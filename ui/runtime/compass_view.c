#include "compass_view.h"
#include "wristflow_ui.h"
#include <stdint.h>
#include <stdio.h>

/* UI-5 heading tape: 4 px per degree, a tick every 5 degrees, a taller tick
 * every 15 degrees and a label at every 30 degree number or 45 degree point.
 * The tape's user data holds heading + 1, or 0 when the heading is unknown. */
#define TAPE_PX_PER_DEGREE 4
#define TAPE_TICK_BOTTOM 52

static lv_obj_t *named(lv_obj_t *root, const char *name)
{
    lv_obj_t *object = lv_obj_find_by_name(root, name);
    LV_ASSERT(object);
    return object;
}

static void tape_label(lv_layer_t *layer, int x, int y, int angle)
{
    static const char *const points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    char text[8];
    if (angle % 45 == 0) snprintf(text, sizeof text, "%s", points[angle / 45]);
    else snprintf(text, sizeof text, "%d", angle);
    lv_draw_label_dsc_t label; lv_draw_label_dsc_init(&label);
    label.text = text; label.text_local = 1; label.font = body_20; label.align = LV_TEXT_ALIGN_CENTER;
    label.color = angle % 45 == 0 ? FG_PRIMARY : FG_SECONDARY;
    lv_area_t area = {x - 24, y, x + 24, y + 22};
    lv_draw_label(layer, &label, &area);
}

static void draw_tape(lv_event_t *event)
{
    lv_obj_t *tape = lv_event_get_target_obj(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    uintptr_t stored = (uintptr_t)lv_obj_get_user_data(tape);
    bool valid = stored != 0;
    int heading = valid ? (int)stored - 1 : 0;
    lv_area_t area; lv_obj_get_coords(tape, &area);
    int centre = (area.x1 + area.x2 + 1) / 2, half = lv_area_get_width(&area) / 2;
    int first = heading - half / TAPE_PX_PER_DEGREE, last = heading + half / TAPE_PX_PER_DEGREE;
    lv_draw_line_dsc_t line; lv_draw_line_dsc_init(&line);
    line.width = 2;
    for (int degree = first - (first % 5 + 5) % 5; degree <= last; degree += 5) {
        int angle = (degree % 360 + 360) % 360;
        int x = centre + (degree - heading) * TAPE_PX_PER_DEGREE;
        if (x < area.x1 + 1 || x > area.x2 - 1) continue;
        bool major = angle % 15 == 0;
        line.color = !valid ? CONTROL_OFF : major ? FG_SECONDARY : FG_MUTED;
        line.p1 = (lv_point_precise_t){x, area.y1 + TAPE_TICK_BOTTOM - (major ? 16 : 8)};
        line.p2 = (lv_point_precise_t){x, area.y1 + TAPE_TICK_BOTTOM};
        lv_draw_line(layer, &line);
        if (valid && (angle % 30 == 0 || angle % 45 == 0) && x - 24 >= area.x1 && x + 24 <= area.x2)
            tape_label(layer, x, area.y1, angle);
    }
}

void wristflow_compass_render(lv_obj_t *root, const wristflow_compass_display_t *display)
{
    if (!root) return;
    bool calibrating = display && display->state == WRISTFLOW_COMPASS_CALIBRATING;
    bool valid = display && display->state == WRISTFLOW_COMPASS_HEADING && display->heading_degrees < 360;
    lv_obj_set_flag(named(root, "compass_dial"), LV_OBJ_FLAG_HIDDEN, calibrating);
    lv_obj_set_flag(named(root, "compass_calibration_panel"), LV_OBJ_FLAG_HIDDEN, !calibrating);
    if (calibrating) return;

    lv_obj_t *tape = named(root, "compass_tape");
    if (!lv_obj_has_flag(tape, LV_OBJ_FLAG_USER_1)) {
        lv_obj_add_event_cb(tape, draw_tape, LV_EVENT_DRAW_MAIN, NULL);
        lv_obj_add_flag(tape, LV_OBJ_FLAG_USER_1);
    }
    lv_obj_set_user_data(tape, (void *)(uintptr_t)(valid ? display->heading_degrees + 1U : 0U));
    lv_obj_invalidate(tape);

    static const char *const directions[] = {"北", "东北", "东", "东南", "南", "西南", "西", "西北"};
    char heading[16];
    if (valid) snprintf(heading, sizeof heading, "%u°", display->heading_degrees);
    else snprintf(heading, sizeof heading, "--°");
    lv_label_set_text(named(root, "compass_heading"), heading);
    lv_label_set_text(named(root, "compass_direction"), valid ? directions[((display->heading_degrees + 22) / 45) % 8] : "--");
    const char *status = "等待数据";
    if (display && (display->reason == WF_COMPASS_IO_FAILURE || display->reason == WF_COMPASS_SELFTEST_FAILURE))
        status = "测量失败";
    else if (display && display->reason == WF_COMPASS_BUSY) status = "暂不可用";
    lv_label_set_text(named(root, "compass_status"), valid ? "" : status);
    lv_label_set_text(named(root, "compass_notice"), display && display->uncalibrated ? "未校准，请保持水平" : "");
    /* No data: no north indication, only the neutral tape and the reason. */
    const char *const reading[] = {"compass_heading", "compass_direction", "compass_index"};
    for (unsigned i = 0; i < sizeof reading / sizeof reading[0]; ++i)
        lv_obj_set_flag(named(root, reading[i]), LV_OBJ_FLAG_HIDDEN, !valid);
    lv_obj_set_flag(named(root, "compass_unavailable"), LV_OBJ_FLAG_HIDDEN, valid);
}

void wristflow_compass_clock(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    if (!root || !snapshot) return;
    lv_obj_t *clock = named(root, "compass_clock");
    /* UI-DESIGN header rule: an invalid device time hides the header time. */
    lv_obj_set_flag(clock, LV_OBJ_FLAG_HIDDEN, snapshot->time_unavailable);
    if (!snapshot->time_unavailable)
        lv_label_set_text_fmt(clock, "%02u:%02u", snapshot->hour_24, snapshot->minute);
}
