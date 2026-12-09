#ifndef WRISTFLOW_COMPASS_VIEW_H
#define WRISTFLOW_COMPASS_VIEW_H
#include "lvgl.h"
#include "compass.h"
#include "watch_core.h"

typedef enum {
    WRISTFLOW_COMPASS_UNAVAILABLE,
    WRISTFLOW_COMPASS_HEADING,
    WRISTFLOW_COMPASS_CALIBRATING
} wristflow_compass_display_state_t;

/* UI-thread display input only. The future provider owns calibration and age. */
typedef struct {
    wristflow_compass_display_state_t state;
    unsigned heading_degrees; /* Clockwise from north, valid only in [0, 359]. */
    bool uncalibrated;
    wf_compass_reason_t reason;
} wristflow_compass_display_t;

void wristflow_compass_render(lv_obj_t *root, const wristflow_compass_display_t *display);
/* Header clock; hidden while the device time is invalid (UI-DESIGN header rule). */
void wristflow_compass_clock(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot);
#endif
