/**
 * @file wristflow_ui_gen.h
 */

#ifndef WRISTFLOW_UI_GEN_H
#define WRISTFLOW_UI_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
    #include "lvgl_private.h"
#else
    #include "lvgl/lvgl.h"
    #include "lvgl/lvgl_private.h"
#endif



/* Prototypes for target functions, needed by responsive const definitions */

void wristflow_ui_set_target(uint32_t target);
uint32_t wristflow_ui_get_target(void);
bool wristflow_ui_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define WRISTFLOW_UI_TARGET_UNDEFINED          (0 << 1)
#define WRISTFLOW_UI_TARGET_HUANGSHAN_390X450  (1 << 1)
#define WRISTFLOW_UI_TARGET_ALL                0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef WRISTFLOW_UI_COMPILE_TARGET
#define WRISTFLOW_UI_COMPILE_TARGET WRISTFLOW_UI_TARGET_ALL
#endif

#define WRISTFLOW_UI_CHECK_COMPILE_TARGET(target) (WRISTFLOW_UI_COMPILE_TARGET & (target) ? 1 : 0)

/**
 * Target AMOLED width
 */
#define SCREEN_WIDTH 390
/**
 * Target AMOLED height
 */
#define SCREEN_HEIGHT 450
/**
 * Top status bar safe inset
 */
#define SAFE_TOP 24
/**
 * Bottom indicator safe inset
 */
#define SAFE_BOTTOM 20
/**
 * Left/right screen edge safe inset
 */
#define SAFE_SIDE 24
/**
 * Minimal spacing
 */
#define SPACE_2XS 4
/**
 * Compact element spacing
 */
#define SPACE_XS 8
/**
 * Default element spacing
 */
#define SPACE_SM 12
/**
 * Component spacing
 */
#define SPACE_MD 16
/**
 * Section separation
 */
#define SPACE_LG 24
/**
 * Small widget radius
 */
#define RADIUS_SM 10
/**
 * Primary card radius
 */
#define RADIUS_MD 20
/**
 * Full screen sheet radius
 */
#define RADIUS_LG 28
/**
 * Pill shape full radius
 */
#define RADIUS_PILL 999
#define TILE_QUARTER_W 165
#define TILE_ROW_H 174
#define TILE_AREA_W 342
#define TILE_AREA_H 362
#define TILE_AREA_X 24
#define TILE_AREA_Y 28
/**
 * Pager indicator dot size
 */
#define PAGER_DOT_SIZE 6
/**
 * Gap between indicator dots
 */
#define PAGER_DOT_GAP 8
/**
 * Vertical position of pager dots
 */
#define PAGER_BOTTOM_Y 423
/**
 * AMOLED pitch black background
 */
#define BG_BLACK lv_color_hex(0x000000)
/**
 * Neutral card background
 */
#define BG_SURFACE lv_color_hex(0x191c20)
/**
 * Secondary surface background
 */
#define BG_SURFACE_SUBTLE lv_color_hex(0x25292e)
/**
 * Pressed list row or card
 */
#define BG_SURFACE_PRESSED lv_color_hex(0x30353c)
/**
 * Soft danger button background
 */
#define BG_DANGER lv_color_hex(0x262626)
/**
 * Switch track when off
 */
#define CONTROL_OFF lv_color_hex(0x3f3f3f)
/**
 * High contrast white text
 */
#define FG_PRIMARY lv_color_hex(0xffffff)
/**
 * Secondary text
 */
#define FG_SECONDARY lv_color_hex(0xa3a3a3)
/**
 * Darker muted text for inactive elements
 */
#define FG_MUTED lv_color_hex(0x6b6b6b)
/**
 * Danger text and symbols
 */
#define FG_DANGER lv_color_hex(0xff4d4f)
/**
 * Charging and success status
 */
#define STATUS_SUCCESS lv_color_hex(0x22d3a6)
/**
 * Stale or warning status
 */
#define STATUS_WARNING lv_color_hex(0xff9f1a)
/**
 * Sky blue accent for battery and system
 */
