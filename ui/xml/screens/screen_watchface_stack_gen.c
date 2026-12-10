/**
 * @file screen_watchface_stack_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_watchface_stack_gen.h"
#include "../wristflow_ui.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * screen_watchface_stack_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_watchface_stack_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);
        lv_obj_set_style_text_color(lv_obj_0, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(lv_obj_0, body_20, 0);

        lv_obj_t * stack_status = lv_obj_create(lv_obj_0);
        lv_obj_set_name(stack_status, "stack_status");
        lv_obj_set_x(stack_status, 120);
        lv_obj_set_y(stack_status, 24);
        lv_obj_set_width(stack_status, 246);
        lv_obj_set_height(stack_status, 30);
        lv_obj_set_flag(stack_status, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_status, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(stack_status, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(stack_status, 0, 0);
        lv_obj_set_style_pad_all(stack_status, 0, 0);
        lv_obj_set_style_radius(stack_status, 0, 0);
        lv_obj_set_style_layout(stack_status, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(stack_status, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(stack_status, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_cross_place(stack_status, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(stack_status, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_column(stack_status, 8, 0);
        lv_obj_t * stack_battery_shell = lv_obj_create(stack_status);
        lv_obj_set_name(stack_battery_shell, "stack_battery_shell");
        lv_obj_set_width(stack_battery_shell, 26);
        lv_obj_set_height(stack_battery_shell, 14);
        lv_obj_set_flag(stack_battery_shell, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_battery_shell, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(stack_battery_shell, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(stack_battery_shell, 2, 0);
        lv_obj_set_style_border_color(stack_battery_shell, FG_SECONDARY, 0);
        lv_obj_set_style_radius(stack_battery_shell, 3, 0);
        lv_obj_set_style_pad_all(stack_battery_shell, 2, 0);
        lv_obj_t * stack_battery_fill = lv_obj_create(stack_battery_shell);
        lv_obj_set_name(stack_battery_fill, "stack_battery_fill");
        lv_obj_set_x(stack_battery_fill, 0);
        lv_obj_set_y(stack_battery_fill, 0);
        lv_obj_set_width(stack_battery_fill, 14);
        lv_obj_set_height(stack_battery_fill, 6);
        lv_obj_set_flag(stack_battery_fill, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_battery_fill, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_battery_fill, FG_SECONDARY, 0);
        lv_obj_set_style_bg_opa(stack_battery_fill, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_battery_fill, 0, 0);
        lv_obj_set_style_radius(stack_battery_fill, 1, 0);
        lv_obj_set_style_pad_all(stack_battery_fill, 0, 0);

        lv_obj_t * stack_battery = lv_label_create(stack_status);
        lv_obj_set_name(stack_battery, "stack_battery");
        lv_label_set_text(stack_battery, "~76%");
        lv_obj_set_style_text_color(stack_battery, FG_SECONDARY, 0);

        lv_obj_t * stack_bluetooth = lv_label_create(stack_status);
        lv_obj_set_name(stack_bluetooth, "stack_bluetooth");
        lv_label_set_text(stack_bluetooth, "");
        lv_obj_set_style_text_font(stack_bluetooth, icons_20, 0);
        lv_obj_set_style_text_color(stack_bluetooth, FG_SECONDARY, 0);

        lv_obj_t * stack_notice_dot = lv_obj_create(stack_status);
        lv_obj_set_name(stack_notice_dot, "stack_notice_dot");
        lv_obj_set_width(stack_notice_dot, 8);
        lv_obj_set_height(stack_notice_dot, 8);
        lv_obj_set_flag(stack_notice_dot, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_notice_dot, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_notice_dot, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(stack_notice_dot, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_notice_dot, 0, 0);
        lv_obj_set_style_radius(stack_notice_dot, 4, 0);
        lv_obj_set_style_pad_all(stack_notice_dot, 0, 0);

        lv_obj_t * stack_notice_count = lv_label_create(stack_status);
        lv_obj_set_name(stack_notice_count, "stack_notice_count");
        lv_label_set_text(stack_notice_count, "3");
        lv_obj_set_style_text_color(stack_notice_count, FG_SECONDARY, 0);

        lv_obj_t * stack_time = lv_label_create(lv_obj_0);
        lv_obj_set_name(stack_time, "stack_time");
        lv_obj_set_x(stack_time, 24);
        lv_obj_set_y(stack_time, 88);
        lv_obj_set_width(stack_time, 342);
        lv_label_set_text(stack_time, "10:08");
        lv_obj_set_style_text_font(stack_time, display_104, 0);

        lv_obj_t * stack_date = lv_label_create(lv_obj_0);
        lv_obj_set_name(stack_date, "stack_date");
        lv_obj_set_x(stack_date, 24);
        lv_obj_set_y(stack_date, 180);
        lv_obj_set_width(stack_date, 342);
        lv_label_set_text(stack_date, "12月3日 周四");
        lv_obj_set_style_text_color(stack_date, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_1, 24);
        lv_obj_set_y(lv_obj_1, 232);
        lv_obj_set_width(lv_obj_1, 342);
        lv_obj_set_height(lv_obj_1, 1);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_1, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_radius(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);

        lv_obj_t * stack_weather_icon = lv_image_create(lv_obj_0);
        lv_obj_set_name(stack_weather_icon, "stack_weather_icon");
        lv_obj_set_x(stack_weather_icon, 24);
        lv_obj_set_y(stack_weather_icon, 250);
        lv_image_set_src(stack_weather_icon, weather_icon_cloud_32);

        lv_obj_t * stack_temp = lv_label_create(lv_obj_0);
        lv_obj_set_name(stack_temp, "stack_temp");
        lv_obj_set_x(stack_temp, 64);
        lv_obj_set_y(stack_temp, 250);
        lv_obj_set_width(stack_temp, 80);
        lv_label_set_text(stack_temp, "12°");
        lv_obj_set_style_text_font(stack_temp, title_24, 0);

        lv_obj_t * stack_condition = lv_label_create(lv_obj_0);
        lv_obj_set_name(stack_condition, "stack_condition");
        lv_obj_set_x(stack_condition, 24);
        lv_obj_set_y(stack_condition, 286);
        lv_obj_set_width(stack_condition, 112);
        lv_label_set_text(stack_condition, "多云");
        lv_label_set_long_mode(stack_condition, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_style_text_font(stack_condition, notification_22, 0);
        lv_obj_set_style_text_color(stack_condition, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_2, 150);
        lv_obj_set_y(lv_obj_2, 246);
        lv_obj_set_width(lv_obj_2, 216);
        lv_obj_set_height(lv_obj_2, 32);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_radius(lv_obj_2, 0, 0);
        lv_obj_set_style_layout(lv_obj_2, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(lv_obj_2, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(lv_obj_2, LV_FLEX_ALIGN_START, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_2, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_track_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_column(lv_obj_2, 6, 0);
        lv_obj_t * stack_steps = lv_label_create(lv_obj_2);
        lv_obj_set_name(stack_steps, "stack_steps");
        lv_label_set_text(stack_steps, "6,248");
        lv_obj_set_style_text_font(stack_steps, title_24, 0);

        lv_obj_t * stack_steps_unit = lv_label_create(lv_obj_2);
        lv_obj_set_name(stack_steps_unit, "stack_steps_unit");
        lv_label_set_text(stack_steps_unit, "步");
        lv_obj_set_style_text_color(stack_steps_unit, FG_SECONDARY, 0);

        lv_obj_t * stack_chart = lv_obj_create(lv_obj_0);
        lv_obj_set_name(stack_chart, "stack_chart");
        lv_obj_set_x(stack_chart, 150);
        lv_obj_set_y(stack_chart, 282);
        lv_obj_set_width(stack_chart, 212);
        lv_obj_set_height(stack_chart, 36);
        lv_obj_set_flag(stack_chart, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_chart, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(stack_chart, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(stack_chart, 0, 0);
        lv_obj_set_style_pad_all(stack_chart, 0, 0);
        lv_obj_set_style_radius(stack_chart, 0, 0);
        lv_obj_t * stack_bar_0 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_0, "stack_bar_0");
        lv_obj_set_x(stack_bar_0, 0);
        lv_obj_set_y(stack_bar_0, 34);
        lv_obj_set_width(stack_bar_0, 5);
        lv_obj_set_height(stack_bar_0, 2);
        lv_obj_set_flag(stack_bar_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_0, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_0, 0, 0);
        lv_obj_set_style_radius(stack_bar_0, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_0, 0, 0);

        lv_obj_t * stack_bar_1 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_1, "stack_bar_1");
        lv_obj_set_x(stack_bar_1, 9);
        lv_obj_set_y(stack_bar_1, 34);
        lv_obj_set_width(stack_bar_1, 5);
        lv_obj_set_height(stack_bar_1, 2);
        lv_obj_set_flag(stack_bar_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_1, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_1, 0, 0);
        lv_obj_set_style_radius(stack_bar_1, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_1, 0, 0);

        lv_obj_t * stack_bar_2 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_2, "stack_bar_2");
        lv_obj_set_x(stack_bar_2, 18);
        lv_obj_set_y(stack_bar_2, 34);
        lv_obj_set_width(stack_bar_2, 5);
        lv_obj_set_height(stack_bar_2, 2);
        lv_obj_set_flag(stack_bar_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_2, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_2, 0, 0);
        lv_obj_set_style_radius(stack_bar_2, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_2, 0, 0);

        lv_obj_t * stack_bar_3 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_3, "stack_bar_3");
        lv_obj_set_x(stack_bar_3, 27);
        lv_obj_set_y(stack_bar_3, 34);
        lv_obj_set_width(stack_bar_3, 5);
        lv_obj_set_height(stack_bar_3, 2);
        lv_obj_set_flag(stack_bar_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_3, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_3, 0, 0);
        lv_obj_set_style_radius(stack_bar_3, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_3, 0, 0);

        lv_obj_t * stack_bar_4 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_4, "stack_bar_4");
        lv_obj_set_x(stack_bar_4, 36);
        lv_obj_set_y(stack_bar_4, 34);
        lv_obj_set_width(stack_bar_4, 5);
        lv_obj_set_height(stack_bar_4, 2);
        lv_obj_set_flag(stack_bar_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_4, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_4, 0, 0);
        lv_obj_set_style_radius(stack_bar_4, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_4, 0, 0);

        lv_obj_t * stack_bar_5 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_5, "stack_bar_5");
        lv_obj_set_x(stack_bar_5, 45);
        lv_obj_set_y(stack_bar_5, 34);
        lv_obj_set_width(stack_bar_5, 5);
        lv_obj_set_height(stack_bar_5, 2);
        lv_obj_set_flag(stack_bar_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_5, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_5, 0, 0);
        lv_obj_set_style_radius(stack_bar_5, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_5, 0, 0);

        lv_obj_t * stack_bar_6 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_6, "stack_bar_6");
        lv_obj_set_x(stack_bar_6, 54);
        lv_obj_set_y(stack_bar_6, 34);
        lv_obj_set_width(stack_bar_6, 5);
        lv_obj_set_height(stack_bar_6, 2);
        lv_obj_set_flag(stack_bar_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_6, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_6, 0, 0);
        lv_obj_set_style_radius(stack_bar_6, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_6, 0, 0);

        lv_obj_t * stack_bar_7 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_7, "stack_bar_7");
        lv_obj_set_x(stack_bar_7, 63);
        lv_obj_set_y(stack_bar_7, 34);
        lv_obj_set_width(stack_bar_7, 5);
        lv_obj_set_height(stack_bar_7, 2);
        lv_obj_set_flag(stack_bar_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_7, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_7, 0, 0);
        lv_obj_set_style_radius(stack_bar_7, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_7, 0, 0);

        lv_obj_t * stack_bar_8 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_8, "stack_bar_8");
        lv_obj_set_x(stack_bar_8, 72);
        lv_obj_set_y(stack_bar_8, 34);
        lv_obj_set_width(stack_bar_8, 5);
        lv_obj_set_height(stack_bar_8, 2);
        lv_obj_set_flag(stack_bar_8, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_8, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_8, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_8, 0, 0);
        lv_obj_set_style_radius(stack_bar_8, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_8, 0, 0);

        lv_obj_t * stack_bar_9 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_9, "stack_bar_9");
        lv_obj_set_x(stack_bar_9, 81);
        lv_obj_set_y(stack_bar_9, 34);
        lv_obj_set_width(stack_bar_9, 5);
        lv_obj_set_height(stack_bar_9, 2);
        lv_obj_set_flag(stack_bar_9, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_9, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_9, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_9, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_9, 0, 0);
        lv_obj_set_style_radius(stack_bar_9, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_9, 0, 0);

        lv_obj_t * stack_bar_10 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_10, "stack_bar_10");
        lv_obj_set_x(stack_bar_10, 90);
        lv_obj_set_y(stack_bar_10, 34);
        lv_obj_set_width(stack_bar_10, 5);
        lv_obj_set_height(stack_bar_10, 2);
        lv_obj_set_flag(stack_bar_10, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_10, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_10, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_10, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_10, 0, 0);
        lv_obj_set_style_radius(stack_bar_10, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_10, 0, 0);

        lv_obj_t * stack_bar_11 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_11, "stack_bar_11");
        lv_obj_set_x(stack_bar_11, 99);
        lv_obj_set_y(stack_bar_11, 34);
        lv_obj_set_width(stack_bar_11, 5);
        lv_obj_set_height(stack_bar_11, 2);
        lv_obj_set_flag(stack_bar_11, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_11, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_11, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_11, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_11, 0, 0);
        lv_obj_set_style_radius(stack_bar_11, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_11, 0, 0);

        lv_obj_t * stack_bar_12 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_12, "stack_bar_12");
        lv_obj_set_x(stack_bar_12, 108);
        lv_obj_set_y(stack_bar_12, 34);
        lv_obj_set_width(stack_bar_12, 5);
        lv_obj_set_height(stack_bar_12, 2);
        lv_obj_set_flag(stack_bar_12, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_12, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_12, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_12, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_12, 0, 0);
        lv_obj_set_style_radius(stack_bar_12, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_12, 0, 0);

        lv_obj_t * stack_bar_13 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_13, "stack_bar_13");
        lv_obj_set_x(stack_bar_13, 117);
        lv_obj_set_y(stack_bar_13, 34);
        lv_obj_set_width(stack_bar_13, 5);
        lv_obj_set_height(stack_bar_13, 2);
        lv_obj_set_flag(stack_bar_13, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_13, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_13, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_13, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_13, 0, 0);
        lv_obj_set_style_radius(stack_bar_13, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_13, 0, 0);

        lv_obj_t * stack_bar_14 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_14, "stack_bar_14");
        lv_obj_set_x(stack_bar_14, 126);
        lv_obj_set_y(stack_bar_14, 34);
        lv_obj_set_width(stack_bar_14, 5);
        lv_obj_set_height(stack_bar_14, 2);
        lv_obj_set_flag(stack_bar_14, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_14, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_14, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_14, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_14, 0, 0);
        lv_obj_set_style_radius(stack_bar_14, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_14, 0, 0);

        lv_obj_t * stack_bar_15 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_15, "stack_bar_15");
        lv_obj_set_x(stack_bar_15, 135);
        lv_obj_set_y(stack_bar_15, 34);
        lv_obj_set_width(stack_bar_15, 5);
        lv_obj_set_height(stack_bar_15, 2);
        lv_obj_set_flag(stack_bar_15, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_15, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_15, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_15, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_15, 0, 0);
        lv_obj_set_style_radius(stack_bar_15, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_15, 0, 0);

        lv_obj_t * stack_bar_16 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_16, "stack_bar_16");
        lv_obj_set_x(stack_bar_16, 144);
        lv_obj_set_y(stack_bar_16, 34);
        lv_obj_set_width(stack_bar_16, 5);
        lv_obj_set_height(stack_bar_16, 2);
        lv_obj_set_flag(stack_bar_16, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_16, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_16, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_16, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_16, 0, 0);
        lv_obj_set_style_radius(stack_bar_16, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_16, 0, 0);

        lv_obj_t * stack_bar_17 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_17, "stack_bar_17");
        lv_obj_set_x(stack_bar_17, 153);
        lv_obj_set_y(stack_bar_17, 34);
        lv_obj_set_width(stack_bar_17, 5);
        lv_obj_set_height(stack_bar_17, 2);
        lv_obj_set_flag(stack_bar_17, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_17, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_17, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_17, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_17, 0, 0);
        lv_obj_set_style_radius(stack_bar_17, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_17, 0, 0);

        lv_obj_t * stack_bar_18 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_18, "stack_bar_18");
        lv_obj_set_x(stack_bar_18, 162);
        lv_obj_set_y(stack_bar_18, 34);
        lv_obj_set_width(stack_bar_18, 5);
        lv_obj_set_height(stack_bar_18, 2);
        lv_obj_set_flag(stack_bar_18, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_18, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_18, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_18, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_18, 0, 0);
        lv_obj_set_style_radius(stack_bar_18, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_18, 0, 0);

        lv_obj_t * stack_bar_19 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_19, "stack_bar_19");
        lv_obj_set_x(stack_bar_19, 171);
        lv_obj_set_y(stack_bar_19, 34);
        lv_obj_set_width(stack_bar_19, 5);
        lv_obj_set_height(stack_bar_19, 2);
        lv_obj_set_flag(stack_bar_19, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_19, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_19, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_19, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_19, 0, 0);
        lv_obj_set_style_radius(stack_bar_19, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_19, 0, 0);

        lv_obj_t * stack_bar_20 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_20, "stack_bar_20");
        lv_obj_set_x(stack_bar_20, 180);
        lv_obj_set_y(stack_bar_20, 34);
        lv_obj_set_width(stack_bar_20, 5);
        lv_obj_set_height(stack_bar_20, 2);
        lv_obj_set_flag(stack_bar_20, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_20, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_20, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_20, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_20, 0, 0);
        lv_obj_set_style_radius(stack_bar_20, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_20, 0, 0);

        lv_obj_t * stack_bar_21 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_21, "stack_bar_21");
        lv_obj_set_x(stack_bar_21, 189);
        lv_obj_set_y(stack_bar_21, 34);
        lv_obj_set_width(stack_bar_21, 5);
        lv_obj_set_height(stack_bar_21, 2);
        lv_obj_set_flag(stack_bar_21, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_21, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_21, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_21, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_21, 0, 0);
        lv_obj_set_style_radius(stack_bar_21, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_21, 0, 0);

        lv_obj_t * stack_bar_22 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_22, "stack_bar_22");
        lv_obj_set_x(stack_bar_22, 198);
        lv_obj_set_y(stack_bar_22, 34);
        lv_obj_set_width(stack_bar_22, 5);
        lv_obj_set_height(stack_bar_22, 2);
        lv_obj_set_flag(stack_bar_22, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_22, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_22, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_22, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_22, 0, 0);
        lv_obj_set_style_radius(stack_bar_22, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_22, 0, 0);

        lv_obj_t * stack_bar_23 = lv_obj_create(stack_chart);
        lv_obj_set_name(stack_bar_23, "stack_bar_23");
        lv_obj_set_x(stack_bar_23, 207);
        lv_obj_set_y(stack_bar_23, 34);
        lv_obj_set_width(stack_bar_23, 5);
        lv_obj_set_height(stack_bar_23, 2);
        lv_obj_set_flag(stack_bar_23, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(stack_bar_23, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(stack_bar_23, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(stack_bar_23, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(stack_bar_23, 0, 0);
        lv_obj_set_style_radius(stack_bar_23, 0, 0);
        lv_obj_set_style_pad_all(stack_bar_23, 0, 0);

        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_3, 24);
        lv_obj_set_y(lv_obj_3, 334);
        lv_obj_set_width(lv_obj_3, 342);
        lv_obj_set_height(lv_obj_3, 1);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_3, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_style_radius(lv_obj_3, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_4, 24);
        lv_obj_set_y(lv_obj_4, 352);
        lv_obj_set_width(lv_obj_4, 342);
        lv_obj_set_height(lv_obj_4, 40);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);
        lv_obj_set_style_radius(lv_obj_4, 0, 0);
        lv_obj_set_style_layout(lv_obj_4, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(lv_obj_4, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(lv_obj_4, LV_FLEX_ALIGN_START, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_column(lv_obj_4, 12, 0);
        lv_obj_t * stack_alarm_icon = lv_label_create(lv_obj_4);
        lv_obj_set_name(stack_alarm_icon, "stack_alarm_icon");
        lv_label_set_text(stack_alarm_icon, "");
        lv_obj_set_style_text_font(stack_alarm_icon, icons_20, 0);
        lv_obj_set_style_text_color(stack_alarm_icon, FACE_STACK_ACCENT, 0);

        lv_obj_t * stack_alarm_time = lv_label_create(lv_obj_4);
        lv_obj_set_name(stack_alarm_time, "stack_alarm_time");
        lv_label_set_text(stack_alarm_time, "07:00");
        lv_obj_set_style_text_font(stack_alarm_time, title_24, 0);

        lv_obj_t * stack_alarm_label = lv_label_create(lv_obj_4);
        lv_obj_set_name(stack_alarm_label, "stack_alarm_label");
        lv_label_set_text(stack_alarm_label, "闹钟");
        lv_obj_set_style_text_color(stack_alarm_label, FG_SECONDARY, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

