#include "ui_shell.h"
#include "mount_screen.h"
#include "apps.h"
#include "components.h"
#include "settings_view.h"
#include "notification_view.h"
#include "reminder_host.h"
#include "charging_view.h"
#include "weather_screen.h"
#include "wristflow_ui.h"
#include "endurance.h"
#include <string.h>

#define PAGE_WIDTH 390
#define PAGE_HEIGHT 450
#define GESTURE_EDGE_WIDTH 40
/* The notification list viewport ends at y=429. */
#define NOTIFICATION_EXIT_EDGE_HEIGHT 20

typedef struct {
    wristflow_ui_shell_t *shell;
    wristflow_surface_t target;
    unsigned page;
    unsigned slot;
} card_link_t;

typedef struct {
    lv_obj_t *panel;
    lv_obj_t *face;
    lv_obj_t *pending_face;
    bool visible, card_timers;
    card_link_t links[4];
} page_slot_t;

struct wristflow_ui_shell {
    lv_obj_t *home;
    lv_obj_t *carousel;
    lv_obj_t *controls;
    lv_timer_t *cleanup_timer;
    lv_timer_t *scroll_settle_timer;
    wristflow_apps_t *apps;
    wristflow_components_t *components;
    lv_timer_t *card_hold, *card_timer;
    card_link_t *pressed_card;
    lv_point_t card_press;
    lv_indev_t *card_input;
    lv_obj_t **indicators;
    page_slot_t *slots;
    const wristflow_watchface_t *watchface;
    wristflow_navigation_t navigation;
    wristflow_watch_snapshot_t snapshot;
    wristflow_card_update_cb_t update_card;
    wristflow_card_target_cb_t card_target;
    bool recentering;
    bool transitioning;
    bool ready;
    bool flashlight_guard;
    bool edge_press;
    lv_point_t edge_origin;
    lv_indev_t *click_pointer;
    lv_point_t click_origin;
    bool click_down, click_drag;
    wristflow_settings_t preferences;
    wristflow_settings_t submitted_settings;
    wristflow_settings_request_cb_t save_settings;
    wristflow_settings_status_cb_t settings_status;
    void *settings_context;
    uint32_t settings_request;
    wristflow_save_state_t settings_save_state;
    bool settings_retry;
    wristflow_firmware_port_t firmware;
    bool (*shutdown_request)(void);
    wristflow_vibration_preview_cb_t vibration_preview;
    wristflow_vibration_cancel_cb_t vibration_cancel;
    void *vibration_context;
    uint32_t vibration_request;
    wristflow_reminder_vibration_cb_t reminder_vibration;
    wristflow_vibration_cancel_cb_t reminder_vibration_cancel;
    void *reminder_vibration_context;
    uint32_t reminder_vibration_request;
    wristflow_reminder_tone_cb_t reminder_tone;
    wristflow_vibration_cancel_cb_t reminder_tone_cancel;
    void *reminder_tone_context;
    uint32_t reminder_tone_request;
    wristflow_display_policy_t display;
    lv_timer_t *display_timer;
    void (*awake_expired)(void *);
    wristflow_brightness_cb_t brightness_cb;
    void *platform_context;
    uint8_t applied_brightness;
    wristflow_brightness_mode_port_t brightness_mode;
    uint8_t auto_brightness_value;
    bool auto_brightness_valid, auto_display_mode;
    unsigned stopwatch_exit;
    wristflow_surface_t stopwatch_destination;
    void (*breathing_complete)(unsigned minutes);
    bool (*breathing_summary)(wristflow_breathing_summary_t *);
    unsigned breathing_exit;
    wristflow_surface_t breathing_destination;
    wristflow_notification_view_t *notifications;
    wristflow_reminder_host_t *reminder;
    wristflow_charging_view_t *charging;
    bool charging_swallow;
    bool reminder_session_exempt;
    wristflow_notification_delete_cb_t delete_notification;
    void *notification_context;
    uint32_t notification_revision, alert_sequence, preview_off_at;
    unsigned notification_count;
    wristflow_alarm_port_t alarm_port;
    bool phone_connected, notification_initialized;
    bool notification_detail;
    int32_t notification_id;
    wristflow_endurance_t endurance;
    uint32_t suspended_keep_at, suspended_keep_ms;
    bool endurance_services_ready, endurance_services_failed;
    wristflow_input_observation_cb_t input_observation;
    void *input_observation_context;
};

static void gesture(lv_event_t *event);
static void face_long_press(lv_event_t *event);
static void commit_notification(void *context);
static void sync_visibility(wristflow_ui_shell_t *shell);
static void list_click(lv_event_t *event);

bool wristflow_ui_shell_charging_active(const wristflow_ui_shell_t *shell)
{ return shell && wristflow_charging_view_active(shell->charging); }

static void cover_charging(wristflow_ui_shell_t *shell)
{
    bool covered = wristflow_ui_shell_reminder_active(shell) ||
        wristflow_notification_view_alert(shell->notifications) != WF_ALERT_NONE;
    wristflow_charging_view_cover(shell->charging, covered);
    if (covered || wristflow_ui_shell_charging_active(shell)) wristflow_apps_flashlight_stop(shell->apps);
}

static void charging_closed(wristflow_ui_shell_t *shell)
{
    bool covered = wristflow_ui_shell_reminder_active(shell);
    wristflow_apps_breathing_cover(shell->apps, covered);
    wristflow_components_suspend_confirm(shell->components, covered);
    sync_visibility(shell);
}

static void dismiss_charging(wristflow_ui_shell_t *shell)
{
    wristflow_charging_view_dismiss(shell->charging);
    charging_closed(shell);
}

static void cancel_vibration_preview(wristflow_ui_shell_t *shell)
{
    if (shell->vibration_request && shell->vibration_cancel)
        shell->vibration_cancel(shell->vibration_request, shell->vibration_context);
    shell->vibration_request = 0;
}
static void cancel_reminder_vibration(wristflow_ui_shell_t *shell)
{
    if (shell->reminder_vibration_request && shell->reminder_vibration_cancel)
        shell->reminder_vibration_cancel(shell->reminder_vibration_request, shell->reminder_vibration_context);
    shell->reminder_vibration_request = 0;
}

static void cancel_reminder_tone(wristflow_ui_shell_t *shell)
{
    if (shell->reminder_tone_request && shell->reminder_tone_cancel)
        shell->reminder_tone_cancel(shell->reminder_tone_request, shell->reminder_tone_context);
    shell->reminder_tone_request = 0;
}

static void apply_brightness(wristflow_ui_shell_t *shell, uint8_t value)
{
    if (!value) wristflow_apps_flashlight_stop(shell->apps);
    wristflow_charging_view_screen(shell->charging, value != 0);
    if (shell->applied_brightness == value) return;
    bool visibility_changed = (shell->applied_brightness == 0) != (value == 0);
    shell->applied_brightness = value;
    if (visibility_changed && shell->ready) sync_visibility(shell);
    if (shell->brightness_cb) shell->brightness_cb(value, shell->platform_context);
}
static uint8_t normal_brightness(const wristflow_ui_shell_t *shell)
{
    return !shell->endurance.enabled && shell->auto_brightness_valid &&
        wristflow_ui_shell_auto_brightness(shell) ? shell->auto_brightness_value : wristflow_apps_brightness(shell->apps);
}
static uint8_t untimed_brightness(const wristflow_ui_shell_t *shell, uint8_t initial)
{
    if (!shell->apps) return initial; /* apps_create emits the initial value synchronously. */
    if (shell->navigation.surface == WRISTFLOW_SURFACE_FLASHLIGHT &&
        !wristflow_ui_shell_charging_active(shell) && !wristflow_ui_shell_reminder_active(shell) &&
        wristflow_notification_view_alert(shell->notifications) != WF_ALERT_PREVIEW) return 100;
    return normal_brightness(shell);
}

static void display_tick(lv_timer_t *timer)
{
    wristflow_ui_shell_t *shell = lv_timer_get_user_data(timer);
    if(shell->flashlight_guard && shell->navigation.surface==WRISTFLOW_SURFACE_FLASHLIGHT &&
        !wristflow_ui_shell_charging_active(shell)) {
        shell->display.flashlight=false;shell->display.keep_ms=0;
        shell->display.phase=WRISTFLOW_DISPLAY_OFF;shell->display.off_at=lv_tick_get();
        apply_brightness(shell,0);return;
    }
    if (shell->endurance.holding) wristflow_display_activity(&shell->display, lv_tick_get());
    cover_charging(shell);
    if (wristflow_display_expired(&shell->display, lv_tick_get())) {
        void *owner = shell->display.lease_owner;
        void (*expired)(void *) = shell->awake_expired;
        if (expired) expired(owner);
        wristflow_ui_shell_release_awake(shell, owner);
    }
    if (wristflow_reminder_host_active(shell->reminder)) {
        bool off = wristflow_reminder_host_phase(shell->reminder, lv_tick_get()) == WRISTFLOW_DISPLAY_OFF;
        apply_brightness(shell, off ? 0 : normal_brightness(shell));
        return;
    }
    if (wristflow_notification_view_alert(shell->notifications) == WF_ALERT_PREVIEW) {
        apply_brightness(shell, normal_brightness(shell));
        return;
    }
    uint32_t keep_before = shell->display.keep_ms;
    wristflow_display_tick(&shell->display, lv_tick_get(), shell->preferences.screen_timeout,
        shell->navigation.surface == WRISTFLOW_SURFACE_FLASHLIGHT && !wristflow_ui_shell_charging_active(shell));
    if (shell->display.phase == WRISTFLOW_DISPLAY_OFF) {
        cancel_vibration_preview(shell);
        wristflow_apps_hide_control_hint(shell->apps);
        wristflow_notification_view_hide(shell->notifications);
    }
    apply_brightness(shell, wristflow_display_brightness(&shell->display, normal_brightness(shell)));
    if (keep_before != shell->display.keep_ms) wristflow_apps_update(shell->apps, &shell->snapshot);
}

static void brightness_changed(uint8_t value, void *context)
{
    wristflow_ui_shell_t *shell = context;
    if (shell->display_timer) {
        wristflow_display_activity(&shell->display, lv_tick_get());
        display_tick(shell->display_timer);
    } else apply_brightness(shell, untimed_brightness(shell, value));
}

static void bubble_events(lv_obj_t *obj)
{
    lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); ++i)
        bubble_events(lv_obj_get_child(obj, i));
}

static unsigned int slot_count(const wristflow_ui_shell_t *shell)
{
    return shell->navigation.page_count + 2;
}

static void set_visible(wristflow_ui_shell_t *shell, page_slot_t *slot, bool visible)
{
    if (slot->face && slot->visible != visible) {
        slot->visible = visible;
        if (shell->watchface->set_visible)
            shell->watchface->set_visible(slot->face, visible);
    }
}

/* Called only for component slots, never a watchface slot. */
static unsigned card_index(const wristflow_ui_shell_t *shell, unsigned slot)
{
    return (slot + shell->navigation.page_count - 1) % shell->navigation.page_count - 1;
}

static void card_tick(lv_timer_t *timer)
{
    wristflow_ui_shell_t *shell = lv_timer_get_user_data(timer);
    if (shell->display.phase == WRISTFLOW_DISPLAY_OFF) return;
    for (unsigned i = 0; i < slot_count(shell); ++i) {
        const page_slot_t *slot = &shell->slots[i];
        if (slot->visible && slot->card_timers)
            wristflow_components_update_timers(shell->components, slot->panel, card_index(shell, i));
    }
}

