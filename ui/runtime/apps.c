#include "apps.h"
#include "header_clock.h"
#include "endurance_view.h"
#include "stopwatch.h"
#include "app_registry.h"
#include "settings_view.h"
#include "aod_view.h"
#include "wristflow_ui.h"
#include "weather_screen.h"
#include "countdown_view.h"
#include "alarm_view.h"
#include "breathing_view.h"
#include "game_2048_view.h"
#include "activity_view.h"
#include "compass_view.h"
#include "mark_dial.h"
#include "reminders.h"
#include "control_center.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

struct wristflow_apps {
    wristflow_ui_shell_t *shell;
    lv_obj_t *screens[WRISTFLOW_SURFACE_COUNT];
    lv_obj_t *controls;
    wristflow_control_center_t *control_center;
    lv_timer_t *timer;
    wristflow_stopwatch_t stopwatch;
    wristflow_countdown_view_t *countdown;
    wristflow_alarm_view_t *alarm;
    wristflow_breathing_view_t *breathing;
    wristflow_2048_view_t *game;
    wristflow_reminders_t *reminders;
    wristflow_countdown_port_t countdown_port;
    wristflow_alarm_port_t alarm_port;
    wristflow_watch_snapshot_t snapshot;
    wristflow_compass_display_t compass_display;
    wristflow_brightness_cb_t brightness_cb;
    void *context;
    uint8_t brightness;
    unsigned int face_index;
    wristflow_surface_t active;
    lv_obj_t *menu_icons[WRISTFLOW_SURFACE_COUNT];
    lv_obj_t *menu_grid_icons[WRISTFLOW_SURFACE_COUNT];
    wristflow_menu_layout_t menu_layout;
    lv_point_t menu_centers[WRISTFLOW_SURFACE_COUNT];
    const wristflow_app_descriptor_t *menu_entries[WRISTFLOW_SURFACE_COUNT];
    unsigned menu_count;
    bool product_mode;
    lv_point_t menu_press, menu_origin, menu_start, menu_end;
    bool menu_dragged;
    unsigned int menu_nearest;
    lv_point_t picker_press;
    int32_t picker_origin_scroll;
    unsigned int picker_slot;
    bool picker_dragged;
    bool picker_settling;
    lv_timer_t *flashlight_timer;
    bool flashlight_hint_seen;
    bool flashlight_strobe;
    bool flashlight_black;
};

/* 12/10 UI-8d picker order: 大字, 栈, 刻, 简洁. Slots 0 and FACE_COUNT + 1 are wrap clones. */
static const wristflow_watchface_t *const faces[] = {
    &wristflow_default_watchface, &wristflow_stack_watchface, &wristflow_mark_watchface, &wristflow_simple_watchface
};
#define FACE_COUNT 4U
#define FACE_SLOTS (FACE_COUNT + 2U)
static const char *const face_names[] = {"大字", "栈", "刻", "简洁"};
static const char *const picker_slots[] = {"face_slot_0", "face_slot_1", "face_slot_2", "face_slot_3", "face_slot_4", "face_slot_5"};
static const char *const aod_slots[] = {"aod_style_0", "aod_style_1", "aod_style_2"};

static lv_obj_t *named(lv_obj_t *root, const char *name)
{
    lv_obj_t *obj = lv_obj_find_by_name(root, name);
    LV_ASSERT(obj);
    return obj;
}

static void flashlight_render(wristflow_apps_t *apps)
{
    lv_obj_t *root = apps->screens[WRISTFLOW_SURFACE_FLASHLIGHT];
    lv_color_t selected = apps->flashlight_black ? FG_PRIMARY : lv_color_hex(0x1a1a1a);
    lv_obj_set_style_bg_color(root, apps->flashlight_black ? lv_color_black() : lv_color_white(), 0);
    lv_obj_set_style_bg_color(named(root, "flashlight_dot_light"), apps->flashlight_strobe ? FG_MUTED : selected, 0);
    lv_obj_set_style_bg_color(named(root, "flashlight_dot_strobe"), apps->flashlight_strobe ? selected : FG_MUTED, 0);
}

static void flashlight_tick(lv_timer_t *timer)
{
    wristflow_apps_t *apps = lv_timer_get_user_data(timer);
    if (apps->flashlight_strobe) {
        apps->flashlight_black = !apps->flashlight_black;
        flashlight_render(apps);
    } else {
        lv_obj_add_flag(named(apps->screens[WRISTFLOW_SURFACE_FLASHLIGHT], "flashlight_hint"), LV_OBJ_FLAG_HIDDEN);
        apps->flashlight_timer = NULL;
        lv_timer_delete(timer);
    }
}

static void flashlight_schedule(wristflow_apps_t *apps, unsigned period)
{
    if (!apps->flashlight_timer) apps->flashlight_timer = lv_timer_create(flashlight_tick, period, apps);
    else {
        lv_timer_set_period(apps->flashlight_timer, period);
        lv_timer_reset(apps->flashlight_timer);
        lv_timer_resume(apps->flashlight_timer);
    }
}

void wristflow_apps_flashlight_stop(wristflow_apps_t *apps)
{
    if (!apps || apps->active != WRISTFLOW_SURFACE_FLASHLIGHT || !apps->flashlight_timer) return;
    lv_timer_delete(apps->flashlight_timer);
    apps->flashlight_timer = NULL;
    lv_obj_add_flag(named(apps->screens[WRISTFLOW_SURFACE_FLASHLIGHT], "flashlight_hint"), LV_OBJ_FLAG_HIDDEN);
    if (!apps->flashlight_strobe) return;
    apps->flashlight_strobe = apps->flashlight_black = false;
    flashlight_render(apps);
}

bool wristflow_apps_flashlight_gesture(wristflow_apps_t *apps, lv_dir_t direction)
{
    if (!apps || apps->active != WRISTFLOW_SURFACE_FLASHLIGHT ||
        (direction != LV_DIR_TOP && direction != LV_DIR_BOTTOM)) return false;
    if (direction == LV_DIR_BOTTOM) wristflow_apps_flashlight_stop(apps);
    else if (!apps->flashlight_strobe) {
        lv_obj_add_flag(named(apps->screens[WRISTFLOW_SURFACE_FLASHLIGHT], "flashlight_hint"), LV_OBJ_FLAG_HIDDEN);
        apps->flashlight_strobe = true;
        flashlight_render(apps);
        flashlight_schedule(apps, 250);
    }
    return true;
}

static void back(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    wristflow_ui_shell_back(apps->shell);
}

static void activity_info(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    wristflow_ui_shell_open(apps->shell, WRISTFLOW_SURFACE_ACTIVITY_INFO);
}

static void activity_scroll(lv_obj_t *root, const char *name)
{
    lv_obj_t *scroll = named(root, name);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    lv_obj_set_scroll_snap_y(scroll, LV_SCROLL_SNAP_NONE);
    lv_obj_remove_flag(scroll, LV_OBJ_FLAG_SCROLL_CHAIN);
}

static void launch(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    if (apps->menu_dragged) return;
    lv_obj_t *target = lv_event_get_current_target_obj(event);
    for (unsigned i = 0; i < apps->menu_count; ++i) {
        if (target != apps->menu_icons[i] && target != apps->menu_grid_icons[i])
            continue;
        wristflow_ui_shell_open(apps->shell, apps->menu_entries[i]->surface);
        return;
    }
}

