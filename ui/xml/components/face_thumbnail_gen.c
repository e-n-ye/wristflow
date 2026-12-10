/**
 * @file face_thumbnail_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "face_thumbnail_gen.h"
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

lv_obj_t * face_thumbnail_create(lv_obj_t * parent, bool simple)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "face_thumbnail_#");
        lv_obj_set_y(lv_obj_0, 12);
        lv_obj_set_width(lv_obj_0, 234);
        lv_obj_set_height(lv_obj_0, 280);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_border_width(lv_obj_0, 1, 0);
        lv_obj_set_style_border_color(lv_obj_0, THUMBNAIL_BORDER, 0);
        lv_obj_set_style_radius(lv_obj_0, 24, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);

        lv_obj_t * thumb_large_hour = lv_label_create(lv_obj_0);
        lv_obj_set_name(thumb_large_hour, "thumb_large_hour");
        lv_obj_set_x(thumb_large_hour, 0);
        lv_obj_set_y(thumb_large_hour, 40);
        lv_obj_set_width(thumb_large_hour, 234);
        lv_label_set_text(thumb_large_hour, "10");
        lv_obj_set_style_text_font(thumb_large_hour, clock_80, 0);
        lv_obj_set_style_text_color(thumb_large_hour, ACCENT_SYSTEM, 0);
        lv_obj_set_style_text_align(thumb_large_hour, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_flag(thumb_large_hour, LV_OBJ_FLAG_HIDDEN, simple);

        lv_obj_t * thumb_large_minute = lv_label_create(lv_obj_0);
        lv_obj_set_name(thumb_large_minute, "thumb_large_minute");
        lv_obj_set_x(thumb_large_minute, 0);
        lv_obj_set_y(thumb_large_minute, 140);
        lv_obj_set_width(thumb_large_minute, 234);
        lv_label_set_text(thumb_large_minute, "08");
        lv_obj_set_style_text_font(thumb_large_minute, clock_80, 0);
        lv_obj_set_style_text_color(thumb_large_minute, ACCENT_SYSTEM, 0);
        lv_obj_set_style_text_align(thumb_large_minute, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_flag(thumb_large_minute, LV_OBJ_FLAG_HIDDEN, simple);

        lv_obj_t * thumb_simple = lv_label_create(lv_obj_0);
        lv_obj_set_name(thumb_simple, "thumb_simple");
        lv_obj_set_x(thumb_simple, 0);
        lv_obj_set_y(thumb_simple, 111);
        lv_obj_set_width(thumb_simple, 234);
        lv_label_set_text(thumb_simple, "22:48");
        lv_obj_set_style_text_font(thumb_simple, value_36, 0);
        lv_obj_set_style_text_align(thumb_simple, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_flag(thumb_simple, LV_OBJ_FLAG_HIDDEN, true);

        lv_obj_t * thumb_stack = lv_obj_create(lv_obj_0);
        lv_obj_set_name(thumb_stack, "thumb_stack");
        lv_obj_set_x(thumb_stack, 0);
        lv_obj_set_y(thumb_stack, 0);
        lv_obj_set_width(thumb_stack, 234);
        lv_obj_set_height(thumb_stack, 280);
        lv_obj_set_flag(thumb_stack, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(thumb_stack, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(thumb_stack, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(thumb_stack, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(thumb_stack, 0, 0);
        lv_obj_set_style_pad_all(thumb_stack, 0, 0);
        lv_obj_set_style_radius(thumb_stack, 0, 0);
        lv_obj_set_style_text_color(thumb_stack, FG_PRIMARY, 0);
        lv_obj_t * lv_label_0 = lv_label_create(thumb_stack);
        lv_obj_set_x(lv_label_0, 18);
        lv_obj_set_y(lv_label_0, 46);
        lv_obj_set_width(lv_label_0, 200);
        lv_label_set_text(lv_label_0, "10:08");
        lv_obj_set_style_text_font(lv_label_0, value_36, 0);

        lv_obj_t * lv_label_1 = lv_label_create(thumb_stack);
        lv_obj_set_x(lv_label_1, 20);
        lv_obj_set_y(lv_label_1, 94);
        lv_obj_set_width(lv_label_1, 200);
        lv_label_set_text(lv_label_1, "12月3日 周四");
        lv_obj_set_style_text_font(lv_label_1, aod_preview_14, 0);
        lv_obj_set_style_text_color(lv_label_1, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(thumb_stack);
        lv_obj_set_x(lv_obj_1, 18);
        lv_obj_set_y(lv_obj_1, 124);
        lv_obj_set_width(lv_obj_1, 198);
        lv_obj_set_height(lv_obj_1, 1);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_1, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_radius(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);

        lv_obj_t * lv_obj_2 = lv_obj_create(thumb_stack);
        lv_obj_set_x(lv_obj_2, 20);
        lv_obj_set_y(lv_obj_2, 138);
        lv_obj_set_width(lv_obj_2, 196);
        lv_obj_set_height(lv_obj_2, 24);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_radius(lv_obj_2, 0, 0);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_3, 0);
        lv_obj_set_y(lv_obj_3, 22);
        lv_obj_set_width(lv_obj_3, 6);
        lv_obj_set_height(lv_obj_3, 2);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_3, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_style_radius(lv_obj_3, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_4, 10);
        lv_obj_set_y(lv_obj_4, 22);
        lv_obj_set_width(lv_obj_4, 6);
        lv_obj_set_height(lv_obj_4, 2);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_4, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_radius(lv_obj_4, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);

        lv_obj_t * lv_obj_5 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_5, 20);
        lv_obj_set_y(lv_obj_5, 22);
        lv_obj_set_width(lv_obj_5, 6);
        lv_obj_set_height(lv_obj_5, 2);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_5, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_5, 0, 0);
        lv_obj_set_style_radius(lv_obj_5, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_5, 0, 0);

        lv_obj_t * lv_obj_6 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_6, 30);
        lv_obj_set_y(lv_obj_6, 22);
        lv_obj_set_width(lv_obj_6, 6);
        lv_obj_set_height(lv_obj_6, 2);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_6, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_6, 0, 0);
        lv_obj_set_style_radius(lv_obj_6, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_6, 0, 0);

        lv_obj_t * lv_obj_7 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_7, 40);
        lv_obj_set_y(lv_obj_7, 22);
        lv_obj_set_width(lv_obj_7, 6);
        lv_obj_set_height(lv_obj_7, 2);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_7, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_7, 0, 0);
        lv_obj_set_style_radius(lv_obj_7, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_7, 0, 0);

        lv_obj_t * lv_obj_8 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_8, 50);
        lv_obj_set_y(lv_obj_8, 22);
        lv_obj_set_width(lv_obj_8, 6);
        lv_obj_set_height(lv_obj_8, 2);
        lv_obj_set_flag(lv_obj_8, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_8, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_8, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_8, 0, 0);
        lv_obj_set_style_radius(lv_obj_8, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_8, 0, 0);

        lv_obj_t * lv_obj_9 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_9, 60);
        lv_obj_set_y(lv_obj_9, 20);
        lv_obj_set_width(lv_obj_9, 6);
        lv_obj_set_height(lv_obj_9, 4);
        lv_obj_set_flag(lv_obj_9, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_9, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_9, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_9, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_9, 0, 0);
        lv_obj_set_style_radius(lv_obj_9, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_9, 0, 0);

        lv_obj_t * lv_obj_10 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_10, 70);
        lv_obj_set_y(lv_obj_10, 18);
        lv_obj_set_width(lv_obj_10, 6);
        lv_obj_set_height(lv_obj_10, 6);
        lv_obj_set_flag(lv_obj_10, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_10, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_10, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_10, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_10, 0, 0);
        lv_obj_set_style_radius(lv_obj_10, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_10, 0, 0);

        lv_obj_t * lv_obj_11 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_11, 80);
        lv_obj_set_y(lv_obj_11, 14);
        lv_obj_set_width(lv_obj_11, 6);
        lv_obj_set_height(lv_obj_11, 10);
        lv_obj_set_flag(lv_obj_11, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_11, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_11, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_11, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_11, 0, 0);
        lv_obj_set_style_radius(lv_obj_11, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_11, 0, 0);

        lv_obj_t * lv_obj_12 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_12, 90);
        lv_obj_set_y(lv_obj_12, 10);
        lv_obj_set_width(lv_obj_12, 6);
        lv_obj_set_height(lv_obj_12, 14);
        lv_obj_set_flag(lv_obj_12, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_12, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_12, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_12, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_12, 0, 0);
        lv_obj_set_style_radius(lv_obj_12, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_12, 0, 0);

        lv_obj_t * lv_obj_13 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_13, 100);
        lv_obj_set_y(lv_obj_13, 6);
        lv_obj_set_width(lv_obj_13, 6);
        lv_obj_set_height(lv_obj_13, 18);
        lv_obj_set_flag(lv_obj_13, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_13, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_13, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_13, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_13, 0, 0);
        lv_obj_set_style_radius(lv_obj_13, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_13, 0, 0);

        lv_obj_t * lv_obj_14 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_14, 110);
        lv_obj_set_y(lv_obj_14, 2);
        lv_obj_set_width(lv_obj_14, 6);
        lv_obj_set_height(lv_obj_14, 22);
        lv_obj_set_flag(lv_obj_14, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_14, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_14, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_14, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_14, 0, 0);
        lv_obj_set_style_radius(lv_obj_14, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_14, 0, 0);

        lv_obj_t * lv_obj_15 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_15, 120);
        lv_obj_set_y(lv_obj_15, 10);
        lv_obj_set_width(lv_obj_15, 6);
        lv_obj_set_height(lv_obj_15, 14);
        lv_obj_set_flag(lv_obj_15, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_15, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_15, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_15, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_15, 0, 0);
        lv_obj_set_style_radius(lv_obj_15, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_15, 0, 0);

        lv_obj_t * lv_obj_16 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_16, 130);
        lv_obj_set_y(lv_obj_16, 14);
        lv_obj_set_width(lv_obj_16, 6);
        lv_obj_set_height(lv_obj_16, 10);
        lv_obj_set_flag(lv_obj_16, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_16, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_16, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_16, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_16, 0, 0);
        lv_obj_set_style_radius(lv_obj_16, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_16, 0, 0);

        lv_obj_t * lv_obj_17 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_17, 140);
        lv_obj_set_y(lv_obj_17, 18);
        lv_obj_set_width(lv_obj_17, 6);
        lv_obj_set_height(lv_obj_17, 6);
        lv_obj_set_flag(lv_obj_17, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_17, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_17, FACE_STACK_ACCENT, 0);
        lv_obj_set_style_bg_opa(lv_obj_17, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_17, 0, 0);
        lv_obj_set_style_radius(lv_obj_17, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_17, 0, 0);

        lv_obj_t * lv_obj_18 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_18, 150);
        lv_obj_set_y(lv_obj_18, 22);
        lv_obj_set_width(lv_obj_18, 6);
        lv_obj_set_height(lv_obj_18, 2);
        lv_obj_set_flag(lv_obj_18, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_18, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_18, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_18, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_18, 0, 0);
        lv_obj_set_style_radius(lv_obj_18, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_18, 0, 0);

        lv_obj_t * lv_obj_19 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_19, 160);
        lv_obj_set_y(lv_obj_19, 22);
        lv_obj_set_width(lv_obj_19, 6);
        lv_obj_set_height(lv_obj_19, 2);
        lv_obj_set_flag(lv_obj_19, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_19, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_19, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_19, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_19, 0, 0);
        lv_obj_set_style_radius(lv_obj_19, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_19, 0, 0);

        lv_obj_t * lv_obj_20 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_20, 170);
        lv_obj_set_y(lv_obj_20, 22);
        lv_obj_set_width(lv_obj_20, 6);
        lv_obj_set_height(lv_obj_20, 2);
        lv_obj_set_flag(lv_obj_20, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_20, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_20, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_20, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_20, 0, 0);
        lv_obj_set_style_radius(lv_obj_20, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_20, 0, 0);

        lv_obj_t * lv_obj_21 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_21, 180);
        lv_obj_set_y(lv_obj_21, 22);
        lv_obj_set_width(lv_obj_21, 6);
        lv_obj_set_height(lv_obj_21, 2);
        lv_obj_set_flag(lv_obj_21, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_21, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_21, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_21, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_21, 0, 0);
        lv_obj_set_style_radius(lv_obj_21, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_21, 0, 0);

        lv_obj_t * lv_obj_22 = lv_obj_create(lv_obj_2);
        lv_obj_set_x(lv_obj_22, 190);
        lv_obj_set_y(lv_obj_22, 22);
        lv_obj_set_width(lv_obj_22, 6);
        lv_obj_set_height(lv_obj_22, 2);
        lv_obj_set_flag(lv_obj_22, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_22, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_22, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_22, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_22, 0, 0);
        lv_obj_set_style_radius(lv_obj_22, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_22, 0, 0);

        lv_obj_t * lv_obj_23 = lv_obj_create(thumb_stack);
        lv_obj_set_x(lv_obj_23, 18);
        lv_obj_set_y(lv_obj_23, 176);
        lv_obj_set_width(lv_obj_23, 198);
        lv_obj_set_height(lv_obj_23, 1);
        lv_obj_set_flag(lv_obj_23, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_23, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_23, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(lv_obj_23, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_23, 0, 0);
        lv_obj_set_style_radius(lv_obj_23, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_23, 0, 0);

        lv_obj_t * lv_label_2 = lv_label_create(thumb_stack);
        lv_obj_set_x(lv_label_2, 20);
        lv_obj_set_y(lv_label_2, 192);
        lv_label_set_text(lv_label_2, "");
        lv_obj_set_style_text_font(lv_label_2, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_2, FACE_STACK_ACCENT, 0);

        lv_obj_t * lv_label_3 = lv_label_create(thumb_stack);
        lv_obj_set_x(lv_label_3, 50);
        lv_obj_set_y(lv_label_3, 190);
        lv_label_set_text(lv_label_3, "07:00");
        lv_obj_set_style_text_font(lv_label_3, body_20, 0);

        lv_obj_t * thumb_mark = lv_obj_create(lv_obj_0);
        lv_obj_set_name(thumb_mark, "thumb_mark");
        lv_obj_set_x(thumb_mark, 0);
        lv_obj_set_y(thumb_mark, 0);
        lv_obj_set_width(thumb_mark, 234);
        lv_obj_set_height(thumb_mark, 280);
        lv_obj_set_flag(thumb_mark, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(thumb_mark, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(thumb_mark, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(thumb_mark, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(thumb_mark, 0, 0);
        lv_obj_set_style_pad_all(thumb_mark, 0, 0);
        lv_obj_set_style_radius(thumb_mark, 0, 0);
        lv_obj_set_style_text_color(thumb_mark, FG_PRIMARY, 0);
        lv_obj_t * lv_obj_24 = lv_obj_create(thumb_mark);
        lv_obj_set_x(lv_obj_24, 105);
        lv_obj_set_y(lv_obj_24, 216);
        lv_obj_set_width(lv_obj_24, 24);
        lv_obj_set_height(lv_obj_24, 20);
        lv_obj_set_flag(lv_obj_24, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_24, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_24, BG_SURFACE_PRESSED, 0);
        lv_obj_set_style_bg_opa(lv_obj_24, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_24, 0, 0);
        lv_obj_set_style_radius(lv_obj_24, 5, 0);
        lv_obj_set_style_pad_all(lv_obj_24, 0, 0);
        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_24);
        lv_obj_set_x(lv_label_4, 0);
        lv_obj_set_y(lv_label_4, 2);
        lv_obj_set_width(lv_label_4, 24);
        lv_label_set_text(lv_label_4, "3");
        lv_obj_set_style_text_font(lv_label_4, aod_preview_14, 0);
        lv_obj_set_style_text_align(lv_label_4, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * thumb_mark_dial = lv_obj_create(thumb_mark);
        lv_obj_set_name(thumb_mark_dial, "thumb_mark_dial");
        lv_obj_set_x(thumb_mark_dial, 0);
        lv_obj_set_y(thumb_mark_dial, 0);
        lv_obj_set_width(thumb_mark_dial, 234);
        lv_obj_set_height(thumb_mark_dial, 280);
        lv_obj_set_flag(thumb_mark_dial, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(thumb_mark_dial, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(thumb_mark_dial, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(thumb_mark_dial, 0, 0);
        lv_obj_set_style_pad_all(thumb_mark_dial, 0, 0);
        lv_obj_set_style_radius(thumb_mark_dial, 0, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

