#ifndef WRISTFLOW_UI_SHELL_H
#define WRISTFLOW_UI_SHELL_H

#include "watchface.h"
#include "product_state.h"
#include "component_layout.h"
#include "display_policy.h"
#include "notifications.h"
#include "countdown_port.h"
#include "alarm_port.h"
#include "breathing.h"
#include "compass.h"

typedef struct wristflow_ui_shell wristflow_ui_shell_t;
typedef lv_obj_t *(*wristflow_screen_factory_t)(void);
typedef void (*wristflow_brightness_cb_t)(uint8_t percent, void *context);
typedef void (*wristflow_card_update_cb_t)(lv_obj_t *root, unsigned index,
                                          const wristflow_watch_snapshot_t *snapshot);
/* Maps named slot_0..slot_3 to apps. COUNT leaves a slot non-interactive. */
typedef wristflow_surface_t (*wristflow_card_target_cb_t)(unsigned page, unsigned slot);
typedef uint32_t (*wristflow_layout_request_cb_t)(const wristflow_layout_t *, void *);
typedef wristflow_save_state_t (*wristflow_layout_status_cb_t)(uint32_t request, void *);
typedef uint32_t (*wristflow_settings_request_cb_t)(const wristflow_settings_t *, void *);
typedef wristflow_save_state_t (*wristflow_settings_status_cb_t)(uint32_t request, void *);
typedef uint32_t (*wristflow_vibration_preview_cb_t)(wristflow_vibration_mode_t, void *);
typedef void (*wristflow_vibration_cancel_cb_t)(uint32_t request, void *);
typedef uint32_t (*wristflow_reminder_vibration_cb_t)(wristflow_vibration_mode_t, void *);
typedef uint32_t (*wristflow_reminder_tone_cb_t)(void *);
typedef wristflow_input_observation_t (*wristflow_input_observation_cb_t)(void *);
/* UI-thread cache/query and command acceptance only; callbacks must not do I/O.
 * Absent callbacks keep automatic brightness unavailable. The provider owns
 * the mode and persistence; the manual brightness preference stays separate. */
typedef struct {
    bool (*automatic)(void *context);
    bool (*request)(bool automatic, void *context);
    void *context;
} wristflow_brightness_mode_port_t;

typedef struct {
    const wristflow_watchface_t *watchface;
    const wristflow_screen_factory_t *cards;
    uint8_t card_count;
    wristflow_screen_factory_t controls;
    wristflow_watch_snapshot_t initial_snapshot;
    bool enable_apps;
    wristflow_brightness_cb_t set_brightness;
    void *platform_context;
    /* NULL keeps deterministic demo defaults. Read only during create. */
    const wristflow_settings_t *initial_settings;
    wristflow_card_update_cb_t update_card;
    wristflow_card_target_cb_t card_target;
    bool product_apps;
    const wristflow_layout_t *initial_layout;
    wristflow_layout_request_cb_t save_layout;
    wristflow_layout_status_cb_t layout_status;
    void *layout_context;
    /* Optional independently scheduled backend; absent Product stays gated. */
    const wristflow_countdown_port_t *countdown;
    const wristflow_alarm_port_t *alarm;
} wristflow_ui_shell_config_t;

/* One 390x450 default display, called on the LVGL thread after UI resource init.
 * The shell owns screen navigation while alive; do not change displays externally.
 * create activates home; the caller retains ownership of its previous screen.
 * destroy switches to a blank screen and cancels owned transitions. */
