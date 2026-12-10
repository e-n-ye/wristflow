/**
 * @file screen_watchface_mark_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_watchface_mark_gen.h"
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

lv_obj_t * screen_watchface_mark_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_watchface_mark_#");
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

        lv_obj_t * mark_steps = lv_label_create(lv_obj_0);
        lv_obj_set_name(mark_steps, "mark_steps");
        lv_obj_set_x(mark_steps, 52);
        lv_obj_set_y(mark_steps, 212);
        lv_obj_set_width(mark_steps, 140);
        lv_label_set_text(mark_steps, "6248 步");

        lv_obj_t * mark_date_box = lv_obj_create(lv_obj_0);
        lv_obj_set_name(mark_date_box, "mark_date_box");
        lv_obj_set_x(mark_date_box, 175);
        lv_obj_set_y(mark_date_box, 352);
        lv_obj_set_width(mark_date_box, 40);
        lv_obj_set_height(mark_date_box, 32);
        lv_obj_set_flag(mark_date_box, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(mark_date_box, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(mark_date_box, BG_SURFACE_PRESSED, 0);
        lv_obj_set_style_bg_opa(mark_date_box, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(mark_date_box, 0, 0);
        lv_obj_set_style_radius(mark_date_box, 8, 0);
        lv_obj_set_style_pad_all(mark_date_box, 0, 0);
        lv_obj_t * mark_date = lv_label_create(mark_date_box);
        lv_obj_set_name(mark_date, "mark_date");
        lv_obj_set_x(mark_date, 0);
        lv_obj_set_y(mark_date, 4);
        lv_obj_set_width(mark_date, 40);
        lv_label_set_text(mark_date, "3");
        lv_obj_set_style_text_align(mark_date, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * mark_dial = lv_obj_create(lv_obj_0);
        lv_obj_set_name(mark_dial, "mark_dial");
        lv_obj_set_x(mark_dial, 0);
        lv_obj_set_y(mark_dial, 0);
        lv_obj_set_width(mark_dial, 390);
        lv_obj_set_height(mark_dial, 450);
        lv_obj_set_flag(mark_dial, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(mark_dial, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(mark_dial, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(mark_dial, 0, 0);
        lv_obj_set_style_pad_all(mark_dial, 0, 0);
        lv_obj_set_style_radius(mark_dial, 0, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

