/**
 * @file wristflow_ui_gen.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "wristflow_ui_gen.h"

#if defined(LV_USE_XML) && LV_USE_XML
#endif /* LV_USE_XML */

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void check_font(lv_font_t ** font, const char * name);

/**********************
 *  STATIC VARIABLES
 **********************/

static uint32_t wristflow_ui_target = WRISTFLOW_UI_TARGET_ALL;

/*----------------
 * Translations
 *----------------*/

/**********************
 *  GLOBAL VARIABLES
 **********************/

/*--------------------
 *  Permanent screens
 *-------------------*/

/*----------------
 * Fonts
 *----------------*/

lv_font_t * compass_32;
extern lv_font_t compass_32_data;
lv_font_t * aod_preview_48;
extern lv_font_t aod_preview_48_data;
lv_font_t * aod_preview_32;
extern lv_font_t aod_preview_32_data;
lv_font_t * aod_preview_14;
extern lv_font_t aod_preview_14_data;
lv_font_t * notification_22;
extern lv_font_t notification_22_data;
lv_font_t * body_20;
extern lv_font_t body_20_data;
lv_font_t * title_24;
extern lv_font_t title_24_data;
lv_font_t * metric_56;
extern lv_font_t metric_56_data;
lv_font_t * guide_40;
extern lv_font_t guide_40_data;
lv_font_t * clock_80;
extern lv_font_t clock_80_data;
lv_font_t * value_36;
extern lv_font_t value_36_data;
lv_font_t * icons_44;
extern lv_font_t icons_44_data;
lv_font_t * icons_20;
extern lv_font_t icons_20_data;
lv_font_t * icons_34;
extern lv_font_t icons_34_data;
lv_font_t * display_216;
extern lv_font_t display_216_data;
lv_font_t * display_104;
extern lv_font_t display_104_data;
lv_font_t * display_outline_216;
extern lv_font_t display_outline_216_data;
lv_font_t * display_outline_80;
extern lv_font_t display_outline_80_data;

/*----------------
 * Images
 *----------------*/

