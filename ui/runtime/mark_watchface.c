#include "watchface.h"
#include "activity_view.h"
#include "face_date.h"
#include "mark_dial.h"
#include "mount_screen.h"
#include "product_state.h"
#include "wristflow_ui.h"
#include <stdio.h>
#include <string.h>

/* 12/10 UI-8d 「刻」: XML owns the labels; mark_dial draws ticks and hands. */
static lv_obj_t *named(lv_obj_t *root, const char *name)
{
    lv_obj_t *object = lv_obj_find_by_name(root, name);
    LV_ASSERT(object);
    return object;
}

static void text(lv_obj_t *label, const char *value)
{
    if (strcmp(lv_label_get_text(label), value)) lv_label_set_text(label, value);
}

static lv_obj_t *create(lv_obj_t *parent)
{
    return wristflow_mount_screen(parent, screen_watchface_mark_create());
}

static void update(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    wristflow_mark_dial_set(named(root, "mark_dial"), WRISTFLOW_MARK_DIAL_MAIN, !snapshot->time_unavailable,
        snapshot->hour_24, snapshot->minute);
    char value[32];
    wristflow_face_date_t date;
    bool available = wristflow_face_date(snapshot, &date);
    lv_obj_set_flag(named(root, "mark_date_box"), LV_OBJ_FLAG_HIDDEN, !available);
    if (available) {
        snprintf(value, sizeof value, "%u", date.day);
        text(named(root, "mark_date"), value);
    }
    const wristflow_activity_metric_t *steps = wristflow_activity_metric(snapshot, "steps");
    if (steps && steps->total_valid) snprintf(value, sizeof value, "%lu 步", (unsigned long)steps->total);
    else snprintf(value, sizeof value, "-- 步");
    text(named(root, "mark_steps"), value);
}

const wristflow_watchface_t wristflow_mark_watchface = {
    "mark", create, update, NULL, NULL, NULL
};