#define ACCENT_BLUE lv_color_hex(0x38bdf8)
/**
 * Rose red accent for heart rate
 */
#define ACCENT_RED lv_color_hex(0xf43f5e)
/**
 * Emerald green accent for activity/steps
 */
#define ACCENT_GREEN lv_color_hex(0x10b981)
/**
 * Orange accent for calories and warnings
 */
#define ACCENT_ORANGE lv_color_hex(0xf97316)
/**
 * Active page dot highlight
 */
#define PAGER_ACTIVE lv_color_hex(0xffffff)
/**
 * Inactive page dot
 */
#define PAGER_INACTIVE lv_color_hex(0x334155)
/**
 * Weather sky-blue symbols and sun arc
 */
#define WEATHER_SKY lv_color_hex(0x59b8ff)
/**
 * Weather sun symbols
 */
#define WEATHER_SUN lv_color_hex(0xf5b048)
/**
 * Countdown card progress, the UI-3 countdown hue
 */
#define COUNTDOWN_PROGRESS lv_color_hex(0xf5b048)
/**
 * WristFlow system interaction accent
 */
#define ACCENT_SYSTEM lv_color_hex(0x008cff)
/**
 * Stack watch face teal accent (UI-8c)
 */
#define FACE_STACK_ACCENT lv_color_hex(0x22d3a6)
/**
 * Activity steps accent
 */
#define ACTIVITY_STEPS lv_color_hex(0xe2db48)
/**
 * Activity standing accent
 */
#define ACTIVITY_STAND lv_color_hex(0x10d6b0)
/**
 * Activity page calorie ring track
 */
#define ACTIVITY_TRACK_CALORIE lv_color_hex(0x492819)
/**
 * Activity page steps ring track
 */
#define ACTIVITY_TRACK_STEPS lv_color_hex(0x3d3b1a)
/**
 * Activity page minutes ring track
 */
#define ACTIVITY_TRACK_MINUTES lv_color_hex(0x163847)
/**
 * Home activity card calorie track
 */
#define ACTIVITY_CARD_TRACK_CALORIE lv_color_hex(0x593820)
/**
 * Home activity card steps track
 */
#define ACTIVITY_CARD_TRACK_STEPS lv_color_hex(0x4c491f)
/**
 * Home activity card minutes track
 */
#define ACTIVITY_CARD_TRACK_MINUTES lv_color_hex(0x183f50)
/**
 * 2048 accent and restart action
 */
#define GAME_TEAL lv_color_hex(0x29bdb0)
/**
 * 2048 digits on light teal tiles
 */
#define GAME_DIGIT_DARK lv_color_hex(0x0b2523)
/**
 * 2048 tile 2
 */
#define GAME_TILE_2 lv_color_hex(0x1b5f5c)
/**
 * 2048 tile 4
 */
#define GAME_TILE_4 lv_color_hex(0x217873)
/**
 * 2048 tile 8
 */
#define GAME_TILE_8 lv_color_hex(0x26877f)
/**
 * 2048 tile 16
 */
#define GAME_TILE_16 lv_color_hex(0x2b9588)
/**
 * 2048 tile 32
 */
#define GAME_TILE_32 lv_color_hex(0x27ab99)
/**
 * 2048 tile 64
 */
#define GAME_TILE_64 lv_color_hex(0x29bdb0)
/**
 * 2048 tile 128
 */
#define GAME_TILE_128 lv_color_hex(0x25ccbb)
/**
 * 2048 tile 256
 */
#define GAME_TILE_256 lv_color_hex(0x21d5c1)
/**
 * 2048 tile 512
 */
#define GAME_TILE_512 lv_color_hex(0x1ddfc7)
/**
 * 2048 tile 1024
 */
#define GAME_TILE_1024 lv_color_hex(0x38e5cf)
/**
 * 2048 tile 2048
 */
#define GAME_TILE_2048 lv_color_hex(0x52ebd6)
/**
 * 2048 tile max
 */
#define GAME_TILE_MAX lv_color_hex(0x8cf3e4)
/**
 * Value and symbol ink on the cyan demo card
 */