/* Targets: any */
const void * breathing_icon = NULL;
extern const void * breathing_icon_data;
const void * compass_icon = NULL;
extern const void * compass_icon_data;
const void * compass_gesture_path = NULL;
extern const void * compass_gesture_path_data;
const void * control_dnd = NULL;
extern const void * control_dnd_data;
const void * control_silent = NULL;
extern const void * control_silent_data;
const void * control_wrist = NULL;
extern const void * control_wrist_data;
const void * control_settings = NULL;
extern const void * control_settings_data;
const void * control_flashlight = NULL;
extern const void * control_flashlight_data;
const void * control_phone = NULL;
extern const void * control_phone_data;
const void * control_drain = NULL;
extern const void * control_drain_data;
const void * control_battery = NULL;
extern const void * control_battery_data;
const void * control_awake = NULL;
extern const void * control_awake_data;
const void * weather_sun_track = NULL;
extern const void * weather_sun_track_data;
const void * weather_icon_sun_48 = NULL;
extern const void * weather_icon_sun_48_data;
const void * weather_icon_sun_32 = NULL;
extern const void * weather_icon_sun_32_data;
const void * weather_icon_part_48 = NULL;
extern const void * weather_icon_part_48_data;
const void * weather_icon_part_32 = NULL;
extern const void * weather_icon_part_32_data;
const void * weather_icon_cloud_48 = NULL;
extern const void * weather_icon_cloud_48_data;
const void * weather_icon_cloud_32 = NULL;
extern const void * weather_icon_cloud_32_data;
const void * weather_icon_rain_48 = NULL;
extern const void * weather_icon_rain_48_data;
const void * weather_icon_rain_32 = NULL;
extern const void * weather_icon_rain_32_data;
const void * weather_icon_storm_48 = NULL;
extern const void * weather_icon_storm_48_data;
const void * weather_icon_storm_32 = NULL;
extern const void * weather_icon_storm_32_data;
const void * weather_icon_snow_48 = NULL;
extern const void * weather_icon_snow_48_data;
const void * weather_icon_snow_32 = NULL;
extern const void * weather_icon_snow_32_data;
const void * weather_icon_fog_48 = NULL;
extern const void * weather_icon_fog_48_data;
const void * weather_icon_fog_32 = NULL;
extern const void * weather_icon_fog_32_data;
const void * countdown_dial = NULL;
extern const void * countdown_dial_data;
const void * countdown_dial_pressed = NULL;
extern const void * countdown_dial_pressed_data;
const void * breathing_ripple = NULL;
extern const void * breathing_ripple_data;
const void * charging_bolt = NULL;
extern const void * charging_bolt_data;
const void * charging_bolt_fault = NULL;
extern const void * charging_bolt_fault_data;
const void * flashlight_hint_chevron = NULL;
extern const void * flashlight_hint_chevron_data;
const void * card_icon_heart_rate = NULL;
extern const void * card_icon_heart_rate_data;
const void * card_icon_heart_rate_white = NULL;
extern const void * card_icon_heart_rate_white_data;
const void * card_icon_battery = NULL;
extern const void * card_icon_battery_data;
const void * card_icon_battery_white = NULL;
extern const void * card_icon_battery_white_data;
const void * card_icon_blood_oxygen = NULL;
extern const void * card_icon_blood_oxygen_data;
const void * card_icon_blood_oxygen_white = NULL;
extern const void * card_icon_blood_oxygen_white_data;
const void * card_icon_stress = NULL;
extern const void * card_icon_stress_data;
const void * card_icon_stress_white = NULL;
extern const void * card_icon_stress_white_data;
const void * card_icon_steps = NULL;
extern const void * card_icon_steps_data;
const void * card_icon_steps_white = NULL;
extern const void * card_icon_steps_white_data;
const void * card_icon_standing = NULL;
extern const void * card_icon_standing_data;
const void * card_icon_standing_white = NULL;
extern const void * card_icon_standing_white_data;
const void * card_icon_calories = NULL;
extern const void * card_icon_calories_data;
const void * card_icon_calories_white = NULL;
extern const void * card_icon_calories_white_data;
const void * card_icon_active_minutes = NULL;
extern const void * card_icon_active_minutes_data;
const void * card_icon_active_minutes_white = NULL;
extern const void * card_icon_active_minutes_white_data;
const void * card_icon_weather = NULL;
extern const void * card_icon_weather_data;
const void * card_icon_weather_white = NULL;
extern const void * card_icon_weather_white_data;
const void * card_icon_countdown = NULL;
extern const void * card_icon_countdown_data;
const void * card_icon_countdown_white = NULL;
extern const void * card_icon_countdown_white_data;
const void * card_icon_breathing = NULL;
extern const void * card_icon_breathing_data;
const void * card_icon_breathing_white = NULL;
extern const void * card_icon_breathing_white_data;
const void * card_icon_sleep = NULL;
extern const void * card_icon_sleep_data;
const void * card_icon_sleep_white = NULL;
extern const void * card_icon_sleep_white_data;
const void * card_icon_alarm = NULL;
extern const void * card_icon_alarm_data;
const void * card_icon_alarm_white = NULL;
extern const void * card_icon_alarm_white_data;
const void * card_icon_heart_rate_28 = NULL;
extern const void * card_icon_heart_rate_28_data;
const void * card_icon_heart_rate_white_28 = NULL;
extern const void * card_icon_heart_rate_white_28_data;
const void * card_icon_battery_28 = NULL;
extern const void * card_icon_battery_28_data;
const void * card_icon_battery_white_28 = NULL;
extern const void * card_icon_battery_white_28_data;
const void * card_icon_blood_oxygen_28 = NULL;
extern const void * card_icon_blood_oxygen_28_data;
const void * card_icon_blood_oxygen_white_28 = NULL;
extern const void * card_icon_blood_oxygen_white_28_data;
const void * card_icon_stress_28 = NULL;
extern const void * card_icon_stress_28_data;
const void * card_icon_stress_white_28 = NULL;
extern const void * card_icon_stress_white_28_data;
const void * card_icon_steps_28 = NULL;
extern const void * card_icon_steps_28_data;
const void * card_icon_steps_white_28 = NULL;
extern const void * card_icon_steps_white_28_data;
const void * card_icon_standing_28 = NULL;
extern const void * card_icon_standing_28_data;
const void * card_icon_standing_white_28 = NULL;
extern const void * card_icon_standing_white_28_data;
const void * card_icon_calories_28 = NULL;
extern const void * card_icon_calories_28_data;
const void * card_icon_calories_white_28 = NULL;
extern const void * card_icon_calories_white_28_data;
const void * card_icon_active_minutes_28 = NULL;
extern const void * card_icon_active_minutes_28_data;
const void * card_icon_active_minutes_white_28 = NULL;
extern const void * card_icon_active_minutes_white_28_data;
const void * card_icon_weather_28 = NULL;
extern const void * card_icon_weather_28_data;
const void * card_icon_weather_white_28 = NULL;
extern const void * card_icon_weather_white_28_data;
const void * card_icon_countdown_28 = NULL;
extern const void * card_icon_countdown_28_data;
const void * card_icon_countdown_white_28 = NULL;
extern const void * card_icon_countdown_white_28_data;
const void * card_icon_breathing_28 = NULL;
extern const void * card_icon_breathing_28_data;
const void * card_icon_breathing_white_28 = NULL;
extern const void * card_icon_breathing_white_28_data;
const void * card_icon_sleep_28 = NULL;
extern const void * card_icon_sleep_28_data;
const void * card_icon_sleep_white_28 = NULL;
extern const void * card_icon_sleep_white_28_data;
const void * card_icon_alarm_28 = NULL;
extern const void * card_icon_alarm_28_data;
const void * card_icon_alarm_white_28 = NULL;
extern const void * card_icon_alarm_white_28_data;
const void * menu_activity_56 = NULL;
extern const void * menu_activity_56_data;
const void * menu_activity_56_pressed = NULL;
extern const void * menu_activity_56_pressed_data;
const void * menu_activity_88 = NULL;
extern const void * menu_activity_88_data;
const void * menu_activity_88_pressed = NULL;
extern const void * menu_activity_88_pressed_data;
const void * menu_alarm_56 = NULL;
extern const void * menu_alarm_56_data;
const void * menu_alarm_56_pressed = NULL;
extern const void * menu_alarm_56_pressed_data;
const void * menu_alarm_88 = NULL;
extern const void * menu_alarm_88_data;
const void * menu_alarm_88_pressed = NULL;
extern const void * menu_alarm_88_pressed_data;
const void * menu_blood_oxygen_56 = NULL;
extern const void * menu_blood_oxygen_56_data;
const void * menu_blood_oxygen_56_pressed = NULL;
extern const void * menu_blood_oxygen_56_pressed_data;
const void * menu_blood_oxygen_88 = NULL;
extern const void * menu_blood_oxygen_88_data;
const void * menu_blood_oxygen_88_pressed = NULL;
extern const void * menu_blood_oxygen_88_pressed_data;
const void * menu_breathing_56 = NULL;
extern const void * menu_breathing_56_data;
const void * menu_breathing_56_pressed = NULL;
extern const void * menu_breathing_56_pressed_data;
const void * menu_breathing_88 = NULL;
extern const void * menu_breathing_88_data;
const void * menu_breathing_88_pressed = NULL;
extern const void * menu_breathing_88_pressed_data;
const void * menu_compass_56 = NULL;
extern const void * menu_compass_56_data;
const void * menu_compass_56_pressed = NULL;
extern const void * menu_compass_56_pressed_data;
const void * menu_compass_88 = NULL;
extern const void * menu_compass_88_data;
const void * menu_compass_88_pressed = NULL;
extern const void * menu_compass_88_pressed_data;
const void * menu_countdown_56 = NULL;
extern const void * menu_countdown_56_data;
const void * menu_countdown_56_pressed = NULL;
extern const void * menu_countdown_56_pressed_data;
const void * menu_countdown_88 = NULL;
extern const void * menu_countdown_88_data;
const void * menu_countdown_88_pressed = NULL;
extern const void * menu_countdown_88_pressed_data;
const void * menu_flashlight_56 = NULL;
extern const void * menu_flashlight_56_data;
const void * menu_flashlight_56_pressed = NULL;
extern const void * menu_flashlight_56_pressed_data;
const void * menu_flashlight_88 = NULL;
extern const void * menu_flashlight_88_data;
const void * menu_flashlight_88_pressed = NULL;
extern const void * menu_flashlight_88_pressed_data;
const void * menu_game_2048_56 = NULL;
extern const void * menu_game_2048_56_data;
const void * menu_game_2048_56_pressed = NULL;
extern const void * menu_game_2048_56_pressed_data;
const void * menu_game_2048_88 = NULL;
extern const void * menu_game_2048_88_data;
const void * menu_game_2048_88_pressed = NULL;
extern const void * menu_game_2048_88_pressed_data;
const void * menu_heart_rate_56 = NULL;
extern const void * menu_heart_rate_56_data;
const void * menu_heart_rate_56_pressed = NULL;
extern const void * menu_heart_rate_56_pressed_data;
const void * menu_heart_rate_88 = NULL;
extern const void * menu_heart_rate_88_data;
const void * menu_heart_rate_88_pressed = NULL;
extern const void * menu_heart_rate_88_pressed_data;
const void * settings_watchfaces_56 = NULL;
extern const void * settings_watchfaces_56_data;
const void * settings_watchfaces_56_pressed = NULL;
extern const void * settings_watchfaces_56_pressed_data;
const void * settings_display_56 = NULL;
extern const void * settings_display_56_data;
const void * settings_display_56_pressed = NULL;
extern const void * settings_display_56_pressed_data;
const void * settings_sound_56 = NULL;
extern const void * settings_sound_56_data;
const void * settings_sound_56_pressed = NULL;
extern const void * settings_sound_56_pressed_data;
const void * settings_dnd_56 = NULL;
extern const void * settings_dnd_56_data;
const void * settings_dnd_56_pressed = NULL;
extern const void * settings_dnd_56_pressed_data;
const void * settings_notifications_56 = NULL;
extern const void * settings_notifications_56_data;
const void * settings_notifications_56_pressed = NULL;
extern const void * settings_notifications_56_pressed_data;
const void * settings_layout_56 = NULL;
extern const void * settings_layout_56_data;
const void * settings_layout_56_pressed = NULL;
extern const void * settings_layout_56_pressed_data;
const void * settings_battery_56 = NULL;
extern const void * settings_battery_56_data;
const void * settings_battery_56_pressed = NULL;
extern const void * settings_battery_56_pressed_data;
const void * settings_system_56 = NULL;
extern const void * settings_system_56_data;
const void * settings_system_56_pressed = NULL;
extern const void * settings_system_56_pressed_data;
const void * settings_about_56 = NULL;
extern const void * settings_about_56_data;
const void * settings_about_56_pressed = NULL;
extern const void * settings_about_56_pressed_data;
const void * menu_settings_56 = NULL;
extern const void * menu_settings_56_data;
const void * menu_settings_56_pressed = NULL;
extern const void * menu_settings_56_pressed_data;
const void * menu_settings_88 = NULL;
extern const void * menu_settings_88_data;
const void * menu_settings_88_pressed = NULL;
extern const void * menu_settings_88_pressed_data;
const void * menu_sleep_56 = NULL;
extern const void * menu_sleep_56_data;
const void * menu_sleep_56_pressed = NULL;
extern const void * menu_sleep_56_pressed_data;
const void * menu_sleep_88 = NULL;
extern const void * menu_sleep_88_data;
const void * menu_sleep_88_pressed = NULL;
extern const void * menu_sleep_88_pressed_data;
const void * menu_stopwatch_56 = NULL;
extern const void * menu_stopwatch_56_data;
const void * menu_stopwatch_56_pressed = NULL;
extern const void * menu_stopwatch_56_pressed_data;
const void * menu_stopwatch_88 = NULL;
extern const void * menu_stopwatch_88_data;
const void * menu_stopwatch_88_pressed = NULL;
extern const void * menu_stopwatch_88_pressed_data;
const void * menu_stress_56 = NULL;
extern const void * menu_stress_56_data;
const void * menu_stress_56_pressed = NULL;
extern const void * menu_stress_56_pressed_data;
const void * menu_stress_88 = NULL;
extern const void * menu_stress_88_data;
const void * menu_stress_88_pressed = NULL;
extern const void * menu_stress_88_pressed_data;
const void * menu_weather_56 = NULL;
extern const void * menu_weather_56_data;
const void * menu_weather_56_pressed = NULL;
extern const void * menu_weather_56_pressed_data;
const void * menu_weather_88 = NULL;
extern const void * menu_weather_88_data;
const void * menu_weather_88_pressed = NULL;
extern const void * menu_weather_88_pressed_data;

