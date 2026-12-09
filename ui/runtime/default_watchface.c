#include "watchface.h"
#include "face_date.h"
#include "mount_screen.h"
#include "watchface_presenter.h"

static lv_obj_t *create(lv_obj_t *parent)
{
    return wristflow_mount_screen(parent, screen_watchface_create());
}

static void update(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    if (snapshot->time_unavailable) {
        lv_label_set_text(lv_obj_find_by_name(root, "large_hour"), "--");
        lv_label_set_text(lv_obj_find_by_name(root, "large_minute"), "--");
    } else {
        bool updated = wristflow_watchface_set_time(root, snapshot->hour_24, snapshot->minute);
        LV_ASSERT(updated);
        (void)updated;
    }

    lv_obj_t *label = lv_obj_find_by_name(root, "large_date");
    wristflow_face_date_t date;
    bool available = wristflow_face_date(snapshot, &date);
    lv_obj_set_flag(label, LV_OBJ_FLAG_HIDDEN, !available);
    if (available)
        lv_label_set_text_fmt(label, "%u月%u日 %s", date.month, date.day, date.weekday);
}

const wristflow_watchface_t wristflow_default_watchface = {
    "large", create, update, NULL, NULL
};