#define CARD_INK_CYAN lv_color_hex(0x09272c)
/**
 * Launcher preview tint: activity
 */
#define MENU_TINT_ACTIVITY lv_color_hex(0x16ba82)
/**
 * Launcher preview tint: compass
 */
#define MENU_TINT_COMPASS lv_color_hex(0x173a69)
/**
 * Launcher preview tint: system
 */
#define MENU_TINT_SYSTEM lv_color_hex(0x21a1bd)
/**
 * Caption ink on the cyan demo card
 */
#define CARD_CAPTION_CYAN lv_color_hex(0x234b54)
/**
 * Value and symbol ink on the pink demo card
 */
#define CARD_INK_PINK lv_color_hex(0x24111b)
/**
 * Launcher icon default tint
 */
#define MENU_TINT_DEFAULT lv_color_hex(0x32d6a0)
/**
 * Component layout preview block
 */
#define LAYOUT_BLOCK_FILL lv_color_hex(0x333333)
/**
 * Sleep product card surface
 */
#define CARD_SLEEP_BLUE lv_color_hex(0x388bfa)
/**
 * Face and AOD thumbnail border
 */
#define THUMBNAIL_BORDER lv_color_hex(0x454a50)
/**
 * Caption ink on the pink demo card
 */
#define CARD_CAPTION_PINK lv_color_hex(0x4c2435)
/**
 * Launcher preview tint: faces
 */
#define MENU_TINT_FACES lv_color_hex(0x616c77)
/**
 * Launcher preview tint: settings
 */
#define MENU_TINT_SETTINGS lv_color_hex(0x647783)
/**
 * Cyan demo card surface and accent
 */
#define CARD_CYAN lv_color_hex(0x67e1f7)
/**
 * Control center disconnected link symbol
 */
#define CONTROL_LINK_OFF lv_color_hex(0x707070)
/**
 * Control center grab handle
 */
#define GRAB_HANDLE lv_color_hex(0x777777)
/**
 * Launcher preview tint: flashlight
 */
#define MENU_TINT_FLASHLIGHT lv_color_hex(0x8b71bf)
/**
 * Compass calibration guide text
 */
#define CALIBRATION_TEXT lv_color_hex(0xb8b8b8)
/**
 * Heart rate launcher tint and product health card
 */
#define APP_HEART_ROSE lv_color_hex(0xef4770)
/**
 * Launcher preview tint: stopwatch
 */
#define MENU_TINT_STOPWATCH lv_color_hex(0xf2a33b)
/**
 * Heart accent on dark demo cards
 */
#define CARD_HEART lv_color_hex(0xff5678)
/**
 * Pink demo card surface and accent
 */
#define CARD_PINK lv_color_hex(0xff648a)


#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

/*----------------
 * Global styles
 *----------------*/

extern lv_style_t screen_base;
extern lv_style_t card_base;
extern lv_style_t text_title;
extern lv_style_t text_secondary;
extern lv_style_t text_muted;

/*----------------
 * Fonts
 *----------------*/

/* Targets: any */
extern lv_font_t * compass_32;
extern lv_font_t * aod_preview_48;
extern lv_font_t * aod_preview_32;
extern lv_font_t * aod_preview_14;
extern lv_font_t * notification_22;
extern lv_font_t * body_20;
extern lv_font_t * title_24;
extern lv_font_t * metric_56;
extern lv_font_t * guide_40;
extern lv_font_t * clock_80;
extern lv_font_t * value_36;
extern lv_font_t * icons_44;
extern lv_font_t * icons_20;
extern lv_font_t * icons_34;
extern lv_font_t * display_216;
extern lv_font_t * display_104;
extern lv_font_t * display_outline_216;
extern lv_font_t * display_outline_80;


/*----------------
 * Images
 *----------------*/