static void menu_position(wristflow_apps_t *apps, int x, int y)
{
    lv_obj_t *root = apps->screens[WRISTFLOW_SURFACE_LAUNCHER];
    lv_obj_set_pos(named(root, "launcher_canvas"), x, y);
    unsigned nearest = 0;
    int32_t nearest_distance = INT32_MAX;
    for (unsigned i = 0; i < apps->menu_count; ++i) {
        lv_obj_t *icon = apps->menu_icons[i];
        int dx = apps->menu_centers[i].x + x - 195;
        int dy = apps->menu_centers[i].y + y - 201;
        int32_t distance = dx * dx + dy * dy;
        if (distance < nearest_distance) {
            nearest_distance = distance;
            nearest = i;
        }
        /* Resize the circle directly: transformed widget trees allocate and
           composite an intermediate layer in the software renderer. */
        int size = 100 - distance / 1280;
        if (size < 64) size = 64;
        lv_obj_set_size(icon, size, size);
        lv_obj_set_pos(icon, apps->menu_centers[i].x - size / 2,
                            apps->menu_centers[i].y - size / 2);
    }
    if (apps->menu_nearest != nearest) {
        apps->menu_nearest = nearest;
        lv_label_set_text(named(root, "launcher_caption"), apps->menu_entries[nearest]->title);
    }
}

static void menu_snap(void *context, int32_t value)
{
    wristflow_apps_t *apps = context;
    menu_position(apps, apps->menu_start.x + (apps->menu_end.x - apps->menu_start.x) * value / 256,
                        apps->menu_start.y + (apps->menu_end.y - apps->menu_start.y) * value / 256);
}

static void menu_touch(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    if (apps->active != WRISTFLOW_SURFACE_LAUNCHER) return;
    lv_indev_t *input = lv_indev_active();
    if (!input) return;
    lv_obj_t *canvas = named(apps->screens[WRISTFLOW_SURFACE_LAUNCHER], "launcher_canvas");
    lv_event_code_t code = lv_event_get_code(event);
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        lv_anim_delete(apps, menu_snap);
        apps->menu_press = point;
        apps->menu_origin = (lv_point_t){lv_obj_get_x(canvas), lv_obj_get_y(canvas)};
        apps->menu_dragged = false;
    } else if (code == LV_EVENT_PRESSING) {
        int dx = point.x - apps->menu_press.x, dy = point.y - apps->menu_press.y;
        if (LV_ABS(dx) > 8 || LV_ABS(dy) > 8) apps->menu_dragged = true;
        if (!apps->menu_dragged) return;
        int x = LV_CLAMP(-330, apps->menu_origin.x + dx, 70);
        int y = LV_CLAMP(-360, apps->menu_origin.y + dy, 60);
        menu_position(apps, x, y);
    } else if ((code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) && apps->menu_dragged) {
        apps->menu_start = (lv_point_t){lv_obj_get_x(canvas), lv_obj_get_y(canvas)};
        apps->menu_end = (lv_point_t){195 - apps->menu_centers[apps->menu_nearest].x,
                                    201 - apps->menu_centers[apps->menu_nearest].y};
        lv_anim_t animation;
        lv_anim_init(&animation);
        lv_anim_set_var(&animation, apps);
        lv_anim_set_exec_cb(&animation, menu_snap);
        lv_anim_set_values(&animation, 0, 256);
        lv_anim_set_duration(&animation, 180);
        lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
        lv_anim_start(&animation);
    }
}

static void render_stopwatch(wristflow_apps_t *apps)
{
    lv_obj_t *root = apps->screens[WRISTFLOW_SURFACE_STOPWATCH];
    if (!root) return;
    bool initial = !apps->stopwatch.running && !apps->stopwatch.elapsed_ms && !apps->stopwatch.lap_count;
    bool full = apps->stopwatch.lap_count == WRISTFLOW_STOPWATCH_MAX_LAPS;
    lv_obj_t *toggle = named(root, "stopwatch_toggle");
    lv_obj_t *icon = named(root, "stopwatch_toggle_icon");
    lv_obj_set_flag(named(root, "stopwatch_reset"), LV_OBJ_FLAG_HIDDEN, initial);
    lv_obj_set_pos(toggle, initial ? 24 : 202, 342);
    lv_obj_set_width(toggle, initial ? 342 : 164);
    lv_obj_set_style_bg_color(toggle, initial ? BG_SURFACE_SUBTLE : ACCENT_SYSTEM, 0);
    lv_obj_set_style_text_font(icon, initial ? title_24 : icons_44, 0);
    lv_label_set_text(icon, initial ? "开始" : apps->stopwatch.running ? "\xef\x81\x8c" : "\xef\x81\x8b");
    lv_label_set_text(named(root, "stopwatch_reset_icon"), apps->stopwatch.running ? "\xef\x80\xa4" : "\xef\x8b\xb1");
    lv_obj_set_state(named(root, "stopwatch_reset"), LV_STATE_DISABLED, apps->stopwatch.running && full);
    lv_obj_set_flag(named(root, "stopwatch_limit"), LV_OBJ_FLAG_HIDDEN, !full);
    wristflow_header_clock(named(root, "stopwatch_clock"), &apps->snapshot);

    lv_obj_t *list = named(root, "stopwatch_laps");
    lv_obj_set_flag(list, LV_OBJ_FLAG_HIDDEN, !apps->stopwatch.lap_count);
    lv_obj_set_height(list, full ? 128 : 159);
    lv_obj_set_y(named(root, "stopwatch_readout"), apps->stopwatch.lap_count ? 80 : 139);
    if (lv_obj_get_child_count(list) != apps->stopwatch.lap_count) {
        lv_obj_clean(list);
        for (unsigned row = 0; row < apps->stopwatch.lap_count; ++row) {
            unsigned index = apps->stopwatch.lap_count - row - 1;
            lv_obj_t *lap = stopwatch_lap_create(list);
            lv_obj_set_y(lap, (int32_t)row * 64);
            char name[32]; snprintf(name, sizeof name, "stopwatch_lap_%u", index + 1);
            lv_obj_set_name(lap, name);
            lv_label_set_text_fmt(named(lap, "lap_number"), "%02u", index + 1);
            uint64_t ms = apps->stopwatch.laps[index];
            unsigned long long seconds = ms / 1000;
            if (seconds < 3600)
                lv_label_set_text_fmt(named(lap, "lap_elapsed"), "%02llu:%02llu.%02u",
                    seconds / 60, seconds % 60, (unsigned)(ms / 10 % 100));
            else
                lv_label_set_text_fmt(named(lap, "lap_elapsed"), "%02llu:%02llu:%02llu.%02u",
                    seconds / 3600, seconds / 60 % 60, seconds % 60, (unsigned)(ms / 10 % 100));
        }
        lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    }
    unsigned long seconds = (unsigned long)(apps->stopwatch.elapsed_ms / 1000);
    lv_obj_set_style_text_font(named(root, "stopwatch_time"), seconds < 3600 ? metric_56 : value_36, 0);
    lv_obj_set_style_text_font(named(root, "stopwatch_fraction"), seconds < 3600 ? metric_56 : value_36, 0);
    if (seconds < 3600)
        lv_label_set_text_fmt(named(root, "stopwatch_time"), "%02lu:%02lu", seconds / 60, seconds % 60);
    else
        lv_label_set_text_fmt(named(root, "stopwatch_time"), "%02lu:%02lu:%02lu",
                             seconds / 3600, seconds / 60 % 60, seconds % 60);
    lv_label_set_text_fmt(named(root, "stopwatch_fraction"), ".%02u",
                         (unsigned)(apps->stopwatch.elapsed_ms / 10 % 100));
}

