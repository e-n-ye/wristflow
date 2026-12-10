#include "mark_dial.h"
#include "wristflow_ui.h"
#include <math.h>

/* Geometry at the full 390×450 size. */
#define DIAL_W 390.0f
#define DIAL_H 450.0f
#define RING_INSET 22.0f
#define RING_RADIUS 70.0f
#define HOUR_LENGTH 100.0f
#define MINUTE_LENGTH 160.0f
#define HAND_WIDTH 8.0f
#define PI_F 3.14159265f

typedef struct {
    float cx, cy, scale;
} frame_t;

/* Distance from the centre to the ring along a ray at angle (0 = 12 o'clock). */
static float ring_distance(float angle, float scale)
{
    float a = (DIAL_W / 2 - RING_INSET) * scale, b = (DIAL_H / 2 - RING_INSET) * scale;
    float r = RING_RADIUS * scale;
    float dx = fabsf(sinf(angle)), dy = fabsf(cosf(angle));
    if (dx > 1e-4f && (a / dx) * dy <= b - r) return a / dx;
    if (dy > 1e-4f && (b / dy) * dx <= a - r) return b / dy;
    float cx = a - r, cy = b - r, dc = dx * cx + dy * cy;
    return dc + sqrtf(dc * dc - (cx * cx + cy * cy) + r * r);
}

static lv_point_precise_t polar(const frame_t *frame, float angle, float distance)
{
    return (lv_point_precise_t){(lv_value_precise_t)lroundf(frame->cx + sinf(angle) * distance),
                                (lv_value_precise_t)lroundf(frame->cy - cosf(angle) * distance)};
}

static int32_t scaled(float value, float scale)
{
    int32_t result = (int32_t)lroundf(value * scale);
    return result < 1 ? 1 : result;
}

static void segment(lv_layer_t *layer, const frame_t *frame, float angle, float from, float to,
                    float width, lv_color_t color, bool round)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = color;
    line.width = scaled(width, frame->scale);
    line.round_start = round;
    line.round_end = round;
    line.p1 = polar(frame, angle, from);
    line.p2 = polar(frame, angle, to);
    lv_draw_line(layer, &line);
}

static void draw_ticks(lv_layer_t *layer, const frame_t *frame, wristflow_mark_dial_style_t style)
{
    for (unsigned tick = 0; tick < 60; ++tick) {
        bool quarter = tick % 15 == 0;
        if (style == WRISTFLOW_MARK_DIAL_AOD && !quarter) continue;
        float angle = (float)tick * PI_F / 30.0f;
        float outer = ring_distance(angle, frame->scale);
        if (style == WRISTFLOW_MARK_DIAL_AOD)
            segment(layer, frame, angle, outer - 18 * frame->scale, outer, 2, FG_SECONDARY, false);
        else if (quarter)
            segment(layer, frame, angle, outer - 18 * frame->scale, outer, 4, FG_PRIMARY, false);
        else
            segment(layer, frame, angle, outer - 9 * frame->scale, outer, 2, FG_SECONDARY, false);
    }
}

static void draw_hands(lv_layer_t *layer, const frame_t *frame, wristflow_mark_dial_style_t style,
                       unsigned hour, unsigned minute)
{
    float minute_angle = (float)minute * PI_F / 30.0f;
    float hour_angle = ((float)(hour % 12U) + (float)minute / 60.0f) * PI_F / 6.0f;
    float hour_length = HOUR_LENGTH * frame->scale, minute_length = MINUTE_LENGTH * frame->scale;
    if (style == WRISTFLOW_MARK_DIAL_MAIN) {
        segment(layer, frame, hour_angle, 0, hour_length, HAND_WIDTH, FG_PRIMARY, true);
        segment(layer, frame, minute_angle, 0, minute_length, HAND_WIDTH, ACCENT_SYSTEM, true);
        return;
    }
    /* Outlined hands: a grey capsule with a black core, then the centre ring. */
    segment(layer, frame, hour_angle, 0, hour_length, HAND_WIDTH + 2, FG_SECONDARY, true);
    segment(layer, frame, hour_angle, 0, hour_length, HAND_WIDTH - 2, BG_BLACK, true);
    segment(layer, frame, minute_angle, 0, minute_length, HAND_WIDTH + 2, FG_SECONDARY, true);
    segment(layer, frame, minute_angle, 0, minute_length, HAND_WIDTH - 2, BG_BLACK, true);
    lv_draw_arc_dsc_t ring;
    lv_draw_arc_dsc_init(&ring);
    ring.center = (lv_point_t){(int32_t)lroundf(frame->cx), (int32_t)lroundf(frame->cy)};
    ring.radius = (uint16_t)scaled(8, frame->scale);
    ring.width = scaled(8, frame->scale);
    ring.start_angle = 0;
    ring.end_angle = 360;
    ring.color = BG_BLACK;
    lv_draw_arc(layer, &ring);
    ring.width = scaled(2, frame->scale);
    ring.color = FG_SECONDARY;
    lv_draw_arc(layer, &ring);
}

static void draw_dial(lv_event_t *event)
{
    lv_obj_t *dial = lv_event_get_target_obj(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    wristflow_mark_dial_style_t style = (wristflow_mark_dial_style_t)(uintptr_t)lv_event_get_user_data(event);
    lv_area_t area;
    lv_obj_get_coords(dial, &area);
    float width = (float)lv_area_get_width(&area), height = (float)lv_area_get_height(&area);
    float scale = fminf(width / DIAL_W, height / DIAL_H);
    frame_t frame = {area.x1 + width / 2.0f, area.y1 + height / 2.0f, scale};
    draw_ticks(layer, &frame, style);
    uintptr_t stored = (uintptr_t)lv_obj_get_user_data(dial);
    if (stored) draw_hands(layer, &frame, style, (unsigned)(stored - 1U) / 60U, (unsigned)(stored - 1U) % 60U);
}

void wristflow_mark_dial_set(lv_obj_t *dial, wristflow_mark_dial_style_t style,
                             bool valid, unsigned hour, unsigned minute)
{
    if (!lv_obj_has_flag(dial, LV_OBJ_FLAG_USER_1)) {
        lv_obj_add_event_cb(dial, draw_dial, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)style);
        lv_obj_add_flag(dial, LV_OBJ_FLAG_USER_1);
    }
    uintptr_t stored = valid ? (uintptr_t)((hour % 24U) * 60U + minute % 60U) + 1U : 0U;
    if ((uintptr_t)lv_obj_get_user_data(dial) == stored) return;
    lv_obj_set_user_data(dial, (void *)stored);
    lv_obj_invalidate(dial);
}