/*----------------
 * Global styles
 *----------------*/

lv_style_t screen_base;
lv_style_t card_base;
lv_style_t text_title;
lv_style_t text_secondary;
lv_style_t text_muted;

/*----------------
 * Subjects
 *----------------*/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void wristflow_ui_init_gen(const char * asset_path)
{
    /* When running from the editor the theme set from the XML should overwrite this */
#if !defined(LV_EDITOR_PREVIEW)
#if LV_USE_THEME_SIMPLE
    lv_display_t * disp = lv_display_get_default();
    lv_theme_t * th = lv_theme_simple_init(disp);
    lv_display_set_theme(disp, th);
#else
    LV_LOG_WARN("Simple theme is selected in project.xml but LV_USE_THEME_SIMPLE is disabled");
#endif
#endif /*LV_EDITOR_PREVIEW*/


    /*----------------
     * Fonts
     *----------------*/

    /* Targets: any */

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        if (!compass_32) {
            /* compass_32 */
            /* get font 'compass_32' from a C array */
            compass_32 = &compass_32_data;

        }
        if (!aod_preview_48) {
            /* aod_preview_48 */
            /* get font 'aod_preview_48' from a C array */
            aod_preview_48 = &aod_preview_48_data;

        }
        if (!aod_preview_32) {
            /* aod_preview_32 */
            /* get font 'aod_preview_32' from a C array */
            aod_preview_32 = &aod_preview_32_data;

        }
        if (!aod_preview_14) {
            /* aod_preview_14 */
            /* get font 'aod_preview_14' from a C array */
            aod_preview_14 = &aod_preview_14_data;

        }
        if (!notification_22) {
            /* notification_22 */
            /* get font 'notification_22' from a C array */
            notification_22 = &notification_22_data;

        }
        if (!body_20) {
            /* body_20 */
            /* get font 'body_20' from a C array */
            body_20 = &body_20_data;

        }
        if (!title_24) {
            /* title_24 */
            /* get font 'title_24' from a C array */
            title_24 = &title_24_data;

        }
        if (!metric_56) {
            /* metric_56 */
            /* get font 'metric_56' from a C array */
            metric_56 = &metric_56_data;

        }
        if (!guide_40) {
            /* guide_40 */
            /* get font 'guide_40' from a C array */
            guide_40 = &guide_40_data;

        }
        if (!clock_80) {
            /* clock_80 */
            /* get font 'clock_80' from a C array */
            clock_80 = &clock_80_data;

        }
        if (!value_36) {
            /* value_36 */
            /* get font 'value_36' from a C array */
            value_36 = &value_36_data;

        }
        if (!icons_44) {
            /* icons_44 */
            /* get font 'icons_44' from a C array */
            icons_44 = &icons_44_data;

        }
        if (!icons_20) {
            /* icons_20 */
            /* get font 'icons_20' from a C array */
            icons_20 = &icons_20_data;

        }
        if (!icons_34) {
            /* icons_34 */
            /* get font 'icons_34' from a C array */
            icons_34 = &icons_34_data;

        }
        if (!display_216) {
            /* display_216 */
            /* get font 'display_216' from a C array */
            display_216 = &display_216_data;

        }
        if (!display_104) {
            /* display_104 */
            /* get font 'display_104' from a C array */
            display_104 = &display_104_data;

        }
        if (!display_outline_216) {
            /* display_outline_216 */
            /* get font 'display_outline_216' from a C array */
            display_outline_216 = &display_outline_216_data;

        }
        if (!display_outline_80) {
            /* display_outline_80 */
            /* get font 'display_outline_80' from a C array */
            display_outline_80 = &display_outline_80_data;

        }
    }
    #endif

    /*----------------
     * Images
     *----------------*/

    /* Targets: any */
    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        /* breathing_icon */
        if (!breathing_icon) {
            breathing_icon = &breathing_icon_data;
        }
        /* compass_icon */
        if (!compass_icon) {
            compass_icon = &compass_icon_data;
        }
        /* compass_gesture_path */
        if (!compass_gesture_path) {
            compass_gesture_path = &compass_gesture_path_data;
        }
        /* control_dnd */
        if (!control_dnd) {
            control_dnd = &control_dnd_data;
        }
        /* control_silent */
        if (!control_silent) {
            control_silent = &control_silent_data;
        }
        /* control_wrist */
        if (!control_wrist) {
            control_wrist = &control_wrist_data;
        }
        /* control_settings */
        if (!control_settings) {
            control_settings = &control_settings_data;
        }
        /* control_flashlight */
        if (!control_flashlight) {
            control_flashlight = &control_flashlight_data;
        }
        /* control_phone */
        if (!control_phone) {
            control_phone = &control_phone_data;
        }
        /* control_drain */
        if (!control_drain) {
            control_drain = &control_drain_data;
        }
        /* control_battery */
        if (!control_battery) {
            control_battery = &control_battery_data;
        }
        /* control_awake */
        if (!control_awake) {
            control_awake = &control_awake_data;
        }
        /* weather_sun_track */
        if (!weather_sun_track) {
            weather_sun_track = &weather_sun_track_data;
        }
        /* weather_icon_sun_48 */
        if (!weather_icon_sun_48) {
            weather_icon_sun_48 = &weather_icon_sun_48_data;
        }
        /* weather_icon_sun_32 */
        if (!weather_icon_sun_32) {
            weather_icon_sun_32 = &weather_icon_sun_32_data;
        }
        /* weather_icon_part_48 */
        if (!weather_icon_part_48) {
            weather_icon_part_48 = &weather_icon_part_48_data;
        }
        /* weather_icon_part_32 */
        if (!weather_icon_part_32) {
            weather_icon_part_32 = &weather_icon_part_32_data;
        }
        /* weather_icon_cloud_48 */
        if (!weather_icon_cloud_48) {
            weather_icon_cloud_48 = &weather_icon_cloud_48_data;
        }
        /* weather_icon_cloud_32 */
        if (!weather_icon_cloud_32) {
            weather_icon_cloud_32 = &weather_icon_cloud_32_data;
        }
        /* weather_icon_rain_48 */
        if (!weather_icon_rain_48) {
            weather_icon_rain_48 = &weather_icon_rain_48_data;
        }
        /* weather_icon_rain_32 */
        if (!weather_icon_rain_32) {
            weather_icon_rain_32 = &weather_icon_rain_32_data;
        }
        /* weather_icon_storm_48 */
        if (!weather_icon_storm_48) {
            weather_icon_storm_48 = &weather_icon_storm_48_data;
        }
        /* weather_icon_storm_32 */
        if (!weather_icon_storm_32) {
            weather_icon_storm_32 = &weather_icon_storm_32_data;
        }
        /* weather_icon_snow_48 */
        if (!weather_icon_snow_48) {
            weather_icon_snow_48 = &weather_icon_snow_48_data;
        }
        /* weather_icon_snow_32 */
        if (!weather_icon_snow_32) {
            weather_icon_snow_32 = &weather_icon_snow_32_data;
        }
        /* weather_icon_fog_48 */
        if (!weather_icon_fog_48) {
            weather_icon_fog_48 = &weather_icon_fog_48_data;
        }
        /* weather_icon_fog_32 */
        if (!weather_icon_fog_32) {
            weather_icon_fog_32 = &weather_icon_fog_32_data;
        }
        /* countdown_dial */
        if (!countdown_dial) {
            countdown_dial = &countdown_dial_data;
        }
        /* countdown_dial_pressed */
        if (!countdown_dial_pressed) {
            countdown_dial_pressed = &countdown_dial_pressed_data;
        }
        /* breathing_ripple */
        if (!breathing_ripple) {
            breathing_ripple = &breathing_ripple_data;
        }
        /* charging_bolt */
        if (!charging_bolt) {
            charging_bolt = &charging_bolt_data;
        }
        /* charging_bolt_fault */
        if (!charging_bolt_fault) {
            charging_bolt_fault = &charging_bolt_fault_data;
        }
        /* flashlight_hint_chevron */
        if (!flashlight_hint_chevron) {
            flashlight_hint_chevron = &flashlight_hint_chevron_data;
        }
        /* card_icon_heart_rate */
        if (!card_icon_heart_rate) {
            card_icon_heart_rate = &card_icon_heart_rate_data;
        }
        /* card_icon_heart_rate_white */
        if (!card_icon_heart_rate_white) {
            card_icon_heart_rate_white = &card_icon_heart_rate_white_data;
        }
        /* card_icon_battery */
        if (!card_icon_battery) {
            card_icon_battery = &card_icon_battery_data;
        }
        /* card_icon_battery_white */
        if (!card_icon_battery_white) {
            card_icon_battery_white = &card_icon_battery_white_data;
        }
        /* card_icon_blood_oxygen */
        if (!card_icon_blood_oxygen) {
            card_icon_blood_oxygen = &card_icon_blood_oxygen_data;
        }
        /* card_icon_blood_oxygen_white */
        if (!card_icon_blood_oxygen_white) {
            card_icon_blood_oxygen_white = &card_icon_blood_oxygen_white_data;
        }
        /* card_icon_stress */
        if (!card_icon_stress) {
            card_icon_stress = &card_icon_stress_data;
        }
        /* card_icon_stress_white */
        if (!card_icon_stress_white) {
            card_icon_stress_white = &card_icon_stress_white_data;
        }
        /* card_icon_steps */
        if (!card_icon_steps) {
            card_icon_steps = &card_icon_steps_data;
        }
        /* card_icon_steps_white */
        if (!card_icon_steps_white) {
            card_icon_steps_white = &card_icon_steps_white_data;
        }
        /* card_icon_standing */
        if (!card_icon_standing) {
            card_icon_standing = &card_icon_standing_data;
        }
        /* card_icon_standing_white */
        if (!card_icon_standing_white) {
            card_icon_standing_white = &card_icon_standing_white_data;
        }
        /* card_icon_calories */
        if (!card_icon_calories) {
            card_icon_calories = &card_icon_calories_data;
        }
        /* card_icon_calories_white */
        if (!card_icon_calories_white) {
            card_icon_calories_white = &card_icon_calories_white_data;
        }
        /* card_icon_active_minutes */
        if (!card_icon_active_minutes) {
            card_icon_active_minutes = &card_icon_active_minutes_data;
        }
        /* card_icon_active_minutes_white */
        if (!card_icon_active_minutes_white) {
            card_icon_active_minutes_white = &card_icon_active_minutes_white_data;
        }
        /* card_icon_weather */
        if (!card_icon_weather) {
            card_icon_weather = &card_icon_weather_data;
        }
        /* card_icon_weather_white */
        if (!card_icon_weather_white) {
            card_icon_weather_white = &card_icon_weather_white_data;
        }
        /* card_icon_countdown */
        if (!card_icon_countdown) {
            card_icon_countdown = &card_icon_countdown_data;
        }
        /* card_icon_countdown_white */
        if (!card_icon_countdown_white) {
            card_icon_countdown_white = &card_icon_countdown_white_data;
        }
        /* card_icon_breathing */
        if (!card_icon_breathing) {
            card_icon_breathing = &card_icon_breathing_data;
        }
        /* card_icon_breathing_white */
        if (!card_icon_breathing_white) {
            card_icon_breathing_white = &card_icon_breathing_white_data;
        }
        /* card_icon_sleep */
        if (!card_icon_sleep) {
            card_icon_sleep = &card_icon_sleep_data;
        }
        /* card_icon_sleep_white */
        if (!card_icon_sleep_white) {
            card_icon_sleep_white = &card_icon_sleep_white_data;
        }
        /* card_icon_alarm */
        if (!card_icon_alarm) {
            card_icon_alarm = &card_icon_alarm_data;
        }
        /* card_icon_alarm_white */
        if (!card_icon_alarm_white) {
            card_icon_alarm_white = &card_icon_alarm_white_data;
        }
        /* card_icon_heart_rate_28 */
        if (!card_icon_heart_rate_28) {
            card_icon_heart_rate_28 = &card_icon_heart_rate_28_data;
        }
        /* card_icon_heart_rate_white_28 */
        if (!card_icon_heart_rate_white_28) {
            card_icon_heart_rate_white_28 = &card_icon_heart_rate_white_28_data;
        }
        /* card_icon_battery_28 */
        if (!card_icon_battery_28) {
            card_icon_battery_28 = &card_icon_battery_28_data;
        }
        /* card_icon_battery_white_28 */
        if (!card_icon_battery_white_28) {
            card_icon_battery_white_28 = &card_icon_battery_white_28_data;
        }
        /* card_icon_blood_oxygen_28 */
        if (!card_icon_blood_oxygen_28) {
            card_icon_blood_oxygen_28 = &card_icon_blood_oxygen_28_data;
        }
        /* card_icon_blood_oxygen_white_28 */
        if (!card_icon_blood_oxygen_white_28) {
            card_icon_blood_oxygen_white_28 = &card_icon_blood_oxygen_white_28_data;
        }
        /* card_icon_stress_28 */
        if (!card_icon_stress_28) {
            card_icon_stress_28 = &card_icon_stress_28_data;
        }
        /* card_icon_stress_white_28 */
        if (!card_icon_stress_white_28) {
            card_icon_stress_white_28 = &card_icon_stress_white_28_data;
        }
        /* card_icon_steps_28 */
        if (!card_icon_steps_28) {
            card_icon_steps_28 = &card_icon_steps_28_data;
        }
        /* card_icon_steps_white_28 */
        if (!card_icon_steps_white_28) {
            card_icon_steps_white_28 = &card_icon_steps_white_28_data;
        }
        /* card_icon_standing_28 */
        if (!card_icon_standing_28) {
            card_icon_standing_28 = &card_icon_standing_28_data;
        }
        /* card_icon_standing_white_28 */
        if (!card_icon_standing_white_28) {
            card_icon_standing_white_28 = &card_icon_standing_white_28_data;
        }
        /* card_icon_calories_28 */
        if (!card_icon_calories_28) {
            card_icon_calories_28 = &card_icon_calories_28_data;
        }
        /* card_icon_calories_white_28 */
        if (!card_icon_calories_white_28) {
            card_icon_calories_white_28 = &card_icon_calories_white_28_data;
        }
        /* card_icon_active_minutes_28 */
        if (!card_icon_active_minutes_28) {
            card_icon_active_minutes_28 = &card_icon_active_minutes_28_data;
        }
        /* card_icon_active_minutes_white_28 */
        if (!card_icon_active_minutes_white_28) {
            card_icon_active_minutes_white_28 = &card_icon_active_minutes_white_28_data;
        }
        /* card_icon_weather_28 */
        if (!card_icon_weather_28) {
            card_icon_weather_28 = &card_icon_weather_28_data;
        }
        /* card_icon_weather_white_28 */
        if (!card_icon_weather_white_28) {
            card_icon_weather_white_28 = &card_icon_weather_white_28_data;
        }
        /* card_icon_countdown_28 */
        if (!card_icon_countdown_28) {
            card_icon_countdown_28 = &card_icon_countdown_28_data;
        }
        /* card_icon_countdown_white_28 */
        if (!card_icon_countdown_white_28) {
            card_icon_countdown_white_28 = &card_icon_countdown_white_28_data;
        }
        /* card_icon_breathing_28 */
        if (!card_icon_breathing_28) {
            card_icon_breathing_28 = &card_icon_breathing_28_data;
        }
        /* card_icon_breathing_white_28 */
        if (!card_icon_breathing_white_28) {
            card_icon_breathing_white_28 = &card_icon_breathing_white_28_data;
        }
        /* card_icon_sleep_28 */
        if (!card_icon_sleep_28) {
            card_icon_sleep_28 = &card_icon_sleep_28_data;
        }
        /* card_icon_sleep_white_28 */
        if (!card_icon_sleep_white_28) {
            card_icon_sleep_white_28 = &card_icon_sleep_white_28_data;
        }
        /* card_icon_alarm_28 */
        if (!card_icon_alarm_28) {
            card_icon_alarm_28 = &card_icon_alarm_28_data;
        }
        /* card_icon_alarm_white_28 */
        if (!card_icon_alarm_white_28) {
            card_icon_alarm_white_28 = &card_icon_alarm_white_28_data;
        }
        /* menu_activity_56 */
        if (!menu_activity_56) {
            menu_activity_56 = &menu_activity_56_data;
        }
        /* menu_activity_56_pressed */
        if (!menu_activity_56_pressed) {
            menu_activity_56_pressed = &menu_activity_56_pressed_data;
        }
        /* menu_activity_88 */
        if (!menu_activity_88) {
            menu_activity_88 = &menu_activity_88_data;
        }
        /* menu_activity_88_pressed */
        if (!menu_activity_88_pressed) {
            menu_activity_88_pressed = &menu_activity_88_pressed_data;
        }
        /* menu_alarm_56 */
        if (!menu_alarm_56) {
            menu_alarm_56 = &menu_alarm_56_data;
        }
        /* menu_alarm_56_pressed */
        if (!menu_alarm_56_pressed) {
            menu_alarm_56_pressed = &menu_alarm_56_pressed_data;
        }
        /* menu_alarm_88 */
        if (!menu_alarm_88) {
            menu_alarm_88 = &menu_alarm_88_data;
        }
        /* menu_alarm_88_pressed */
        if (!menu_alarm_88_pressed) {
            menu_alarm_88_pressed = &menu_alarm_88_pressed_data;
        }
        /* menu_blood_oxygen_56 */
        if (!menu_blood_oxygen_56) {
            menu_blood_oxygen_56 = &menu_blood_oxygen_56_data;
        }
        /* menu_blood_oxygen_56_pressed */
        if (!menu_blood_oxygen_56_pressed) {
            menu_blood_oxygen_56_pressed = &menu_blood_oxygen_56_pressed_data;
        }
        /* menu_blood_oxygen_88 */
        if (!menu_blood_oxygen_88) {
            menu_blood_oxygen_88 = &menu_blood_oxygen_88_data;
        }
        /* menu_blood_oxygen_88_pressed */
        if (!menu_blood_oxygen_88_pressed) {
            menu_blood_oxygen_88_pressed = &menu_blood_oxygen_88_pressed_data;
        }
        /* menu_breathing_56 */
        if (!menu_breathing_56) {
            menu_breathing_56 = &menu_breathing_56_data;
        }
        /* menu_breathing_56_pressed */
        if (!menu_breathing_56_pressed) {
            menu_breathing_56_pressed = &menu_breathing_56_pressed_data;
        }
        /* menu_breathing_88 */
        if (!menu_breathing_88) {
            menu_breathing_88 = &menu_breathing_88_data;
        }
        /* menu_breathing_88_pressed */
        if (!menu_breathing_88_pressed) {
            menu_breathing_88_pressed = &menu_breathing_88_pressed_data;
        }
        /* menu_compass_56 */
        if (!menu_compass_56) {
            menu_compass_56 = &menu_compass_56_data;
        }
        /* menu_compass_56_pressed */
        if (!menu_compass_56_pressed) {
            menu_compass_56_pressed = &menu_compass_56_pressed_data;
        }
        /* menu_compass_88 */
        if (!menu_compass_88) {
            menu_compass_88 = &menu_compass_88_data;
        }
        /* menu_compass_88_pressed */
        if (!menu_compass_88_pressed) {
            menu_compass_88_pressed = &menu_compass_88_pressed_data;
        }
        /* menu_countdown_56 */
        if (!menu_countdown_56) {
            menu_countdown_56 = &menu_countdown_56_data;
        }
        /* menu_countdown_56_pressed */
        if (!menu_countdown_56_pressed) {
            menu_countdown_56_pressed = &menu_countdown_56_pressed_data;
        }
        /* menu_countdown_88 */
        if (!menu_countdown_88) {
            menu_countdown_88 = &menu_countdown_88_data;
        }
        /* menu_countdown_88_pressed */
        if (!menu_countdown_88_pressed) {
            menu_countdown_88_pressed = &menu_countdown_88_pressed_data;
        }
        /* menu_flashlight_56 */
        if (!menu_flashlight_56) {
            menu_flashlight_56 = &menu_flashlight_56_data;
        }
        /* menu_flashlight_56_pressed */
        if (!menu_flashlight_56_pressed) {
            menu_flashlight_56_pressed = &menu_flashlight_56_pressed_data;
        }
        /* menu_flashlight_88 */
        if (!menu_flashlight_88) {
            menu_flashlight_88 = &menu_flashlight_88_data;
        }
        /* menu_flashlight_88_pressed */
        if (!menu_flashlight_88_pressed) {
            menu_flashlight_88_pressed = &menu_flashlight_88_pressed_data;
        }
        /* menu_game_2048_56 */
        if (!menu_game_2048_56) {
            menu_game_2048_56 = &menu_game_2048_56_data;
        }
        /* menu_game_2048_56_pressed */
        if (!menu_game_2048_56_pressed) {
            menu_game_2048_56_pressed = &menu_game_2048_56_pressed_data;
        }
        /* menu_game_2048_88 */
        if (!menu_game_2048_88) {
            menu_game_2048_88 = &menu_game_2048_88_data;
        }
        /* menu_game_2048_88_pressed */
        if (!menu_game_2048_88_pressed) {
            menu_game_2048_88_pressed = &menu_game_2048_88_pressed_data;
        }
        /* menu_heart_rate_56 */
        if (!menu_heart_rate_56) {
            menu_heart_rate_56 = &menu_heart_rate_56_data;
        }
        /* menu_heart_rate_56_pressed */
        if (!menu_heart_rate_56_pressed) {
            menu_heart_rate_56_pressed = &menu_heart_rate_56_pressed_data;
        }
        /* menu_heart_rate_88 */
        if (!menu_heart_rate_88) {
            menu_heart_rate_88 = &menu_heart_rate_88_data;
        }
        /* menu_heart_rate_88_pressed */
        if (!menu_heart_rate_88_pressed) {
            menu_heart_rate_88_pressed = &menu_heart_rate_88_pressed_data;
        }
        /* settings_watchfaces_56 */
        if (!settings_watchfaces_56) {
            settings_watchfaces_56 = &settings_watchfaces_56_data;
        }
        /* settings_watchfaces_56_pressed */
        if (!settings_watchfaces_56_pressed) {
            settings_watchfaces_56_pressed = &settings_watchfaces_56_pressed_data;
        }
        /* settings_display_56 */
        if (!settings_display_56) {
            settings_display_56 = &settings_display_56_data;
        }
        /* settings_display_56_pressed */
        if (!settings_display_56_pressed) {
            settings_display_56_pressed = &settings_display_56_pressed_data;
        }
        /* settings_sound_56 */
        if (!settings_sound_56) {
            settings_sound_56 = &settings_sound_56_data;
        }
        /* settings_sound_56_pressed */
        if (!settings_sound_56_pressed) {
            settings_sound_56_pressed = &settings_sound_56_pressed_data;
        }
        /* settings_dnd_56 */
        if (!settings_dnd_56) {
            settings_dnd_56 = &settings_dnd_56_data;
        }
        /* settings_dnd_56_pressed */
        if (!settings_dnd_56_pressed) {
            settings_dnd_56_pressed = &settings_dnd_56_pressed_data;
        }
        /* settings_notifications_56 */
        if (!settings_notifications_56) {
            settings_notifications_56 = &settings_notifications_56_data;
        }
        /* settings_notifications_56_pressed */
        if (!settings_notifications_56_pressed) {
            settings_notifications_56_pressed = &settings_notifications_56_pressed_data;
        }
        /* settings_layout_56 */
        if (!settings_layout_56) {
            settings_layout_56 = &settings_layout_56_data;
        }
        /* settings_layout_56_pressed */
        if (!settings_layout_56_pressed) {
            settings_layout_56_pressed = &settings_layout_56_pressed_data;
        }
        /* settings_battery_56 */
        if (!settings_battery_56) {
            settings_battery_56 = &settings_battery_56_data;
        }
        /* settings_battery_56_pressed */
        if (!settings_battery_56_pressed) {
            settings_battery_56_pressed = &settings_battery_56_pressed_data;
        }
        /* settings_system_56 */
        if (!settings_system_56) {
            settings_system_56 = &settings_system_56_data;
        }
        /* settings_system_56_pressed */
        if (!settings_system_56_pressed) {
            settings_system_56_pressed = &settings_system_56_pressed_data;
        }
        /* settings_about_56 */
        if (!settings_about_56) {
            settings_about_56 = &settings_about_56_data;
        }
        /* settings_about_56_pressed */
        if (!settings_about_56_pressed) {
            settings_about_56_pressed = &settings_about_56_pressed_data;
        }
        /* menu_settings_56 */
        if (!menu_settings_56) {
            menu_settings_56 = &menu_settings_56_data;
        }
        /* menu_settings_56_pressed */
        if (!menu_settings_56_pressed) {
            menu_settings_56_pressed = &menu_settings_56_pressed_data;
        }
        /* menu_settings_88 */
        if (!menu_settings_88) {
            menu_settings_88 = &menu_settings_88_data;
        }
        /* menu_settings_88_pressed */
        if (!menu_settings_88_pressed) {
            menu_settings_88_pressed = &menu_settings_88_pressed_data;
        }
        /* menu_sleep_56 */
        if (!menu_sleep_56) {
            menu_sleep_56 = &menu_sleep_56_data;
        }
        /* menu_sleep_56_pressed */
        if (!menu_sleep_56_pressed) {
            menu_sleep_56_pressed = &menu_sleep_56_pressed_data;
        }
        /* menu_sleep_88 */
        if (!menu_sleep_88) {
            menu_sleep_88 = &menu_sleep_88_data;
        }
        /* menu_sleep_88_pressed */
        if (!menu_sleep_88_pressed) {
            menu_sleep_88_pressed = &menu_sleep_88_pressed_data;
        }
        /* menu_stopwatch_56 */
        if (!menu_stopwatch_56) {
            menu_stopwatch_56 = &menu_stopwatch_56_data;
        }
        /* menu_stopwatch_56_pressed */
        if (!menu_stopwatch_56_pressed) {
            menu_stopwatch_56_pressed = &menu_stopwatch_56_pressed_data;
        }
        /* menu_stopwatch_88 */
        if (!menu_stopwatch_88) {
            menu_stopwatch_88 = &menu_stopwatch_88_data;
        }
        /* menu_stopwatch_88_pressed */
        if (!menu_stopwatch_88_pressed) {
            menu_stopwatch_88_pressed = &menu_stopwatch_88_pressed_data;
        }
        /* menu_stress_56 */
        if (!menu_stress_56) {
            menu_stress_56 = &menu_stress_56_data;
        }
        /* menu_stress_56_pressed */
        if (!menu_stress_56_pressed) {
            menu_stress_56_pressed = &menu_stress_56_pressed_data;
        }
        /* menu_stress_88 */
        if (!menu_stress_88) {
            menu_stress_88 = &menu_stress_88_data;
        }
        /* menu_stress_88_pressed */
        if (!menu_stress_88_pressed) {
            menu_stress_88_pressed = &menu_stress_88_pressed_data;
        }
        /* menu_weather_56 */
        if (!menu_weather_56) {
            menu_weather_56 = &menu_weather_56_data;
        }
        /* menu_weather_56_pressed */
        if (!menu_weather_56_pressed) {
            menu_weather_56_pressed = &menu_weather_56_pressed_data;
        }
        /* menu_weather_88 */
        if (!menu_weather_88) {
            menu_weather_88 = &menu_weather_88_data;
        }
        /* menu_weather_88_pressed */
        if (!menu_weather_88_pressed) {
            menu_weather_88_pressed = &menu_weather_88_pressed_data;
        }
    }
    #endif

    /*----------------
     * Global styles
     *----------------*/

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&screen_base);
        lv_style_init(&card_base);
        lv_style_init(&text_title);
        lv_style_init(&text_secondary);
        lv_style_init(&text_muted);

        lv_style_set_bg_color(&screen_base, BG_BLACK);
        lv_style_set_text_color(&screen_base, FG_PRIMARY);
        lv_style_set_bg_color(&card_base, BG_SURFACE);
        lv_style_set_radius(&card_base, RADIUS_MD);
        lv_style_set_text_color(&card_base, FG_PRIMARY);
        lv_style_set_text_color(&text_title, FG_PRIMARY);
        lv_style_set_text_color(&text_secondary, FG_SECONDARY);
        lv_style_set_text_color(&text_muted, FG_MUTED);

        style_inited = true;
    }

    /*----------------
     * Subjects
     *----------------*/
    /*----------------
     * Translations
     *----------------*/