wristflow_ui_shell_t *wristflow_ui_shell_create(const wristflow_ui_shell_config_t *config);
void wristflow_ui_shell_destroy(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_update(wristflow_ui_shell_t *shell,
                              const wristflow_watch_snapshot_t *snapshot);
/* Reconcile the synchronized charging cycle on the UI thread, even with LVGL
 * timers stopped. True only for a newly accepted presentation (may need wake).
 * The caller then updates the ordinary snapshot; no I/O or charge control. */
bool wristflow_ui_shell_charging_event(wristflow_ui_shell_t *, const wristflow_watch_snapshot_t *);
bool wristflow_ui_shell_charging_active(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_notification_active(const wristflow_ui_shell_t *);
/* Replaces only face instances, preserving card objects and navigation state.
 * A failed create keeps all old instances and the selected face unchanged. */
bool wristflow_ui_shell_set_watchface(wristflow_ui_shell_t *shell,
                                    const wristflow_watchface_t *watchface);
bool wristflow_ui_shell_open_controls(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_close_controls(wristflow_ui_shell_t *shell);
/* Push a distinct application on the bounded navigation path. Back pops one;
 * home/key clears the path. Nonresident views are freed after the transition,
 * while parent views and app models survive. Calls during a transition fail. */
bool wristflow_ui_shell_open(wristflow_ui_shell_t *shell, wristflow_surface_t surface);
bool wristflow_ui_shell_back(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_key(wristflow_ui_shell_t *shell);
/* UI thread only: wake OFF/DIM without navigation or acknowledgement. Motion
 * while ACTIVE does not extend the display timeout. Respects the user switch. */
bool wristflow_ui_shell_wrist_wake(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_home(wristflow_ui_shell_t *shell);
/* UI-thread experiment safety stop: inhibit flashlight keep-awake/brightness
 * until input power returns (caller clears stop); no charger or poweroff I/O. */
void wristflow_ui_shell_flashlight_guard(wristflow_ui_shell_t *,bool stop);
const wristflow_navigation_t *wristflow_ui_shell_navigation(const wristflow_ui_shell_t *shell);
typedef struct {
    uint32_t sampled_ms, mismatch;
    int32_t x, left, right;
    int32_t edge_x[2], edge_width[2];
    unsigned page, pages, surface, display_phase;
    unsigned dots_present, dots_visible;
    /* Endpoint bits: hidden=1, floating=2, snappable=4. */
    uint8_t edge_flags[2];
    bool scrolling, settling, transitioning, recentering, selected_dots, settled;
} wristflow_carousel_snapshot_t;
/* UI thread only, no layout/input/navigation changes. Mismatch bits apply only
 * to a settled HOME ring: position=1, page=2, dots=4, extent=8, endpoints=16. */
bool wristflow_ui_shell_carousel_snapshot(const wristflow_ui_shell_t *, wristflow_carousel_snapshot_t *);
const char *wristflow_ui_shell_watchface_id(const wristflow_ui_shell_t *shell);
/* User preference, not temporary flashlight or power-policy brightness. */
bool wristflow_ui_shell_get_settings(const wristflow_ui_shell_t *shell, wristflow_settings_t *settings);
/* UI-thread read only; exact remaining temporary keep time, clipped at zero. */
uint32_t wristflow_ui_shell_keep_remaining_ms(const wristflow_ui_shell_t *);
/* UI-thread collection point, including brightness/menu/face changes. Call after
 * input dispatch and before sleeping; callbacks only enqueue/copy state. */
void wristflow_ui_shell_bind_settings_store(wristflow_ui_shell_t *, wristflow_settings_request_cb_t,
    wristflow_settings_status_cb_t, void *context);
void wristflow_ui_shell_sync_settings_save(wristflow_ui_shell_t *);
bool wristflow_ui_shell_has_settings_store(const wristflow_ui_shell_t *);
wristflow_save_state_t wristflow_ui_shell_settings_save_state(const wristflow_ui_shell_t *);
void wristflow_ui_shell_retry_settings_save(wristflow_ui_shell_t *);
const wristflow_layout_t *wristflow_ui_shell_layout(const wristflow_ui_shell_t *shell);
typedef struct { uint32_t version; bool (*request)(void); } wristflow_firmware_port_t;
void wristflow_ui_shell_bind_firmware(wristflow_ui_shell_t *, uint32_t version, bool (*request)(void));
const wristflow_firmware_port_t *wristflow_ui_shell_firmware(const wristflow_ui_shell_t *);
void wristflow_ui_shell_firmware_failed(wristflow_ui_shell_t *);
void wristflow_ui_shell_bind_shutdown(wristflow_ui_shell_t *, bool (*request)(void));
bool wristflow_ui_shell_shutdown_available(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_request_shutdown(wristflow_ui_shell_t *);
/* Editor commits rebuild the ring outside pointer dispatch on its old cards. */
void wristflow_ui_shell_rebuild_components(wristflow_ui_shell_t *shell, unsigned selected);
bool wristflow_ui_shell_finish_edit(wristflow_ui_shell_t *shell, unsigned selected);
const wristflow_watch_snapshot_t *wristflow_ui_shell_snapshot(const wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_configure(wristflow_ui_shell_t *shell, const wristflow_settings_t *settings);
void wristflow_ui_shell_bind_brightness_mode(wristflow_ui_shell_t *, const wristflow_brightness_mode_port_t *);
bool wristflow_ui_shell_has_auto_brightness(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_auto_brightness(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_request_auto_brightness(wristflow_ui_shell_t *, bool automatic);
/* UI-thread runtime value only, never replaces/saves the manual preference.
 * The product owner supplies validity/freshness and closes mode on fault. */
void wristflow_ui_shell_auto_brightness_sample(wristflow_ui_shell_t *, bool valid, uint8_t value);
bool wristflow_ui_shell_auto_brightness_sampling(const wristflow_ui_shell_t *);
/* True only while the actual foreground compass is visible, including DIM.
 * No I/O; Product calls qualification before/after input and before OFF. */
bool wristflow_ui_shell_compass_sampling(const wristflow_ui_shell_t *);
void wristflow_ui_shell_compass_sample(wristflow_ui_shell_t *, const wf_compass_snapshot_t *);
/* Callbacks enqueue/cancel only. Binding/configuration never starts a preview.
 * Explicit changed selection on its visible page is the sole preview trigger. */
void wristflow_ui_shell_bind_vibration_preview(wristflow_ui_shell_t *,
    wristflow_vibration_preview_cb_t, wristflow_vibration_cancel_cb_t, void *);
bool wristflow_ui_shell_has_vibration_preview(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_set_vibration_mode(wristflow_ui_shell_t *, wristflow_vibration_mode_t);
/* Bind never starts/replays an existing reminder. The queue coordinator calls
 * start only after a different displayed occurrence has been accepted. */
void wristflow_ui_shell_bind_reminder_vibration(wristflow_ui_shell_t *,
    wristflow_reminder_vibration_cb_t, wristflow_vibration_cancel_cb_t, void *);
bool wristflow_ui_shell_has_reminder_vibration(const wristflow_ui_shell_t *);
/* Alarm/countdown tone: same bind/start/close lifecycle as reminder vibration,
 * but not gated by vibration mode, silent mode or DND. */
void wristflow_ui_shell_bind_reminder_tone(wristflow_ui_shell_t *,
    wristflow_reminder_tone_cb_t, wristflow_vibration_cancel_cb_t, void *);
bool wristflow_ui_shell_has_reminder_tone(const wristflow_ui_shell_t *);
/* Starts the bound reminder vibration and tone for the displayed occurrence. */
void wristflow_ui_shell_start_reminder_vibration(wristflow_ui_shell_t *);
void wristflow_ui_shell_enable_display_policy(wristflow_ui_shell_t *shell);
/* Called by the platform's raw pointer read wrapper, before LVGL dispatch. */
bool wristflow_ui_shell_filter_touch(wristflow_ui_shell_t *shell, bool pressed);
/* Pass each post-filter sample before LVGL dispatches pointer events. */
void wristflow_ui_shell_track_pointer(wristflow_ui_shell_t *shell, lv_indev_t *input,
    const lv_indev_data_t *data);
/* True from the sample that moves the current or last press past the tap
 * threshold until the next press; non-scrolling views use it to drop taps. */
bool wristflow_ui_shell_pointer_dragged(const wristflow_ui_shell_t *shell);
wristflow_display_phase_t wristflow_ui_shell_display_phase(const wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_keep_awake(wristflow_ui_shell_t *shell, unsigned minutes);
unsigned wristflow_ui_shell_keep_minutes(const wristflow_ui_shell_t *shell);
/* LVGL thread only. Owner/reason must outlive the lease; expiry stops the owner
 * before release. One foreground lease, separate from user keep-awake. */
bool wristflow_ui_shell_acquire_awake(wristflow_ui_shell_t *shell, void *owner,
    const char *reason, uint32_t duration_ms, void (*expired)(void *));
bool wristflow_ui_shell_renew_awake(wristflow_ui_shell_t *shell, void *owner, uint32_t duration_ms);
void wristflow_ui_shell_release_awake(wristflow_ui_shell_t *shell, void *owner);
bool wristflow_ui_shell_set_breathing_minutes(wristflow_ui_shell_t *shell, unsigned minutes);
/* Product feeds verified boot data and the in-memory summary through its storage worker. */
void wristflow_ui_shell_bind_breathing_completion(wristflow_ui_shell_t *, void (*complete)(unsigned minutes),
    bool (*summary)(wristflow_breathing_summary_t *));
bool wristflow_ui_shell_breathing_summary(const wristflow_ui_shell_t *, wristflow_breathing_summary_t *);
uint32_t wristflow_ui_shell_next_alarm(const wristflow_ui_shell_t *);
void wristflow_ui_shell_breathing_complete(wristflow_ui_shell_t *, unsigned minutes);
void wristflow_ui_shell_display_retry(wristflow_ui_shell_t *shell);
void wristflow_ui_shell_display_force_off(wristflow_ui_shell_t *shell);
/* UI-thread only. The caller supplies a synchronized, bounded copy. Returns
 * true if an off display now needs a notification preview. */
bool wristflow_ui_shell_notifications(wristflow_ui_shell_t *shell,
    const wristflow_notifications_snapshot_t *snapshot);
void wristflow_ui_shell_bind_notification_delete(wristflow_ui_shell_t *shell,
    wristflow_notification_delete_cb_t callback, void *context);
void wristflow_ui_shell_delete_notification(wristflow_ui_shell_t *shell, bool all, int32_t id,
    const wf_phone_metadata_t *expected);
bool wristflow_ui_shell_open_notification(wristflow_ui_shell_t *shell, bool detail, int32_t id);
void wristflow_ui_shell_notification_dismiss(wristflow_ui_shell_t *shell, bool timeout);
bool wristflow_ui_shell_dnd(const wristflow_ui_shell_t *shell);
void wristflow_ui_shell_set_dnd(wristflow_ui_shell_t *shell, bool enabled);
bool wristflow_ui_shell_phone_connected(const wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_endurance(const wristflow_ui_shell_t *);
bool wristflow_ui_shell_set_endurance(wristflow_ui_shell_t *, bool enabled);
/* Cached qualification only, no I/O. Refreshes the entry baseline at the
 * accepted mode boundary so an earlier insertion cannot look like a new one. */
void wristflow_ui_shell_bind_input_observation(wristflow_ui_shell_t *, wristflow_input_observation_cb_t, void *);
void wristflow_ui_shell_endurance_prompt(wristflow_ui_shell_t *);
void wristflow_ui_shell_endurance_key(wristflow_ui_shell_t *, bool down, uint32_t press_id, uint32_t elapsed_ms);
void wristflow_ui_shell_endurance_services(wristflow_ui_shell_t *, bool ready, bool failed);
const char *wristflow_ui_shell_endurance_status(const wristflow_ui_shell_t *);
/* UI-thread event reconciliation is safe with LVGL timers disabled. A mailbox
 * bit is a hint; the synchronized service snapshot is authoritative. */
bool wristflow_ui_shell_countdown_event(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_reminder_event(wristflow_ui_shell_t *shell);
/* Exclusive reminder slot, separate from navigation and ordinary sleep time.
 * Adapter owns content until shell destruction; close does not delete it. */
bool wristflow_ui_shell_present_reminder(wristflow_ui_shell_t *shell, lv_obj_t *content);
bool wristflow_ui_shell_replace_reminder(wristflow_ui_shell_t *shell, lv_obj_t *content);
void wristflow_ui_shell_wake_reminder(wristflow_ui_shell_t *shell);
void wristflow_ui_shell_close_reminder(wristflow_ui_shell_t *shell);
bool wristflow_ui_shell_reminder_active(const wristflow_ui_shell_t *shell);

#endif
