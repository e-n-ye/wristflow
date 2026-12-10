/**
 * @file boot_splash_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "boot_splash_gen.h"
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

lv_obj_t * boot_splash_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "boot_splash_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);

        lv_obj_t * boot_splash_mark = lv_label_create(lv_obj_0);
        lv_obj_set_name(boot_splash_mark, "boot_splash_mark");
        lv_obj_set_x(boot_splash_mark, 24);
        lv_obj_set_y(boot_splash_mark, 176);
        lv_obj_set_width(boot_splash_mark, 342);
        lv_label_set_text(boot_splash_mark, "WristFlow");
        lv_obj_set_style_text_font(boot_splash_mark, metric_56, 0);
        lv_obj_set_style_text_color(boot_splash_mark, FG_PRIMARY, 0);
        lv_obj_set_style_text_align(boot_splash_mark, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * boot_splash_line = lv_obj_create(lv_obj_0);
        lv_obj_set_name(boot_splash_line, "boot_splash_line");
        lv_obj_set_align(boot_splash_line, LV_ALIGN_TOP_MID);
        lv_obj_set_y(boot_splash_line, 240);
        lv_obj_set_width(boot_splash_line, 120);
        lv_obj_set_height(boot_splash_line, 2);
        lv_obj_set_flag(boot_splash_line, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(boot_splash_line, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(boot_splash_line, ACCENT_SYSTEM, 0);
        lv_obj_set_style_bg_opa(boot_splash_line, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(boot_splash_line, 0, 0);
        lv_obj_set_style_pad_all(boot_splash_line, 0, 0);
        lv_obj_set_style_radius(boot_splash_line, 0, 0);

        lv_obj_t * boot_splash_version = lv_label_create(lv_obj_0);
        lv_obj_set_name(boot_splash_version, "boot_splash_version");
        lv_obj_set_x(boot_splash_version, 24);
        lv_obj_set_y(boot_splash_version, 256);
        lv_obj_set_width(boot_splash_version, 342);
        lv_label_set_text(boot_splash_version, "2026121005");
        lv_obj_set_style_text_font(boot_splash_version, body_20, 0);
        lv_obj_set_style_text_color(boot_splash_version, FG_MUTED, 0);
        lv_obj_set_style_text_align(boot_splash_version, LV_TEXT_ALIGN_CENTER, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