static void sync_visibility(wristflow_ui_shell_t *shell)
{
    int32_t x = lv_obj_get_scroll_x(shell->carousel);
    bool home_visible = shell->ready && !shell->transitioning && !wristflow_ui_shell_reminder_active(shell) &&
                        !wristflow_ui_shell_charging_active(shell) &&
                        shell->navigation.surface == WRISTFLOW_SURFACE_HOME;
    wristflow_apps_home_visible(shell->apps, home_visible && shell->navigation.page_index == 0 && x == PAGE_WIDTH);
    bool poll_cards = false;
    for (unsigned i = 0; i < slot_count(shell); ++i) {
        page_slot_t *slot = &shell->slots[i];
        int32_t left = (int32_t)i * PAGE_WIDTH - x;
        bool visible = home_visible && left < PAGE_WIDTH && left + PAGE_WIDTH > 0;
        if (slot->face) set_visible(shell, slot, visible);
        else if (shell->components) {
            visible = visible && shell->display.phase != WRISTFLOW_DISPLAY_OFF &&
                wristflow_notification_view_alert(shell->notifications) != WF_ALERT_PREVIEW;
            if (visible && !slot->visible) {
                unsigned index = card_index(shell, i);
                wristflow_components_update(shell->components, slot->panel, index, &shell->snapshot);
                if (slot->card_timers) wristflow_components_update_timers(shell->components, slot->panel, index);
            }
            slot->visible = visible;
            poll_cards |= visible && slot->card_timers;
        }
    }
    if (shell->card_timer) {
        if (poll_cards) lv_timer_resume(shell->card_timer);
        else lv_timer_pause(shell->card_timer);
    }
}

static void commit_scroll(wristflow_ui_shell_t *shell)
{
    int32_t x = lv_obj_get_scroll_x(shell->carousel);
    if (x < 0 || x % PAGE_WIDTH) return;
    unsigned int slot = (unsigned int)(x / PAGE_WIDTH);
    if (slot >= slot_count(shell)) return;
    if (slot == 0 || slot == shell->navigation.page_count + 1) {
        shell->recentering = true;
        slot = slot == 0 ? shell->navigation.page_count : 1;
        lv_obj_scroll_to_x(shell->carousel, (int32_t)slot * PAGE_WIDTH, LV_ANIM_OFF);
        shell->recentering = false;
    }
    wristflow_navigation_commit_page(&shell->navigation, slot - 1);
    for (unsigned int i = 0; i < shell->navigation.page_count; ++i)
        if (shell->indicators[i])
            lv_obj_set_flag(shell->indicators[i], LV_OBJ_FLAG_HIDDEN,
                            i != shell->navigation.page_index);
}

static void settle_scroll(lv_timer_t *timer)
{
    wristflow_ui_shell_t *shell = lv_timer_get_user_data(timer);
    lv_timer_pause(timer);
    /* LVGL sends the release END before clearing indev.scroll_obj. A snap
     * animation's final END re-arms this one-shot if motion is still active. */
    if (!shell->ready || shell->recentering || lv_obj_is_scrolling(shell->carousel)) return;
    commit_scroll(shell);
    sync_visibility(shell);
}

static void scroll_event(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    if (!shell->ready || shell->recentering) return;
    if (lv_event_get_code(event) == LV_EVENT_SCROLL_END) {
        if (lv_obj_is_scrolling(shell->carousel)) {
            lv_timer_reset(shell->scroll_settle_timer);
            lv_timer_resume(shell->scroll_settle_timer);
        } else {
            lv_timer_pause(shell->scroll_settle_timer);
            commit_scroll(shell);
        }
    }
    sync_visibility(shell);
}

bool wristflow_ui_shell_carousel_snapshot(const wristflow_ui_shell_t *shell, wristflow_carousel_snapshot_t *out)
{
    if (!shell || !shell->ready || !out) return false;
    wristflow_carousel_snapshot_t s = {0};
    s.sampled_ms = lv_tick_get();
    s.x = lv_obj_get_scroll_x(shell->carousel);
    s.left = lv_obj_get_scroll_left(shell->carousel);
    s.right = lv_obj_get_scroll_right(shell->carousel);
    s.page = shell->navigation.page_index;
    s.pages = shell->navigation.page_count;
    s.surface = shell->navigation.surface;
    s.display_phase = wristflow_ui_shell_display_phase(shell);
    s.scrolling = lv_obj_is_scrolling(shell->carousel);
    s.settling = !lv_timer_get_paused(shell->scroll_settle_timer);
    s.transitioning = shell->transitioning;
    s.recentering = shell->recentering;
    for (unsigned i = 0; i < s.pages; ++i) {
        if (!shell->indicators[i]) continue;
        ++s.dots_present;
        if (lv_obj_has_flag(shell->indicators[i], LV_OBJ_FLAG_HIDDEN)) continue;
        ++s.dots_visible;
        if (i == s.page) s.selected_dots = true;
    }
    for (unsigned i = 0; i < 2; ++i) {
        lv_obj_t *panel = shell->slots[i ? slot_count(shell) - 1 : 0].panel;
        s.edge_x[i] = lv_obj_get_x(panel);
        s.edge_width[i] = lv_obj_get_width(panel);
        s.edge_flags[i] = (lv_obj_has_flag(panel, LV_OBJ_FLAG_HIDDEN) ? 1 : 0) |
            (lv_obj_has_flag(panel, LV_OBJ_FLAG_FLOATING) ? 2 : 0) |
            (lv_obj_has_flag(panel, LV_OBJ_FLAG_SNAPPABLE) ? 4 : 0);
    }
    s.settled = s.surface == WRISTFLOW_SURFACE_HOME && !s.scrolling && !s.settling &&
        !s.transitioning && !s.recentering;
    if (s.settled) {
        int32_t end = (int32_t)(s.pages + 1) * PAGE_WIDTH;
        if (s.x < PAGE_WIDTH || s.x >= (int32_t)(s.pages + 1) * PAGE_WIDTH || s.x % PAGE_WIDTH)
            s.mismatch |= 1;
        if (s.x != (int32_t)(s.page + 1) * PAGE_WIDTH) s.mismatch |= 2;
        if (s.dots_present != s.pages - 1 || s.dots_visible != (s.page ? 1U : 0U) ||
            (s.page && !s.selected_dots)) s.mismatch |= 4;
        if (s.left != s.x || s.right != end - s.x) s.mismatch |= 8;
        if (s.edge_x[0] != 0 || s.edge_x[1] != end || s.edge_width[0] != PAGE_WIDTH ||
            s.edge_width[1] != PAGE_WIDTH || s.edge_flags[0] != 4 || s.edge_flags[1] != 4)
            s.mismatch |= 16;
    }
    *out = s;
    return true;
}

static void finish_transition(lv_timer_t *timer)
{
    wristflow_ui_shell_t *shell = lv_timer_get_user_data(timer);
    /* SCREEN_LOADED runs before LVGL clears prev_scr. Wait until that entire
       callback has returned before releasing any outgoing view. */
    if (lv_display_get_screen_prev(NULL)) return;
    lv_timer_pause(timer);
    wristflow_apps_collect(shell->apps, &shell->navigation);
    wristflow_components_collect(shell->components, &shell->navigation);
    shell->transitioning = false;
    sync_visibility(shell);
}

static void screen_loaded(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    if (!shell->ready) return;
    if (shell->transitioning) {
        lv_timer_reset(shell->cleanup_timer);
        lv_timer_resume(shell->cleanup_timer);
    } else {
        sync_visibility(shell);
    }
}

static void transition(wristflow_ui_shell_t *shell, lv_obj_t *screen, lv_screen_load_anim_t animation)
{
    if (shell->navigation.surface != WRISTFLOW_SURFACE_VIBRATION_SETTINGS) cancel_vibration_preview(shell);
    /* Controls are retained outside the navigation stack; discard pending prompts on exit. */
    wristflow_settings_dismiss(lv_screen_active());
    wristflow_apps_activate(shell->apps, shell->navigation.surface);
    if (shell->display.phase == WRISTFLOW_DISPLAY_OFF) {
        shell->transitioning = false;
        lv_screen_load(screen);
        wristflow_apps_collect(shell->apps, &shell->navigation);
        wristflow_components_collect(shell->components, &shell->navigation);
        sync_visibility(shell);
        return;
    }
    shell->transitioning = true;
    sync_visibility(shell);
    lv_screen_load_anim(screen, animation, 180, 0, false);
}

static void app_pressed(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    lv_indev_t *input = lv_indev_active();
    lv_point_t point;
    if (input) {
        lv_indev_get_point(input, &point);
        shell->edge_press = point.x <= GESTURE_EDGE_WIDTH;
        shell->edge_origin = point;
    }
}

static void editor_back(lv_event_t *event)
{ wristflow_ui_shell_back(lv_event_get_user_data(event)); }

static bool load_surface_with_weather_mode(wristflow_ui_shell_t *shell, bool passive_weather)
{
    wristflow_surface_t surface = shell->navigation.surface;
    lv_obj_t *screen = surface == WRISTFLOW_SURFACE_HOME ? shell->home :
                       surface == WRISTFLOW_SURFACE_CONTROLS ? shell->controls : NULL;
    if (!screen) {
        bool created;
        screen = (surface == WRISTFLOW_SURFACE_NOTIFICATIONS || surface == WRISTFLOW_SURFACE_NOTIFICATION_DETAIL)
            ? (shell->notifications ? wristflow_notification_view_screen(shell->notifications, surface, &created) : NULL)
            : surface >= WRISTFLOW_SURFACE_COMPONENT_EDITOR && surface <= WRISTFLOW_SURFACE_COMPONENT_TEMPLATES
            ? wristflow_components_screen(shell->components, surface, &created)
            : wristflow_apps_screen(shell->apps, surface, &created, passive_weather);
        if (!screen) return false;
        if (created) {
            if ((surface >= WRISTFLOW_SURFACE_COMPONENT_EDITOR && surface <= WRISTFLOW_SURFACE_COMPONENT_TEMPLATES) || surface == WRISTFLOW_SURFACE_NOTIFICATIONS ||
                surface == WRISTFLOW_SURFACE_NOTIFICATION_DETAIL)
                lv_obj_add_event_cb(lv_obj_find_by_name(screen, "app_back"), editor_back, LV_EVENT_SHORT_CLICKED, shell);
            bubble_events(screen);
            lv_obj_add_event_cb(screen, screen_loaded, LV_EVENT_SCREEN_LOADED, shell);
            lv_obj_add_event_cb(screen, app_pressed, LV_EVENT_PRESSED, shell);
            lv_obj_add_event_cb(screen, gesture, LV_EVENT_GESTURE, shell);
        }
    }
    if (surface == WRISTFLOW_SURFACE_HOME) {
        shell->recentering = true;
        lv_obj_scroll_to_x(shell->carousel, (int32_t)(shell->navigation.page_index + 1) * PAGE_WIDTH, LV_ANIM_OFF);
        shell->recentering = false;
        for (unsigned i = 0; i < shell->navigation.page_count; ++i)
            if (shell->indicators[i]) lv_obj_set_flag(shell->indicators[i], LV_OBJ_FLAG_HIDDEN,
                                                     i != shell->navigation.page_index);
    }
    shell->edge_press = false;
    if (lv_screen_active() == screen) {
        wristflow_apps_activate(shell->apps, surface);
        wristflow_apps_collect(shell->apps, &shell->navigation);
        wristflow_components_collect(shell->components, &shell->navigation);
        sync_visibility(shell);
    } else {
        transition(shell, screen, LV_SCR_LOAD_ANIM_FADE_IN);
    }
    return true;
}

static bool load_surface(wristflow_ui_shell_t *shell)
{ return load_surface_with_weather_mode(shell, false); }

enum { STOPWATCH_EXIT_BACK = 1, STOPWATCH_EXIT_HOME, STOPWATCH_EXIT_OPEN, STOPWATCH_EXIT_NOTIFICATION };

static bool dismiss_stopwatch_exit(void)
{
    lv_obj_t *dialog = lv_obj_find_by_name(lv_screen_active(), "stopwatch_exit_confirm");
    if (!dialog) return false;
    lv_obj_delete(dialog);
    return true;
}

static void stopwatch_exit_cancel(lv_event_t *event)
{ (void)event; dismiss_stopwatch_exit(); }

static void stopwatch_exit_accept(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    dismiss_stopwatch_exit();
    wristflow_apps_timer_clear(shell->apps);
    if (shell->stopwatch_exit == STOPWATCH_EXIT_NOTIFICATION) { commit_notification(shell); return; }
    if (shell->stopwatch_exit == STOPWATCH_EXIT_BACK) wristflow_ui_shell_back(shell);
    else if (shell->stopwatch_exit == STOPWATCH_EXIT_HOME) wristflow_ui_shell_home(shell);
    else wristflow_ui_shell_open(shell, shell->stopwatch_destination);
}

