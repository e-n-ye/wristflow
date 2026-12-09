/**
 * @file screen_flashlight_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_flashlight_gen.h"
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

lv_obj_t * screen_flashlight_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_flashlight_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, FG_PRIMARY, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);

        lv_obj_t * flashlight_dot_light = lv_obj_create(lv_obj_0);
        lv_obj_set_name(flashlight_dot_light, "flashlight_dot_light");
        lv_obj_set_x(flashlight_dot_light, 24);
        lv_obj_set_y(flashlight_dot_light, 215);
        lv_obj_set_width(flashlight_dot_light, 6);
        lv_obj_set_height(flashlight_dot_light, 6);
        lv_obj_set_flag(flashlight_dot_light, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(flashlight_dot_light, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(flashlight_dot_light, lv_color_hex(0x1a1a1a), 0);
        lv_obj_set_style_bg_opa(flashlight_dot_light, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(flashlight_dot_light, 0, 0);
        lv_obj_set_style_pad_all(flashlight_dot_light, 0, 0);
        lv_obj_set_style_radius(flashlight_dot_light, 3, 0);

        lv_obj_t * flashlight_dot_strobe = lv_obj_create(lv_obj_0);
        lv_obj_set_name(flashlight_dot_strobe, "flashlight_dot_strobe");
        lv_obj_set_x(flashlight_dot_strobe, 24);
        lv_obj_set_y(flashlight_dot_strobe, 229);
        lv_obj_set_width(flashlight_dot_strobe, 6);
        lv_obj_set_height(flashlight_dot_strobe, 6);
        lv_obj_set_flag(flashlight_dot_strobe, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(flashlight_dot_strobe, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(flashlight_dot_strobe, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(flashlight_dot_strobe, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(flashlight_dot_strobe, 0, 0);
        lv_obj_set_style_pad_all(flashlight_dot_strobe, 0, 0);
        lv_obj_set_style_radius(flashlight_dot_strobe, 3, 0);

        lv_obj_t * flashlight_hint = lv_obj_create(lv_obj_0);
        lv_obj_set_name(flashlight_hint, "flashlight_hint");
        lv_obj_set_x(flashlight_hint, 109);
        lv_obj_set_y(flashlight_hint, 361);
        lv_obj_set_width(flashlight_hint, 172);
        lv_obj_set_height(flashlight_hint, 50);
        lv_obj_set_flag(flashlight_hint, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(flashlight_hint, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(flashlight_hint, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(flashlight_hint, lv_color_hex(0x262626), 0);
        lv_obj_set_style_bg_opa(flashlight_hint, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(flashlight_hint, 0, 0);
        lv_obj_set_style_pad_all(flashlight_hint, 0, 0);
        lv_obj_set_style_radius(flashlight_hint, 25, 0);
        lv_obj_t * lv_image_0 = lv_image_create(flashlight_hint);
        lv_image_set_src(lv_image_0, flashlight_hint_chevron);
        lv_obj_set_align(lv_image_0, LV_ALIGN_LEFT_MID);
        lv_obj_set_x(lv_image_0, 20);
        lv_obj_set_width(lv_image_0, 20);
        lv_obj_set_height(lv_image_0, 12);

        lv_obj_t * lv_label_0 = lv_label_create(flashlight_hint);
        lv_label_set_text(lv_label_0, "上滑到闪屏");
        lv_obj_set_align(lv_label_0, LV_ALIGN_LEFT_MID);
        lv_obj_set_x(lv_label_0, 51);
        lv_obj_set_style_text_color(lv_label_0, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(lv_label_0, notification_22, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

