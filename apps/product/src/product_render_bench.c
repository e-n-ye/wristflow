#ifdef WF_RENDER_BENCH
#include "product_render_bench.h"
#include <finsh.h>
#include <msh.h>
#include <rtthread.h>
#include <rthw.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(RT_TICK_PER_SECOND == 1000, "bench requires millisecond ticks");

enum { PREP_MS = 450, LEG_MS = 1200, LEGS = 4, BREATHING_MS = 6000, WINDOW_LIMIT_MS = 8000, MAX_FRAMES = 512 };
typedef enum { MENU, MENU_IMAGES, WATCH, CARDS, ACTIVITY_OVERVIEW, ACTIVITY_METRICS, BREATHING } scenario_t;
static const char *const scenario_names[] = {
    "menu", "menu-images", "watch", "cards", "activity-overview", "activity-metrics", "breathing"
};
typedef enum { IDLE, QUEUED, PREPARING, RUNNING, DONE } state_t;

typedef struct {
    uint16_t at_ms, render_ms, flush_ms, wait_ms, chunks;
    uint8_t leg, snap;
    uint32_t pixels;
} frame_t;

/* The single HCPU publishes request/result ownership with the IRQ lock.
 * Only the UI thread touches LVGL. FinSH reads frames only after DONE. */
static volatile state_t state;
static struct {
    scenario_t scenario;
    wristflow_surface_t surface;
    lv_obj_t *screen, *scroll, *training, *breathing_end;
    lv_display_t *display;
    bool interrupted, horizontal, snap, leg_end, hook, owns_scene;
    unsigned leg, count, phase_ms[2], handler_ms[2];
    uint32_t prepared_at, started_at, leg_at;
    int32_t origin, target, snap_target, last_pos;
    unsigned card_page;
    const char *error;
    uint32_t render_start, flush_start, wait_start;
    frame_t frame, frames[MAX_FRAMES];
} bench;

static void display_event(lv_event_t *event)
{
    uint32_t now = rt_tick_get();
    frame_t *frame = &bench.frame;
    switch (lv_event_get_code(event)) {
    case LV_EVENT_REFR_START:
        *frame = (frame_t){.at_ms = now - bench.started_at, .leg = bench.leg, .snap = bench.snap};
        break;
    case LV_EVENT_RENDER_START:
        bench.render_start = now;
        break;
    case LV_EVENT_RENDER_READY: {
        uint32_t span = now - bench.render_start;
        uint32_t io = frame->flush_ms + frame->wait_ms;
        frame->render_ms = span >= io ? span - io : 0;
        break;
    }
    case LV_EVENT_FLUSH_START:
        bench.flush_start = now;
        frame->chunks++;
        frame->pixels += lv_area_get_size(lv_event_get_param(event));
        break;
    case LV_EVENT_FLUSH_FINISH:
        frame->flush_ms += now - bench.flush_start;
        break;
    case LV_EVENT_FLUSH_WAIT_START:
        bench.wait_start = now;
        break;
    case LV_EVENT_FLUSH_WAIT_FINISH:
        frame->wait_ms += now - bench.wait_start;
        break;
    case LV_EVENT_REFR_READY:
        if (!frame->chunks) break;
        if (bench.count == MAX_FRAMES) bench.error = "frame_capacity";
        else bench.frames[bench.count++] = *frame;
        break;
    default:
        break;
    }
}

static void finish(wristflow_ui_shell_t *shell, const char *error)
{
    if (bench.hook) lv_display_remove_event_cb_with_user_data(bench.display, display_event, NULL);
    /* End our session before returning home, which would otherwise ask for confirmation.
     * On interruption the user's navigation and any overlay take precedence. */
    if (bench.breathing_end && wristflow_ui_shell_navigation(shell)->surface == bench.surface &&
        lv_obj_is_valid(bench.breathing_end))
        lv_obj_send_event(bench.breathing_end, LV_EVENT_SHORT_CLICKED, NULL);
    if (bench.owns_scene && wristflow_ui_shell_display_phase(shell) == WRISTFLOW_DISPLAY_ACTIVE &&
        wristflow_ui_shell_navigation(shell)->surface == bench.surface &&
        !wristflow_ui_shell_charging_active(shell) && !wristflow_ui_shell_reminder_active(shell) &&
        !wristflow_ui_shell_notification_active(shell)) {
        if (!bench.interrupted && (bench.surface != WRISTFLOW_SURFACE_HOME || bench.scenario == CARDS)) {
            if (!wristflow_ui_shell_home(shell) && bench.scenario == BREATHING && !error)
                error = "return_home_failed";
        }
        else if (bench.horizontal && bench.scroll && lv_screen_active() == bench.screen &&
                 !lv_obj_is_scrolling(bench.scroll))
            lv_obj_update_snap(bench.scroll, LV_ANIM_ON);
    }
    bench.error = error;
    rt_base_t level = rt_hw_interrupt_disable();
    state = DONE;
    rt_hw_interrupt_enable(level);
}