/* Targets: any */
extern const void * breathing_icon;
extern const void * compass_icon;
extern const void * compass_gesture_path;
extern const void * control_dnd;
extern const void * control_silent;
extern const void * control_wrist;
extern const void * control_settings;
extern const void * control_flashlight;
extern const void * control_phone;
extern const void * control_drain;
extern const void * control_battery;
extern const void * control_awake;
extern const void * weather_sun_track;
extern const void * weather_icon_sun_48;
extern const void * weather_icon_sun_32;
extern const void * weather_icon_part_48;
extern const void * weather_icon_part_32;
extern const void * weather_icon_cloud_48;
extern const void * weather_icon_cloud_32;
extern const void * weather_icon_rain_48;
extern const void * weather_icon_rain_32;
extern const void * weather_icon_storm_48;
extern const void * weather_icon_storm_32;
extern const void * weather_icon_snow_48;
extern const void * weather_icon_snow_32;
extern const void * weather_icon_fog_48;
extern const void * weather_icon_fog_32;
extern const void * countdown_dial;
extern const void * countdown_dial_pressed;
extern const void * breathing_ripple;
extern const void * charging_bolt;
extern const void * charging_bolt_fault;
extern const void * flashlight_hint_chevron;
extern const void * card_icon_heart_rate;
extern const void * card_icon_heart_rate_white;
extern const void * card_icon_battery;
extern const void * card_icon_battery_white;
extern const void * card_icon_blood_oxygen;
extern const void * card_icon_blood_oxygen_white;
extern const void * card_icon_stress;
extern const void * card_icon_stress_white;
extern const void * card_icon_steps;
extern const void * card_icon_steps_white;
extern const void * card_icon_standing;
extern const void * card_icon_standing_white;
extern const void * card_icon_calories;
extern const void * card_icon_calories_white;
extern const void * card_icon_active_minutes;
extern const void * card_icon_active_minutes_white;
extern const void * card_icon_weather;
extern const void * card_icon_weather_white;
extern const void * card_icon_countdown;
extern const void * card_icon_countdown_white;
extern const void * card_icon_breathing;
extern const void * card_icon_breathing_white;
extern const void * card_icon_sleep;
extern const void * card_icon_sleep_white;
extern const void * card_icon_alarm;
extern const void * card_icon_alarm_white;
extern const void * card_icon_heart_rate_28;
extern const void * card_icon_heart_rate_white_28;
extern const void * card_icon_battery_28;
extern const void * card_icon_battery_white_28;
extern const void * card_icon_blood_oxygen_28;
extern const void * card_icon_blood_oxygen_white_28;
extern const void * card_icon_stress_28;
extern const void * card_icon_stress_white_28;
extern const void * card_icon_steps_28;
extern const void * card_icon_steps_white_28;
extern const void * card_icon_standing_28;
extern const void * card_icon_standing_white_28;
extern const void * card_icon_calories_28;
extern const void * card_icon_calories_white_28;
extern const void * card_icon_active_minutes_28;
extern const void * card_icon_active_minutes_white_28;
extern const void * card_icon_weather_28;
extern const void * card_icon_weather_white_28;
extern const void * card_icon_countdown_28;
extern const void * card_icon_countdown_white_28;
extern const void * card_icon_breathing_28;
extern const void * card_icon_breathing_white_28;
extern const void * card_icon_sleep_28;
extern const void * card_icon_sleep_white_28;
extern const void * card_icon_alarm_28;
extern const void * card_icon_alarm_white_28;
extern const void * menu_activity_56;
extern const void * menu_activity_56_pressed;
extern const void * menu_activity_88;
extern const void * menu_activity_88_pressed;
extern const void * menu_alarm_56;
extern const void * menu_alarm_56_pressed;
extern const void * menu_alarm_88;
extern const void * menu_alarm_88_pressed;
extern const void * menu_blood_oxygen_56;
extern const void * menu_blood_oxygen_56_pressed;
extern const void * menu_blood_oxygen_88;
extern const void * menu_blood_oxygen_88_pressed;
extern const void * menu_breathing_56;
extern const void * menu_breathing_56_pressed;
extern const void * menu_breathing_88;
extern const void * menu_breathing_88_pressed;
extern const void * menu_compass_56;
extern const void * menu_compass_56_pressed;
extern const void * menu_compass_88;
extern const void * menu_compass_88_pressed;
extern const void * menu_countdown_56;
extern const void * menu_countdown_56_pressed;
extern const void * menu_countdown_88;
extern const void * menu_countdown_88_pressed;
extern const void * menu_flashlight_56;
extern const void * menu_flashlight_56_pressed;
extern const void * menu_flashlight_88;
extern const void * menu_flashlight_88_pressed;
extern const void * menu_game_2048_56;
extern const void * menu_game_2048_56_pressed;
extern const void * menu_game_2048_88;
extern const void * menu_game_2048_88_pressed;
extern const void * menu_heart_rate_56;
extern const void * menu_heart_rate_56_pressed;
extern const void * menu_heart_rate_88;
extern const void * menu_heart_rate_88_pressed;
extern const void * settings_watchfaces_56;
extern const void * settings_watchfaces_56_pressed;
extern const void * settings_display_56;
extern const void * settings_display_56_pressed;
extern const void * settings_sound_56;
extern const void * settings_sound_56_pressed;
extern const void * settings_dnd_56;
extern const void * settings_dnd_56_pressed;
extern const void * settings_notifications_56;
extern const void * settings_notifications_56_pressed;
extern const void * settings_layout_56;
extern const void * settings_layout_56_pressed;
extern const void * settings_battery_56;
extern const void * settings_battery_56_pressed;
extern const void * settings_system_56;
extern const void * settings_system_56_pressed;
extern const void * settings_about_56;
extern const void * settings_about_56_pressed;
extern const void * menu_settings_56;
extern const void * menu_settings_56_pressed;
extern const void * menu_settings_88;
extern const void * menu_settings_88_pressed;
extern const void * menu_sleep_56;
extern const void * menu_sleep_56_pressed;
extern const void * menu_sleep_88;
extern const void * menu_sleep_88_pressed;
extern const void * menu_stopwatch_56;
extern const void * menu_stopwatch_56_pressed;
extern const void * menu_stopwatch_88;
extern const void * menu_stopwatch_88_pressed;
extern const void * menu_stress_56;
extern const void * menu_stress_56_pressed;
extern const void * menu_stress_88;
extern const void * menu_stress_88_pressed;
extern const void * menu_weather_56;
extern const void * menu_weather_56_pressed;
extern const void * menu_weather_88;
extern const void * menu_weather_88_pressed;