#if defined(LV_USE_XML) && LV_USE_XML
    /* Register widgets */

    /* Check all fonts / default if needed. This prevents fonts that are used in one target but
       defined in another from causing assertion failures during rendering of the Preview. */
    check_font(&compass_32, "compass_32");
    check_font(&aod_preview_48, "aod_preview_48");
    check_font(&aod_preview_32, "aod_preview_32");
    check_font(&aod_preview_14, "aod_preview_14");
    check_font(&notification_22, "notification_22");
    check_font(&body_20, "body_20");
    check_font(&title_24, "title_24");
    check_font(&metric_56, "metric_56");
    check_font(&guide_40, "guide_40");
    check_font(&clock_80, "clock_80");
    check_font(&value_36, "value_36");
    check_font(&icons_44, "icons_44");
    check_font(&icons_20, "icons_20");
    check_font(&icons_34, "icons_34");
    check_font(&display_216, "display_216");
    check_font(&display_104, "display_104");
    check_font(&display_outline_216, "display_outline_216");
    check_font(&display_outline_80, "display_outline_80");

    /* Register fonts */
    lv_xml_register_font(NULL, "compass_32", compass_32);
    lv_xml_register_font(NULL, "aod_preview_48", aod_preview_48);
    lv_xml_register_font(NULL, "aod_preview_32", aod_preview_32);
    lv_xml_register_font(NULL, "aod_preview_14", aod_preview_14);
    lv_xml_register_font(NULL, "notification_22", notification_22);
    lv_xml_register_font(NULL, "body_20", body_20);
    lv_xml_register_font(NULL, "title_24", title_24);
    lv_xml_register_font(NULL, "metric_56", metric_56);
    lv_xml_register_font(NULL, "guide_40", guide_40);
    lv_xml_register_font(NULL, "clock_80", clock_80);
    lv_xml_register_font(NULL, "value_36", value_36);
    lv_xml_register_font(NULL, "icons_44", icons_44);
    lv_xml_register_font(NULL, "icons_20", icons_20);
    lv_xml_register_font(NULL, "icons_34", icons_34);
    lv_xml_register_font(NULL, "display_216", display_216);
    lv_xml_register_font(NULL, "display_104", display_104);
    lv_xml_register_font(NULL, "display_outline_216", display_outline_216);
    lv_xml_register_font(NULL, "display_outline_80", display_outline_80);

    /* Register subjects */

    /* Register callbacks */
