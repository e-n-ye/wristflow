#include "charging_view.h"
#include "wristflow_ui.h"
#include <stdio.h>

#define CHARGING_SEGMENTS 24U
#define FLOW_FRAME_MS 20U
#define FLOW_REST_MS 3000U

struct wristflow_charging_view {
    lv_obj_t *root;
    lv_obj_t *segments[CHARGING_SEGMENTS];
    lv_timer_t *flow_timer;
    lv_color_t dim_color, lit_color;
    unsigned lit, target, fade_frame;
    uint32_t seen_cycle, cycle;
    bool active, covered, screen_on, flowing;
    bool time_unavailable;
    uint8_t hour, minute;
    wristflow_charge_display_t charge;
    bool percent_valid;
    uint8_t percent;
};

/* UI batch 8 (R5 C): segments run clockwise from the top-left corner. */
unsigned wristflow_charging_view_lit_segments(bool percent_valid, uint8_t percent,
    wristflow_charge_display_t charge)
{
    if (!percent_valid || charge == WF_POWER_CHARGE_FAULT) return 0;
    if (charge == WF_POWER_CHARGE_FULL) return CHARGING_SEGMENTS;
    unsigned value = LV_MIN(percent, 100U);
    unsigned lit = (value*CHARGING_SEGMENTS+50U)/100U;
    return value && !lit ? 1U : lit;
}

static void paint_segments(wristflow_charging_view_t *view, unsigned lit)
{
    unsigned end = LV_MAX(view->lit, lit);
    for (unsigned i = LV_MIN(view->lit, lit); i < end; ++i)
        lv_obj_set_style_bg_color(view->segments[i],
            i < lit ? view->lit_color : view->dim_color, 0);
    view->lit = lit;
}

static void clear_leading_segment(wristflow_charging_view_t *view)
{
    if (!view->fade_frame) return;
    lv_obj_set_style_bg_color(view->segments[view->lit], view->dim_color, 0);
    view->fade_frame = 0;
}

static void flow_tick(lv_timer_t *timer)
{
    wristflow_charging_view_t *view = lv_timer_get_user_data(timer);
    if (view->lit >= view->target) {
        paint_segments(view, 0);
        lv_timer_set_period(timer, FLOW_FRAME_MS);
        return;
    }
    /* Smoothstep samples. Only the leading segment changes during the sweep. */
    static const uint8_t blend[] = {27, 90, 165, 228, 255};
    lv_color_t color = lv_color_mix(view->lit_color, view->dim_color, blend[view->fade_frame]);
    lv_obj_set_style_bg_color(view->segments[view->lit], color, 0);
    if (++view->fade_frame == sizeof blend) {
        view->fade_frame = 0;
        if (++view->lit == view->target) lv_timer_set_period(timer, FLOW_REST_MS);
    }
}

static void sync_flow(wristflow_charging_view_t *view)
{
    if (!view->root) return;
    bool run = view->active && !view->covered && view->screen_on &&
        view->charge == WF_POWER_CHARGE_ACTIVE && view->target != 0;
    if (run == view->flowing) {
        if (view->active && (!run || view->lit >= view->target)) {
            clear_leading_segment(view);
            if (view->lit > view->target && run) {
                lv_timer_set_period(view->flow_timer, FLOW_REST_MS);
                lv_timer_reset(view->flow_timer);
            }
            paint_segments(view, view->target);
        }
        return;
    }
    view->flowing = run;
    if (run) {
        paint_segments(view, 0);
        lv_timer_set_period(view->flow_timer, FLOW_FRAME_MS);
        lv_timer_reset(view->flow_timer);
        lv_timer_resume(view->flow_timer);
    } else {
        lv_timer_pause(view->flow_timer);
        clear_leading_segment(view);
        if (view->active) paint_segments(view, view->target);
    }
}

wristflow_charging_view_t *wristflow_charging_view_create(void)
{
    wristflow_charging_view_t *view = lv_malloc_zeroed(sizeof *view);
    LV_ASSERT_MALLOC(view);
    view->screen_on = true;
    return view;
}