static void stopwatch_action(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    if (lv_event_get_current_target_obj(event) == named(apps->screens[WRISTFLOW_SURFACE_STOPWATCH], "stopwatch_reset")) {
        if (apps->stopwatch.running) wristflow_stopwatch_lap(&apps->stopwatch, lv_tick_get());
        else wristflow_stopwatch_reset(&apps->stopwatch, lv_tick_get());
    } else
        wristflow_stopwatch_toggle(&apps->stopwatch, lv_tick_get());
    if (apps->stopwatch.running) lv_timer_resume(apps->timer);
    else lv_timer_pause(apps->timer);
    render_stopwatch(apps);
}

static void tick(lv_timer_t *timer)
{
    wristflow_apps_t *apps = lv_timer_get_user_data(timer);
    wristflow_stopwatch_update(&apps->stopwatch, lv_tick_get());
    if (apps->active == WRISTFLOW_SURFACE_STOPWATCH && apps->stopwatch.running)
        render_stopwatch(apps);
}

static void picker_apply(wristflow_apps_t *apps)
{
    if (apps->active == WRISTFLOW_SURFACE_AOD_STYLES) {
        wristflow_settings_t settings;
        if (wristflow_ui_shell_get_settings(apps->shell, &settings)) {
            settings.aod_style = wristflow_aod_slot_style(apps->picker_slot);
            if (wristflow_ui_shell_configure(apps->shell, &settings))
                wristflow_ui_shell_back(apps->shell);
        }
        return;
    }
    if (wristflow_ui_shell_set_watchface(apps->shell, faces[apps->face_index]))
        wristflow_ui_shell_home(apps->shell);
}

static bool picker_surface(wristflow_surface_t surface)
{ return surface == WRISTFLOW_SURFACE_FACE_PICKER || surface == WRISTFLOW_SURFACE_AOD_STYLES; }

static lv_obj_t *picker_carousel(wristflow_apps_t *apps)
{
    return named(apps->screens[apps->active], apps->active == WRISTFLOW_SURFACE_AOD_STYLES ?
        "aod_carousel" : "face_carousel");
}

static const char *picker_card(wristflow_apps_t *apps, unsigned slot)
{ return apps->active == WRISTFLOW_SURFACE_AOD_STYLES ? aod_slots[slot] : picker_slots[slot]; }

static unsigned int picker_slot_face(unsigned int slot)
{
    return (slot + FACE_COUNT - 1U) % FACE_COUNT;
}

/* A settled clone jumps to the real card for the same face. */
static unsigned int picker_unclone(unsigned int slot)
{
    return slot == 0 ? FACE_COUNT : slot == FACE_COUNT + 1U ? 1U : slot;
}

static void picker_thumbnail(lv_obj_t *thumbnail, unsigned int face)
{
    lv_obj_set_flag(named(thumbnail, "thumb_large_hour"), LV_OBJ_FLAG_HIDDEN, face != 0);
    lv_obj_set_flag(named(thumbnail, "thumb_large_minute"), LV_OBJ_FLAG_HIDDEN, face != 0);
    lv_obj_set_flag(named(thumbnail, "thumb_stack"), LV_OBJ_FLAG_HIDDEN, face != 1);
    lv_obj_set_flag(named(thumbnail, "thumb_mark"), LV_OBJ_FLAG_HIDDEN, face != 2);
    lv_obj_set_flag(named(thumbnail, "thumb_simple"), LV_OBJ_FLAG_HIDDEN, face != 3);
    if (face == 2) wristflow_mark_dial_set(named(thumbnail, "thumb_mark_dial"), WRISTFLOW_MARK_DIAL_MAIN, true, 10, 8);
}

static void picker_render(wristflow_apps_t *apps, unsigned int slot)
{
    lv_obj_t *root = apps->screens[apps->active];
    if (!root) return;
    if (apps->active == WRISTFLOW_SURFACE_AOD_STYLES) {
        apps->picker_slot = slot > 2U ? 2U : slot;
        wristflow_aod_settings_refresh(root, apps->active, apps->shell);
        return;
    }
    if (slot > FACE_SLOTS - 1U) slot = FACE_SLOTS - 1U;
    apps->picker_slot = slot;
    apps->face_index = picker_slot_face(slot);
    lv_obj_t *name = named(root, "face_name");
    /* title_24 carries 简洁 only; 大字 and 栈 come from the message font. */
    lv_obj_set_style_text_font(name, apps->face_index == 3 ? title_24 : notification_22, 0);
    lv_label_set_text(name, face_names[apps->face_index]);
    lv_obj_set_flag(named(root, "face_selected"), LV_OBJ_FLAG_HIDDEN,
        strcmp(faces[apps->face_index]->id, wristflow_ui_shell_watchface_id(apps->shell)) != 0);
}

static void picker_snap(void *context, int32_t value)
{
    wristflow_apps_t *apps = context;
    lv_obj_t *carousel = picker_carousel(apps);
    int32_t target = (int32_t)apps->picker_slot * 266;
    int32_t start = apps->picker_origin_scroll;
    lv_obj_scroll_to_x(carousel, start + (target - start) * value / 256, LV_ANIM_OFF);
}

static void picker_snap_ready(lv_anim_t *animation)
{
    wristflow_apps_t *apps = lv_anim_get_user_data(animation);
    apps->picker_settling = false;
    /* End clones make browsing wrap without exposing an empty edge. */
    if (apps->active == WRISTFLOW_SURFACE_FACE_PICKER && picker_unclone(apps->picker_slot) != apps->picker_slot) {
        apps->picker_slot = picker_unclone(apps->picker_slot);
        lv_obj_scroll_to_x(named(apps->screens[WRISTFLOW_SURFACE_FACE_PICKER], "face_carousel"),
                           (int32_t)apps->picker_slot * 266, LV_ANIM_OFF);
    }
    picker_render(apps, apps->picker_slot);
}