static unsigned activity_card_page(const wristflow_ui_shell_t *shell)
{
    const wristflow_layout_t *layout = wristflow_ui_shell_layout(shell);
    if (layout) {
        for (unsigned page = 0; page < layout->count; page++) {
            const wristflow_layout_page_t *entry = &layout->pages[page];
            for (unsigned slot = 0; slot < wristflow_template_slots(entry->template_id); slot++) {
                const wristflow_component_t *card = &entry->slots[slot];
                if (card->size == WRISTFLOW_CARD_HALF && !strcmp(card->app_id, "activity"))
                    return page + 1; /* carousel page 0 is the watchface */
            }
        }
    }
    return 0;
}

static bool prepare_path(wristflow_ui_shell_t *shell)
{
    int32_t from = 0, to = 0;
    const char *name = "activity_scroll";
    bench.screen = lv_screen_active();
    if (bench.horizontal) name = "demo_carousel";
    else if (bench.surface == WRISTFLOW_SURFACE_LAUNCHER) name = "launcher_list";
    bench.scroll = lv_obj_find_by_name(bench.screen, name);
    if (!bench.scroll || lv_obj_has_flag(bench.scroll, LV_OBJ_FLAG_HIDDEN)) return false;
    lv_obj_update_layout(bench.screen);
    if (bench.horizontal) {
        int32_t width = lv_obj_get_width(bench.scroll);
        unsigned page = bench.scenario == CARDS ? activity_card_page(shell) : 1;
        wristflow_carousel_snapshot_t home;
        if (!page || width <= 0 || !wristflow_ui_shell_carousel_snapshot(shell, &home) ||
            !home.settled || page >= home.pages || home.pages < 2) return false;
        from = (int32_t)page * width;
        to = from + width;
        bench.card_page = page;
    } else if (bench.surface == WRISTFLOW_SURFACE_LAUNCHER) {
        int32_t max = lv_obj_get_scroll_y(bench.scroll) + lv_obj_get_scroll_bottom(bench.scroll);
        const int32_t distance = 440;
        if (max < distance) return false;
        from = bench.scenario == MENU_IMAGES ? max - distance : 0;
        to = from + distance;
    } else if (bench.scenario == ACTIVITY_OVERVIEW) {
        to = 450;
    } else {
        from = 450;
        to = 876;
    }
    bench.origin = from;
    bench.target = to;
    bench.last_pos = from;
    if (bench.horizontal) lv_obj_scroll_to_x(bench.scroll, from, LV_ANIM_OFF);
    else lv_obj_scroll_to_y(bench.scroll, from, LV_ANIM_OFF);
    return true;
}

static bool start_breathing(void)
{
    bench.screen = lv_screen_active();
    lv_obj_t *start = lv_obj_find_by_name(bench.screen, "breathing_start");
    lv_obj_t *end = lv_obj_find_by_name(bench.screen, "breathing_end");
    bench.training = lv_obj_find_by_name(bench.screen, "breathing_training_panel");
    if (!start || !end || !bench.training || !lv_obj_is_visible(start)) return false;
    bench.breathing_end = end;
    lv_obj_send_event(start, LV_EVENT_SHORT_CLICKED, NULL);
    return lv_obj_is_visible(bench.training);
}

void wf_render_bench_interrupt(void)
{
    if (state == PREPARING || state == RUNNING) bench.interrupted = true;
}

