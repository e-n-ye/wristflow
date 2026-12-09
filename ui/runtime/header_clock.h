#ifndef WRISTFLOW_HEADER_CLOCK_H
#define WRISTFLOW_HEADER_CLOCK_H
#include "lvgl.h"
#include "watch_core.h"

/* UI-DESIGN header rule (12/03, applied to every app header in UI-7 on
 * 12/09): an invalid device time hides the header time instead of showing
 * "--:--". Watch faces, AOD and endurance keep their own large-time rules. */
static inline void wristflow_header_clock(lv_obj_t *label, const wristflow_watch_snapshot_t *snapshot)
{
    if (!label || !snapshot) return;
    lv_obj_set_flag(label, LV_OBJ_FLAG_HIDDEN, snapshot->time_unavailable);
    if (!snapshot->time_unavailable)
        lv_label_set_text_fmt(label, "%02u:%02u", snapshot->hour_24, snapshot->minute);
}

#endif