static void picker_touch(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    if (!picker_surface(apps->active)) return;
    lv_event_code_t code = lv_event_get_code(event);
    if (code != LV_EVENT_PRESSED && code != LV_EVENT_PRESSING &&
        code != LV_EVENT_RELEASED && code != LV_EVENT_PRESS_LOST) return;
    lv_indev_t *input = lv_indev_active();
    if (!input) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    lv_obj_t *carousel = picker_carousel(apps);
    unsigned max_slot = apps->active == WRISTFLOW_SURFACE_AOD_STYLES ? 2U : FACE_SLOTS - 1U;
    if (code == LV_EVENT_PRESSED) {
        bool interrupted = apps->picker_settling;
        lv_anim_delete(apps, picker_snap);
        apps->picker_settling = false;
        apps->picker_press = point;
        apps->picker_origin_scroll = lv_obj_get_scroll_x(carousel);
        apps->picker_dragged = interrupted;
    } else if (code == LV_EVENT_PRESSING) {
        if (LV_ABS(point.x - apps->picker_press.x) > 12)
            apps->picker_dragged = true;
        if (apps->picker_dragged) {
            int32_t scroll = LV_CLAMP(0, apps->picker_origin_scroll -
                                         (point.x - apps->picker_press.x), (int32_t)max_slot * 266);
            lv_obj_scroll_to_x(carousel, scroll, LV_ANIM_OFF);
            unsigned int slot = (unsigned int)LV_CLAMP(0, (scroll + 133) / 266, (int32_t)max_slot);
            if (slot != apps->picker_slot) picker_render(apps, slot);
        }
    } else if ((code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) &&
               apps->picker_dragged) {
        int32_t scroll = lv_obj_get_scroll_x(carousel);
        apps->picker_slot = (unsigned int)LV_CLAMP(0, (scroll + 133) / 266, (int32_t)max_slot);
        apps->picker_origin_scroll = scroll;
        apps->picker_settling = true;
        lv_anim_t animation;
        lv_anim_init(&animation);
        lv_anim_set_var(&animation, apps);
        lv_anim_set_user_data(&animation, apps);
        lv_anim_set_exec_cb(&animation, picker_snap);
        lv_anim_set_values(&animation, 0, 256);
        lv_anim_set_duration(&animation, 180);
        lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
        lv_anim_set_completed_cb(&animation, picker_snap_ready);
        lv_anim_start(&animation);
    } else if (code == LV_EVENT_RELEASED && !apps->picker_dragged &&
               !apps->picker_settling) {
        lv_area_t area;
        lv_obj_get_coords(named(apps->screens[apps->active], picker_card(apps, apps->picker_slot)), &area);
        if (point.x >= area.x1 && point.x <= area.x2 &&
            point.y >= area.y1 && point.y <= area.y2)
            picker_apply(apps);
    }
}

static void render_power(lv_obj_t *root, const wristflow_watch_snapshot_t *snapshot, bool product_mode)
{
    if (!root) return;
    char battery[16];
    if (snapshot->battery_unavailable) snprintf(battery, sizeof battery, "--%%");
    else wristflow_battery_text(snapshot, battery, sizeof battery);
    lv_label_set_text(named(root, "battery_percent"), battery);
    const wristflow_power_snapshot_t *power = &snapshot->power;
    bool charging = power->charge == WF_POWER_CHARGE_ACTIVE || power->charge == WF_POWER_CHARGE_FULL;
    /* 12/09 R6 P2: the status color alone carries success, danger or neutral. */
    lv_color_t color = power->charge == WF_POWER_CHARGE_FAULT ? FG_DANGER :
        charging ? STATUS_SUCCESS : FG_SECONDARY;
    lv_obj_t *status = named(root, "battery_status");
    lv_label_set_text(status, wristflow_power_charge_text(power));
    lv_obj_set_style_text_color(status, color, 0);
    lv_label_set_text(named(root, "battery_reason"), wristflow_power_charge_reason_text(power));
    lv_obj_t *voltage = named(root, "battery_voltage");
    if (power->voltage_valid) {
        unsigned centivolts = (power->millivolts+5U)/10U;
        lv_label_set_text_fmt(voltage, "%u.%02uV", centivolts/100U, centivolts%100U);
    } else lv_label_set_text(voltage, "--");
    lv_label_set_text(named(root, "battery_input"), !power->input_valid ? "USB 输入未知" :
        power->input_good ? "USB 输入有效" : "USB 输入无效");
    /* R5 removed the estimate notes; only UI Demo still marks its sample data. */
    lv_obj_set_flag(named(root, "battery_source"), LV_OBJ_FLAG_HIDDEN, product_mode);
    wristflow_header_clock(named(root, "battery_time"), snapshot);
}

static void sync_brightness(wristflow_apps_t *apps)
{
    lv_obj_t *settings = apps->screens[WRISTFLOW_SURFACE_SETTINGS];
    if (settings && !apps->product_mode) {
        lv_slider_set_value(named(settings, "settings_brightness"), apps->brightness, LV_ANIM_OFF);
        lv_label_set_text_fmt(named(settings, "settings_brightness_value"), "%u%%", (unsigned)apps->brightness);
        lv_obj_set_style_text_font(named(settings, "settings_battery"),
            apps->snapshot.battery_unavailable ? LV_FONT_DEFAULT : body_20, 0);
        char text[16];
        wristflow_battery_text(&apps->snapshot, text, sizeof text);
        lv_label_set_text(named(settings, "settings_battery"), text);
    }
    lv_obj_t *adjust = apps->screens[WRISTFLOW_SURFACE_BRIGHTNESS_ADJUST];
    if (adjust) {
        lv_slider_set_value(named(adjust, "settings_brightness"), apps->brightness, LV_ANIM_OFF);
        lv_label_set_text_fmt(named(adjust, "settings_brightness_value"), "%u%%", (unsigned)apps->brightness);
    }
}

void wristflow_apps_set_brightness(wristflow_apps_t *apps, uint8_t brightness)
{
    if (!apps || brightness < 10 || brightness > 100) return;
    apps->brightness = brightness;
    sync_brightness(apps);
    if (apps->brightness_cb) apps->brightness_cb(brightness, apps->context);
}

bool wristflow_apps_timer_running(const wristflow_apps_t *apps)
{ return apps && apps->active == WRISTFLOW_SURFACE_STOPWATCH && apps->stopwatch.running; }

bool wristflow_apps_timer_has_data(const wristflow_apps_t *apps)
{ return apps && apps->active == WRISTFLOW_SURFACE_STOPWATCH &&
    (apps->stopwatch.running || apps->stopwatch.elapsed_ms != 0 || apps->stopwatch.lap_count != 0); }

void wristflow_apps_timer_clear(wristflow_apps_t *apps)
{
    wristflow_stopwatch_reset(&apps->stopwatch, lv_tick_get());
    lv_timer_pause(apps->timer);
    if (apps->screens[WRISTFLOW_SURFACE_STOPWATCH]) render_stopwatch(apps);
}

static void brightness_changed(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    wristflow_apps_set_brightness(apps, (uint8_t)lv_slider_get_value(lv_event_get_current_target_obj(event)));
}

static void open_battery(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    wristflow_ui_shell_open(apps->shell, WRISTFLOW_SURFACE_SYSTEM);
}

static void bind_click(lv_obj_t *screen, const char *name, lv_event_cb_t callback, wristflow_apps_t *apps)
{
    lv_obj_add_event_cb(named(screen, name), callback, LV_EVENT_SHORT_CLICKED, apps);
}

static void sync_menu_layout(wristflow_apps_t *apps)
{
    bool grid = apps->menu_layout == WRISTFLOW_MENU_GRID;
    lv_obj_t *menu = apps->screens[WRISTFLOW_SURFACE_LAUNCHER];
    if (menu && apps->product_mode) {
        lv_obj_set_flag(named(menu, "launcher_list"), LV_OBJ_FLAG_HIDDEN, grid);
        lv_obj_set_flag(named(menu, "launcher_grid"), LV_OBJ_FLAG_HIDDEN, !grid);
    }
    lv_obj_t *settings = apps->screens[WRISTFLOW_SURFACE_SETTINGS];
    if (settings && !apps->product_mode) lv_label_set_text(named(settings, "settings_layout_value"), grid ? "多列" : "列表");
    lv_obj_t *selection = apps->screens[WRISTFLOW_SURFACE_MENU_LAYOUT];
    if (selection) {
        lv_obj_set_flag(named(selection, "layout_list_check"), LV_OBJ_FLAG_HIDDEN, grid);
        lv_obj_set_flag(named(selection, "layout_grid_check"), LV_OBJ_FLAG_HIDDEN, !grid);
    }
}

