#include "charging_view.h"
#include "wristflow_ui.h"
#include <stdio.h>

struct wristflow_charging_view {
    lv_obj_t *root;
    uint32_t seen_cycle, cycle;
    bool active;
    bool time_unavailable;
    uint8_t hour, minute;
    wristflow_charge_display_t charge;
    bool percent_valid;
    uint8_t percent;
};

#define CHARGING_SEGMENTS 24U

/* UI batch 8 (R5 C): segments run clockwise from the top-left corner. The
 * edge flow while charging is a follow-up; this paints the resting state. */
unsigned wristflow_charging_view_lit_segments(bool percent_valid, uint8_t percent,
    wristflow_charge_display_t charge)
{
    if (!percent_valid || charge == WF_POWER_CHARGE_FAULT) return 0;
    if (charge == WF_POWER_CHARGE_FULL) return CHARGING_SEGMENTS;
    unsigned value = LV_MIN(percent, 100U);
    unsigned lit = (value*CHARGING_SEGMENTS+50U)/100U;
    return value && !lit ? 1U : lit;
}

static void paint_segments(lv_obj_t *root, unsigned lit)
{
    for (unsigned i = 0; i < CHARGING_SEGMENTS; ++i) {
        char name[20]; snprintf(name, sizeof name, "charging_seg_%u", i);
        lv_obj_set_style_bg_color(lv_obj_find_by_name(root, name),
            i < lit ? STATUS_SUCCESS : CONTROL_OFF, 0);
    }
}

wristflow_charging_view_t *wristflow_charging_view_create(void)
{
    wristflow_charging_view_t *view = lv_malloc_zeroed(sizeof *view);
    LV_ASSERT_MALLOC(view);
    return view;
}

bool wristflow_charging_view_update(wristflow_charging_view_t *view,
    const wristflow_watch_snapshot_t *snapshot, bool allow_present)
{
    if (!view || !snapshot) return false;
    uint32_t cycle = snapshot->power.charge_cycle;
    if (view->active && view->cycle != cycle) wristflow_charging_view_dismiss(view);
    bool opened = false;
    if (!view->active && cycle && cycle != view->seen_cycle && allow_present &&
        snapshot->power.charge == WF_POWER_CHARGE_ACTIVE) {
        if (!view->root) {
            view->root = charging_panel_create(lv_layer_top());
            lv_obj_remove_flag(view->root, LV_OBJ_FLAG_EVENT_BUBBLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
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
        paint_segments(view->root, wristflow_charging_view_lit_segments(
            view->percent_valid, view->percent, view->charge));
    }
    return opened;
}

void wristflow_charging_view_cover(wristflow_charging_view_t *view, bool covered)
{
    if (!view || !view->root) return;
    lv_obj_set_flag(view->root, LV_OBJ_FLAG_HIDDEN, !view->active || covered);
    if (view->active && !covered) lv_obj_move_foreground(view->root);
}

void wristflow_charging_view_dismiss(wristflow_charging_view_t *view)
{
    if (!view) return;
    view->active = false;
    if (view->root) lv_obj_add_flag(view->root, LV_OBJ_FLAG_HIDDEN);
}
bool wristflow_charging_view_active(const wristflow_charging_view_t *view)
{ return view && view->active; }
void wristflow_charging_view_destroy(wristflow_charging_view_t *view)
{
    if (!view) return;
    if (view->root) lv_obj_delete(view->root);
    lv_free(view);
}
