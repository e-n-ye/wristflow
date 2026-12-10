#include "watchface.h"
#include "activity_view.h"
#include "face_date.h"
#include "mount_screen.h"
#include "product_state.h"
#include "weather.h"
#include "weather_screen.h"
#include "wristflow_ui.h"
#include <stdio.h>
#include <string.h>

/* 12/10 UI-8c 「栈」: XML owns geometry; this file only fills values. */
#define CHART_HEIGHT 36
#define BATTERY_FILL 18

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
    return wristflow_mount_screen(parent, screen_watchface_stack_create());
}

static void update_battery(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    char value[16];
    wristflow_battery_text(snapshot, value, sizeof value);
    text(named(root, "stack_battery"), value);
    lv_obj_t *fill = named(root, "stack_battery_fill");
    lv_obj_set_flag(fill, LV_OBJ_FLAG_HIDDEN, snapshot->battery_unavailable);
    unsigned percent = snapshot->battery_percent > 100 ? 100 : snapshot->battery_percent;
    lv_obj_set_width(fill, LV_MAX(2, (int32_t)(percent * BATTERY_FILL + 50) / 100));
    bool charging = snapshot->power.charge == WF_POWER_CHARGE_ACTIVE || snapshot->power.charge == WF_POWER_CHARGE_FULL;
    lv_color_t color = snapshot->power.charge == WF_POWER_CHARGE_FAULT ? FG_DANGER :
        charging ? STATUS_SUCCESS : FG_SECONDARY;
    lv_obj_set_style_bg_color(fill, color, 0);
    lv_obj_set_style_border_color(named(root, "stack_battery_shell"), color, 0);
    lv_obj_set_style_text_color(named(root, "stack_battery"), color, 0);
}

static void update_weather(lv_obj_t *root)
{
    wristflow_weather_data_t weather;
    bool ready = wristflow_weather_get_current(&weather, NULL);
    const void *icon = ready ? wristflow_weather_icon_src(weather.icon, false) : NULL;
    lv_obj_t *image = named(root, "stack_weather_icon");
    if (icon) lv_image_set_src(image, icon);
    lv_obj_set_flag(image, LV_OBJ_FLAG_HIDDEN, icon == NULL);
    lv_obj_set_x(named(root, "stack_temp"), icon ? 64 : 24);
    char value[16];
    if (ready && weather.temperature_valid) snprintf(value, sizeof value, "%d°", weather.temperature);
    else snprintf(value, sizeof value, "--°");
    text(named(root, "stack_temp"), value);
    lv_obj_t *condition = named(root, "stack_condition");
    text(condition, ready ? weather.condition : "暂无天气");
    lv_obj_set_style_text_color(condition, ready && weather.expired ? STATUS_WARNING : FG_SECONDARY, 0);
}

static void update_steps(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    const wristflow_activity_metric_t *steps = wristflow_activity_metric(snapshot, "steps");
    char value[16];
    if (steps && steps->total_valid && steps->total >= 1000)
        snprintf(value, sizeof value, "%lu,%03lu", (unsigned long)(steps->total / 1000),
            (unsigned long)(steps->total % 1000));
    else if (steps && steps->total_valid) snprintf(value, sizeof value, "%lu", (unsigned long)steps->total);
    else snprintf(value, sizeof value, "--");
    text(named(root, "stack_steps"), value);
    uint32_t peak = 0;
    for (unsigned hour = 0; steps && hour < 24; ++hour)
        if ((steps->hours_valid >> hour) & 1U) peak = LV_MAX(peak, steps->hourly[hour]);
    for (unsigned hour = 0; hour < 24; ++hour) {
        char name[16];
        snprintf(name, sizeof name, "stack_bar_%u", hour);
        lv_obj_t *bar = named(root, name);
        bool measured = steps && ((steps->hours_valid >> hour) & 1U) && steps->hourly[hour] && peak;
        /* Unmeasured or zero hours stay as the muted 2 px dash of the baseline. */
        int32_t height = measured ? LV_MAX(4, (int32_t)((uint64_t)steps->hourly[hour] * CHART_HEIGHT / peak)) : 2;
        lv_obj_set_height(bar, height);
        lv_obj_set_y(bar, CHART_HEIGHT - height);
        lv_obj_set_style_bg_color(bar, measured ? FACE_STACK_ACCENT : FG_MUTED, 0);
    }
}

static void update(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot)
{
    char value[32];
    if (snapshot->time_unavailable) snprintf(value, sizeof value, "--:--");
    else snprintf(value, sizeof value, "%02u:%02u", snapshot->hour_24, snapshot->minute);
    text(named(root, "stack_time"), value);
    lv_obj_t *label = named(root, "stack_date");
    wristflow_face_date_t date;
    bool available = wristflow_face_date(snapshot, &date);
    lv_obj_set_flag(label, LV_OBJ_FLAG_HIDDEN, !available);
    if (available) {
        snprintf(value, sizeof value, "%u月%u日 %s", date.month, date.day, date.weekday);
        text(label, value);
    }
    update_battery(root, snapshot);
    update_weather(root);
    update_steps(root, snapshot);
}

static void status(lv_obj_t *root, const wristflow_face_status_t *status)
{
    lv_obj_set_flag(named(root, "stack_bluetooth"), LV_OBJ_FLAG_HIDDEN, !status->phone_connected);
    bool notices = status->notifications > 0;
    lv_obj_set_flag(named(root, "stack_notice_dot"), LV_OBJ_FLAG_HIDDEN, !notices);
    lv_obj_set_flag(named(root, "stack_notice_count"), LV_OBJ_FLAG_HIDDEN, !notices);
    char value[16];
    snprintf(value, sizeof value, "%u", status->notifications > 99 ? 99 : status->notifications);
    text(named(root, "stack_notice_count"), value);
    if (status->alarm_valid) snprintf(value, sizeof value, "%02u:%02u", status->alarm_hour, status->alarm_minute);
    else snprintf(value, sizeof value, "--:--");
    text(named(root, "stack_alarm_time"), value);
    lv_obj_set_style_text_color(named(root, "stack_alarm_icon"),
        status->alarm_valid ? FACE_STACK_ACCENT : FG_MUTED, 0);
}

const wristflow_watchface_t wristflow_stack_watchface = {
    "stack", create, update, NULL, NULL, status
};
