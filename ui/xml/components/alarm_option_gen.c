/**
 * @file alarm_option_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "alarm_option_gen.h"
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

lv_obj_t * alarm_option_create(lv_obj_t * parent, const char * label)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t row_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&row_pressed);

        lv_style_set_bg_color(&row_pressed, BG_SURFACE_PRESSED);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_button_0 = lv_button_create(parent);
        lv_obj_set_name_static(lv_button_0, "alarm_option_#");
        lv_obj_set_width(lv_button_0, 342);
        lv_obj_set_height(lv_button_0, 78);
        lv_obj_set_flag(lv_button_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_button_0, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(lv_button_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_button_0, 0, 0);
        lv_obj_set_style_shadow_width(lv_button_0, 0, 0);
        lv_obj_set_style_pad_all(lv_button_0, 0, 0);
        lv_obj_set_style_radius(lv_button_0, 12, 0);
        lv_obj_set_style_text_color(lv_button_0, FG_PRIMARY, 0);

        lv_obj_add_style(lv_button_0, &row_pressed, LV_STATE_PRESSED);
        lv_obj_t * option_label = lv_label_create(lv_button_0);
        lv_obj_set_name(option_label, "option_label");
        lv_obj_set_x(option_label, 16);
        lv_obj_set_align(option_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_width(option_label, 252);
        lv_label_set_text(option_label, label);
        lv_obj_set_style_text_font(option_label, title_24, 0);

        lv_obj_t * option_check = lv_obj_create(lv_button_0);
        lv_obj_set_name(option_check, "option_check");
        lv_obj_set_x(option_check, -16);
        lv_obj_set_align(option_check, LV_ALIGN_RIGHT_MID);
        lv_obj_set_width(option_check, 42);
        lv_obj_set_height(option_check, 42);
        lv_obj_set_flag(option_check, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(option_check, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(option_check, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(option_check, ACCENT_SYSTEM, 0);
        lv_obj_set_style_bg_opa(option_check, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(option_check, 0, 0);
        lv_obj_set_style_radius(option_check, 21, 0);
        lv_obj_set_style_pad_all(option_check, 0, 0);
        lv_obj_t * lv_obj_0 = lv_obj_create(option_check);
        lv_obj_set_align(lv_obj_0, LV_ALIGN_CENTER);
        lv_obj_set_width(lv_obj_0, 18);
        lv_obj_set_height(lv_obj_0, 18);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, FG_PRIMARY, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 9, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);

        the_root = lv_button_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