static void choose_menu_layout(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    apps->menu_layout = lv_event_get_current_target_obj(event) ==
        named(apps->screens[WRISTFLOW_SURFACE_MENU_LAYOUT], "layout_grid")
        ? WRISTFLOW_MENU_GRID : WRISTFLOW_MENU_LIST;
    sync_menu_layout(apps);
}

static void open_menu_layout(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    wristflow_ui_shell_open(apps->shell, WRISTFLOW_SURFACE_MENU_LAYOUT);
}

static void product_menu_touch(lv_event_t *event)
{
    wristflow_apps_t *apps = lv_event_get_user_data(event);
    lv_indev_t *input = lv_indev_active();
    if (!input) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (lv_event_get_code(event) == LV_EVENT_PRESSED) {
        apps->menu_press = point;
        apps->menu_dragged = false;
    } else if (lv_event_get_code(event) == LV_EVENT_PRESSING &&
        (LV_ABS(point.x - apps->menu_press.x) > 8 || LV_ABS(point.y - apps->menu_press.y) > 8)) {
        apps->menu_dragged = true;
    }
}

static void set_menu_artwork(lv_obj_t *slot, const wristflow_menu_icon_t *artwork)
{
    lv_obj_set_style_bg_image_src(slot, *artwork->normal, LV_PART_MAIN);
    lv_obj_set_style_bg_image_src(slot, *artwork->pressed, LV_PART_MAIN | LV_STATE_PRESSED);
}

