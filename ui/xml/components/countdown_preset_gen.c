/**
 * @file countdown_preset_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "countdown_preset_gen.h"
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

lv_obj_t * countdown_preset_create(lv_obj_t * parent, const char * minutes)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t dial_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&dial_pressed);

        lv_style_set_bg_image_src(&dial_pressed, countdown_dial_pressed);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_button_0 = lv_button_create(parent);
        lv_obj_set_name_static(lv_button_0, "countdown_preset_#");
        lv_obj_set_width(lv_button_0, 104);
        lv_obj_set_height(lv_button_0, 104);
        lv_obj_set_flag(lv_button_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_opa(lv_button_0, (255 * 0 / 100), 0);
        lv_obj_set_style_bg_image_src(lv_button_0, countdown_dial, 0);
        lv_obj_set_style_radius(lv_button_0, 52, 0);
        lv_obj_set_style_border_width(lv_button_0, 0, 0);
        lv_obj_set_style_shadow_width(lv_button_0, 0, 0);
        lv_obj_set_style_pad_all(lv_button_0, 0, 0);

        lv_obj_add_style(lv_button_0, &dial_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_0 = lv_label_create(lv_button_0);
        lv_obj_set_x(lv_label_0, 0);
        lv_obj_set_y(lv_label_0, 21);
        lv_obj_set_width(lv_label_0, 104);
        lv_label_set_text(lv_label_0, minutes);
        lv_obj_set_style_text_font(lv_label_0, value_36, 0);
        lv_obj_set_style_text_color(lv_label_0, ACCENT_SYSTEM, 0);
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_button_0);
        lv_obj_set_x(lv_label_1, 0);
        lv_obj_set_y(lv_label_1, 61);
        lv_obj_set_width(lv_label_1, 104);
        lv_label_set_text(lv_label_1, "min");
        lv_obj_set_style_text_font(lv_label_1, body_20, 0);
        lv_obj_set_style_text_color(lv_label_1, FG_SECONDARY, 0);
        lv_obj_set_style_text_align(lv_label_1, LV_TEXT_ALIGN_CENTER, 0);

        the_root = lv_button_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

