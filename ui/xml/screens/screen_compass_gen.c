/**
 * @file screen_compass_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_compass_gen.h"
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

lv_obj_t * screen_compass_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * compass_page = lv_obj_create(NULL);
        lv_obj_set_name_static(compass_page, "screen_compass_#");
        lv_obj_set_name(compass_page, "compass_page");
        lv_obj_set_width(compass_page, 390);
        lv_obj_set_height(compass_page, 450);
        lv_obj_set_flag(compass_page, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(compass_page, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(compass_page, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(compass_page, 0, 0);
        lv_obj_set_style_pad_all(compass_page, 0, 0);
        lv_obj_set_style_radius(compass_page, 0, 0);
        lv_obj_set_style_text_color(compass_page, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(compass_page, title_24, 0);

        lv_obj_t * app_back = lv_button_create(compass_page);
        lv_obj_set_name(app_back, "app_back");
        lv_obj_set_x(app_back, 24);
        lv_obj_set_y(app_back, 18);
        lv_obj_set_width(app_back, 222);
        lv_obj_set_height(app_back, 48);
        lv_obj_set_style_bg_opa(app_back, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(app_back, 0, 0);
        lv_obj_set_style_shadow_width(app_back, 0, 0);
        lv_obj_set_style_pad_all(app_back, 0, 0);
        lv_obj_t * lv_label_0 = lv_label_create(app_back);
        lv_obj_set_x(lv_label_0, 1);
        lv_obj_set_align(lv_label_0, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_0, "");
        lv_obj_set_style_text_font(lv_label_0, icons_20, 0);

        lv_obj_t * lv_label_1 = lv_label_create(app_back);
        lv_obj_set_x(lv_label_1, 30);
        lv_obj_set_align(lv_label_1, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_1, "指南针");
        lv_obj_set_style_text_font(lv_label_1, title_24, 0);

        lv_obj_t * compass_clock = lv_label_create(compass_page);
        lv_obj_set_name(compass_clock, "compass_clock");
        lv_obj_set_x(compass_clock, 270);
        lv_obj_set_y(compass_clock, 26);
        lv_obj_set_width(compass_clock, 96);
        lv_label_set_text(compass_clock, "13:40");
        lv_obj_set_style_text_font(compass_clock, title_24, 0);
        lv_obj_set_style_text_align(compass_clock, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * compass_dial = lv_obj_create(compass_page);
        lv_obj_set_name(compass_dial, "compass_dial");
        lv_obj_set_x(compass_dial, 0);
        lv_obj_set_y(compass_dial, 66);
        lv_obj_set_width(compass_dial, 390);
        lv_obj_set_height(compass_dial, 384);
        lv_obj_set_flag(compass_dial, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(compass_dial, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(compass_dial, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(compass_dial, 0, 0);
        lv_obj_set_style_pad_all(compass_dial, 0, 0);
        lv_obj_set_style_radius(compass_dial, 0, 0);
        lv_obj_t * compass_tape = lv_obj_create(compass_dial);
        lv_obj_set_name(compass_tape, "compass_tape");
        lv_obj_set_x(compass_tape, 24);
        lv_obj_set_y(compass_tape, 28);
        lv_obj_set_width(compass_tape, 342);
        lv_obj_set_height(compass_tape, 52);
        lv_obj_set_flag(compass_tape, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(compass_tape, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(compass_tape, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(compass_tape, 0, 0);
        lv_obj_set_style_pad_all(compass_tape, 0, 0);
        lv_obj_set_style_radius(compass_tape, 0, 0);
        lv_obj_set_style_text_font(compass_tape, body_20, 0);

        lv_obj_t * compass_index = lv_obj_create(compass_dial);
        lv_obj_set_name(compass_index, "compass_index");
        lv_obj_set_x(compass_index, 193);
        lv_obj_set_y(compass_index, 84);
        lv_obj_set_width(compass_index, 4);
        lv_obj_set_height(compass_index, 12);
        lv_obj_set_flag(compass_index, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(compass_index, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(compass_index, FG_DANGER, 0);
        lv_obj_set_style_bg_opa(compass_index, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(compass_index, 0, 0);
        lv_obj_set_style_radius(compass_index, 2, 0);
        lv_obj_set_style_pad_all(compass_index, 0, 0);

        lv_obj_t * compass_heading = lv_label_create(compass_dial);
        lv_obj_set_name(compass_heading, "compass_heading");
        lv_obj_set_x(compass_heading, 45);
        lv_obj_set_y(compass_heading, 140);
        lv_obj_set_width(compass_heading, 300);
        lv_obj_set_height(compass_heading, 72);
        lv_label_set_text(compass_heading, "305°");
        lv_obj_set_style_text_font(compass_heading, metric_56, 0);
        lv_obj_set_style_text_align(compass_heading, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * compass_direction = lv_label_create(compass_dial);
        lv_obj_set_name(compass_direction, "compass_direction");
        lv_obj_set_x(compass_direction, 45);
        lv_obj_set_y(compass_direction, 250);
        lv_obj_set_width(compass_direction, 300);
        lv_label_set_text(compass_direction, "西北");
        lv_obj_set_style_text_color(compass_direction, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(compass_direction, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * compass_unavailable = lv_label_create(compass_dial);
        lv_obj_set_name(compass_unavailable, "compass_unavailable");
        lv_obj_set_x(compass_unavailable, 24);
        lv_obj_set_y(compass_unavailable, 158);
        lv_obj_set_width(compass_unavailable, 342);
        lv_label_set_text(compass_unavailable, "暂时无法读取方向");
        lv_obj_set_flag(compass_unavailable, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_style_text_font(compass_unavailable, notification_22, 0);
        lv_obj_set_style_text_align(compass_unavailable, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * compass_status = lv_label_create(compass_dial);
        lv_obj_set_name(compass_status, "compass_status");
        lv_obj_set_x(compass_status, 24);
        lv_obj_set_y(compass_status, 196);
        lv_obj_set_width(compass_status, 342);
        lv_label_set_text(compass_status, "");
        lv_obj_set_style_text_font(compass_status, body_20, 0);
        lv_obj_set_style_text_color(compass_status, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(compass_status, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * compass_notice = lv_label_create(compass_dial);
        lv_obj_set_name(compass_notice, "compass_notice");
        lv_obj_set_x(compass_notice, 24);
        lv_obj_set_y(compass_notice, 354);
        lv_obj_set_width(compass_notice, 342);
        lv_obj_set_height(compass_notice, 26);
        lv_label_set_text(compass_notice, "");
        lv_obj_set_style_text_font(compass_notice, body_20, 0);
        lv_obj_set_style_text_color(compass_notice, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(compass_notice, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * compass_calibration_panel = compass_calibration_create(compass_page);
        lv_obj_set_name(compass_calibration_panel, "compass_calibration_panel");
        lv_obj_set_flag(compass_calibration_panel, LV_OBJ_FLAG_HIDDEN, true);

        the_root = compass_page;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