static bool confirm_stopwatch_exit(wristflow_ui_shell_t *shell, unsigned action, wristflow_surface_t target)
{
    if (!shell->components || !wristflow_apps_timer_has_data(shell->apps)) return false;
    if (lv_obj_find_by_name(lv_screen_active(), "stopwatch_exit_confirm")) return true;
    shell->stopwatch_exit = action;
    shell->stopwatch_destination = target;
    lv_obj_t *dialog = component_confirm_create(lv_screen_active());
    lv_obj_set_name(dialog, "stopwatch_exit_confirm");
    lv_label_set_text(lv_obj_find_by_name(dialog, "confirm_text"), "秒表不支持后台运行，确认退出？");
    lv_obj_add_event_cb(lv_obj_find_by_name(dialog, "confirm_cancel"), stopwatch_exit_cancel, LV_EVENT_SHORT_CLICKED, shell);
    lv_obj_add_event_cb(lv_obj_find_by_name(dialog, "confirm_accept"), stopwatch_exit_accept, LV_EVENT_SHORT_CLICKED, shell);
    lv_obj_remove_flag(dialog, LV_OBJ_FLAG_EVENT_BUBBLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
    return true;
}

static void breathing_exit_commit(void *context)
{
    wristflow_ui_shell_t *shell = context;
    if (shell->breathing_exit == STOPWATCH_EXIT_NOTIFICATION) { commit_notification(shell); return; }
    if (shell->breathing_exit == STOPWATCH_EXIT_BACK) wristflow_ui_shell_back(shell);
    else if (shell->breathing_exit == STOPWATCH_EXIT_HOME) wristflow_ui_shell_home(shell);
    else wristflow_ui_shell_open(shell, shell->breathing_destination);
}

static bool confirm_breathing_exit(wristflow_ui_shell_t *shell, unsigned action, wristflow_surface_t target)
{
    if (shell->navigation.surface != WRISTFLOW_SURFACE_BREATHING) return false;
    if (lv_obj_find_by_name(lv_screen_active(), "breathing_exit_confirm")) return true;
    shell->breathing_exit = action;
    shell->breathing_destination = target;
    return wristflow_apps_breathing_confirm_leave(shell->apps, breathing_exit_commit, shell);
}

static bool open_surface(wristflow_ui_shell_t *shell, wristflow_surface_t surface, bool passive_weather)
{
    if (shell && shell->endurance.enabled) return false;
    /* Retain old API destinations while all activity components share one page. */
    if (surface == WRISTFLOW_SURFACE_STEPS || surface == WRISTFLOW_SURFACE_STANDING)
        surface = WRISTFLOW_SURFACE_ACTIVITY;
    if (!shell || !shell->apps || shell->transitioning || wristflow_ui_shell_reminder_active(shell)) return false;
    if (surface == WRISTFLOW_SURFACE_BRIGHTNESS_ADJUST && wristflow_ui_shell_auto_brightness(shell)) return false;
    if (!wristflow_apps_allows(shell->apps, surface)) return false;
    if (surface != shell->navigation.surface &&
        confirm_breathing_exit(shell, STOPWATCH_EXIT_OPEN, surface)) return true;
    if (surface != shell->navigation.surface &&
        confirm_stopwatch_exit(shell, STOPWATCH_EXIT_OPEN, surface)) return true;
    if (shell->navigation.surface == WRISTFLOW_SURFACE_HOME &&
        (lv_obj_is_scrolling(shell->carousel) || lv_obj_get_scroll_x(shell->carousel) !=
            (int32_t)(shell->navigation.page_index + 1) * PAGE_WIDTH))
        return false;
    wristflow_navigation_t previous = shell->navigation;
    if (!wristflow_navigation_open(&shell->navigation, surface)) return false;
    if (load_surface_with_weather_mode(shell, passive_weather)) return true;
    shell->navigation = previous;
    return false;
}

bool wristflow_ui_shell_open(wristflow_ui_shell_t *shell, wristflow_surface_t surface)
{ return open_surface(shell, surface, false); }

bool wristflow_ui_shell_home(wristflow_ui_shell_t *shell)
{
    if (shell && shell->endurance.enabled) return false;
    if (!shell || shell->transitioning || wristflow_ui_shell_reminder_active(shell)) return false;
    if (confirm_breathing_exit(shell, STOPWATCH_EXIT_HOME, WRISTFLOW_SURFACE_HOME)) return true;
    if (confirm_stopwatch_exit(shell, STOPWATCH_EXIT_HOME, WRISTFLOW_SURFACE_HOME)) return true;
    if (wristflow_components_back(shell->components, true)) return true;
    wristflow_navigation_home(&shell->navigation);
    return load_surface(shell);
}
void wristflow_ui_shell_flashlight_guard(wristflow_ui_shell_t *shell,bool stop)
{
    if(!shell)return;
    shell->flashlight_guard=stop;
    if(stop && shell->navigation.surface==WRISTFLOW_SURFACE_FLASHLIGHT) {
        shell->display.flashlight=false;shell->display.keep_ms=0;
        shell->display.phase=WRISTFLOW_DISPLAY_OFF;shell->display.off_at=lv_tick_get();apply_brightness(shell,0);
    }
}

static bool session_exempt(wristflow_ui_shell_t *shell)
{
    if (shell->endurance.enabled) return true;
    if (wristflow_ui_shell_charging_active(shell)) return true;
    wristflow_surface_t surface = shell->navigation.surface;
    return (surface >= WRISTFLOW_SURFACE_COMPONENT_EDITOR && surface <= WRISTFLOW_SURFACE_COMPONENT_TEMPLATES) ||
        (surface == WRISTFLOW_SURFACE_COUNTDOWN && wristflow_apps_countdown_active(shell->apps)) ||
        wristflow_apps_alarm_editing(shell->apps) ||
        wristflow_apps_breathing_active(shell->apps) ||
        (shell->components ? wristflow_apps_timer_has_data(shell->apps) : wristflow_apps_timer_running(shell->apps));
}

static void restore_after_long_sleep(wristflow_ui_shell_t *shell, uint32_t off_at)
{
    if (lv_tick_get() - off_at >= 120000U && !session_exempt(shell))
        wristflow_ui_shell_home(shell);
}

bool wristflow_ui_shell_wrist_wake(wristflow_ui_shell_t *shell)
{
    if (!shell || shell->endurance.enabled || !shell->preferences.wrist_wake || !shell->display_timer ||
        wristflow_ui_shell_display_phase(shell) == WRISTFLOW_DISPLAY_ACTIVE) return false;
    if (wristflow_ui_shell_reminder_active(shell)) {
        wristflow_ui_shell_wake_reminder(shell);
        return true;
    }
    if (shell->display.phase == WRISTFLOW_DISPLAY_OFF &&
        wristflow_notification_view_alert(shell->notifications) != WF_ALERT_PREVIEW)
        restore_after_long_sleep(shell, shell->display.off_at);
    wristflow_display_activity(&shell->display, lv_tick_get());
    display_tick(shell->display_timer);
    return true;
}

bool wristflow_ui_shell_key(wristflow_ui_shell_t *shell)
{
    if (wristflow_ui_shell_reminder_active(shell)) {
        wristflow_reminder_host_wake(shell->reminder, lv_tick_get());
        if (shell->display_timer) display_tick(shell->display_timer);
        return true;
    }
    if (shell && wristflow_notification_view_alert(shell->notifications) == WF_ALERT_PREVIEW) {
        wristflow_ui_shell_notification_dismiss(shell, false);
        return true;
    }
    if (shell) wristflow_notification_view_hide(shell->notifications);
    if (shell && shell->display_timer) {
        bool was_off = shell->display.phase == WRISTFLOW_DISPLAY_OFF;
        if (was_off) restore_after_long_sleep(shell, shell->display.off_at);
        bool pass = wristflow_display_key(&shell->display, lv_tick_get());
        display_tick(shell->display_timer);
        if (!pass) return true;
    }
    if (wristflow_ui_shell_charging_active(shell)) {
        dismiss_charging(shell);
        return true;
    }
    if (shell && shell->endurance.enabled) return true;
    if (!shell || !shell->apps || shell->transitioning || lv_obj_is_scrolling(shell->carousel)) return false;
    if (dismiss_stopwatch_exit()) return true;
    if (wristflow_apps_breathing_cancel_leave(shell->apps)) return true;
    if (confirm_breathing_exit(shell, STOPWATCH_EXIT_HOME, WRISTFLOW_SURFACE_HOME)) return true;
    if (confirm_stopwatch_exit(shell, STOPWATCH_EXIT_HOME, WRISTFLOW_SURFACE_HOME)) return true;
    if (wristflow_components_back(shell->components, true)) return true;
    wristflow_navigation_t previous = shell->navigation;
    wristflow_navigation_key(&shell->navigation);
    if (load_surface(shell)) return true;
    shell->navigation = previous;
    return false;
}

bool wristflow_ui_shell_back(wristflow_ui_shell_t *shell)
{
    if (shell && shell->endurance.enabled) return false;
    if (!shell || shell->transitioning || wristflow_ui_shell_reminder_active(shell)) return false;
    if (dismiss_stopwatch_exit()) return true;
    if (wristflow_settings_dismiss(lv_screen_active())) return true;
    if (wristflow_apps_back(shell->apps)) return true;
    if (confirm_breathing_exit(shell, STOPWATCH_EXIT_BACK, WRISTFLOW_SURFACE_HOME)) return true;
    if (confirm_stopwatch_exit(shell, STOPWATCH_EXIT_BACK, WRISTFLOW_SURFACE_HOME)) return true;
    if (wristflow_components_back(shell->components, false)) return true;
    wristflow_navigation_t previous = shell->navigation;
    if (!wristflow_navigation_back(&shell->navigation)) return false;
    if (load_surface(shell)) return true;
    shell->navigation = previous;
    return false;
}

static void face_long_press(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    if (!shell->preferences.face_long_press) return;
    if (wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_FACE_PICKER)) {
        lv_indev_t *input = lv_indev_active();
        if (input) lv_indev_wait_release(input);
    }
}

bool wristflow_ui_shell_open_controls(wristflow_ui_shell_t *shell)
{
    if (shell && shell->endurance.enabled) return false;
    if (!shell || shell->transitioning || wristflow_ui_shell_reminder_active(shell) || lv_obj_is_scrolling(shell->carousel) ||
        lv_obj_get_scroll_x(shell->carousel) != PAGE_WIDTH ||
        !wristflow_navigation_open_controls(&shell->navigation))
        return false;
    transition(shell, shell->controls, LV_SCR_LOAD_ANIM_MOVE_TOP);
    return true;
}

bool wristflow_ui_shell_close_controls(wristflow_ui_shell_t *shell)
{
    if (!shell || shell->transitioning || wristflow_ui_shell_reminder_active(shell) || !wristflow_navigation_close_controls(&shell->navigation))
        return false;
    transition(shell, shell->home, LV_SCR_LOAD_ANIM_MOVE_BOTTOM);
    return true;
}