static void create_product_menu(wristflow_apps_t *apps, lv_obj_t *root)
{
    lv_obj_t *list = named(root, "launcher_list");
    lv_obj_t *grid = named(root, "launcher_grid");
    apps->menu_count = 0;
    for (size_t i = 0; i < wristflow_app_count(); ++i) {
        const wristflow_app_descriptor_t *entry = wristflow_app_at(i);
        if (entry->component_only || entry->surface == WRISTFLOW_SURFACE_FACE_PICKER ||
            entry->surface == WRISTFLOW_SURFACE_SYSTEM ||
            !wristflow_apps_allows(apps, entry->surface)) continue;
        unsigned index = apps->menu_count++;
        LV_ASSERT(index < WRISTFLOW_SURFACE_COUNT);
        apps->menu_entries[index] = entry;
        lv_obj_t *row = app_list_item_create(list, entry->title);
        lv_obj_t *icon = app_grid_item_create(grid);
        lv_obj_add_flag(row, LV_OBJ_FLAG_STATE_TRICKLE);
        set_menu_artwork(named(row, "menu_icon_slot"), &entry->list_icon);
        set_menu_artwork(icon, &entry->grid_icon);
        lv_obj_set_name(row, entry->launcher_name);
        lv_obj_set_name(icon, entry->launcher_name);
        apps->menu_icons[index] = row;
        apps->menu_grid_icons[index] = icon;
        /* Keep a drag on its original item instead of retargeting another icon. */
        lv_obj_add_flag(row, LV_OBJ_FLAG_PRESS_LOCK);
        lv_obj_add_flag(icon, LV_OBJ_FLAG_PRESS_LOCK);
        lv_obj_add_event_cb(row, launch, LV_EVENT_SHORT_CLICKED, apps);
        lv_obj_add_event_cb(icon, launch, LV_EVENT_SHORT_CLICKED, apps);
    }
    lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scroll_dir(grid, LV_DIR_VER);
    lv_obj_add_flag(root, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(root, product_menu_touch, LV_EVENT_PRESSED, apps);
    lv_obj_add_event_cb(root, product_menu_touch, LV_EVENT_PRESSING, apps);
    sync_menu_layout(apps);
}

wristflow_apps_t *wristflow_apps_create(wristflow_ui_shell_t *shell, lv_obj_t *controls,
                                      wristflow_brightness_cb_t brightness, void *context,
                                      uint8_t initial_brightness, bool product_mode,
                                      wristflow_menu_layout_t menu_layout,
                                      const wristflow_countdown_port_t *countdown,
                                      const wristflow_alarm_port_t *alarm)
{
    wristflow_apps_t *apps = lv_malloc_zeroed(sizeof(*apps));
    LV_ASSERT_MALLOC(apps);
    apps->shell = shell;
    apps->controls = controls;
    apps->brightness = initial_brightness;
    apps->brightness_cb = brightness;
    apps->context = context;
    apps->product_mode = product_mode;
    apps->reminders = wristflow_reminders_create(shell);
    if (countdown) apps->countdown_port = *countdown;
    if (alarm) apps->alarm_port = *alarm;
    if (!product_mode || countdown) apps->countdown = wristflow_countdown_view_create(shell, countdown, apps->reminders);
    if (!product_mode || alarm) apps->alarm = wristflow_alarm_view_create_with_backend(shell, alarm, apps->reminders);
    apps->breathing = wristflow_breathing_view_create(shell);
    apps->game = wristflow_2048_view_create(shell);
    apps->menu_layout = menu_layout;
    apps->timer = lv_timer_create(tick, 40, apps);
    lv_timer_pause(apps->timer);
    apps->control_center = wristflow_control_center_create(controls, shell, product_mode);
    if (brightness) brightness(apps->brightness, context);
    return apps;
}

uint8_t wristflow_apps_brightness(const wristflow_apps_t *apps)
{
    return apps ? apps->brightness : 60;
}

wristflow_menu_layout_t wristflow_apps_menu_layout(const wristflow_apps_t *apps)
{
    return apps ? apps->menu_layout : WRISTFLOW_MENU_LIST;
}

bool wristflow_apps_allows(const wristflow_apps_t *apps, wristflow_surface_t surface)
{
    const wristflow_app_descriptor_t *app = wristflow_app_for_surface(surface);
    if (surface == WRISTFLOW_SURFACE_COUNTDOWN) return apps && apps->countdown;
    if (surface == WRISTFLOW_SURFACE_ALARM) return apps && apps->alarm;
    if (surface == WRISTFLOW_SURFACE_BREATHING) return apps && apps->breathing;
    return apps && !(apps->product_mode && app && app->demo_only);
}

bool wristflow_apps_countdown_event(wristflow_apps_t *apps)
{ return wristflow_apps_reminder_event(apps); }

bool wristflow_apps_reminder_event(wristflow_apps_t *apps)
{
    if (!apps) return false;
    uint64_t cutoff = apps->alarm_port.now64 ? apps->alarm_port.now64(apps->alarm_port.context) :
        apps->countdown_port.now64 ? apps->countdown_port.now64(apps->countdown_port.context) : UINT64_MAX;
    if (apps->alarm_port.sync) apps->alarm_port.sync(apps->alarm_port.context);
    if (apps->countdown_port.sync) apps->countdown_port.sync(apps->countdown_port.context);
    wristflow_reminders_begin(apps->reminders);
    wristflow_alarm_view_refresh(apps->alarm, cutoff);
    wristflow_countdown_view_refresh(apps->countdown, cutoff);
    return wristflow_reminders_end(apps->reminders);
}

bool wristflow_apps_countdown_active(const wristflow_apps_t *apps)
{ return apps && wristflow_countdown_view_active(apps->countdown); }

void wristflow_apps_bind_home(wristflow_apps_t *apps, lv_obj_t *home)
{ if (apps) wristflow_countdown_view_bind_home(apps->countdown, home); }

void wristflow_apps_home_visible(wristflow_apps_t *apps, bool visible)
{ if (apps) wristflow_countdown_view_home_visible(apps->countdown, visible); }

bool wristflow_apps_back(wristflow_apps_t *apps)
{
    if (apps && apps->active == WRISTFLOW_SURFACE_GAME_2048)
        return wristflow_2048_view_back(apps->game);
    if (apps && apps->active == WRISTFLOW_SURFACE_BREATHING)
        return wristflow_breathing_view_back(apps->breathing);
    if (apps && apps->active == WRISTFLOW_SURFACE_ALARM)
        return wristflow_alarm_view_back(apps->alarm);
    return apps && apps->active == WRISTFLOW_SURFACE_COUNTDOWN &&
        wristflow_countdown_view_back(apps->countdown);
}

bool wristflow_apps_alarm_editing(const wristflow_apps_t *apps)
{ return apps && apps->active == WRISTFLOW_SURFACE_ALARM && wristflow_alarm_view_editing(apps->alarm); }

bool wristflow_apps_breathing_confirm_leave(wristflow_apps_t *apps, void (*commit)(void *), void *context)
{ return apps && apps->active == WRISTFLOW_SURFACE_BREATHING &&
    wristflow_breathing_view_confirm_leave(apps->breathing, commit, context); }

bool wristflow_apps_breathing_cancel_leave(wristflow_apps_t *apps)
{ return apps && wristflow_breathing_view_cancel_leave(apps->breathing); }

bool wristflow_apps_breathing_active(const wristflow_apps_t *apps)
{ return apps && apps->active == WRISTFLOW_SURFACE_BREATHING && wristflow_breathing_view_active(apps->breathing); }

void wristflow_apps_breathing_cover(wristflow_apps_t *apps, bool covered)
{ if (apps && apps->active == WRISTFLOW_SURFACE_BREATHING) wristflow_breathing_view_cover(apps->breathing, covered); }

bool wristflow_apps_breathing_gesture(wristflow_apps_t *apps, lv_dir_t direction, bool edge)
{ return apps && apps->active == WRISTFLOW_SURFACE_BREATHING &&
    wristflow_breathing_view_gesture(apps->breathing, direction, edge); }

bool wristflow_apps_game_gesture(wristflow_apps_t *apps, lv_dir_t direction, bool edge, lv_point_t origin)
{ return apps && apps->active == WRISTFLOW_SURFACE_GAME_2048 &&
    wristflow_2048_view_gesture(apps->game, direction, edge, origin); }

lv_obj_t *wristflow_apps_screen(wristflow_apps_t *apps, wristflow_surface_t surface, bool *created, bool passive_weather)
{
    if (created) *created = false;
    if (!apps || surface < WRISTFLOW_SURFACE_LAUNCHER || surface >= WRISTFLOW_SURFACE_COUNT)
        return NULL;
    if (!wristflow_apps_allows(apps, surface)) return NULL;
    if (apps->screens[surface]) return apps->screens[surface];
    lv_obj_t *root = NULL;
    const wristflow_app_descriptor_t *app = wristflow_app_for_surface(surface);
    if (apps->product_mode) root = wristflow_settings_screen(apps->shell, surface);
    if (root) { /* XML settings factories own their bindings. */ }
    else if (surface == WRISTFLOW_SURFACE_LAUNCHER)
        root = apps->product_mode ? screen_product_launcher_create() : screen_launcher_create();
    else if (surface == WRISTFLOW_SURFACE_MENU_LAYOUT && apps->product_mode)
        root = screen_menu_layout_create();
    else if (surface == WRISTFLOW_SURFACE_WEATHER && passive_weather)
        root = wristflow_weather_screen_open(false);
    else if (surface == WRISTFLOW_SURFACE_COUNTDOWN)
        root = wristflow_countdown_view_screen(apps->countdown);
    else if (surface == WRISTFLOW_SURFACE_ALARM)
        root = wristflow_alarm_view_screen(apps->alarm);
    else if (surface == WRISTFLOW_SURFACE_BREATHING)
        root = wristflow_breathing_view_screen(apps->breathing);
    else if (surface == WRISTFLOW_SURFACE_GAME_2048)
        root = wristflow_2048_view_screen(apps->game);
    else if (surface == WRISTFLOW_SURFACE_ACTIVITY_INFO)
        root = screen_activity_info_create();
    else if (surface == WRISTFLOW_SURFACE_ENDURANCE)
        root = screen_endurance_create();
    else if (app)
        root = apps->product_mode && app->capability != WRISTFLOW_CAPABILITY_READY
            ? screen_product_placeholder_create() : app->create();
    if (!root) return NULL;
    apps->screens[surface] = root;
    if (created) *created = true;
    lv_obj_t *header = lv_obj_find_by_name(root, "app_back");
    if (header) lv_obj_add_event_cb(header, back, LV_EVENT_SHORT_CLICKED, apps);
    if (surface == WRISTFLOW_SURFACE_LAUNCHER && apps->product_mode) {
        create_product_menu(apps, root);
    } else if (surface == WRISTFLOW_SURFACE_LAUNCHER) {
        lv_obj_update_layout(root);
        apps->menu_count = 0;
        for (size_t i = 0; i < wristflow_app_count(); ++i) {
            const wristflow_app_descriptor_t *entry = wristflow_app_at(i);
            if (entry->component_only) continue;
            lv_obj_t *icon = lv_obj_find_by_name(root, entry->launcher_name);
            if (!icon) continue; /* Demo XML chooses its visible entries. */
            unsigned index = apps->menu_count++;
            LV_ASSERT(index < WRISTFLOW_SURFACE_COUNT);
            apps->menu_entries[index] = entry;
            apps->menu_icons[index] = icon;
            apps->menu_centers[index] = (lv_point_t){lv_obj_get_x(icon) + 50, lv_obj_get_y(icon) + 50};
            lv_label_set_text(named(icon, "launcher_icon_label"), entry->icon);
            lv_obj_set_style_bg_color(icon, lv_color_hex(entry->color), 0);
            lv_obj_add_flag(icon, LV_OBJ_FLAG_PRESS_LOCK);
            bind_click(root, entry->launcher_name, launch, apps);
        }
        lv_obj_t *scroll = named(root, "launcher_scroll");
        lv_obj_remove_flag(scroll, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(scroll, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
        lv_obj_add_event_cb(scroll, menu_touch, LV_EVENT_ALL, apps);
        apps->menu_nearest = UINT32_MAX;
        menu_position(apps, -130, -124);
    } else if (surface == WRISTFLOW_SURFACE_COUNTDOWN || surface == WRISTFLOW_SURFACE_ALARM || surface == WRISTFLOW_SURFACE_BREATHING || surface == WRISTFLOW_SURFACE_GAME_2048) {
        /* The app adapter owns bindings; the shell owns navigation and lifetime. */
    } else if (surface == WRISTFLOW_SURFACE_STOPWATCH) {
        bind_click(root, "stopwatch_toggle", stopwatch_action, apps);
        bind_click(root, "stopwatch_reset", stopwatch_action, apps);
        lv_obj_set_scroll_dir(named(root, "stopwatch_laps"), LV_DIR_VER);
        lv_obj_remove_flag(named(root, "stopwatch_laps"), LV_OBJ_FLAG_SCROLL_CHAIN);
    } else if (picker_surface(surface)) {
        bool aod = surface == WRISTFLOW_SURFACE_AOD_STYLES;
        lv_obj_t *carousel = named(root, aod ? "aod_carousel" : "face_carousel");
        lv_obj_remove_flag(carousel, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(carousel, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
        for (unsigned int i = 0; i < (aod ? 3U : FACE_SLOTS); ++i) {
            lv_obj_t *thumbnail = named(root, aod ? aod_slots[i] : picker_slots[i]);
            lv_obj_add_flag(thumbnail, LV_OBJ_FLAG_PRESS_LOCK);
            if (!aod) picker_thumbnail(thumbnail, picker_slot_face(i));
        }
        lv_obj_add_event_cb(carousel, picker_touch, LV_EVENT_ALL, apps);
        if (aod) {
            wristflow_settings_t settings;
            wristflow_ui_shell_get_settings(apps->shell, &settings);
            apps->picker_slot = wristflow_aod_style_slot(settings.aod_style);
        } else {
            apps->face_index = 0;
            for (unsigned int i = 0; i < FACE_COUNT; ++i)
                if (!strcmp(wristflow_ui_shell_watchface_id(apps->shell), faces[i]->id)) apps->face_index = i;
            apps->picker_slot = apps->face_index + 1U;
        }
    } else if (surface == WRISTFLOW_SURFACE_FLASHLIGHT) {
        lv_obj_add_event_cb(root, back, LV_EVENT_SHORT_CLICKED, apps);
    } else if (surface == WRISTFLOW_SURFACE_BRIGHTNESS_ADJUST) {
        lv_obj_add_event_cb(named(root, "settings_brightness"), brightness_changed, LV_EVENT_VALUE_CHANGED, apps);
        sync_brightness(apps);
    } else if (apps->product_mode && (surface == WRISTFLOW_SURFACE_SETTINGS ||
        (surface >= WRISTFLOW_SURFACE_FACE_MANAGEMENT && surface <= WRISTFLOW_SURFACE_WAKE_SETTINGS) ||
        surface == WRISTFLOW_SURFACE_VIBRATION_SETTINGS || surface == WRISTFLOW_SURFACE_DND_START ||
        surface == WRISTFLOW_SURFACE_DND_END || surface == WRISTFLOW_SURFACE_ENDURANCE_SETTINGS ||
        surface == WRISTFLOW_SURFACE_BATTERY_OPTIMIZATION || surface == WRISTFLOW_SURFACE_BATTERY_INFO ||
        wristflow_aod_settings_surface(surface))) {
        wristflow_settings_refresh(root, surface, apps->shell);
    } else if (surface == WRISTFLOW_SURFACE_SETTINGS) {
        lv_obj_add_event_cb(named(root, "settings_brightness"), brightness_changed, LV_EVENT_VALUE_CHANGED, apps);
        lv_obj_add_flag(named(root, "settings_battery"), LV_OBJ_FLAG_CLICKABLE);
        bind_click(root, "settings_battery", open_battery, apps);
        lv_obj_set_flag(named(root, "settings_layout"), LV_OBJ_FLAG_HIDDEN, !apps->product_mode);
        if (apps->product_mode) bind_click(root, "settings_layout", open_menu_layout, apps);
        sync_menu_layout(apps);
    } else if (surface == WRISTFLOW_SURFACE_MENU_LAYOUT) {
        bind_click(root, "layout_list", choose_menu_layout, apps);
        bind_click(root, "layout_grid", choose_menu_layout, apps);
        sync_menu_layout(apps);
    } else if (surface == WRISTFLOW_SURFACE_WEATHER) {
        /* Weather owns its full-screen view and per-page back headers. */
        wristflow_weather_screen_set_time(root, &apps->snapshot);
    } else if (surface == WRISTFLOW_SURFACE_ACTIVITY || surface == WRISTFLOW_SURFACE_ACTIVITY_INFO) {
        activity_scroll(root, surface == WRISTFLOW_SURFACE_ACTIVITY ? "activity_scroll" : "activity_info_scroll");
        if (surface == WRISTFLOW_SURFACE_ACTIVITY) bind_click(root, "activity_info", activity_info, apps);
        wristflow_activity_render(root, &apps->snapshot);
    } else if (surface == WRISTFLOW_SURFACE_SYSTEM) {
        render_power(root, &apps->snapshot, apps->product_mode);
        wristflow_settings_battery_bind(root, apps->shell);
    } else if (surface == WRISTFLOW_SURFACE_ENDURANCE) {
        wristflow_endurance_render(root, apps->shell);
    } else if (surface == WRISTFLOW_SURFACE_COMPASS) {
        wristflow_compass_display_t display = {.state = apps->product_mode ? WRISTFLOW_COMPASS_UNAVAILABLE : WRISTFLOW_COMPASS_HEADING,
            .heading_degrees = 305, .uncalibrated = apps->product_mode};
        apps->compass_display = display;
        wristflow_compass_render(root, &display);
        wristflow_compass_clock(root, &apps->snapshot);
    } else {
        lv_label_set_text(named(root, "app_title"), app->title);
        lv_label_set_text(named(root, "placeholder_icon"), app->icon);
        if (apps->product_mode) {
            lv_obj_set_style_text_color(named(root, "placeholder_icon"), lv_color_hex(app->color), 0);
            lv_label_set_text(named(root, "placeholder_label"), app->reason);
        } else if (apps->snapshot.metrics_unavailable) {
            lv_obj_t *status = named(root, "placeholder_label");
            lv_obj_set_style_text_font(status, LV_FONT_DEFAULT, 0);
            lv_label_set_text(status, "--");
        }
    }
    return root;
}

static void stop_view_effects(wristflow_apps_t *apps, wristflow_surface_t surface)
{
    if (surface == WRISTFLOW_SURFACE_LAUNCHER) lv_anim_delete(apps, menu_snap);
    if (picker_surface(surface)) {
        lv_anim_delete(apps, picker_snap);
        apps->picker_settling = false;
    }
}

void wristflow_apps_activate(wristflow_apps_t *apps, wristflow_surface_t surface)
{
    if (!apps || apps->active == surface) return;
    if (surface != WRISTFLOW_SURFACE_CONTROLS) wristflow_control_center_leave(apps->control_center);
    if (apps->active == WRISTFLOW_SURFACE_BREATHING) wristflow_breathing_view_leave(apps->breathing);
    wristflow_apps_flashlight_stop(apps);
    stop_view_effects(apps, apps->active);
    if (apps->brightness_cb && (surface == WRISTFLOW_SURFACE_FLASHLIGHT || apps->active == WRISTFLOW_SURFACE_FLASHLIGHT))
        apps->brightness_cb(surface == WRISTFLOW_SURFACE_FLASHLIGHT ? 100 : apps->brightness, apps->context);
    apps->active = surface;
    if (surface == WRISTFLOW_SURFACE_FLASHLIGHT && !apps->flashlight_hint_seen &&
        wristflow_ui_shell_display_phase(apps->shell) != WRISTFLOW_DISPLAY_OFF) {
        apps->flashlight_hint_seen = true;
        lv_obj_remove_flag(named(apps->screens[surface], "flashlight_hint"), LV_OBJ_FLAG_HIDDEN);
        flashlight_schedule(apps, 1800);
    }
    lv_timer_set_period(apps->timer, surface == WRISTFLOW_SURFACE_STOPWATCH ? 40 : 1000);
    wristflow_stopwatch_update(&apps->stopwatch, lv_tick_get());
    if (surface == WRISTFLOW_SURFACE_STOPWATCH) {
        if (apps->stopwatch.running) lv_timer_resume(apps->timer);
        else lv_timer_pause(apps->timer);
        render_stopwatch(apps);
    } else {
        /* Product exits clear the model; only the historical demo runs hidden. */
        if (!apps->product_mode && apps->stopwatch.running) lv_timer_resume(apps->timer);
        else lv_timer_pause(apps->timer);
    }
    if (surface == WRISTFLOW_SURFACE_SETTINGS) sync_brightness(apps);
    if (surface == WRISTFLOW_SURFACE_BREATHING) wristflow_breathing_view_clock(apps->breathing, &apps->snapshot);
    if (apps->product_mode) wristflow_settings_refresh(apps->screens[surface], surface, apps->shell);
    if (picker_surface(surface)) {
        /* Resume a retained parent at the selected slot; a new view starts at
           the current face. A cancelled snap must not leave it between cards. */
        if (surface == WRISTFLOW_SURFACE_FACE_PICKER)
            apps->picker_slot = picker_unclone(apps->picker_slot);
        apps->picker_settling = false;
        lv_obj_scroll_to_x(picker_carousel(apps),
                           (int32_t)apps->picker_slot * 266, LV_ANIM_OFF);
        picker_render(apps, apps->picker_slot);
    }
}

void wristflow_apps_refresh_settings_save(wristflow_apps_t *apps)
{
    if (apps && apps->product_mode) {
        wristflow_settings_refresh(apps->screens[apps->active], apps->active, apps->shell);
        if (apps->active == WRISTFLOW_SURFACE_ENDURANCE)
            wristflow_endurance_render(apps->screens[apps->active], apps->shell);
    }
}

void wristflow_apps_hide_control_hint(wristflow_apps_t *apps)
{ if (apps) wristflow_control_center_leave(apps->control_center); }

void wristflow_apps_compass_sample(wristflow_apps_t *apps, const wf_compass_snapshot_t *sample)
{
    if (!apps || !apps->product_mode || !sample || !apps->screens[WRISTFLOW_SURFACE_COMPASS]) return;
    wristflow_compass_display_t next = {.state = sample->valid ? WRISTFLOW_COMPASS_HEADING : WRISTFLOW_COMPASS_UNAVAILABLE,
        .heading_degrees = sample->heading_degrees, .uncalibrated = true, .reason = sample->reason};
    wristflow_compass_display_t *previous = &apps->compass_display;
    if (next.state == previous->state && next.heading_degrees == previous->heading_degrees &&
        next.reason == previous->reason && next.uncalibrated == previous->uncalibrated) return;
    *previous = next;
    wristflow_compass_render(apps->screens[WRISTFLOW_SURFACE_COMPASS], &next);
}

void wristflow_apps_update(wristflow_apps_t *apps, const wristflow_watch_snapshot_t *snapshot)
{
    if (!apps) return;
    apps->snapshot = *snapshot;
    wristflow_breathing_view_clock(apps->breathing, snapshot);
    wristflow_alarm_view_update(apps->alarm, snapshot);
    wristflow_countdown_view_clock(apps->countdown, snapshot);
    wristflow_compass_clock(apps->screens[WRISTFLOW_SURFACE_COMPASS], snapshot);
    if (apps->active == WRISTFLOW_SURFACE_STOPWATCH) {
        wristflow_stopwatch_update(&apps->stopwatch, lv_tick_get());
        render_stopwatch(apps);
    }
    wristflow_weather_screen_set_time(apps->screens[WRISTFLOW_SURFACE_WEATHER], snapshot);
    sync_brightness(apps);
    render_power(apps->screens[WRISTFLOW_SURFACE_SYSTEM], snapshot, apps->product_mode);
    wristflow_activity_render(apps->screens[WRISTFLOW_SURFACE_ACTIVITY], snapshot);
    wristflow_activity_render(apps->screens[WRISTFLOW_SURFACE_ACTIVITY_INFO], snapshot);
    wristflow_control_center_update(apps->control_center, snapshot);
    wristflow_endurance_render(apps->screens[WRISTFLOW_SURFACE_ENDURANCE], apps->shell);
    if (apps->product_mode) {
        wristflow_settings_refresh(apps->screens[apps->active], apps->active, apps->shell);
    }
}

void wristflow_apps_endurance_progress(wristflow_apps_t *apps, unsigned progress, bool showing)
{ if (apps) wristflow_endurance_progress(apps->screens[WRISTFLOW_SURFACE_ENDURANCE], progress, showing); }

static void release_screen(wristflow_apps_t *apps, wristflow_surface_t surface)
{
    lv_obj_t *root = apps->screens[surface];
    if (!root) return;
    stop_view_effects(apps, surface);
    apps->screens[surface] = NULL;
    if (surface == WRISTFLOW_SURFACE_COUNTDOWN) wristflow_countdown_view_detach(apps->countdown);
    if (surface == WRISTFLOW_SURFACE_ALARM) wristflow_alarm_view_detach(apps->alarm);
    if (surface == WRISTFLOW_SURFACE_BREATHING) wristflow_breathing_view_detach(apps->breathing);
    if (surface == WRISTFLOW_SURFACE_GAME_2048) wristflow_2048_view_detach(apps->game);
    if (surface == WRISTFLOW_SURFACE_LAUNCHER)
        memset(apps->menu_icons, 0, sizeof apps->menu_icons);
    lv_obj_delete(root);
}

void wristflow_apps_collect(wristflow_apps_t *apps, const wristflow_navigation_t *navigation)
{
    if (!apps) return;
    for (unsigned int i = WRISTFLOW_SURFACE_STOPWATCH; i < WRISTFLOW_SURFACE_COUNT; ++i)
        if (!wristflow_navigation_contains(navigation, (wristflow_surface_t)i))
            release_screen(apps, (wristflow_surface_t)i);
}

void wristflow_apps_destroy(wristflow_apps_t *apps)
{
    if (!apps) return;
    if (apps->active == WRISTFLOW_SURFACE_FLASHLIGHT && apps->brightness_cb)
        apps->brightness_cb(apps->brightness, apps->context);
    if (apps->flashlight_timer) lv_timer_delete(apps->flashlight_timer);
    lv_timer_delete(apps->timer);
    wristflow_control_center_destroy(apps->control_center);
    for (unsigned i = 0; i < WRISTFLOW_SURFACE_COUNT; ++i)
        release_screen(apps, (wristflow_surface_t)i);
    wristflow_reminders_destroy(apps->reminders);
    wristflow_countdown_view_destroy(apps->countdown);
    wristflow_alarm_view_destroy(apps->alarm);
    wristflow_breathing_view_destroy(apps->breathing);
    wristflow_2048_view_destroy(apps->game);
    lv_free(apps);
}