#endif

    /* Register all the global assets so that they won't be created again when globals.xml is parsed.
     * While running in the editor skip this step to update the preview when the XML changes */
#if defined(LV_USE_XML) && LV_USE_XML && !defined(LV_EDITOR_PREVIEW)
    /* Register images */
    lv_xml_register_image(NULL, "breathing_icon", breathing_icon);
    lv_xml_register_image(NULL, "compass_icon", compass_icon);
    lv_xml_register_image(NULL, "compass_gesture_path", compass_gesture_path);
    lv_xml_register_image(NULL, "control_dnd", control_dnd);
    lv_xml_register_image(NULL, "control_silent", control_silent);
    lv_xml_register_image(NULL, "control_wrist", control_wrist);
    lv_xml_register_image(NULL, "control_settings", control_settings);
    lv_xml_register_image(NULL, "control_flashlight", control_flashlight);
    lv_xml_register_image(NULL, "control_phone", control_phone);
    lv_xml_register_image(NULL, "control_drain", control_drain);
    lv_xml_register_image(NULL, "control_battery", control_battery);
    lv_xml_register_image(NULL, "control_awake", control_awake);
    lv_xml_register_image(NULL, "weather_sun_track", weather_sun_track);
    lv_xml_register_image(NULL, "weather_icon_sun_48", weather_icon_sun_48);
    lv_xml_register_image(NULL, "weather_icon_sun_32", weather_icon_sun_32);
    lv_xml_register_image(NULL, "weather_icon_part_48", weather_icon_part_48);
    lv_xml_register_image(NULL, "weather_icon_part_32", weather_icon_part_32);
    lv_xml_register_image(NULL, "weather_icon_cloud_48", weather_icon_cloud_48);
    lv_xml_register_image(NULL, "weather_icon_cloud_32", weather_icon_cloud_32);
    lv_xml_register_image(NULL, "weather_icon_rain_48", weather_icon_rain_48);
    lv_xml_register_image(NULL, "weather_icon_rain_32", weather_icon_rain_32);
    lv_xml_register_image(NULL, "weather_icon_storm_48", weather_icon_storm_48);
    lv_xml_register_image(NULL, "weather_icon_storm_32", weather_icon_storm_32);
    lv_xml_register_image(NULL, "weather_icon_snow_48", weather_icon_snow_48);
    lv_xml_register_image(NULL, "weather_icon_snow_32", weather_icon_snow_32);
    lv_xml_register_image(NULL, "weather_icon_fog_48", weather_icon_fog_48);
    lv_xml_register_image(NULL, "weather_icon_fog_32", weather_icon_fog_32);
    lv_xml_register_image(NULL, "countdown_dial", countdown_dial);
    lv_xml_register_image(NULL, "countdown_dial_pressed", countdown_dial_pressed);
    lv_xml_register_image(NULL, "breathing_ripple", breathing_ripple);
    lv_xml_register_image(NULL, "charging_bolt", charging_bolt);
    lv_xml_register_image(NULL, "charging_bolt_fault", charging_bolt_fault);
    lv_xml_register_image(NULL, "flashlight_hint_chevron", flashlight_hint_chevron);
    lv_xml_register_image(NULL, "card_icon_heart_rate", card_icon_heart_rate);
    lv_xml_register_image(NULL, "card_icon_heart_rate_white", card_icon_heart_rate_white);
    lv_xml_register_image(NULL, "card_icon_battery", card_icon_battery);
    lv_xml_register_image(NULL, "card_icon_battery_white", card_icon_battery_white);
    lv_xml_register_image(NULL, "card_icon_blood_oxygen", card_icon_blood_oxygen);
    lv_xml_register_image(NULL, "card_icon_blood_oxygen_white", card_icon_blood_oxygen_white);
    lv_xml_register_image(NULL, "card_icon_stress", card_icon_stress);
    lv_xml_register_image(NULL, "card_icon_stress_white", card_icon_stress_white);
    lv_xml_register_image(NULL, "card_icon_steps", card_icon_steps);
    lv_xml_register_image(NULL, "card_icon_steps_white", card_icon_steps_white);
    lv_xml_register_image(NULL, "card_icon_standing", card_icon_standing);
    lv_xml_register_image(NULL, "card_icon_standing_white", card_icon_standing_white);
    lv_xml_register_image(NULL, "card_icon_calories", card_icon_calories);
    lv_xml_register_image(NULL, "card_icon_calories_white", card_icon_calories_white);
    lv_xml_register_image(NULL, "card_icon_active_minutes", card_icon_active_minutes);
    lv_xml_register_image(NULL, "card_icon_active_minutes_white", card_icon_active_minutes_white);
    lv_xml_register_image(NULL, "card_icon_weather", card_icon_weather);
    lv_xml_register_image(NULL, "card_icon_weather_white", card_icon_weather_white);
    lv_xml_register_image(NULL, "card_icon_countdown", card_icon_countdown);
    lv_xml_register_image(NULL, "card_icon_countdown_white", card_icon_countdown_white);
    lv_xml_register_image(NULL, "card_icon_breathing", card_icon_breathing);
    lv_xml_register_image(NULL, "card_icon_breathing_white", card_icon_breathing_white);
    lv_xml_register_image(NULL, "card_icon_sleep", card_icon_sleep);
    lv_xml_register_image(NULL, "card_icon_sleep_white", card_icon_sleep_white);
    lv_xml_register_image(NULL, "card_icon_alarm", card_icon_alarm);
    lv_xml_register_image(NULL, "card_icon_alarm_white", card_icon_alarm_white);
    lv_xml_register_image(NULL, "card_icon_heart_rate_28", card_icon_heart_rate_28);
    lv_xml_register_image(NULL, "card_icon_heart_rate_white_28", card_icon_heart_rate_white_28);
    lv_xml_register_image(NULL, "card_icon_battery_28", card_icon_battery_28);
    lv_xml_register_image(NULL, "card_icon_battery_white_28", card_icon_battery_white_28);
    lv_xml_register_image(NULL, "card_icon_blood_oxygen_28", card_icon_blood_oxygen_28);
    lv_xml_register_image(NULL, "card_icon_blood_oxygen_white_28", card_icon_blood_oxygen_white_28);
    lv_xml_register_image(NULL, "card_icon_stress_28", card_icon_stress_28);
    lv_xml_register_image(NULL, "card_icon_stress_white_28", card_icon_stress_white_28);
    lv_xml_register_image(NULL, "card_icon_steps_28", card_icon_steps_28);
    lv_xml_register_image(NULL, "card_icon_steps_white_28", card_icon_steps_white_28);
    lv_xml_register_image(NULL, "card_icon_standing_28", card_icon_standing_28);
    lv_xml_register_image(NULL, "card_icon_standing_white_28", card_icon_standing_white_28);
    lv_xml_register_image(NULL, "card_icon_calories_28", card_icon_calories_28);
    lv_xml_register_image(NULL, "card_icon_calories_white_28", card_icon_calories_white_28);
    lv_xml_register_image(NULL, "card_icon_active_minutes_28", card_icon_active_minutes_28);
    lv_xml_register_image(NULL, "card_icon_active_minutes_white_28", card_icon_active_minutes_white_28);
    lv_xml_register_image(NULL, "card_icon_weather_28", card_icon_weather_28);
    lv_xml_register_image(NULL, "card_icon_weather_white_28", card_icon_weather_white_28);
    lv_xml_register_image(NULL, "card_icon_countdown_28", card_icon_countdown_28);
    lv_xml_register_image(NULL, "card_icon_countdown_white_28", card_icon_countdown_white_28);
    lv_xml_register_image(NULL, "card_icon_breathing_28", card_icon_breathing_28);
    lv_xml_register_image(NULL, "card_icon_breathing_white_28", card_icon_breathing_white_28);
    lv_xml_register_image(NULL, "card_icon_sleep_28", card_icon_sleep_28);
    lv_xml_register_image(NULL, "card_icon_sleep_white_28", card_icon_sleep_white_28);
    lv_xml_register_image(NULL, "card_icon_alarm_28", card_icon_alarm_28);
    lv_xml_register_image(NULL, "card_icon_alarm_white_28", card_icon_alarm_white_28);
    lv_xml_register_image(NULL, "menu_activity_56", menu_activity_56);
    lv_xml_register_image(NULL, "menu_activity_56_pressed", menu_activity_56_pressed);
    lv_xml_register_image(NULL, "menu_activity_88", menu_activity_88);
    lv_xml_register_image(NULL, "menu_activity_88_pressed", menu_activity_88_pressed);
    lv_xml_register_image(NULL, "menu_alarm_56", menu_alarm_56);
    lv_xml_register_image(NULL, "menu_alarm_56_pressed", menu_alarm_56_pressed);
    lv_xml_register_image(NULL, "menu_alarm_88", menu_alarm_88);
    lv_xml_register_image(NULL, "menu_alarm_88_pressed", menu_alarm_88_pressed);
    lv_xml_register_image(NULL, "menu_blood_oxygen_56", menu_blood_oxygen_56);
    lv_xml_register_image(NULL, "menu_blood_oxygen_56_pressed", menu_blood_oxygen_56_pressed);
    lv_xml_register_image(NULL, "menu_blood_oxygen_88", menu_blood_oxygen_88);
    lv_xml_register_image(NULL, "menu_blood_oxygen_88_pressed", menu_blood_oxygen_88_pressed);
    lv_xml_register_image(NULL, "menu_breathing_56", menu_breathing_56);
    lv_xml_register_image(NULL, "menu_breathing_56_pressed", menu_breathing_56_pressed);
    lv_xml_register_image(NULL, "menu_breathing_88", menu_breathing_88);
    lv_xml_register_image(NULL, "menu_breathing_88_pressed", menu_breathing_88_pressed);
    lv_xml_register_image(NULL, "menu_compass_56", menu_compass_56);
    lv_xml_register_image(NULL, "menu_compass_56_pressed", menu_compass_56_pressed);
    lv_xml_register_image(NULL, "menu_compass_88", menu_compass_88);
    lv_xml_register_image(NULL, "menu_compass_88_pressed", menu_compass_88_pressed);
    lv_xml_register_image(NULL, "menu_countdown_56", menu_countdown_56);
    lv_xml_register_image(NULL, "menu_countdown_56_pressed", menu_countdown_56_pressed);
    lv_xml_register_image(NULL, "menu_countdown_88", menu_countdown_88);
    lv_xml_register_image(NULL, "menu_countdown_88_pressed", menu_countdown_88_pressed);
    lv_xml_register_image(NULL, "menu_flashlight_56", menu_flashlight_56);
    lv_xml_register_image(NULL, "menu_flashlight_56_pressed", menu_flashlight_56_pressed);
    lv_xml_register_image(NULL, "menu_flashlight_88", menu_flashlight_88);
    lv_xml_register_image(NULL, "menu_flashlight_88_pressed", menu_flashlight_88_pressed);
    lv_xml_register_image(NULL, "menu_game_2048_56", menu_game_2048_56);
    lv_xml_register_image(NULL, "menu_game_2048_56_pressed", menu_game_2048_56_pressed);
    lv_xml_register_image(NULL, "menu_game_2048_88", menu_game_2048_88);
    lv_xml_register_image(NULL, "menu_game_2048_88_pressed", menu_game_2048_88_pressed);
    lv_xml_register_image(NULL, "menu_heart_rate_56", menu_heart_rate_56);
    lv_xml_register_image(NULL, "menu_heart_rate_56_pressed", menu_heart_rate_56_pressed);
    lv_xml_register_image(NULL, "menu_heart_rate_88", menu_heart_rate_88);
    lv_xml_register_image(NULL, "menu_heart_rate_88_pressed", menu_heart_rate_88_pressed);
    lv_xml_register_image(NULL, "settings_watchfaces_56", settings_watchfaces_56);
    lv_xml_register_image(NULL, "settings_watchfaces_56_pressed", settings_watchfaces_56_pressed);
    lv_xml_register_image(NULL, "settings_display_56", settings_display_56);
    lv_xml_register_image(NULL, "settings_display_56_pressed", settings_display_56_pressed);
    lv_xml_register_image(NULL, "settings_sound_56", settings_sound_56);
    lv_xml_register_image(NULL, "settings_sound_56_pressed", settings_sound_56_pressed);
    lv_xml_register_image(NULL, "settings_dnd_56", settings_dnd_56);
    lv_xml_register_image(NULL, "settings_dnd_56_pressed", settings_dnd_56_pressed);
    lv_xml_register_image(NULL, "settings_notifications_56", settings_notifications_56);
    lv_xml_register_image(NULL, "settings_notifications_56_pressed", settings_notifications_56_pressed);
    lv_xml_register_image(NULL, "settings_layout_56", settings_layout_56);
    lv_xml_register_image(NULL, "settings_layout_56_pressed", settings_layout_56_pressed);
    lv_xml_register_image(NULL, "settings_battery_56", settings_battery_56);
    lv_xml_register_image(NULL, "settings_battery_56_pressed", settings_battery_56_pressed);
    lv_xml_register_image(NULL, "settings_system_56", settings_system_56);
    lv_xml_register_image(NULL, "settings_system_56_pressed", settings_system_56_pressed);
    lv_xml_register_image(NULL, "settings_about_56", settings_about_56);
    lv_xml_register_image(NULL, "settings_about_56_pressed", settings_about_56_pressed);
    lv_xml_register_image(NULL, "menu_settings_56", menu_settings_56);
    lv_xml_register_image(NULL, "menu_settings_56_pressed", menu_settings_56_pressed);
    lv_xml_register_image(NULL, "menu_settings_88", menu_settings_88);
    lv_xml_register_image(NULL, "menu_settings_88_pressed", menu_settings_88_pressed);
    lv_xml_register_image(NULL, "menu_sleep_56", menu_sleep_56);
    lv_xml_register_image(NULL, "menu_sleep_56_pressed", menu_sleep_56_pressed);
    lv_xml_register_image(NULL, "menu_sleep_88", menu_sleep_88);
    lv_xml_register_image(NULL, "menu_sleep_88_pressed", menu_sleep_88_pressed);
    lv_xml_register_image(NULL, "menu_stopwatch_56", menu_stopwatch_56);
    lv_xml_register_image(NULL, "menu_stopwatch_56_pressed", menu_stopwatch_56_pressed);
    lv_xml_register_image(NULL, "menu_stopwatch_88", menu_stopwatch_88);
    lv_xml_register_image(NULL, "menu_stopwatch_88_pressed", menu_stopwatch_88_pressed);
    lv_xml_register_image(NULL, "menu_stress_56", menu_stress_56);
    lv_xml_register_image(NULL, "menu_stress_56_pressed", menu_stress_56_pressed);
    lv_xml_register_image(NULL, "menu_stress_88", menu_stress_88);
    lv_xml_register_image(NULL, "menu_stress_88_pressed", menu_stress_88_pressed);
    lv_xml_register_image(NULL, "menu_weather_56", menu_weather_56);
    lv_xml_register_image(NULL, "menu_weather_56_pressed", menu_weather_56_pressed);
    lv_xml_register_image(NULL, "menu_weather_88", menu_weather_88);
    lv_xml_register_image(NULL, "menu_weather_88_pressed", menu_weather_88_pressed);
#endif

#if defined(LV_USE_XML) && LV_USE_XML == 0
    /*--------------------
     *  Permanent screens
     *-------------------*/
    /* If XML is enabled it's assumed that the permanent screens are created
     * manually from XML using lv_xml_create() */
#endif
}

void wristflow_ui_set_target(uint32_t target)
{
    wristflow_ui_target = target;
}

uint32_t wristflow_ui_get_target(void)
{
    return wristflow_ui_target;
}

bool wristflow_ui_check_target(uint32_t target)
{
    return (wristflow_ui_target & target) ? true : false;
}

/* Callbacks */

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void check_font(lv_font_t ** font, const char * name)
{
    if (!(*font)) {
        *font = (lv_font_t *)LV_FONT_DEFAULT;
        LV_LOG_WARN("font `%s` was not set. Using `LV_FONT_DEFAULT` instead", name);
    }
}