static void gesture(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    if (shell->endurance.enabled) return;
    lv_indev_t *input = lv_indev_active();
    if (!input)
        return;
    lv_dir_t direction = lv_indev_get_gesture_dir(input);
    bool tracked_press = shell->click_pointer == input && shell->click_down;
    /* The demo launcher and face picker own horizontal drags. The product
       launcher's list/grid only scroll vertically, leaving edge Back available. */
    if ((shell->navigation.surface == WRISTFLOW_SURFACE_LAUNCHER && !shell->components) ||
        shell->navigation.surface == WRISTFLOW_SURFACE_FACE_PICKER ||
        shell->navigation.surface == WRISTFLOW_SURFACE_AOD_STYLES)
        return;
    bool handled = false;
    if (wristflow_apps_game_gesture(shell->apps, direction, shell->edge_press, shell->edge_origin))
        handled = true;
    else if (wristflow_apps_breathing_gesture(shell->apps, direction, shell->edge_press))
        handled = true;
    else if (!shell->flashlight_guard && wristflow_apps_flashlight_gesture(shell->apps, direction))
        handled = true;
    else if (shell->navigation.surface == WRISTFLOW_SURFACE_NOTIFICATIONS && direction == LV_DIR_TOP &&
        tracked_press && shell->click_origin.y >= PAGE_HEIGHT - NOTIFICATION_EXIT_EDGE_HEIGHT &&
        lv_obj_get_scroll_y(lv_obj_find_by_name(lv_screen_active(), "notification_list")) == 0)
        handled = wristflow_ui_shell_home(shell);
    else if (shell->navigation.surface == WRISTFLOW_SURFACE_LAUNCHER ||
        shell->navigation.surface >= WRISTFLOW_SURFACE_STOPWATCH) {
        if (direction == LV_DIR_RIGHT && shell->edge_press) {
            bool allowed = shell->navigation.surface != WRISTFLOW_SURFACE_WEATHER ||
                wristflow_weather_screen_edge_back_allowed(lv_screen_active(), shell->edge_origin);
            if (allowed) handled = wristflow_ui_shell_back(shell);
        }
    } else if (direction == LV_DIR_BOTTOM && tracked_press && shell->click_origin.y < GESTURE_EDGE_WIDTH) {
        if (shell->navigation.surface == WRISTFLOW_SURFACE_HOME && shell->navigation.page_index == 0 && shell->notifications)
            handled = wristflow_ui_shell_open_notification(shell, false, 0);
        else
            handled = wristflow_ui_shell_close_controls(shell);
    } else if (direction == LV_DIR_TOP && tracked_press &&
               shell->click_origin.y >= PAGE_HEIGHT - GESTURE_EDGE_WIDTH) {
        handled = wristflow_ui_shell_open_controls(shell);
    }
    if (handled) lv_indev_wait_release(input);
}

uint32_t wristflow_ui_shell_next_alarm(const wristflow_ui_shell_t *shell)
{
    if (!shell) return 0;
    const wristflow_alarm_port_t *port = &shell->alarm_port;
    if (!port->read || shell->snapshot.time_unavailable ||
        shell->snapshot.utc_seconds < WRISTFLOW_TIME_MIN || shell->snapshot.utc_seconds > WRISTFLOW_TIME_MAX) return 0;
    wristflow_alarm_snapshot_t alarms = {0};
    port->read(port->context, &alarms);
    return alarms.time_valid && alarms.next_utc > shell->snapshot.utc_seconds ? alarms.next_utc : 0;
}

static void face_status(const wristflow_ui_shell_t *shell, wristflow_face_status_t *status)
{
    *status = (wristflow_face_status_t){.phone_connected = shell->phone_connected,
        .notifications = shell->notification_count};
    wristflow_watch_snapshot_t next = wristflow_product_snapshot(true, wristflow_ui_shell_next_alarm(shell));
    if (next.time_unavailable) return;
    status->alarm_valid = true;
    status->alarm_hour = next.hour_24;
    status->alarm_minute = next.minute;
}

static void refresh_face_status(wristflow_ui_shell_t *shell)
{
    if (!shell->watchface || !shell->watchface->status) return;
    wristflow_face_status_t status;
    face_status(shell, &status);
    for (unsigned int i = 0; i < slot_count(shell); ++i)
        if (shell->slots[i].face) shell->watchface->status(shell->slots[i].face, &status);
}

static void destroy_face(const wristflow_watchface_t *watchface, lv_obj_t *root)
{
    if (watchface->destroy)
        watchface->destroy(root);
    lv_obj_delete(root);
}

bool wristflow_ui_shell_set_watchface(wristflow_ui_shell_t *shell,
                                    const wristflow_watchface_t *watchface)
{
    if (!shell || !watchface || !watchface->id || !watchface->id[0] ||
        !watchface->create || !watchface->update)
        return false;
    /* Stage every loop copy before touching the current face. */
    for (unsigned int i = 0; i < slot_count(shell); ++i) {
        if ((i + shell->navigation.page_count - 1) % shell->navigation.page_count != 0)
            continue;
        page_slot_t *slot = &shell->slots[i];
        slot->pending_face = watchface->create(slot->panel);
        if (!slot->pending_face) {
            for (unsigned int j = 0; j < i; ++j) {
                if (shell->slots[j].pending_face) {
                    destroy_face(watchface, shell->slots[j].pending_face);
                    shell->slots[j].pending_face = NULL;
                }
            }
            return false;
        }
        watchface->update(slot->pending_face, &shell->snapshot);
        bubble_events(slot->pending_face);
        lv_obj_add_event_cb(slot->pending_face, face_long_press, LV_EVENT_LONG_PRESSED, shell);
        if (watchface->set_visible)
            watchface->set_visible(slot->pending_face, false);
    }
    for (unsigned int i = 0; i < slot_count(shell); ++i) {
        page_slot_t *slot = &shell->slots[i];
        if (!slot->pending_face)
            continue;
        if (slot->face) {
            set_visible(shell, slot, false);
            destroy_face(shell->watchface, slot->face);
        }
        slot->face = slot->pending_face;
        slot->pending_face = NULL;
    }
    shell->watchface = watchface;
    refresh_face_status(shell);
    sync_visibility(shell);
    return true;
}

bool wristflow_ui_shell_update(wristflow_ui_shell_t *shell,
                              const wristflow_watch_snapshot_t *snapshot)
{
    if (!shell || !wristflow_snapshot_valid(snapshot))
        return false;
    shell->snapshot = *snapshot;
    if (wristflow_endurance_usb(&shell->endurance, &snapshot->power.input_observation))
        wristflow_ui_shell_set_endurance(shell, false);
    if (wristflow_ui_shell_dnd(shell) &&
        wristflow_notification_view_alert(shell->notifications) != WF_ALERT_NONE)
        wristflow_ui_shell_notification_dismiss(shell, true);
    wristflow_apps_update(shell->apps, snapshot);
    for (unsigned int i = 0; i < slot_count(shell); ++i) {
        if (shell->slots[i].face)
            shell->watchface->update(shell->slots[i].face, &shell->snapshot);
        else if (shell->components || shell->update_card) {
            unsigned index = (i + shell->navigation.page_count - 1) % shell->navigation.page_count;
            if (shell->components) wristflow_components_update(shell->components, shell->slots[i].panel, index - 1, &shell->snapshot);
            else shell->update_card(shell->slots[i].panel, index - 1, &shell->snapshot);
        }
    }
    refresh_face_status(shell);
    return true;
}

bool wristflow_ui_shell_charging_event(wristflow_ui_shell_t *shell,
    const wristflow_watch_snapshot_t *snapshot)
{
    if (!shell || !wristflow_snapshot_valid(snapshot)) return false;
    if (wristflow_endurance_usb(&shell->endurance, &snapshot->power.input_observation))
        wristflow_ui_shell_set_endurance(shell, false);
    bool was_active = wristflow_ui_shell_charging_active(shell);
    bool opened = wristflow_charging_view_update(shell->charging, snapshot,
        !shell->transitioning && !wristflow_ui_shell_reminder_active(shell) &&
        wristflow_notification_view_alert(shell->notifications) == WF_ALERT_NONE);
    if (was_active && !wristflow_ui_shell_charging_active(shell)) charging_closed(shell);
    if (opened) {
        cancel_vibration_preview(shell);
        wristflow_apps_hide_control_hint(shell->apps);
        shell->pressed_card = NULL; shell->edge_press = false;
        lv_timer_pause(shell->card_hold);
        wristflow_components_suspend_confirm(shell->components, true);
        wristflow_apps_breathing_cover(shell->apps, true);
        shell->charging_swallow = true;
        for (lv_indev_t *input = lv_indev_get_next(NULL); input; input = lv_indev_get_next(input)) {
            lv_indev_reset(input, NULL); lv_indev_wait_release(input);
        }
        wristflow_display_activity(&shell->display, lv_tick_get());
        sync_visibility(shell);
    }
    cover_charging(shell);
    if (shell->display_timer) display_tick(shell->display_timer);
    return opened;
}

static void card_clicked(lv_event_t *event)
{
    card_link_t *link = lv_event_get_user_data(event);
    if (link->shell->navigation.surface != WRISTFLOW_SURFACE_HOME ||
        link->shell->navigation.page_index != link->page) return;
    if (open_surface(link->shell, link->target, true)) lv_event_stop_bubbling(event);
}

static void card_hold_ready(lv_timer_t *timer)
{
    wristflow_ui_shell_t *shell = lv_timer_get_user_data(timer);
    lv_timer_pause(timer);
    card_link_t *link = shell->pressed_card;
    shell->pressed_card = NULL;
    if (!link || shell->transitioning || shell->navigation.surface != WRISTFLOW_SURFACE_HOME ||
        shell->navigation.page_index != link->page || lv_obj_is_scrolling(shell->carousel)) return;
    if (wristflow_components_enter(shell->components, link->page - 1)) {
        if (shell->card_input) lv_indev_wait_release(shell->card_input);
    }
}

static void card_touch(lv_event_t *event)
{
    card_link_t *link = lv_event_get_user_data(event);
    wristflow_ui_shell_t *shell = link->shell;
    lv_indev_t *input = lv_indev_active();
    if (!input || !shell->components) return;
    lv_event_code_t code = lv_event_get_code(event);
    lv_point_t point; lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        shell->pressed_card = link; shell->card_press = point; shell->card_input = input;
        lv_timer_reset(shell->card_hold); lv_timer_resume(shell->card_hold);
    } else if (code == LV_EVENT_PRESSING) {
        int dx = point.x - shell->card_press.x, dy = point.y - shell->card_press.y;
        if (dx * dx + dy * dy > 100) {
            shell->pressed_card = NULL; lv_timer_pause(shell->card_hold);
        }
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        shell->pressed_card = NULL; lv_timer_pause(shell->card_hold);
    }
}

static void mount_card(wristflow_ui_shell_t *shell, lv_obj_t *screen,
                       unsigned int slot, unsigned int index)
{
    lv_obj_t *indicator = lv_obj_find_by_name(screen, "page_dots_0");
    if (indicator) {
        if (shell->indicators[index])
            lv_obj_delete(indicator);
        else {
            shell->indicators[index] = indicator;
            /* The carousel includes the face; the dots describe only card pages. */
            wristflow_component_page_dots(indicator, shell->navigation.page_count - 1, index - 1);
            lv_obj_set_parent(indicator, shell->home);
            lv_obj_add_flag(indicator, LV_OBJ_FLAG_HIDDEN);
        }
    }
    wristflow_mount_screen(shell->slots[slot].panel, screen);
    if (shell->components) shell->slots[slot].card_timers = wristflow_components_have_timers(shell->components, index - 1);
    else if (shell->update_card) shell->update_card(shell->slots[slot].panel, index - 1, &shell->snapshot);
    if (shell->components || shell->card_target) {
        static const char *const names[] = {"slot_0", "slot_1", "slot_2", "slot_3"};
        for (unsigned i = 0; i < 4; ++i) {
            wristflow_surface_t target = shell->components
                ? wristflow_components_target(shell->components, index - 1, i)
                : shell->card_target(index - 1, i);
            bool navigable = target >= WRISTFLOW_SURFACE_STOPWATCH && target < WRISTFLOW_SURFACE_COUNT;
            if (!navigable && !shell->components) continue;
            lv_obj_t *component = lv_obj_find_by_name(shell->slots[slot].panel, names[i]);
            if (!component) { LV_ASSERT(!navigable); continue; }
            card_link_t *link = &shell->slots[slot].links[i];
            *link = (card_link_t){shell, target, index, i};
            lv_obj_add_flag(component, LV_OBJ_FLAG_CLICKABLE);
            bubble_events(component);
            if (navigable) lv_obj_add_event_cb(component, card_clicked, LV_EVENT_SHORT_CLICKED, link);
            if (shell->components) lv_obj_add_event_cb(component, card_touch, LV_EVENT_ALL, link);
        }
    }
}

