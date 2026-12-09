/**
 * @file screen_watchface_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_watchface_gen.h"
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

lv_obj_t * screen_watchface_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_watchface_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);
        lv_obj_set_style_text_color(lv_obj_0, ACCENT_SYSTEM, 0);
        lv_obj_set_style_text_font(lv_obj_0, display_216, 0);

        lv_obj_t * large_hour = lv_label_create(lv_obj_0);
        lv_obj_set_name(large_hour, "large_hour");
        lv_obj_set_x(large_hour, 0);
        lv_obj_set_y(large_hour, 72);
        lv_obj_set_width(large_hour, 390);
        lv_label_set_text(large_hour, "10");
        lv_obj_set_style_text_align(large_hour, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * large_minute = lv_label_create(lv_obj_0);
        lv_obj_set_name(large_minute, "large_minute");
        lv_obj_set_x(large_minute, 0);
        lv_obj_set_y(large_minute, 248);
        lv_obj_set_width(large_minute, 390);
        lv_label_set_text(large_minute, "08");
        lv_obj_set_style_text_align(large_minute, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * large_date = lv_label_create(lv_obj_0);
        lv_obj_set_name(large_date, "large_date");
        lv_obj_set_x(large_date, 24);
        lv_obj_set_y(large_date, 24);
        lv_obj_set_width(large_date, 242);
        lv_label_set_text(large_date, "12月8日 周二");
        lv_obj_set_style_text_font(large_date, body_20, 0);
        lv_obj_set_style_text_color(large_date, FG_SECONDARY, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

