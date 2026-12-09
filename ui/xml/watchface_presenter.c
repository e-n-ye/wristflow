#include "watchface_presenter.h"

bool wristflow_watchface_set_time(lv_obj_t *screen, unsigned int hour_24,
                                 unsigned int minute)
{
    if (screen == NULL || hour_24 >= 24 || minute >= 60)
        return false;
    lv_obj_t *hour = lv_obj_find_by_name(screen, "large_hour");
    lv_obj_t *minutes = lv_obj_find_by_name(screen, "large_minute");
    if (hour == NULL || minutes == NULL)
        return false;
    lv_label_set_text_fmt(hour, "%02u", hour_24);
    lv_label_set_text_fmt(minutes, "%02u", minute);
    return true;
}