bool wf_render_bench_poll(wristflow_ui_shell_t *shell, bool eligible)
{
    state_t current = state;
    if (current == QUEUED) {
        rt_base_t level = rt_hw_interrupt_disable();
        current = state;
        if (current == QUEUED) state = PREPARING;
        rt_hw_interrupt_enable(level);
    }
    if (current != QUEUED && current != PREPARING && current != RUNNING) return false;
    uint32_t now = rt_tick_get();
    const wristflow_navigation_t *navigation = wristflow_ui_shell_navigation(shell);
    if (!eligible || bench.interrupted || wristflow_ui_shell_display_phase(shell) != WRISTFLOW_DISPLAY_ACTIVE ||
        wristflow_ui_shell_endurance(shell) || wristflow_ui_shell_charging_active(shell) ||
        wristflow_ui_shell_notification_active(shell) || wristflow_ui_shell_reminder_active(shell)) {
        finish(shell, "interrupted_or_display_unavailable");
        return false;
    }
    if (current == QUEUED) {
        wristflow_carousel_snapshot_t home;
        if (!wristflow_ui_shell_carousel_snapshot(shell, &home) || !home.settled || home.page != 0) {
            finish(shell, "start_on_idle_watchface");
            return false;
        }
        bench.owns_scene = true;
        bench.horizontal = bench.scenario == WATCH || bench.scenario == CARDS;
        bench.surface = bench.horizontal ? WRISTFLOW_SURFACE_HOME : WRISTFLOW_SURFACE_LAUNCHER;
        bench.prepared_at = now;
        if (bench.horizontal) {
            if (!prepare_path(shell)) finish(shell, "scene_unavailable");
        } else if (!wristflow_ui_shell_key(shell)) {
            finish(shell, "scene_unavailable");
        }
        return false;
    }
    if (navigation->surface != bench.surface || (bench.screen && lv_screen_active() != bench.screen)) {
        finish(shell, "scene_changed");
        return false;
    }
    if (current == PREPARING) {
        if (now - bench.prepared_at < PREP_MS) return false;
        if (bench.surface == WRISTFLOW_SURFACE_LAUNCHER &&
            (bench.scenario == ACTIVITY_OVERVIEW || bench.scenario == ACTIVITY_METRICS ||
             bench.scenario == BREATHING)) {
            wristflow_surface_t destination = bench.scenario == BREATHING ?
                WRISTFLOW_SURFACE_BREATHING : WRISTFLOW_SURFACE_ACTIVITY;
            if (!wristflow_ui_shell_open(shell, destination)) {
                finish(shell, "scene_unavailable");
            } else {
                bench.surface = destination;
                bench.prepared_at = now;
            }
            return false;
        }
        if (bench.scenario != BREATHING && !bench.scroll) {
            if (!prepare_path(shell)) finish(shell, "scene_unavailable");
            else bench.prepared_at = now;
            return false;
        }
        bench.started_at = bench.leg_at = now;
        bench.display = lv_display_get_default();
        lv_display_add_event_cb(bench.display, display_event, LV_EVENT_ALL, NULL);
        bench.hook = true;
        if (bench.scenario == BREATHING && !start_breathing()) {
            finish(shell, "breathing_start_failed");
            return false;
        }
        state = RUNNING;
    }
    if (bench.error || now - bench.started_at >= WINDOW_LIMIT_MS) {
        finish(shell, bench.error ? bench.error : "motion_timeout");
        return false;
    }
    if (bench.scenario == BREATHING) {
        if (!lv_obj_is_visible(bench.training)) {
            finish(shell, "scene_changed");
            return false;
        }
        if (now - bench.started_at >= BREATHING_MS) {
            bench.phase_ms[0] = now - bench.started_at;
            finish(shell, bench.count > 1 ? NULL : "insufficient_frames");
            return false;
        }
        return true;
    }
    if (bench.leg_end && (!bench.snap || !lv_obj_is_scrolling(bench.scroll))) {
        if (bench.snap && lv_obj_get_scroll_x(bench.scroll) != bench.snap_target) {
            finish(shell, "snap_target_mismatch");
            return false;
        }
        bench.phase_ms[bench.snap] += now - bench.leg_at;
        bench.snap = bench.leg_end = false;
        if (++bench.leg == LEGS) {
            finish(shell, bench.count > 1 ? NULL : "insufficient_frames");
            return false;
        }
        bench.leg_at = now;
    }
    if (!bench.leg_end) {
        int32_t from = bench.leg % 2 ? bench.target : bench.origin;
        int32_t to = bench.leg % 2 ? bench.origin : bench.target;
        uint32_t elapsed = now - bench.leg_at;
        if (bench.horizontal && elapsed >= LEG_MS) {
            bench.phase_ms[0] += elapsed;
            bench.snap_target = to;
            bench.snap = bench.leg_end = true;
            bench.leg_at = now;
            lv_obj_update_snap(bench.scroll, LV_ANIM_ON);
        } else {
            /* Leave a quarter of the page to the native snap after the linear drag. */
            int32_t distance = to - from;
            if (bench.horizontal) distance = distance * 3 / 4;
            int32_t pos = from + distance * (int32_t)LV_MIN(elapsed, LEG_MS) / LEG_MS;
            if (pos != bench.last_pos) {
                if (bench.horizontal) lv_obj_scroll_to_x(bench.scroll, pos, LV_ANIM_OFF);
                else lv_obj_scroll_to_y(bench.scroll, pos, LV_ANIM_OFF);
                bench.last_pos = pos;
            }
            bench.leg_end = elapsed >= LEG_MS;
        }
    }
    return true;
}

void wf_render_bench_timer_elapsed(uint32_t elapsed_ms)
{
    bench.handler_ms[bench.snap] += elapsed_ms;
}

static uint16_t sorted[MAX_FRAMES];

static int compare_ms(const void *p, const void *q)
{
    return (int)*(const uint16_t *)p - (int)*(const uint16_t *)q;
}

