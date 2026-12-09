/**
 * @file breathing_result_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "breathing_result_gen.h"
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

lv_obj_t * breathing_result_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t surface_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&surface_pressed);

        lv_style_set_bg_color(&surface_pressed, BG_SURFACE_PRESSED);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "breathing_result_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 374);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);
        lv_obj_set_style_text_font(lv_obj_0, title_24, 0);
        lv_obj_set_style_text_color(lv_obj_0, FG_PRIMARY, 0);

        lv_obj_t * lv_image_0 = lv_image_create(lv_obj_0);
        lv_image_set_src(lv_image_0, menu_breathing_56);
        lv_obj_set_x(lv_image_0, 167);
        lv_obj_set_y(lv_image_0, 0);
        lv_obj_set_width(lv_image_0, 56);
        lv_obj_set_height(lv_image_0, 56);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_0, 24);
        lv_obj_set_y(lv_label_0, 66);
        lv_obj_set_width(lv_label_0, 342);
        lv_label_set_text(lv_label_0, "训练完成");
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_1, 40);
        lv_obj_set_y(lv_label_1, 118);
        lv_label_set_text(lv_label_1, "训练前");
        lv_obj_set_style_text_color(lv_label_1, FG_SECONDARY, 0);

        lv_obj_t * breathing_before = lv_label_create(lv_obj_0);
        lv_obj_set_name(breathing_before, "breathing_before");
        lv_obj_set_x(breathing_before, 150);
        lv_obj_set_y(breathing_before, 118);
        lv_obj_set_width(breathing_before, 200);
        lv_label_set_text(breathing_before, "--次/分");
        lv_obj_set_style_text_align(breathing_before, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_2, 40);
        lv_obj_set_y(lv_label_2, 164);
        lv_label_set_text(lv_label_2, "训练后");
        lv_obj_set_style_text_color(lv_label_2, FG_SECONDARY, 0);

        lv_obj_t * breathing_after = lv_label_create(lv_obj_0);
        lv_obj_set_name(breathing_after, "breathing_after");
        lv_obj_set_x(breathing_after, 150);
        lv_obj_set_y(breathing_after, 164);
        lv_obj_set_width(breathing_after, 200);
        lv_label_set_text(breathing_after, "--次/分");
        lv_obj_set_style_text_align(breathing_after, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_3, 40);
        lv_obj_set_y(lv_label_3, 210);
        lv_label_set_text(lv_label_3, "时长");
        lv_obj_set_style_text_color(lv_label_3, FG_SECONDARY, 0);

        lv_obj_t * breathing_result_minutes = lv_label_create(lv_obj_0);
        lv_obj_set_name(breathing_result_minutes, "breathing_result_minutes");
        lv_obj_set_x(breathing_result_minutes, 150);
        lv_obj_set_y(breathing_result_minutes, 210);
        lv_obj_set_width(breathing_result_minutes, 200);
        lv_label_set_text(breathing_result_minutes, "1分钟");
        lv_obj_set_style_text_align(breathing_result_minutes, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * breathing_done = lv_button_create(lv_obj_0);
        lv_obj_set_name(breathing_done, "breathing_done");
        lv_obj_set_x(breathing_done, 30);
        lv_obj_set_y(breathing_done, 289);
        lv_obj_set_width(breathing_done, 330);
        lv_obj_set_height(breathing_done, 66);
        lv_obj_set_style_bg_color(breathing_done, BG_SURFACE_SUBTLE, 0);
        lv_obj_set_style_radius(breathing_done, 33, 0);
        lv_obj_set_style_shadow_width(breathing_done, 0, 0);
        lv_obj_set_style_pad_all(breathing_done, 0, 0);
        lv_obj_add_style(breathing_done, &surface_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_4 = lv_label_create(breathing_done);
        lv_obj_set_align(lv_label_4, LV_ALIGN_CENTER);
        lv_label_set_text(lv_label_4, "完成");
        lv_obj_set_style_text_font(lv_label_4, value_36, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

