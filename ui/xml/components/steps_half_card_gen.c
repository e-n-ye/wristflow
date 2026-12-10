/**
 * @file steps_half_card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "steps_half_card_gen.h"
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

lv_obj_t * steps_half_card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * tile_half_0 = tile_half_create(parent, BG_SURFACE);
        lv_obj_set_name_static(tile_half_0, "steps_half_card_#");

        lv_obj_t * icon_image = lv_image_create(tile_half_0);
        lv_obj_set_name(icon_image, "icon_image");
        lv_obj_set_x(icon_image, 14);
        lv_obj_set_y(icon_image, 14);
        lv_obj_set_width(icon_image, 56);
        lv_obj_set_height(icon_image, 56);
        lv_image_set_src(icon_image, card_icon_steps);
        lv_obj_set_flag(icon_image, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * title_label = lv_label_create(tile_half_0);
        lv_obj_set_name(title_label, "title_label");
        lv_obj_set_x(title_label, 84);
        lv_obj_set_y(title_label, 16);
        lv_obj_set_width(title_label, 110);
        lv_label_set_long_mode(title_label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(title_label, "今日步数");
        lv_obj_set_style_text_font(title_label, body_20, 0);
        lv_obj_set_style_text_color(title_label, FG_SECONDARY, 0);

        lv_obj_t * goal_label = lv_label_create(tile_half_0);
        lv_obj_set_name(goal_label, "goal_label");
        lv_obj_set_x(goal_label, 196);
        lv_obj_set_y(goal_label, 16);
        lv_obj_set_width(goal_label, 126);
        lv_label_set_long_mode(goal_label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(goal_label, "63% / 10000");
        lv_obj_set_style_text_font(goal_label, body_20, 0);
        lv_obj_set_style_text_color(goal_label, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(goal_label, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * value_label = lv_label_create(tile_half_0);
        lv_obj_set_name(value_label, "value_label");
        lv_obj_set_x(value_label, 84);
        lv_obj_set_y(value_label, 34);
        lv_obj_set_width(value_label, 238);
        lv_label_set_long_mode(value_label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(value_label, "6,284");
        lv_obj_set_style_text_font(value_label, metric_56, 0);
        lv_obj_set_style_text_color(value_label, FG_PRIMARY, 0);

        lv_obj_t * steps_bars = lv_obj_create(tile_half_0);
        lv_obj_set_name(steps_bars, "steps_bars");
        lv_obj_set_x(steps_bars, 20);
        lv_obj_set_y(steps_bars, 114);
        lv_obj_set_width(steps_bars, 284);
        lv_obj_set_height(steps_bars, 36);
        lv_obj_set_flag(steps_bars, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bars, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(steps_bars, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(steps_bars, 0, 0);
        lv_obj_set_style_pad_all(steps_bars, 0, 0);
        lv_obj_set_style_radius(steps_bars, 0, 0);
        lv_obj_t * steps_bar_0 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_0, "steps_bar_0");
        lv_obj_set_x(steps_bar_0, 0);
        lv_obj_set_y(steps_bar_0, 34);
        lv_obj_set_width(steps_bar_0, 8);
        lv_obj_set_height(steps_bar_0, 2);
        lv_obj_set_flag(steps_bar_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_0, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_0, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_0, 0, 0);
        lv_obj_set_style_radius(steps_bar_0, 0, 0);

        lv_obj_t * steps_bar_1 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_1, "steps_bar_1");
        lv_obj_set_x(steps_bar_1, 12);
        lv_obj_set_y(steps_bar_1, 34);
        lv_obj_set_width(steps_bar_1, 8);
        lv_obj_set_height(steps_bar_1, 2);
        lv_obj_set_flag(steps_bar_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_1, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_1, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_1, 0, 0);
        lv_obj_set_style_radius(steps_bar_1, 0, 0);

        lv_obj_t * steps_bar_2 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_2, "steps_bar_2");
        lv_obj_set_x(steps_bar_2, 24);
        lv_obj_set_y(steps_bar_2, 34);
        lv_obj_set_width(steps_bar_2, 8);
        lv_obj_set_height(steps_bar_2, 2);
        lv_obj_set_flag(steps_bar_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_2, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_2, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_2, 0, 0);
        lv_obj_set_style_radius(steps_bar_2, 0, 0);

        lv_obj_t * steps_bar_3 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_3, "steps_bar_3");
        lv_obj_set_x(steps_bar_3, 36);
        lv_obj_set_y(steps_bar_3, 34);
        lv_obj_set_width(steps_bar_3, 8);
        lv_obj_set_height(steps_bar_3, 2);
        lv_obj_set_flag(steps_bar_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_3, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_3, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_3, 0, 0);
        lv_obj_set_style_radius(steps_bar_3, 0, 0);

        lv_obj_t * steps_bar_4 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_4, "steps_bar_4");
        lv_obj_set_x(steps_bar_4, 48);
        lv_obj_set_y(steps_bar_4, 34);
        lv_obj_set_width(steps_bar_4, 8);
        lv_obj_set_height(steps_bar_4, 2);
        lv_obj_set_flag(steps_bar_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_4, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_4, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_4, 0, 0);
        lv_obj_set_style_radius(steps_bar_4, 0, 0);

        lv_obj_t * steps_bar_5 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_5, "steps_bar_5");
        lv_obj_set_x(steps_bar_5, 60);
        lv_obj_set_y(steps_bar_5, 34);
        lv_obj_set_width(steps_bar_5, 8);
        lv_obj_set_height(steps_bar_5, 2);
        lv_obj_set_flag(steps_bar_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_5, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_5, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_5, 0, 0);
        lv_obj_set_style_radius(steps_bar_5, 0, 0);

        lv_obj_t * steps_bar_6 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_6, "steps_bar_6");
        lv_obj_set_x(steps_bar_6, 72);
        lv_obj_set_y(steps_bar_6, 30);
        lv_obj_set_width(steps_bar_6, 8);
        lv_obj_set_height(steps_bar_6, 6);
        lv_obj_set_flag(steps_bar_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_6, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_6, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_6, 0, 0);
        lv_obj_set_style_radius(steps_bar_6, 0, 0);

        lv_obj_t * steps_bar_7 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_7, "steps_bar_7");
        lv_obj_set_x(steps_bar_7, 84);
        lv_obj_set_y(steps_bar_7, 22);
        lv_obj_set_width(steps_bar_7, 8);
        lv_obj_set_height(steps_bar_7, 14);
        lv_obj_set_flag(steps_bar_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_7, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_7, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_7, 0, 0);
        lv_obj_set_style_radius(steps_bar_7, 0, 0);

        lv_obj_t * steps_bar_8 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_8, "steps_bar_8");
        lv_obj_set_x(steps_bar_8, 96);
        lv_obj_set_y(steps_bar_8, 14);
        lv_obj_set_width(steps_bar_8, 8);
        lv_obj_set_height(steps_bar_8, 22);
        lv_obj_set_flag(steps_bar_8, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_8, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_8, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_8, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_8, 0, 0);
        lv_obj_set_style_radius(steps_bar_8, 0, 0);

        lv_obj_t * steps_bar_9 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_9, "steps_bar_9");
        lv_obj_set_x(steps_bar_9, 108);
        lv_obj_set_y(steps_bar_9, 24);
        lv_obj_set_width(steps_bar_9, 8);
        lv_obj_set_height(steps_bar_9, 12);
        lv_obj_set_flag(steps_bar_9, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_9, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_9, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_9, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_9, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_9, 0, 0);
        lv_obj_set_style_radius(steps_bar_9, 0, 0);

        lv_obj_t * steps_bar_10 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_10, "steps_bar_10");
        lv_obj_set_x(steps_bar_10, 120);
        lv_obj_set_y(steps_bar_10, 26);
        lv_obj_set_width(steps_bar_10, 8);
        lv_obj_set_height(steps_bar_10, 10);
        lv_obj_set_flag(steps_bar_10, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_10, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_10, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_10, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_10, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_10, 0, 0);
        lv_obj_set_style_radius(steps_bar_10, 0, 0);

        lv_obj_t * steps_bar_11 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_11, "steps_bar_11");
        lv_obj_set_x(steps_bar_11, 132);
        lv_obj_set_y(steps_bar_11, 18);
        lv_obj_set_width(steps_bar_11, 8);
        lv_obj_set_height(steps_bar_11, 18);
        lv_obj_set_flag(steps_bar_11, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_11, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_11, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_11, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_11, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_11, 0, 0);
        lv_obj_set_style_radius(steps_bar_11, 0, 0);

        lv_obj_t * steps_bar_12 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_12, "steps_bar_12");
        lv_obj_set_x(steps_bar_12, 144);
        lv_obj_set_y(steps_bar_12, 0);
        lv_obj_set_width(steps_bar_12, 8);
        lv_obj_set_height(steps_bar_12, 36);
        lv_obj_set_flag(steps_bar_12, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_12, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_12, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_12, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_12, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_12, 0, 0);
        lv_obj_set_style_radius(steps_bar_12, 0, 0);

        lv_obj_t * steps_bar_13 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_13, "steps_bar_13");
        lv_obj_set_x(steps_bar_13, 156);
        lv_obj_set_y(steps_bar_13, 20);
        lv_obj_set_width(steps_bar_13, 8);
        lv_obj_set_height(steps_bar_13, 16);
        lv_obj_set_flag(steps_bar_13, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_13, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_13, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_13, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_13, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_13, 0, 0);
        lv_obj_set_style_radius(steps_bar_13, 0, 0);

        lv_obj_t * steps_bar_14 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_14, "steps_bar_14");
        lv_obj_set_x(steps_bar_14, 168);
        lv_obj_set_y(steps_bar_14, 28);
        lv_obj_set_width(steps_bar_14, 8);
        lv_obj_set_height(steps_bar_14, 8);
        lv_obj_set_flag(steps_bar_14, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_14, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_14, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_14, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_14, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_14, 0, 0);
        lv_obj_set_style_radius(steps_bar_14, 0, 0);

        lv_obj_t * steps_bar_15 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_15, "steps_bar_15");
        lv_obj_set_x(steps_bar_15, 180);
        lv_obj_set_y(steps_bar_15, 34);
        lv_obj_set_width(steps_bar_15, 8);
        lv_obj_set_height(steps_bar_15, 2);
        lv_obj_set_flag(steps_bar_15, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_15, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_15, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_15, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_15, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_15, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_15, 0, 0);
        lv_obj_set_style_radius(steps_bar_15, 0, 0);

        lv_obj_t * steps_bar_16 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_16, "steps_bar_16");
        lv_obj_set_x(steps_bar_16, 192);
        lv_obj_set_y(steps_bar_16, 34);
        lv_obj_set_width(steps_bar_16, 8);
        lv_obj_set_height(steps_bar_16, 2);
        lv_obj_set_flag(steps_bar_16, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_16, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_16, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_16, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_16, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_16, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_16, 0, 0);
        lv_obj_set_style_radius(steps_bar_16, 0, 0);

        lv_obj_t * steps_bar_17 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_17, "steps_bar_17");
        lv_obj_set_x(steps_bar_17, 204);
        lv_obj_set_y(steps_bar_17, 34);
        lv_obj_set_width(steps_bar_17, 8);
        lv_obj_set_height(steps_bar_17, 2);
        lv_obj_set_flag(steps_bar_17, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_17, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_17, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_17, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_17, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_17, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_17, 0, 0);
        lv_obj_set_style_radius(steps_bar_17, 0, 0);

        lv_obj_t * steps_bar_18 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_18, "steps_bar_18");
        lv_obj_set_x(steps_bar_18, 216);
        lv_obj_set_y(steps_bar_18, 34);
        lv_obj_set_width(steps_bar_18, 8);
        lv_obj_set_height(steps_bar_18, 2);
        lv_obj_set_flag(steps_bar_18, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_18, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_18, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_18, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_18, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_18, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_18, 0, 0);
        lv_obj_set_style_radius(steps_bar_18, 0, 0);

        lv_obj_t * steps_bar_19 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_19, "steps_bar_19");
        lv_obj_set_x(steps_bar_19, 228);
        lv_obj_set_y(steps_bar_19, 34);
        lv_obj_set_width(steps_bar_19, 8);
        lv_obj_set_height(steps_bar_19, 2);
        lv_obj_set_flag(steps_bar_19, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_19, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_19, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_19, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_19, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_19, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_19, 0, 0);
        lv_obj_set_style_radius(steps_bar_19, 0, 0);

        lv_obj_t * steps_bar_20 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_20, "steps_bar_20");
        lv_obj_set_x(steps_bar_20, 240);
        lv_obj_set_y(steps_bar_20, 34);
        lv_obj_set_width(steps_bar_20, 8);
        lv_obj_set_height(steps_bar_20, 2);
        lv_obj_set_flag(steps_bar_20, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_20, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_20, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_20, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_20, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_20, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_20, 0, 0);
        lv_obj_set_style_radius(steps_bar_20, 0, 0);

        lv_obj_t * steps_bar_21 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_21, "steps_bar_21");
        lv_obj_set_x(steps_bar_21, 252);
        lv_obj_set_y(steps_bar_21, 34);
        lv_obj_set_width(steps_bar_21, 8);
        lv_obj_set_height(steps_bar_21, 2);
        lv_obj_set_flag(steps_bar_21, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_21, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_21, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_21, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_21, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_21, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_21, 0, 0);
        lv_obj_set_style_radius(steps_bar_21, 0, 0);

        lv_obj_t * steps_bar_22 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_22, "steps_bar_22");
        lv_obj_set_x(steps_bar_22, 264);
        lv_obj_set_y(steps_bar_22, 34);
        lv_obj_set_width(steps_bar_22, 8);
        lv_obj_set_height(steps_bar_22, 2);
        lv_obj_set_flag(steps_bar_22, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_22, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_22, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_22, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_22, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_22, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_22, 0, 0);
        lv_obj_set_style_radius(steps_bar_22, 0, 0);

        lv_obj_t * steps_bar_23 = lv_obj_create(steps_bars);
        lv_obj_set_name(steps_bar_23, "steps_bar_23");
        lv_obj_set_x(steps_bar_23, 276);
        lv_obj_set_y(steps_bar_23, 34);
        lv_obj_set_width(steps_bar_23, 8);
        lv_obj_set_height(steps_bar_23, 2);
        lv_obj_set_flag(steps_bar_23, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(steps_bar_23, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(steps_bar_23, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(steps_bar_23, ACTIVITY_STEPS, 0);
        lv_obj_set_style_bg_opa(steps_bar_23, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(steps_bar_23, 0, 0);
        lv_obj_set_style_pad_all(steps_bar_23, 0, 0);
        lv_obj_set_style_radius(steps_bar_23, 0, 0);

        lv_obj_t * axis_start = lv_label_create(tile_half_0);
        lv_obj_set_name(axis_start, "axis_start");
        lv_obj_set_x(axis_start, 20);
        lv_obj_set_y(axis_start, 152);
        lv_label_set_text(axis_start, "00");
        lv_obj_set_style_text_font(axis_start, aod_preview_14, 0);
        lv_obj_set_style_text_color(axis_start, FG_MUTED, 0);

        lv_obj_t * axis_mid = lv_label_create(tile_half_0);
        lv_obj_set_name(axis_mid, "axis_mid");
        lv_obj_set_x(axis_mid, 148);
        lv_obj_set_y(axis_mid, 152);
        lv_obj_set_width(axis_mid, 40);
        lv_label_set_text(axis_mid, "12");
        lv_obj_set_style_text_font(axis_mid, aod_preview_14, 0);
        lv_obj_set_style_text_color(axis_mid, FG_MUTED, 0);
        lv_obj_set_style_text_align(axis_mid, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * axis_end = lv_label_create(tile_half_0);
        lv_obj_set_name(axis_end, "axis_end");
        lv_obj_set_x(axis_end, 264);
        lv_obj_set_y(axis_end, 152);
        lv_obj_set_width(axis_end, 40);
        lv_label_set_text(axis_end, "24");
        lv_obj_set_style_text_font(axis_end, aod_preview_14, 0);
        lv_obj_set_style_text_color(axis_end, FG_MUTED, 0);
        lv_obj_set_style_text_align(axis_end, LV_TEXT_ALIGN_RIGHT, 0);

        the_root = tile_half_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

