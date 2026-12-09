/**
 * @file screen_weather_indices_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_weather_indices_gen.h"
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

lv_obj_t * screen_weather_indices_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_weather_indices_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);

        lv_obj_t * weather_back_indices = lv_button_create(lv_obj_0);
        lv_obj_set_name(weather_back_indices, "weather_back_indices");
        lv_obj_set_x(weather_back_indices, 24);
        lv_obj_set_y(weather_back_indices, 18);
        lv_obj_set_width(weather_back_indices, 240);
        lv_obj_set_height(weather_back_indices, 48);
        lv_obj_set_style_bg_opa(weather_back_indices, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(weather_back_indices, 0, 0);
        lv_obj_set_style_shadow_width(weather_back_indices, 0, 0);
        lv_obj_set_style_pad_all(weather_back_indices, 0, 0);
        lv_obj_t * lv_label_0 = lv_label_create(weather_back_indices);
        lv_obj_set_x(lv_label_0, 1);
        lv_obj_set_align(lv_label_0, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_0, "");
        lv_obj_set_style_text_font(lv_label_0, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_0, FG_PRIMARY, 0);

        lv_obj_t * weather_indices_title = lv_label_create(weather_back_indices);
        lv_obj_set_name(weather_indices_title, "weather_indices_title");
        lv_obj_set_x(weather_indices_title, 30);
        lv_obj_set_align(weather_indices_title, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_indices_title, 200);
        lv_label_set_text(weather_indices_title, "天气指数");
        lv_obj_set_style_text_font(weather_indices_title, notification_22, 0);
        lv_obj_set_style_text_color(weather_indices_title, FG_PRIMARY, 0);

        lv_obj_t * weather_indices_clock = lv_label_create(lv_obj_0);
        lv_obj_set_name(weather_indices_clock, "weather_indices_clock");
        lv_obj_set_x(weather_indices_clock, 296);
        lv_obj_set_y(weather_indices_clock, 26);
        lv_obj_set_width(weather_indices_clock, 70);
        lv_obj_set_height(weather_indices_clock, 30);
        lv_obj_set_flag(weather_indices_clock, LV_OBJ_FLAG_HIDDEN, true);
        lv_label_set_text(weather_indices_clock, "--:--");
        lv_obj_set_style_text_font(weather_indices_clock, body_20, 0);
        lv_obj_set_style_text_color(weather_indices_clock, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(weather_indices_clock, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * weather_index_0 = lv_obj_create(lv_obj_0);
        lv_obj_set_name(weather_index_0, "weather_index_0");
        lv_obj_set_x(weather_index_0, 24);
        lv_obj_set_y(weather_index_0, 82);
        lv_obj_set_width(weather_index_0, 342);
        lv_obj_set_height(weather_index_0, 68);
        lv_obj_set_flag(weather_index_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(weather_index_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(weather_index_0, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(weather_index_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(weather_index_0, 0, 0);
        lv_obj_set_style_pad_all(weather_index_0, 0, 0);
        lv_obj_set_style_radius(weather_index_0, 12, 0);
        lv_obj_t * weather_index_0_icon = lv_label_create(weather_index_0);
        lv_obj_set_name(weather_index_0_icon, "weather_index_0_icon");
        lv_obj_set_x(weather_index_0_icon, 12);
        lv_obj_set_align(weather_index_0_icon, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_0_icon, 32);
        lv_label_set_text(weather_index_0_icon, "");
        lv_obj_set_style_text_font(weather_index_0_icon, icons_20, 0);
        lv_obj_set_style_text_color(weather_index_0_icon, WEATHER_SKY, 0);
        lv_obj_set_style_text_align(weather_index_0_icon, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * weather_index_0_label = lv_label_create(weather_index_0);
        lv_obj_set_name(weather_index_0_label, "weather_index_0_label");
        lv_obj_set_x(weather_index_0_label, 52);
        lv_obj_set_align(weather_index_0_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_0_label, 170);
        lv_label_set_text(weather_index_0_label, "空气质量");
        lv_obj_set_style_text_font(weather_index_0_label, notification_22, 0);
        lv_obj_set_style_text_color(weather_index_0_label, FG_PRIMARY, 0);

        lv_obj_t * weather_index_0_value = lv_label_create(weather_index_0);
        lv_obj_set_name(weather_index_0_value, "weather_index_0_value");
        lv_obj_set_x(weather_index_0_value, -16);
        lv_obj_set_align(weather_index_0_value, LV_ALIGN_RIGHT_MID);
        lv_obj_set_width(weather_index_0_value, 110);
        lv_label_set_text(weather_index_0_value, "--");
        lv_obj_set_style_text_font(weather_index_0_value, value_36, 0);
        lv_obj_set_style_text_color(weather_index_0_value, FG_PRIMARY, 0);
        lv_obj_set_style_text_align(weather_index_0_value, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * weather_index_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_name(weather_index_1, "weather_index_1");
        lv_obj_set_x(weather_index_1, 24);
        lv_obj_set_y(weather_index_1, 162);
        lv_obj_set_width(weather_index_1, 342);
        lv_obj_set_height(weather_index_1, 68);
        lv_obj_set_flag(weather_index_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(weather_index_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(weather_index_1, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(weather_index_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(weather_index_1, 0, 0);
        lv_obj_set_style_pad_all(weather_index_1, 0, 0);
        lv_obj_set_style_radius(weather_index_1, 12, 0);
        lv_obj_t * weather_index_1_icon = lv_label_create(weather_index_1);
        lv_obj_set_name(weather_index_1_icon, "weather_index_1_icon");
        lv_obj_set_x(weather_index_1_icon, 12);
        lv_obj_set_align(weather_index_1_icon, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_1_icon, 32);
        lv_label_set_text(weather_index_1_icon, "");
        lv_obj_set_style_text_font(weather_index_1_icon, icons_20, 0);
        lv_obj_set_style_text_color(weather_index_1_icon, WEATHER_SKY, 0);
        lv_obj_set_style_text_align(weather_index_1_icon, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * weather_index_1_label = lv_label_create(weather_index_1);
        lv_obj_set_name(weather_index_1_label, "weather_index_1_label");
        lv_obj_set_x(weather_index_1_label, 52);
        lv_obj_set_align(weather_index_1_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_1_label, 170);
        lv_label_set_text(weather_index_1_label, "相对湿度(%)");
        lv_obj_set_style_text_font(weather_index_1_label, notification_22, 0);
        lv_obj_set_style_text_color(weather_index_1_label, FG_PRIMARY, 0);

        lv_obj_t * weather_index_1_value = lv_label_create(weather_index_1);
        lv_obj_set_name(weather_index_1_value, "weather_index_1_value");
        lv_obj_set_x(weather_index_1_value, -16);
        lv_obj_set_align(weather_index_1_value, LV_ALIGN_RIGHT_MID);
        lv_obj_set_width(weather_index_1_value, 110);
        lv_label_set_text(weather_index_1_value, "--");
        lv_obj_set_style_text_font(weather_index_1_value, value_36, 0);
        lv_obj_set_style_text_color(weather_index_1_value, FG_PRIMARY, 0);
        lv_obj_set_style_text_align(weather_index_1_value, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * weather_index_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_name(weather_index_2, "weather_index_2");
        lv_obj_set_x(weather_index_2, 24);
        lv_obj_set_y(weather_index_2, 242);
        lv_obj_set_width(weather_index_2, 342);
        lv_obj_set_height(weather_index_2, 68);
        lv_obj_set_flag(weather_index_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(weather_index_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(weather_index_2, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(weather_index_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(weather_index_2, 0, 0);
        lv_obj_set_style_pad_all(weather_index_2, 0, 0);
        lv_obj_set_style_radius(weather_index_2, 12, 0);
        lv_obj_t * weather_index_2_icon = lv_label_create(weather_index_2);
        lv_obj_set_name(weather_index_2_icon, "weather_index_2_icon");
        lv_obj_set_x(weather_index_2_icon, 12);
        lv_obj_set_align(weather_index_2_icon, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_2_icon, 32);
        lv_label_set_text(weather_index_2_icon, "");
        lv_obj_set_style_text_font(weather_index_2_icon, icons_20, 0);
        lv_obj_set_style_text_color(weather_index_2_icon, WEATHER_SKY, 0);
        lv_obj_set_style_text_align(weather_index_2_icon, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * weather_index_2_label = lv_label_create(weather_index_2);
        lv_obj_set_name(weather_index_2_label, "weather_index_2_label");
        lv_obj_set_x(weather_index_2_label, 52);
        lv_obj_set_align(weather_index_2_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_2_label, 170);
        lv_label_set_text(weather_index_2_label, "风力");
        lv_obj_set_style_text_font(weather_index_2_label, notification_22, 0);
        lv_obj_set_style_text_color(weather_index_2_label, FG_PRIMARY, 0);

        lv_obj_t * weather_index_2_value = lv_label_create(weather_index_2);
        lv_obj_set_name(weather_index_2_value, "weather_index_2_value");
        lv_obj_set_x(weather_index_2_value, -16);
        lv_obj_set_align(weather_index_2_value, LV_ALIGN_RIGHT_MID);
        lv_obj_set_width(weather_index_2_value, 110);
        lv_label_set_text(weather_index_2_value, "--");
        lv_obj_set_style_text_font(weather_index_2_value, value_36, 0);
        lv_obj_set_style_text_color(weather_index_2_value, FG_PRIMARY, 0);
        lv_obj_set_style_text_align(weather_index_2_value, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * weather_index_3 = lv_obj_create(lv_obj_0);
        lv_obj_set_name(weather_index_3, "weather_index_3");
        lv_obj_set_x(weather_index_3, 24);
        lv_obj_set_y(weather_index_3, 322);
        lv_obj_set_width(weather_index_3, 342);
        lv_obj_set_height(weather_index_3, 68);
        lv_obj_set_flag(weather_index_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(weather_index_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(weather_index_3, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(weather_index_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(weather_index_3, 0, 0);
        lv_obj_set_style_pad_all(weather_index_3, 0, 0);
        lv_obj_set_style_radius(weather_index_3, 12, 0);
        lv_obj_t * weather_index_3_icon = lv_label_create(weather_index_3);
        lv_obj_set_name(weather_index_3_icon, "weather_index_3_icon");
        lv_obj_set_x(weather_index_3_icon, 12);
        lv_obj_set_align(weather_index_3_icon, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_3_icon, 32);
        lv_label_set_text(weather_index_3_icon, "");
        lv_obj_set_style_text_font(weather_index_3_icon, icons_20, 0);
        lv_obj_set_style_text_color(weather_index_3_icon, WEATHER_SUN, 0);
        lv_obj_set_style_text_align(weather_index_3_icon, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * weather_index_3_label = lv_label_create(weather_index_3);
        lv_obj_set_name(weather_index_3_label, "weather_index_3_label");
        lv_obj_set_x(weather_index_3_label, 52);
        lv_obj_set_align(weather_index_3_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(weather_index_3_label, 170);
        lv_label_set_text(weather_index_3_label, "紫外线指数");
        lv_obj_set_style_text_font(weather_index_3_label, notification_22, 0);
        lv_obj_set_style_text_color(weather_index_3_label, FG_PRIMARY, 0);

        lv_obj_t * weather_index_3_value = lv_label_create(weather_index_3);
        lv_obj_set_name(weather_index_3_value, "weather_index_3_value");
        lv_obj_set_x(weather_index_3_value, -16);
        lv_obj_set_align(weather_index_3_value, LV_ALIGN_RIGHT_MID);
        lv_obj_set_width(weather_index_3_value, 110);
        lv_label_set_text(weather_index_3_value, "--");
        lv_obj_set_style_text_font(weather_index_3_value, value_36, 0);
        lv_obj_set_style_text_color(weather_index_3_value, FG_PRIMARY, 0);
        lv_obj_set_style_text_align(weather_index_3_value, LV_TEXT_ALIGN_RIGHT, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