static void timing(const char *label, unsigned phase, unsigned metric)
{
    unsigned count = 0;
    for (unsigned i = 0; i < bench.count; i++) {
        const frame_t *frame = &bench.frames[i];
        if (frame->snap != phase) continue;
        if (metric == 0) {
            if (i && bench.frames[i - 1].leg == frame->leg && bench.frames[i - 1].snap == phase)
                sorted[count++] = frame->at_ms - bench.frames[i - 1].at_ms;
        } else {
            sorted[count++] = metric == 1 ? frame->render_ms : metric == 2 ? frame->flush_ms : frame->wait_ms;
        }
    }
    if (!count) return;
    qsort(sorted, count, sizeof(sorted[0]), compare_ms);
    unsigned twice_median = sorted[count / 2] + sorted[(count - 1) / 2];
    rt_kprintf(" %s_med_ms_x2=%u %s_p95_ms=%u", label, twice_median, label,
               sorted[(count * 95 + 99) / 100 - 1]);
}

static int snapshot(const char *when)
{
    char system[] = "sysinfo", pm[] = "pm_dump";
    rt_kprintf("[bench] snapshot=%s\n", when);
    int sys_result = msh_exec(system, sizeof(system) - 1);
    /* SDK pm_dump is exported as a void function. Its console output is the receipt. */
    msh_exec(pm, sizeof(pm) - 1);
    return sys_result;
}

static int wf_bench(int argc, char **argv)
{
    unsigned scene = 0;
    if (argc == 2)
        while (scene < sizeof(scenario_names) / sizeof(scenario_names[0]) && strcmp(argv[1], scenario_names[scene])) scene++;
    if (argc != 2 || scene == sizeof(scenario_names) / sizeof(scenario_names[0])) {
        rt_kprintf("wf_bench menu|menu-images|watch|cards|activity-overview|activity-metrics|breathing\n");
        return -1;
    }
    if (state != IDLE) {
        rt_kprintf("[bench] busy\n");
        return -1;
    }
    if (snapshot("before")) {
        rt_kprintf("[bench] end error=snapshot_before\n");
        return -1;
    }
    memset(&bench, 0, sizeof(bench));
    bench.scenario = (scenario_t)scene;
    rt_kprintf("[bench] request scene=%s\n", scenario_names[scene]);
    rt_base_t level = rt_hw_interrupt_disable();
    uint32_t requested_at = rt_tick_get();
    state = QUEUED;
    rt_hw_interrupt_enable(level);
    while (state != DONE) {
        /* An asleep UI may never accept the pending request. Cancel only while queued. */
        if (rt_tick_get() - requested_at >= 1500) {
            level = rt_hw_interrupt_disable();
            bool unclaimed = state == QUEUED;
            if (unclaimed) state = IDLE;
            rt_hw_interrupt_enable(level);
            if (unclaimed) {
                rt_kprintf("[bench] end error=ui_not_ready\n");
                return -1;
            }
        }
        rt_thread_mdelay(25);
    }
    int snapshot_failed = snapshot("after");
    rt_kprintf("[bench] result scene=%s from=%d to=%d card_page=%u frames=%u\n",
               scenario_names[scene], (int)bench.origin, (int)bench.target, bench.card_page, bench.count);
    unsigned phases = bench.horizontal ? 2 : 1;
    for (unsigned phase = 0; phase < phases; phase++) {
        unsigned count = 0;
        for (unsigned i = 0; i < bench.count; i++) if (bench.frames[i].snap == phase) count++;
        unsigned elapsed = bench.phase_ms[phase];
        if (!elapsed) continue;
        const char *label = bench.scenario == BREATHING ? "start" : (phase ? "snap" : "drag");
        rt_kprintf("[bench] phase=%s frames=%u elapsed_ms=%u fps_x100=%u lv_timer_busy_pct=%u",
                   label, count, elapsed, count * 100000 / elapsed,
                   bench.handler_ms[phase] * 100 / elapsed);
        timing("frame", phase, 0);
        timing("render", phase, 1);
        timing("flush", phase, 2);
        timing("wait", phase, 3);
        rt_kprintf("\n");
    }
    rt_kprintf("[bench] csv=leg,snap,at_ms,render_ms,flush_ms,wait_ms,chunks,pixels\n");
    for (unsigned i = 0; i < bench.count; i++) {
        const frame_t *frame = &bench.frames[i];
        rt_kprintf("[bench] %u,%u,%u,%u,%u,%u,%u,%u\n", frame->leg, frame->snap, frame->at_ms,
                   frame->render_ms, frame->flush_ms, frame->wait_ms, frame->chunks, (unsigned)frame->pixels);
    }
    const char *error = snapshot_failed ? "snapshot_after" : bench.error;
    rt_kprintf("[bench] end error=%s\n", error ? error : "none");
    state = IDLE;
    return error ? -1 : 0;
}
MSH_CMD_EXPORT(wf_bench, Measure fixed Product rendering scenarios);
#endif