wristflow_ui_shell_t *wristflow_ui_shell_create(const wristflow_ui_shell_config_t *config)
{
    if (!config || !config->controls || !wristflow_snapshot_valid(&config->initial_snapshot) ||
        (config->card_count && !config->cards))
        return NULL;
    for (unsigned int i = 0; i < config->card_count; ++i)
        if (!config->cards[i])
            return NULL;
    if (config->initial_settings && !wristflow_settings_valid(config->initial_settings)) return NULL;
    wristflow_ui_shell_t *shell = lv_malloc_zeroed(sizeof(*shell));
    LV_ASSERT_MALLOC(shell);
    wristflow_navigation_init(&shell->navigation, (unsigned int)config->card_count + 1);
    shell->snapshot = config->initial_snapshot;
    if (config->alarm) shell->alarm_port = *config->alarm;
    shell->preferences = config->initial_settings ? *config->initial_settings : wristflow_settings_default();
    shell->brightness_cb = config->set_brightness;
    shell->platform_context = config->platform_context;
    shell->applied_brightness = 255;
    wristflow_display_init(&shell->display, lv_tick_get());
    if (config->product_apps) {
        shell->components = wristflow_components_create(shell, config->initial_layout,
            config->save_layout, config->layout_status, config->layout_context, config->countdown);
        shell->navigation.page_count = wristflow_components_layout(shell->components)->count + 1;
    }
    shell->card_hold = lv_timer_create(card_hold_ready, 700, shell);
    lv_timer_pause(shell->card_hold);
    shell->update_card = config->update_card;
    shell->card_target = config->card_target;
    shell->slots = lv_malloc_zeroed(slot_count(shell) * sizeof(*shell->slots));
    shell->indicators = lv_malloc_zeroed(shell->navigation.page_count * sizeof(*shell->indicators));
    LV_ASSERT_MALLOC(shell->slots);
    LV_ASSERT_MALLOC(shell->indicators);
    shell->home = lv_obj_create(NULL);
    lv_obj_remove_style_all(shell->home);
    lv_obj_set_style_bg_color(shell->home, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(shell->home, LV_OPA_COVER, 0);
    lv_obj_remove_flag(shell->home, LV_OBJ_FLAG_SCROLLABLE);
    shell->carousel = lv_obj_create(shell->home);
    lv_obj_set_name(shell->carousel, "demo_carousel");
    lv_obj_remove_style_all(shell->carousel);
    lv_obj_set_size(shell->carousel, PAGE_WIDTH, PAGE_HEIGHT);
    lv_obj_set_scroll_dir(shell->carousel, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(shell->carousel, LV_SCROLL_SNAP_CENTER);
    lv_obj_set_scrollbar_mode(shell->carousel, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(shell->carousel, LV_OBJ_FLAG_SCROLL_ONE | LV_OBJ_FLAG_SCROLL_MOMENTUM);
    lv_obj_remove_flag(shell->carousel, LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_set_style_anim_duration(shell->carousel, 220, 0);
    for (unsigned int slot = 0; slot < slot_count(shell); ++slot) {
        lv_obj_t *panel = lv_obj_create(shell->carousel);
        shell->slots[slot].panel = panel;
        lv_obj_remove_style_all(panel);
        lv_obj_set_pos(panel, (int32_t)slot * PAGE_WIDTH, 0);
        lv_obj_set_size(panel, PAGE_WIDTH, PAGE_HEIGHT);
        lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(panel, LV_OBJ_FLAG_SNAPPABLE);
        unsigned int index = (slot + shell->navigation.page_count - 1) % shell->navigation.page_count;
        if (index)
            mount_card(shell, shell->components ? wristflow_components_page(shell->components, index - 1)
                : config->cards[index - 1](), slot, index);
    }
    if (!wristflow_ui_shell_set_watchface(shell, config->watchface)) {
        wristflow_components_destroy(shell->components);
        lv_timer_delete(shell->card_hold);
        lv_obj_delete(shell->home);
        lv_free(shell->slots);
        lv_free(shell->indicators);
        lv_free(shell);
        return NULL;
    }
    shell->controls = config->controls();
    shell->reminder = wristflow_reminder_host_create();
    shell->charging = wristflow_charging_view_create();
    if (config->product_apps) shell->notifications = wristflow_notification_view_create(shell);
    if (config->enable_apps) {
        shell->apps = wristflow_apps_create(shell, shell->controls, brightness_changed, shell,
            config->initial_settings ? config->initial_settings->brightness : 60, config->product_apps,
            config->initial_settings ? config->initial_settings->menu_layout : WRISTFLOW_MENU_LIST, config->countdown, config->alarm);
        wristflow_apps_update(shell->apps, &shell->snapshot);
        wristflow_apps_bind_home(shell->apps, shell->home);
    }
    lv_obj_add_event_cb(shell->home, gesture, LV_EVENT_GESTURE, shell);
    lv_obj_add_event_cb(shell->controls, gesture, LV_EVENT_GESTURE, shell);
    lv_obj_add_event_cb(shell->home, screen_loaded, LV_EVENT_SCREEN_LOADED, shell);
    lv_obj_add_event_cb(shell->controls, screen_loaded, LV_EVENT_SCREEN_LOADED, shell);
    lv_obj_update_layout(shell->home);
    lv_obj_scroll_to_x(shell->carousel, PAGE_WIDTH, LV_ANIM_OFF);
    shell->scroll_settle_timer = lv_timer_create(settle_scroll, 1, shell);
    lv_timer_pause(shell->scroll_settle_timer);
    lv_obj_add_event_cb(shell->carousel, scroll_event, LV_EVENT_SCROLL, shell);
    lv_obj_add_event_cb(shell->carousel, scroll_event, LV_EVENT_SCROLL_END, shell);
    shell->cleanup_timer = lv_timer_create(finish_transition, 1, shell);
    lv_timer_pause(shell->cleanup_timer);
    if (shell->components) {
        shell->card_timer = lv_timer_create(card_tick, 250, shell);
        lv_timer_pause(shell->card_timer);
    }
    shell->ready = true;
    lv_screen_load(shell->home);
    if (shell->preferences.endurance_mode) {
        shell->preferences.endurance_mode = false;
        wristflow_ui_shell_set_endurance(shell, true);
    }
    sync_visibility(shell);
    return shell;
}

void wristflow_ui_shell_destroy(wristflow_ui_shell_t *shell)
{
    if (!shell)
        return;
    if (shell->click_pointer) lv_indev_remove_event_cb_with_user_data(shell->click_pointer, list_click, shell);
    cancel_vibration_preview(shell);
    shell->ready = false;
    cancel_reminder_vibration(shell);
    cancel_reminder_tone(shell);
    sync_visibility(shell);
    lv_timer_delete(shell->cleanup_timer);
    lv_timer_delete(shell->scroll_settle_timer);
    if (shell->card_timer) lv_timer_delete(shell->card_timer);
    lv_timer_delete(shell->card_hold);
    if (shell->display_timer) lv_timer_delete(shell->display_timer);
    shell->display_timer = NULL;
    /* Loading without animation completes/cancels any pending LVGL screen load. */
    lv_screen_load(lv_obj_create(NULL));
    wristflow_notification_view_destroy(shell->notifications);
    wristflow_charging_view_destroy(shell->charging);
    wristflow_apps_destroy(shell->apps);
    wristflow_reminder_host_destroy(shell->reminder);
    wristflow_components_destroy(shell->components);
    for (unsigned int i = 0; i < slot_count(shell); ++i)
        if (shell->slots[i].face)
            destroy_face(shell->watchface, shell->slots[i].face);
    lv_obj_delete(shell->controls);
    lv_obj_delete(shell->home);
    lv_free(shell->slots);
    lv_free(shell->indicators);
    lv_free(shell);
}

const wristflow_navigation_t *wristflow_ui_shell_navigation(const wristflow_ui_shell_t *shell)
{
    return shell ? &shell->navigation : NULL;
}

const char *wristflow_ui_shell_watchface_id(const wristflow_ui_shell_t *shell)
{
    return shell ? shell->watchface->id : NULL;
}

bool wristflow_ui_shell_get_settings(const wristflow_ui_shell_t *shell, wristflow_settings_t *settings)
{
    if (!shell || !shell->apps || !settings || strlen(shell->watchface->id) >= sizeof settings->face_id)
        return false;
    wristflow_settings_t current = shell->preferences;
    current.brightness = wristflow_apps_brightness(shell->apps);
    if (wristflow_ui_shell_has_auto_brightness(shell)) current.auto_brightness = wristflow_ui_shell_auto_brightness(shell);
    current.menu_layout = wristflow_apps_menu_layout(shell->apps);
    strcpy(current.face_id, shell->watchface->id);
    if (!wristflow_settings_valid(&current)) return false;
    *settings = current;
    return true;
}

void wristflow_ui_shell_bind_settings_store(wristflow_ui_shell_t *shell,
    wristflow_settings_request_cb_t request, wristflow_settings_status_cb_t status, void *context)
{
    if (!shell) return;
    shell->save_settings = request;
    shell->settings_status = status;
    shell->settings_context = context;
    shell->settings_request = 0;
    shell->settings_save_state = WRISTFLOW_SAVE_IDLE;
    shell->settings_retry = false;
    wristflow_ui_shell_get_settings(shell, &shell->submitted_settings);
}
bool wristflow_ui_shell_has_settings_store(const wristflow_ui_shell_t *shell)
{ return shell && shell->save_settings && shell->settings_status; }
wristflow_save_state_t wristflow_ui_shell_settings_save_state(const wristflow_ui_shell_t *shell)
{ return shell ? shell->settings_save_state : WRISTFLOW_SAVE_IDLE; }

void wristflow_ui_shell_sync_settings_save(wristflow_ui_shell_t *shell)
{
    if (!wristflow_ui_shell_has_settings_store(shell)) return;
    wristflow_settings_t value;
    if (!wristflow_ui_shell_get_settings(shell, &value)) return;
    bool submitted = shell->settings_retry || !wristflow_settings_equal(&value, &shell->submitted_settings);
    wristflow_save_state_t previous = shell->settings_save_state;
    if (submitted) {
        shell->settings_retry = false;
        shell->submitted_settings = value;
        shell->settings_request = shell->save_settings(&value, shell->settings_context);
        shell->settings_save_state = shell->settings_request ? WRISTFLOW_SAVE_PENDING : WRISTFLOW_SAVE_FAILED;
    }
    if (shell->settings_request && shell->settings_save_state == WRISTFLOW_SAVE_PENDING)
        shell->settings_save_state = shell->settings_status(shell->settings_request, shell->settings_context);
    if (submitted || previous != shell->settings_save_state)
        wristflow_apps_refresh_settings_save(shell->apps);
}
void wristflow_ui_shell_retry_settings_save(wristflow_ui_shell_t *shell)
{
    if (!wristflow_ui_shell_has_settings_store(shell) || shell->settings_save_state != WRISTFLOW_SAVE_FAILED) return;
    shell->settings_retry = true;
    wristflow_ui_shell_sync_settings_save(shell);
}

const wristflow_layout_t *wristflow_ui_shell_layout(const wristflow_ui_shell_t *shell)
{ return shell ? wristflow_components_layout(shell->components) : NULL; }

void wristflow_ui_shell_bind_firmware(wristflow_ui_shell_t *shell, uint32_t version, bool (*request)(void))
{
    if (shell) shell->firmware = (wristflow_firmware_port_t){version, request};
}
const wristflow_firmware_port_t *wristflow_ui_shell_firmware(const wristflow_ui_shell_t *shell)
{ return shell ? &shell->firmware : NULL; }
void wristflow_ui_shell_firmware_failed(wristflow_ui_shell_t *shell)
{
    if (!shell || shell->navigation.surface != WRISTFLOW_SURFACE_SYSTEM_SETTINGS) return;
    lv_obj_t *row = lv_obj_find_by_name(lv_screen_active(), "system_update");
    if (row) lv_label_set_text(lv_obj_find_by_name(row, "row_detail"), "未进入，可重试");
}

const wristflow_watch_snapshot_t *wristflow_ui_shell_snapshot(const wristflow_ui_shell_t *shell)
{ return &shell->snapshot; }

bool wristflow_ui_shell_configure(wristflow_ui_shell_t *shell, const wristflow_settings_t *settings)
{
    if (!shell || !wristflow_settings_valid(settings) ||
        settings->endurance_mode != shell->endurance.enabled) return false;
    if (shell->preferences.vibration_mode != settings->vibration_mode) {
        cancel_vibration_preview(shell);
        cancel_reminder_vibration(shell); /* A mode change never replays the same occurrence. */
    }
    shell->preferences = *settings;
    if (wristflow_ui_shell_dnd(shell) && wristflow_notification_view_alert(shell->notifications) != WF_ALERT_NONE)
        wristflow_ui_shell_notification_dismiss(shell, true);
    wristflow_apps_set_brightness(shell->apps, settings->brightness);
    wristflow_display_activity(&shell->display, lv_tick_get());
    return true;
}

void wristflow_ui_shell_bind_brightness_mode(wristflow_ui_shell_t *shell,
    const wristflow_brightness_mode_port_t *port)
{
    if (!shell) return;
    shell->brightness_mode = port && port->automatic && port->request ? *port :
        (wristflow_brightness_mode_port_t){0};
    wristflow_apps_refresh_settings_save(shell->apps);
}
bool wristflow_ui_shell_has_auto_brightness(const wristflow_ui_shell_t *shell)
{ return shell && shell->brightness_mode.automatic && shell->brightness_mode.request; }
bool wristflow_ui_shell_auto_brightness(const wristflow_ui_shell_t *shell)
{ return wristflow_ui_shell_has_auto_brightness(shell) && shell->brightness_mode.automatic(shell->brightness_mode.context); }
bool wristflow_ui_shell_request_auto_brightness(wristflow_ui_shell_t *shell, bool automatic)
{
    if (!wristflow_ui_shell_has_auto_brightness(shell)) return false;
    bool accepted = shell->brightness_mode.request(automatic, shell->brightness_mode.context);
    wristflow_apps_refresh_settings_save(shell->apps);
    return accepted;
}
void wristflow_ui_shell_auto_brightness_sample(wristflow_ui_shell_t *shell, bool valid, uint8_t value)
{
    if (!shell) return;
    bool mode = wristflow_ui_shell_auto_brightness(shell);
    valid = valid && mode && value >= 10 && value <= 100;
    bool mode_changed = mode != shell->auto_display_mode;
    bool changed = mode_changed || valid != shell->auto_brightness_valid ||
        (valid && value != shell->auto_brightness_value);
    shell->auto_display_mode = mode;
    shell->auto_brightness_valid = valid;
    shell->auto_brightness_value = value;
    if (changed) {
        if (shell->display_timer) display_tick(shell->display_timer);
        else apply_brightness(shell, untimed_brightness(shell, value));
    }
    if (mode_changed) wristflow_apps_refresh_settings_save(shell->apps);
}
bool wristflow_ui_shell_notification_active(const wristflow_ui_shell_t *shell)
{ return shell && wristflow_notification_view_alert(shell->notifications) != WF_ALERT_NONE; }

bool wristflow_ui_shell_auto_brightness_sampling(const wristflow_ui_shell_t *shell)
{
    return shell && !shell->endurance.enabled &&
        wristflow_ui_shell_display_phase(shell) != WRISTFLOW_DISPLAY_OFF &&
        (shell->navigation.surface != WRISTFLOW_SURFACE_FLASHLIGHT ||
         wristflow_ui_shell_charging_active(shell) || wristflow_ui_shell_reminder_active(shell) ||
         wristflow_notification_view_alert(shell->notifications) == WF_ALERT_PREVIEW);
}

bool wristflow_ui_shell_compass_sampling(const wristflow_ui_shell_t *shell)
{
    return shell && !shell->transitioning && !shell->endurance.enabled &&
        shell->navigation.surface == WRISTFLOW_SURFACE_COMPASS &&
        wristflow_ui_shell_display_phase(shell) != WRISTFLOW_DISPLAY_OFF &&
        !wristflow_ui_shell_charging_active(shell) && !wristflow_ui_shell_reminder_active(shell) &&
        wristflow_notification_view_alert(shell->notifications) == WF_ALERT_NONE;
}

void wristflow_ui_shell_compass_sample(wristflow_ui_shell_t *shell, const wf_compass_snapshot_t *sample)
{
    if (!shell || !sample) return;
    wf_compass_snapshot_t visible = *sample;
    if (!wristflow_ui_shell_compass_sampling(shell)) visible.valid = false;
    wristflow_apps_compass_sample(shell->apps, &visible);
}

void wristflow_ui_shell_bind_vibration_preview(wristflow_ui_shell_t *shell,
    wristflow_vibration_preview_cb_t preview, wristflow_vibration_cancel_cb_t cancel, void *context)
{
    if (!shell) return;
    cancel_vibration_preview(shell);
    shell->vibration_preview = preview && cancel ? preview : NULL;
    shell->vibration_cancel = preview && cancel ? cancel : NULL;
    shell->vibration_context = context;
}
bool wristflow_ui_shell_has_vibration_preview(const wristflow_ui_shell_t *shell)
{ return shell && shell->vibration_preview && shell->vibration_cancel; }

void wristflow_ui_shell_bind_reminder_vibration(wristflow_ui_shell_t *shell,
    wristflow_reminder_vibration_cb_t request, wristflow_vibration_cancel_cb_t cancel, void *context)
{
    if (!shell) return;
    cancel_reminder_vibration(shell);
    shell->reminder_vibration = request && cancel ? request : NULL;
    shell->reminder_vibration_cancel = request && cancel ? cancel : NULL;
    shell->reminder_vibration_context = context;
}
bool wristflow_ui_shell_has_reminder_vibration(const wristflow_ui_shell_t *shell)
{ return shell && shell->reminder_vibration && shell->reminder_vibration_cancel; }
void wristflow_ui_shell_bind_reminder_tone(wristflow_ui_shell_t *shell,
    wristflow_reminder_tone_cb_t request, wristflow_vibration_cancel_cb_t cancel, void *context)
{
    if (!shell) return;
    cancel_reminder_tone(shell);
    shell->reminder_tone = request && cancel ? request : NULL;
    shell->reminder_tone_cancel = request && cancel ? cancel : NULL;
    shell->reminder_tone_context = context;
}
bool wristflow_ui_shell_has_reminder_tone(const wristflow_ui_shell_t *shell)
{ return shell && shell->reminder_tone && shell->reminder_tone_cancel; }
void wristflow_ui_shell_start_reminder_vibration(wristflow_ui_shell_t *shell)
{
    if (!shell || !wristflow_ui_shell_reminder_active(shell)) return;
    cancel_reminder_vibration(shell);
    cancel_reminder_tone(shell);
    /* Alarm/countdown sound is independent of vibration, silent mode and DND. */
    if (wristflow_ui_shell_has_reminder_tone(shell))
        shell->reminder_tone_request = shell->reminder_tone(shell->reminder_tone_context);
    if (shell->preferences.vibration_mode != WRISTFLOW_VIBRATION_OFF && wristflow_ui_shell_has_reminder_vibration(shell))
        shell->reminder_vibration_request = shell->reminder_vibration(shell->preferences.vibration_mode,
            shell->reminder_vibration_context);
}

bool wristflow_ui_shell_set_vibration_mode(wristflow_ui_shell_t *shell, wristflow_vibration_mode_t mode)
{
    if (!shell || (unsigned)mode >= WRISTFLOW_VIBRATION_COUNT || shell->transitioning ||
        shell->navigation.surface != WRISTFLOW_SURFACE_VIBRATION_SETTINGS ||
        shell->display.phase == WRISTFLOW_DISPLAY_OFF || wristflow_ui_shell_reminder_active(shell)) return false;
    wristflow_settings_t settings;
    if (!wristflow_ui_shell_get_settings(shell, &settings)) return false;
    if (settings.vibration_mode == mode) return true;
    settings.vibration_mode = mode;
    if (!wristflow_ui_shell_configure(shell, &settings)) return false;
    if (mode != WRISTFLOW_VIBRATION_OFF && wristflow_ui_shell_has_vibration_preview(shell))
        shell->vibration_request = shell->vibration_preview(mode, shell->vibration_context);
    return true;
}

void wristflow_ui_shell_enable_display_policy(wristflow_ui_shell_t *shell)
{
    if (!shell || shell->display_timer) return;
    shell->display_timer = lv_timer_create(display_tick, 50, shell);
}

bool wristflow_ui_shell_filter_touch(wristflow_ui_shell_t *shell, bool pressed)
{
    if (!shell) return true;
    if (shell->charging_swallow) {
        if (!pressed) shell->charging_swallow = false;
        return false;
    }
    if (!shell->display_timer) return true;
    if (wristflow_ui_shell_reminder_active(shell)) {
        bool pass = wristflow_reminder_host_touch(shell->reminder, lv_tick_get(), pressed);
        display_tick(shell->display_timer);
        return pass;
    }
    bool pass = wristflow_display_touch(&shell->display, lv_tick_get(), pressed);
    if (pass && pressed && wristflow_ui_shell_charging_active(shell) &&
        wristflow_notification_view_alert(shell->notifications) == WF_ALERT_NONE) {
        shell->charging_swallow = true;
        dismiss_charging(shell);
        pass = false;
    }
    if (pressed && pass) wristflow_notification_view_activity(shell->notifications);
    display_tick(shell->display_timer);
    return pass;
}

static void list_click(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_DELETE) {
        shell->click_pointer = NULL;
        shell->click_down = shell->click_drag = false;
        return;
    }
    if (!shell->click_drag || (code != LV_EVENT_RELEASED && code != LV_EVENT_SHORT_CLICKED &&
        code != LV_EVENT_CLICKED && code != LV_EVENT_LONG_PRESSED && code != LV_EVENT_LONG_PRESSED_REPEAT)) return;
    lv_indev_t *input = lv_event_get_current_target(event);
    if (lv_indev_get_scroll_obj(input)) return;
    lv_obj_t *target = lv_event_get_param(event);
    if (!target || (code == LV_EVENT_RELEASED && !lv_obj_has_flag(target, LV_OBJ_FLAG_CHECKABLE))) return;
    for (lv_obj_t *parent = lv_obj_get_parent(target); parent; parent = lv_obj_get_parent(parent)) {
        if (!lv_obj_has_flag(parent, LV_OBJ_FLAG_SCROLLABLE)) continue;
        /* A fitted list cannot start LVGL scrolling. Consume the synthesized
         * click, including a checkable row's release-time toggle. */
        lv_indev_stop_processing(input);
        if (code == LV_EVENT_RELEASED) lv_obj_send_event(target, LV_EVENT_PRESS_LOST, input);
        break;
    }
}

void wristflow_ui_shell_track_pointer(wristflow_ui_shell_t *shell, lv_indev_t *input,
    const lv_indev_data_t *data)
{
    if (!shell || !input || !data) return;
    if (!shell->click_pointer) {
        shell->click_pointer = input;
        lv_indev_add_event_cb(input, list_click, LV_EVENT_ALL, shell);
    }
    if (input != shell->click_pointer) return;
    if (data->state == LV_INDEV_STATE_PRESSED) {
        if (!shell->click_down) {
            shell->click_origin = data->point;
            shell->click_drag = false;
        } else {
            int dx = data->point.x - shell->click_origin.x, dy = data->point.y - shell->click_origin.y;
            if (dx >= 10 || dx <= -10 || dy >= 10 || dy <= -10) shell->click_drag = true;
        }
        shell->click_down = true;
    } else shell->click_down = false;
}

bool wristflow_ui_shell_pointer_dragged(const wristflow_ui_shell_t *shell)
{ return shell && shell->click_pointer && shell->click_drag; }

wristflow_display_phase_t wristflow_ui_shell_display_phase(const wristflow_ui_shell_t *shell)
{
    if (wristflow_ui_shell_reminder_active(shell))
        return wristflow_reminder_host_phase(shell->reminder, lv_tick_get());
    return shell ? shell->display.phase : WRISTFLOW_DISPLAY_ACTIVE;
}

bool wristflow_ui_shell_keep_awake(wristflow_ui_shell_t *shell, unsigned minutes)
{
    if (shell && shell->endurance.enabled) return false;
    if (!shell || !wristflow_display_keep(&shell->display, lv_tick_get(), minutes)) return false;
    wristflow_apps_update(shell->apps, &shell->snapshot);
    if (shell->display_timer) display_tick(shell->display_timer);
    return true;
}

unsigned wristflow_ui_shell_keep_minutes(const wristflow_ui_shell_t *shell)
{ return shell ? shell->display.keep_ms / 60000U : 0; }

uint32_t wristflow_ui_shell_keep_remaining_ms(const wristflow_ui_shell_t *shell)
{
    if(!shell || !shell->display.keep_ms)return 0;
    uint32_t elapsed=lv_tick_get()-shell->display.keep_at;
    return elapsed<shell->display.keep_ms ? shell->display.keep_ms-elapsed:0;
}

bool wristflow_ui_shell_acquire_awake(wristflow_ui_shell_t *shell, void *owner,
    const char *reason, uint32_t duration_ms, void (*expired)(void *))
{
    if (!shell || !expired || !wristflow_display_acquire(&shell->display, lv_tick_get(),
        owner, reason, duration_ms)) return false;
    shell->awake_expired = expired;
    if (shell->ready && !wristflow_ui_shell_reminder_active(shell))
        apply_brightness(shell, normal_brightness(shell));
    return true;
}

bool wristflow_ui_shell_renew_awake(wristflow_ui_shell_t *shell, void *owner, uint32_t duration_ms)
{
    uint32_t now = lv_tick_get();
    if (!shell || !owner || shell->display.lease_owner != owner ||
        wristflow_display_expired(&shell->display, now)) return false;
    return wristflow_display_acquire(&shell->display, now, owner, shell->display.lease_reason, duration_ms);
}

void wristflow_ui_shell_release_awake(wristflow_ui_shell_t *shell, void *owner)
{
    if (shell && wristflow_display_release(&shell->display, lv_tick_get(), owner))
        shell->awake_expired = NULL;
}

void wristflow_ui_shell_bind_breathing_completion(wristflow_ui_shell_t *shell, void (*complete)(unsigned minutes),
    bool (*summary)(wristflow_breathing_summary_t *))
{
    if (!shell) return;
    shell->breathing_complete = complete;
    shell->breathing_summary = summary;
}

bool wristflow_ui_shell_breathing_summary(const wristflow_ui_shell_t *shell, wristflow_breathing_summary_t *summary)
{ return shell && shell->breathing_summary && shell->breathing_summary(summary); }

void wristflow_ui_shell_breathing_complete(wristflow_ui_shell_t *shell, unsigned minutes)
{ if (shell && shell->breathing_complete) shell->breathing_complete(minutes); }

bool wristflow_ui_shell_set_breathing_minutes(wristflow_ui_shell_t *shell, unsigned minutes)
{
    if (!shell || minutes < 1 || minutes > 5) return false;
    shell->preferences.breathing_minutes = minutes;
    return true;
}

void wristflow_ui_shell_display_retry(wristflow_ui_shell_t *shell)
{
    if (wristflow_ui_shell_reminder_active(shell)) {
        wristflow_reminder_host_wake(shell->reminder, lv_tick_get());
        if (shell->display_timer) display_tick(shell->display_timer);
        return;
    }
    wristflow_display_activity(&shell->display, lv_tick_get());
    if (shell->display_timer) display_tick(shell->display_timer);
}

void wristflow_ui_shell_display_force_off(wristflow_ui_shell_t *shell)
{
    shell->display.phase = WRISTFLOW_DISPLAY_OFF;
    shell->display.off_at = lv_tick_get();
    wristflow_apps_flashlight_stop(shell->apps);
    wristflow_charging_view_screen(shell->charging, false);
    sync_visibility(shell);
}

void wristflow_ui_shell_rebuild_components(wristflow_ui_shell_t *shell, unsigned selected)
{
    shell->ready = false; shell->recentering = true;
    lv_timer_pause(shell->scroll_settle_timer);
    shell->pressed_card = NULL; lv_timer_pause(shell->card_hold);
    sync_visibility(shell);
    for (unsigned i = 0; i < slot_count(shell); ++i)
        if (shell->slots[i].face) destroy_face(shell->watchface, shell->slots[i].face);
    lv_obj_clean(shell->carousel);
    for (unsigned i = 0; i < shell->navigation.page_count; ++i)
        if (shell->indicators[i]) lv_obj_delete(shell->indicators[i]);
    lv_free(shell->slots); lv_free(shell->indicators);
    shell->navigation.page_count = wristflow_components_layout(shell->components)->count + 1;
    shell->navigation.page_index = selected;
    shell->slots = lv_malloc_zeroed(slot_count(shell) * sizeof(*shell->slots));
    shell->indicators = lv_malloc_zeroed(shell->navigation.page_count * sizeof(*shell->indicators));
    LV_ASSERT_MALLOC(shell->slots); LV_ASSERT_MALLOC(shell->indicators);
    for (unsigned i = 0; i < slot_count(shell); ++i) {
        lv_obj_t *panel = lv_obj_create(shell->carousel); shell->slots[i].panel = panel;
        lv_obj_remove_style_all(panel); lv_obj_set_pos(panel, (int32_t)i * PAGE_WIDTH, 0);
        lv_obj_set_size(panel, PAGE_WIDTH, PAGE_HEIGHT);
        lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE); lv_obj_add_flag(panel, LV_OBJ_FLAG_SNAPPABLE);
        unsigned index = (i + shell->navigation.page_count - 1) % shell->navigation.page_count;
        if (index) mount_card(shell, wristflow_components_page(shell->components, index - 1), i, index);
    }
    wristflow_ui_shell_set_watchface(shell, shell->watchface);
    lv_obj_update_layout(shell->home);
    lv_obj_scroll_to_x(shell->carousel, (int32_t)(selected + 1) * PAGE_WIDTH, LV_ANIM_OFF);
    shell->recentering = false; shell->ready = true;
    sync_visibility(shell);
}

bool wristflow_ui_shell_finish_edit(wristflow_ui_shell_t *shell, unsigned selected)
{
    if (shell->transitioning || selected >= shell->navigation.page_count) return false;
    wristflow_navigation_home(&shell->navigation);
    shell->navigation.page_index = selected;
    return load_surface(shell);
}

void wristflow_ui_shell_bind_notification_delete(wristflow_ui_shell_t *shell,
    wristflow_notification_delete_cb_t callback, void *context)
{ shell->delete_notification = callback; shell->notification_context = context; }

void wristflow_ui_shell_delete_notification(wristflow_ui_shell_t *shell, bool all, int32_t id,
    const wf_phone_metadata_t *expected)
{ if (shell->delete_notification) shell->delete_notification(all, id, expected, shell->notification_context); }

bool wristflow_ui_shell_phone_connected(const wristflow_ui_shell_t *shell)
{ return shell && shell->phone_connected; }
bool wristflow_ui_shell_dnd(const wristflow_ui_shell_t *shell)
{ return shell && wristflow_settings_dnd_active(&shell->preferences, &shell->snapshot); }
void wristflow_ui_shell_set_dnd(wristflow_ui_shell_t *shell, bool enabled)
{
    shell->preferences.dnd_mode = enabled ? WRISTFLOW_DND_ALL_DAY : WRISTFLOW_DND_OFF;
    if (enabled && wristflow_notification_view_alert(shell->notifications) != WF_ALERT_NONE)
        wristflow_ui_shell_notification_dismiss(shell, true);
    wristflow_apps_update(shell->apps, &shell->snapshot);
}

bool wristflow_ui_shell_notifications(wristflow_ui_shell_t *shell, const wristflow_notifications_snapshot_t *snapshot)
{
    if (!shell || !shell->notifications || !snapshot || snapshot->count > WF_PHONE_MESSAGES) return false;
    bool connected = snapshot->connected && snapshot->subscribed;
    if (shell->notification_initialized && shell->notification_revision == snapshot->revision &&
        shell->phone_connected == connected) return false;
    bool alert = shell->alert_sequence != snapshot->alert_sequence;
    shell->notification_initialized = true;
    shell->notification_revision = snapshot->revision;
    shell->alert_sequence = snapshot->alert_sequence;
    shell->phone_connected = connected;
    shell->notification_count = snapshot->count;
    refresh_face_status(shell);
    wristflow_notification_view_update(shell->notifications, snapshot);
    wristflow_apps_update(shell->apps, &shell->snapshot);
    if (!alert || shell->endurance.enabled || wristflow_ui_shell_reminder_active(shell) || wristflow_apps_breathing_active(shell->apps) ||
        wristflow_ui_shell_dnd(shell) ||
        !wristflow_notification_view_contains(shell->notifications, snapshot->alert_id)) return false;
    bool off = shell->display.phase == WRISTFLOW_DISPLAY_OFF;
    bool preview = off || wristflow_notification_view_alert(shell->notifications) == WF_ALERT_PREVIEW;
    if (off) {
        shell->preview_off_at = shell->display.off_at;
    }
    /* A new alert gets its full visible duration even when normal dim/off was
     * imminent. DND and non-notification events never refresh activity. */
    wristflow_display_activity(&shell->display, lv_tick_get());
    wristflow_notification_view_show(shell->notifications, preview ? WF_ALERT_PREVIEW : WF_ALERT_BANNER,
        snapshot->alert_id);
    if (preview) sync_visibility(shell);
    if (shell->display_timer) display_tick(shell->display_timer);
    return off;
}

void wristflow_ui_shell_notification_dismiss(wristflow_ui_shell_t *shell, bool timeout)
{
    wristflow_alert_t kind = wristflow_notification_view_alert(shell->notifications);
    if (kind == WF_ALERT_NONE) return;
    if (kind == WF_ALERT_PREVIEW && timeout) {
        /* Keep the original sleep timestamp: previews do not restart the
         * two-minute page-retention clock and never approve a draft exit. */
        shell->display.phase = WRISTFLOW_DISPLAY_OFF;
        shell->display.off_at = shell->preview_off_at;
        apply_brightness(shell, 0);
    } else if (kind == WF_ALERT_PREVIEW) {
        restore_after_long_sleep(shell, shell->preview_off_at);
        wristflow_display_activity(&shell->display, lv_tick_get());
    }
    wristflow_notification_view_hide(shell->notifications);
    if (kind == WF_ALERT_PREVIEW) sync_visibility(shell);
    if (!timeout && shell->display_timer) display_tick(shell->display_timer);
}

static void commit_notification(void *context)
{
    wristflow_ui_shell_t *shell = context;
    wristflow_navigation_t previous = shell->navigation;
    /* Accepted draft exits release the editor. Other explicit entries retain
     * their Back path (for example Settings -> Notifications -> Center). */
    if (shell->navigation.surface >= WRISTFLOW_SURFACE_COMPONENT_EDITOR &&
        shell->navigation.surface <= WRISTFLOW_SURFACE_COMPONENT_TEMPLATES)
        wristflow_navigation_home(&shell->navigation);
    if (wristflow_navigation_contains(&shell->navigation, WRISTFLOW_SURFACE_NOTIFICATIONS)) {
        while (shell->navigation.surface != WRISTFLOW_SURFACE_NOTIFICATIONS)
            wristflow_navigation_back(&shell->navigation);
    } else if (!wristflow_navigation_open(&shell->navigation, WRISTFLOW_SURFACE_NOTIFICATIONS)) {
        shell->navigation = previous; return;
    }
    if (shell->notification_detail &&
        wristflow_notification_view_contains(shell->notifications, shell->notification_id)) {
        wristflow_notification_view_select(shell->notifications, shell->notification_id);
        if (!wristflow_navigation_open(&shell->navigation, WRISTFLOW_SURFACE_NOTIFICATION_DETAIL)) {
            shell->navigation = previous; return;
        }
    }
    load_surface(shell);
}

bool wristflow_ui_shell_open_notification(wristflow_ui_shell_t *shell, bool detail, int32_t id)
{
    if (shell && shell->endurance.enabled) return false;
    if (!shell || !shell->notifications || shell->transitioning || wristflow_ui_shell_reminder_active(shell)) return false;
    if (detail && !wristflow_notification_view_contains(shell->notifications, id)) return false;
    if (wristflow_ui_shell_charging_active(shell)) dismiss_charging(shell);
    if (lv_obj_find_by_name(lv_screen_active(), "stopwatch_exit_confirm") ||
        lv_obj_find_by_name(lv_screen_active(), "breathing_exit_confirm")) return false;
    /* An explicit tap ends the temporary presentation before showing the same
     * exit confirmations used by KEY1/Back. Cancel leaves the original view. */
    wristflow_notification_view_hide(shell->notifications);
    shell->notification_detail = detail; shell->notification_id = id;
    bool breathing_exit = confirm_breathing_exit(shell, STOPWATCH_EXIT_NOTIFICATION, WRISTFLOW_SURFACE_NOTIFICATIONS);
    wristflow_display_activity(&shell->display, lv_tick_get());
    if (shell->display_timer) display_tick(shell->display_timer);
    if (breathing_exit) return true;
    if (confirm_stopwatch_exit(shell, STOPWATCH_EXIT_NOTIFICATION, WRISTFLOW_SURFACE_NOTIFICATIONS)) return true;
    if (wristflow_components_confirm_leave(shell->components, commit_notification, shell)) return true;
    commit_notification(shell);
    return true;
}

bool wristflow_ui_shell_reminder_active(const wristflow_ui_shell_t *shell)
{ return shell && wristflow_reminder_host_active(shell->reminder); }

bool wristflow_ui_shell_countdown_event(wristflow_ui_shell_t *shell)
{ return wristflow_ui_shell_reminder_event(shell); }

bool wristflow_ui_shell_reminder_event(wristflow_ui_shell_t *shell)
{
    if (!shell) return false;
    bool started = wristflow_apps_reminder_event(shell->apps);
    refresh_face_status(shell);
    return started;
}

bool wristflow_ui_shell_replace_reminder(wristflow_ui_shell_t *shell, lv_obj_t *content)
{
    if (!shell || !wristflow_reminder_host_replace(shell->reminder, content, lv_tick_get())) return false;
    sync_visibility(shell);
    if (shell->display_timer) display_tick(shell->display_timer);
    return true;
}
void wristflow_ui_shell_wake_reminder(wristflow_ui_shell_t *shell)
{
    if (!wristflow_ui_shell_reminder_active(shell)) return;
    wristflow_reminder_host_wake(shell->reminder, lv_tick_get());
    sync_visibility(shell);
    if (shell->display_timer) display_tick(shell->display_timer);
}

bool wristflow_ui_shell_present_reminder(wristflow_ui_shell_t *shell, lv_obj_t *content)
{
    if (!shell || wristflow_ui_shell_reminder_active(shell)) return false;
    if (wristflow_notification_view_alert(shell->notifications) == WF_ALERT_PREVIEW) {
        shell->display.phase = WRISTFLOW_DISPLAY_OFF;
        shell->display.off_at = shell->preview_off_at;
    }
    wristflow_notification_view_hide(shell->notifications);
    if (!wristflow_reminder_host_present(shell->reminder, content, lv_tick_get())) return false;
    wristflow_endurance_block(&shell->endurance);
    wristflow_apps_endurance_progress(shell->apps, 0, false);
    wristflow_apps_hide_control_hint(shell->apps);
    cancel_vibration_preview(shell);
    wristflow_apps_breathing_cover(shell->apps, true);
    shell->reminder_session_exempt = session_exempt(shell);
    shell->pressed_card = NULL; shell->edge_press = false;
    lv_timer_pause(shell->card_hold);
    wristflow_components_suspend_confirm(shell->components, true);
    sync_visibility(shell);
    if (shell->display_timer) display_tick(shell->display_timer);
    return true;
}

void wristflow_ui_shell_close_reminder(wristflow_ui_shell_t *shell)
{
    if (!wristflow_ui_shell_reminder_active(shell)) return;
    cancel_reminder_vibration(shell);
    cancel_reminder_tone(shell);
    uint32_t now = lv_tick_get();
    /* Advance the covered page's ORIGINAL policy, with exact logical deadlines
     * rather than treating closing/waking a reminder as new page activity. */
    if (shell->display.keep_ms && now - shell->display.keep_at >= shell->display.keep_ms) {
        shell->display.activity_at = shell->display.keep_at + shell->display.keep_ms;
        shell->display.keep_ms = 0;
    }
    if (shell->display.phase != WRISTFLOW_DISPLAY_OFF && !shell->display.keep_ms && !shell->display.lease_owner &&
        shell->navigation.surface != WRISTFLOW_SURFACE_FLASHLIGHT &&
        now - shell->display.activity_at >= shell->preferences.screen_timeout * 1000U) {
        shell->display.phase = WRISTFLOW_DISPLAY_OFF;
        shell->display.off_at = shell->display.activity_at + shell->preferences.screen_timeout * 1000U;
    }
    wristflow_reminder_host_close(shell->reminder);
    if (shell->display.phase == WRISTFLOW_DISPLAY_OFF && !shell->reminder_session_exempt)
        restore_after_long_sleep(shell, shell->display.off_at);
    wristflow_components_suspend_confirm(shell->components, wristflow_ui_shell_charging_active(shell));
    wristflow_apps_breathing_cover(shell->apps, wristflow_ui_shell_charging_active(shell));
    wristflow_display_activity(&shell->display, now);
    sync_visibility(shell);
    wristflow_apps_update(shell->apps, &shell->snapshot);
    if (shell->display_timer) display_tick(shell->display_timer);
}

bool wristflow_ui_shell_endurance(const wristflow_ui_shell_t *shell)
{ return shell && shell->endurance.enabled; }

const char *wristflow_ui_shell_endurance_status(const wristflow_ui_shell_t *shell)
{
    return shell->endurance_services_failed ? "后台暂停失败，请退出" :
        shell->endurance_services_ready ? "" : "正在暂停后台服务";
}

void wristflow_ui_shell_endurance_services(wristflow_ui_shell_t *shell, bool ready, bool failed)
{
    if (!shell || (shell->endurance_services_ready == ready && shell->endurance_services_failed == failed)) return;
    shell->endurance_services_ready = ready;
    shell->endurance_services_failed = failed;
    wristflow_apps_update(shell->apps, &shell->snapshot);
}

bool wristflow_ui_shell_set_endurance(wristflow_ui_shell_t *shell, bool enabled)
{
    if (!shell || !shell->apps || shell->transitioning || enabled == shell->endurance.enabled) return false;
    if (enabled && (wristflow_ui_shell_reminder_active(shell) || wristflow_apps_breathing_active(shell->apps) ||
        wristflow_apps_timer_has_data(shell->apps) || shell->display.lease_owner)) return false;
    wristflow_navigation_t previous = shell->navigation;
    wristflow_navigation_home(&shell->navigation);
    if (enabled) shell->navigation.surface = WRISTFLOW_SURFACE_ENDURANCE;
    if (enabled) {
        shell->suspended_keep_at = shell->display.keep_at;
        shell->suspended_keep_ms = shell->display.keep_ms;
        shell->display.keep_ms = 0;
        wristflow_apps_hide_control_hint(shell->apps);
        wristflow_notification_view_hide(shell->notifications);
        if (wristflow_ui_shell_charging_active(shell)) dismiss_charging(shell);
    }
    if (enabled && shell->input_observation)
        shell->snapshot.power.input_observation = shell->input_observation(shell->input_observation_context);
    wristflow_endurance_init(&shell->endurance, enabled, &shell->snapshot.power.input_observation);
    shell->preferences.endurance_mode = enabled;
    shell->endurance_services_ready = false;
    shell->endurance_services_failed = false;
    if (!enabled && shell->suspended_keep_ms && lv_tick_get() - shell->suspended_keep_at < shell->suspended_keep_ms) {
        shell->display.keep_at = shell->suspended_keep_at;
        shell->display.keep_ms = shell->suspended_keep_ms;
    }
    if (!load_surface(shell)) {
        shell->navigation = previous;
        shell->preferences.endurance_mode = shell->endurance.enabled = !enabled;
        return false;
    }
    wristflow_display_activity(&shell->display, lv_tick_get());
    wristflow_apps_update(shell->apps, &shell->snapshot);
    if (shell->display_timer) display_tick(shell->display_timer);
    return true;
}

static void endurance_cancel(lv_event_t *event)
{ (void)event; wristflow_settings_dismiss(lv_screen_active()); }
void wristflow_ui_shell_bind_input_observation(wristflow_ui_shell_t *shell,
    wristflow_input_observation_cb_t read, void *context)
{
    if (!shell) return;
    shell->input_observation = read;
    shell->input_observation_context = context;
    /* Startup mode may have been restored before the cached source was bound. */
    if (shell->endurance.enabled && read) {
        shell->snapshot.power.input_observation = read(context);
        wristflow_endurance_init(&shell->endurance,true,&shell->snapshot.power.input_observation);
    }
}
static void endurance_accept(lv_event_t *event)
{
    wristflow_ui_shell_t *shell = lv_event_get_user_data(event);
    wristflow_settings_dismiss(lv_screen_active());
    wristflow_ui_shell_set_endurance(shell, true);
}
void wristflow_ui_shell_endurance_prompt(wristflow_ui_shell_t *shell)
{
    if (!shell || shell->endurance.enabled || shell->transitioning ||
        lv_obj_find_by_name(lv_screen_active(), "settings_confirm")) return;
    lv_obj_t *dialog = component_confirm_create(lv_screen_active());
    lv_obj_set_name(dialog, "settings_confirm");
    lv_obj_t *message = lv_obj_find_by_name(dialog, "confirm_text");
    lv_obj_set_style_text_font(message, notification_22, 0);
    lv_label_set_text(message, "保留时间、计步与已有提醒。暂停蓝牙、抬腕和常亮。\n按住按键3秒或新接USB退出。确定开启？");
    lv_obj_remove_flag(dialog, LV_OBJ_FLAG_EVENT_BUBBLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(lv_obj_find_by_name(dialog, "confirm_cancel"), endurance_cancel, LV_EVENT_SHORT_CLICKED, shell);
    lv_obj_add_event_cb(lv_obj_find_by_name(dialog, "confirm_accept"), endurance_accept, LV_EVENT_SHORT_CLICKED, shell);
}

void wristflow_ui_shell_endurance_key(wristflow_ui_shell_t *shell, bool down, uint32_t id, uint32_t elapsed)
{
    if (!shell || !shell->endurance.enabled) return;
    if (wristflow_ui_shell_reminder_active(shell) || shell->transitioning) {
        if (down) {
            if (shell->endurance.key_id != id && wristflow_ui_shell_reminder_active(shell))
                wristflow_ui_shell_wake_reminder(shell);
            shell->endurance.key_id = id;
            wristflow_endurance_block(&shell->endurance);
        }
        else wristflow_endurance_hold(&shell->endurance, false, id, 0);
    } else if (wristflow_endurance_hold(&shell->endurance, down, id, elapsed)) {
        wristflow_apps_endurance_progress(shell->apps, 0, false);
        wristflow_ui_shell_set_endurance(shell, false);
        return;
    }
    wristflow_apps_endurance_progress(shell->apps, shell->endurance.progress, shell->endurance.holding);
    if (shell->endurance.holding) wristflow_display_activity(&shell->display, lv_tick_get());
    if (shell->display_timer) display_tick(shell->display_timer);
}
void wristflow_ui_shell_bind_shutdown(wristflow_ui_shell_t *shell, bool (*request)(void))
{
    if (shell) shell->shutdown_request = request;
}

bool wristflow_ui_shell_shutdown_available(const wristflow_ui_shell_t *shell)
{
    return shell && shell->shutdown_request;
}

bool wristflow_ui_shell_request_shutdown(wristflow_ui_shell_t *shell)
{
    return wristflow_ui_shell_shutdown_available(shell) && shell->shutdown_request();
}