/*----------------
 * Subjects
 *----------------*/

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

/**
 * Initialize the component library
 */

void wristflow_ui_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/activity_full_gen.h"
#include "components/activity_metric_gen.h"
#include "components/activity_plot_gen.h"
#include "components/activity_rings_gen.h"
#include "components/activity_summary_gen.h"
#include "components/alarm_item_gen.h"
#include "components/alarm_option_gen.h"
#include "components/alarm_reminder_gen.h"
#include "components/aod_content_gen.h"
#include "components/aod_thumbnail_gen.h"
#include "components/app_grid_item_gen.h"
#include "components/app_header_gen.h"
#include "components/app_list_item_gen.h"
#include "components/boot_splash_gen.h"
#include "components/breathing_controls_gen.h"
#include "components/breathing_duration_gen.h"
#include "components/breathing_home_gen.h"
#include "components/breathing_result_gen.h"
#include "components/breathing_ring_gen.h"
#include "components/breathing_training_gen.h"
#include "components/card_container_gen.h"
#include "components/card_status_quarter_gen.h"
#include "components/charging_panel_gen.h"
#include "components/choice_confirm_gen.h"
#include "components/compass_calibration_gen.h"
#include "components/component_confirm_gen.h"
#include "components/component_group_gen.h"
#include "components/countdown_indicator_gen.h"
#include "components/countdown_preset_gen.h"
#include "components/editor_card_gen.h"
#include "components/face_thumbnail_gen.h"
#include "components/game_tile_gen.h"
#include "components/launcher_icon_gen.h"
#include "components/layout_block_gen.h"
#include "components/layout_option_gen.h"
#include "components/layout_save_status_gen.h"
#include "components/metric_full_gen.h"
#include "components/metric_half_gen.h"
#include "components/notification_banner_gen.h"
#include "components/notification_history_message_gen.h"
#include "components/notification_preview_gen.h"
#include "components/notification_row_gen.h"
#include "components/page_dot_gen.h"
#include "components/page_dots_gen.h"
#include "components/picker_header_gen.h"
#include "components/picker_list_gen.h"
#include "components/product_metric_full_gen.h"
#include "components/settings_choice_gen.h"
#include "components/settings_entry_gen.h"
#include "components/settings_note_gen.h"
#include "components/settings_row_gen.h"
#include "components/settings_switch_gen.h"
#include "components/status_toast_gen.h"
#include "components/steps_half_card_gen.h"
#include "components/stopwatch_lap_gen.h"
#include "components/tile_full_gen.h"
#include "components/tile_grid_gen.h"
#include "components/tile_half_gen.h"
#include "components/tile_quarter_gen.h"
#include "components/time_picker_gen.h"
#include "components/weather_day_page_gen.h"
#include "components/weather_day_row_gen.h"
#include "components/weather_hour_column_gen.h"
#include "components/weather_hour_page_gen.h"
#include "components/weather_quarter_card_gen.h"
#include "screens/screen_activity_gen.h"
#include "screens/screen_activity_info_gen.h"
#include "screens/screen_alarm_gen.h"
#include "screens/screen_aod_gen.h"
#include "screens/screen_aod_styles_gen.h"
#include "screens/screen_aod_time_gen.h"
#include "screens/screen_app_placeholder_gen.h"
#include "screens/screen_battery_gen.h"
#include "screens/screen_breathing_gen.h"
#include "screens/screen_brightness_adjust_gen.h"
#include "screens/screen_compass_calibration_gen.h"
#include "screens/screen_compass_gen.h"
#include "screens/screen_component_editor_gen.h"
#include "screens/screen_component_page_gen.h"
#include "screens/screen_component_picker_gen.h"
#include "screens/screen_component_templates_gen.h"
#include "screens/screen_control_center_gen.h"
#include "screens/screen_countdown_gen.h"
#include "screens/screen_dnd_time_gen.h"
#include "screens/screen_endurance_gen.h"
#include "screens/screen_face_picker_gen.h"
#include "screens/screen_flashlight_gen.h"
#include "screens/screen_game_2048_gen.h"
#include "screens/screen_launcher_gen.h"
#include "screens/screen_layout_picker_gen.h"
#include "screens/screen_menu_layout_gen.h"
#include "screens/screen_notification_detail_gen.h"
#include "screens/screen_notifications_gen.h"
#include "screens/screen_picker_full_gen.h"
#include "screens/screen_picker_half_gen.h"
#include "screens/screen_picker_quarter_gen.h"
#include "screens/screen_product_activity_gen.h"
#include "screens/screen_product_daily_gen.h"
#include "screens/screen_product_health_gen.h"
#include "screens/screen_product_launcher_gen.h"
#include "screens/screen_product_placeholder_gen.h"
#include "screens/screen_product_settings_gen.h"
#include "screens/screen_settings_gen.h"
#include "screens/screen_settings_list_gen.h"
#include "screens/screen_stopwatch_gen.h"
#include "screens/screen_tile_activity_gen.h"
#include "screens/screen_tile_full_gen.h"
#include "screens/screen_tile_heart_rate_gen.h"
#include "screens/screen_tile_system_gen.h"
#include "screens/screen_watchface_gen.h"
#include "screens/screen_watchface_mark_gen.h"
#include "screens/screen_watchface_simple_gen.h"
#include "screens/screen_watchface_stack_gen.h"
#include "screens/screen_weather_current_gen.h"
#include "screens/screen_weather_daily_gen.h"
#include "screens/screen_weather_host_gen.h"
#include "screens/screen_weather_hourly_gen.h"
#include "screens/screen_weather_indices_gen.h"
#include "screens/screen_weather_sun_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*WRISTFLOW_UI_GEN_H*/