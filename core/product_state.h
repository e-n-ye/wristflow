#ifndef WRISTFLOW_PRODUCT_STATE_H
#define WRISTFLOW_PRODUCT_STATE_H

#include "watch_core.h"
#include <stddef.h>

#define WRISTFLOW_SETTINGS_BYTES 24U
#define WRISTFLOW_TIME_MIN 1767225600U /* 2026-01-01 UTC */
#define WRISTFLOW_TIME_MAX 4102444799U /* 2099-12-31 UTC */

typedef enum {
    WRISTFLOW_MENU_LIST,
    WRISTFLOW_MENU_GRID,
    WRISTFLOW_MENU_COUNT
} wristflow_menu_layout_t;

typedef enum {
    WRISTFLOW_VIBRATION_OFF, WRISTFLOW_VIBRATION_STANDARD, WRISTFLOW_VIBRATION_ENHANCED,
    WRISTFLOW_VIBRATION_COUNT
} wristflow_vibration_mode_t;

typedef enum {
    WRISTFLOW_DND_OFF, WRISTFLOW_DND_ALL_DAY, WRISTFLOW_DND_SCHEDULED,
    WRISTFLOW_DND_COUNT
} wristflow_dnd_mode_t;

typedef enum {
    WRISTFLOW_AOD_OFF, WRISTFLOW_AOD_SCHEDULED, WRISTFLOW_AOD_MODE_COUNT
} wristflow_aod_mode_t;

/* Stored values keep their v11 codes; FOLLOW (v13, 12/10 UI-8b) uses the
 * current watch face's own AOD and falls back to CENTER for faces without one. */
typedef enum {
    WRISTFLOW_AOD_CENTER, WRISTFLOW_AOD_CORNER, WRISTFLOW_AOD_FOLLOW, WRISTFLOW_AOD_STYLE_COUNT
} wristflow_aod_style_t;

/* What the resident AOD actually draws after resolving FOLLOW. */
typedef enum {
    WRISTFLOW_AOD_LAYOUT_CENTER, WRISTFLOW_AOD_LAYOUT_CORNER, WRISTFLOW_AOD_LAYOUT_LARGE,
    WRISTFLOW_AOD_LAYOUT_STACK, WRISTFLOW_AOD_LAYOUT_MARK
} wristflow_aod_layout_t;

typedef struct {
    uint8_t brightness;
    char face_id[16];
    wristflow_menu_layout_t menu_layout;
    bool face_long_press;
    uint8_t screen_timeout;
    wristflow_dnd_mode_t dnd_mode;
    uint8_t breathing_minutes;
    wristflow_vibration_mode_t vibration_mode;
    bool wrist_wake;
    bool silent_mode;
    bool endurance_mode;
    bool auto_brightness;
    uint16_t dnd_start_minute, dnd_end_minute;
    wristflow_aod_mode_t aod_mode;
    wristflow_aod_style_t aod_style;
    uint16_t aod_start_minute, aod_end_minute;
} wristflow_settings_t;

bool wristflow_screen_timeout_valid(unsigned seconds);

wristflow_settings_t wristflow_settings_default(void);
bool wristflow_settings_valid(const wristflow_settings_t *settings);
bool wristflow_settings_equal(const wristflow_settings_t *a, const wristflow_settings_t *b);
/* Local wall time, start inclusive/end exclusive. Unknown time never activates
 * a schedule. Effective state is derived, never persisted at a clock boundary. */
bool wristflow_settings_dnd_active(const wristflow_settings_t *settings,
    const wristflow_watch_snapshot_t *clock);
wristflow_aod_layout_t wristflow_aod_layout(const wristflow_settings_t *settings);
bool wristflow_settings_aod_active(const wristflow_settings_t *settings,
    const wristflow_watch_snapshot_t *clock);
bool wristflow_settings_encode(const wristflow_settings_t *settings, uint8_t data[WRISTFLOW_SETTINGS_BYTES]);
/* Invalid records leave the caller's defaults intact. No raw C structs on flash. */
bool wristflow_settings_decode(wristflow_settings_t *settings, const uint8_t *data, size_t size);
/* RTC stores UTC. Product display currently uses a fixed UTC+8 offset. */
wristflow_watch_snapshot_t wristflow_product_snapshot(bool rtc_read, uint32_t utc_seconds);
void wristflow_product_apply_power(wristflow_watch_snapshot_t *snapshot,
    const wristflow_power_snapshot_t *power);
/* Product voltage estimates carry an explicit '~'; demo percentages stay exact. */
void wristflow_battery_text(const wristflow_watch_snapshot_t *snapshot, char *text, size_t size);

#endif