bool wristflow_charging_view_update(wristflow_charging_view_t *view,
    const wristflow_watch_snapshot_t *snapshot, bool allow_present)
{
    if (!view || !snapshot) return false;
    uint32_t cycle = snapshot->power.charge_cycle;
    if (view->active && view->cycle != cycle) wristflow_charging_view_dismiss(view);
    bool present = cycle == WF_CHARGE_CYCLE_USB_WAKE ?
        snapshot->power.input_observation.valid && snapshot->power.input_observation.good :
        snapshot->power.charge == WF_POWER_CHARGE_ACTIVE;
    bool opened = false;
    if (!view->active && cycle && cycle != view->seen_cycle && allow_present && present) {
        if (!view->root) {
            view->root = charging_panel_create(lv_layer_top());
            lv_obj_remove_flag(view->root, LV_OBJ_FLAG_EVENT_BUBBLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
            for (unsigned i = 0; i < CHARGING_SEGMENTS; ++i) {
                char name[20]; snprintf(name, sizeof name, "charging_seg_%u", i);
                view->segments[i] = lv_obj_find_by_name(view->root, name);
            }
            view->dim_color = lv_obj_get_style_bg_color(view->segments[0], 0);
            view->lit_color = STATUS_SUCCESS;
            view->flow_timer = lv_timer_create(flow_tick, FLOW_FRAME_MS, view);
            lv_timer_pause(view->flow_timer);
        }
        view->seen_cycle = view->cycle = cycle;
        view->active = opened = true;
    }
    if (view->active && (opened || view->time_unavailable != snapshot->time_unavailable ||
        view->hour != snapshot->hour_24 || view->minute != snapshot->minute || view->charge != snapshot->power.charge ||
        view->percent_valid != snapshot->power.estimate_valid || view->percent != snapshot->power.estimated_percent)) {
        view->time_unavailable = snapshot->time_unavailable;
        view->hour = snapshot->hour_24; view->minute = snapshot->minute;
        view->charge = snapshot->power.charge;
        view->percent_valid = snapshot->power.estimate_valid;
        view->percent = snapshot->power.estimated_percent;
        lv_obj_t *clock = lv_obj_find_by_name(view->root, "charging_clock");
        /* R5 C leaves an invalid clock blank instead of a placeholder. */
        if (snapshot->time_unavailable) lv_label_set_text(clock, "");
        else lv_label_set_text_fmt(clock, "%02u:%02u", snapshot->hour_24, snapshot->minute);
        bool fault = snapshot->power.charge == WF_POWER_CHARGE_FAULT;
        lv_obj_t *state = lv_obj_find_by_name(view->root, "charging_state");
        lv_label_set_text(state, wristflow_power_charge_text(&snapshot->power));
        lv_obj_set_style_text_color(state, fault ? FG_DANGER : STATUS_SUCCESS, 0);
        lv_image_set_src(lv_obj_find_by_name(view->root, "charging_bolt"),
            fault ? charging_bolt_fault : charging_bolt);
        lv_obj_t *percent = lv_obj_find_by_name(view->root,"charging_percent");
        if (view->percent_valid) lv_label_set_text_fmt(percent,"~%u%%",view->percent);
        else lv_label_set_text(percent,"--%");
        lv_label_set_text(lv_obj_find_by_name(view->root,"charging_hint"),
            view->percent_valid ? "估算电量" : "电量未知");
        unsigned target = wristflow_charging_view_lit_segments(view->percent_valid, view->percent, view->charge);
        if (view->flowing && target > view->target && view->lit == view->target) {
            lv_timer_set_period(view->flow_timer, FLOW_FRAME_MS);
            lv_timer_reset(view->flow_timer);
        }
        view->target = target;
        sync_flow(view);
    }
    return opened;
}

void wristflow_charging_view_cover(wristflow_charging_view_t *view, bool covered)
{
    if (!view || !view->root) return;
    view->covered = covered;
    lv_obj_set_flag(view->root, LV_OBJ_FLAG_HIDDEN, !view->active || covered);
    if (view->active && !covered) lv_obj_move_foreground(view->root);
    sync_flow(view);
}

void wristflow_charging_view_screen(wristflow_charging_view_t *view, bool on)
{
    if (!view || view->screen_on == on) return;
    view->screen_on = on;
    sync_flow(view);
}

void wristflow_charging_view_dismiss(wristflow_charging_view_t *view)
{
    if (!view) return;
    view->active = false;
    if (view->root) lv_obj_add_flag(view->root, LV_OBJ_FLAG_HIDDEN);
    sync_flow(view);
}
bool wristflow_charging_view_active(const wristflow_charging_view_t *view)
{ return view && view->active; }
void wristflow_charging_view_destroy(wristflow_charging_view_t *view)
{
    if (!view) return;
    if (view->flow_timer) lv_timer_delete(view->flow_timer);
    if (view->root) lv_obj_delete(view->root);
    lv_free(view);
}
