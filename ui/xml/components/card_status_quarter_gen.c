/**
 * @file card_status_quarter_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "card_status_quarter_gen.h"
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

lv_obj_t * card_status_quarter_create(lv_obj_t * parent, const char * card_title, const char * metric_val, const char * status_text)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * card_container_0 = card_container_create(parent, card_title, metric_val, "", BG_SURFACE, FG_PRIMARY, FG_SECONDARY, ACCENT_BLUE);
        lv_obj_set_name_static(card_container_0, "card_status_quarter_#");

        lv_obj_t * card_status = lv_label_create(card_container_0);
        lv_obj_set_name(card_status, "card_status");
        lv_obj_set_x(card_status, 80);
        lv_obj_set_y(card_status, 31);
        lv_obj_set_width(card_status, 71);
        lv_label_set_long_mode(card_status, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(card_status, status_text);
        lv_obj_set_style_text_font(card_status, body_20, 0);
        lv_obj_set_style_text_color(card_status, FG_SECONDARY, 0);

        lv_obj_t * card_track = lv_obj_create(card_container_0);
        lv_obj_set_name(card_track, "card_track");
        lv_obj_set_x(card_track, 16);
        lv_obj_set_y(card_track, 166);
        lv_obj_set_width(card_track, 133);
        lv_obj_set_height(card_track, 3);
        lv_obj_set_flag(card_track, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(card_track, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(card_track, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(card_track, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(card_track, 0, 0);
        lv_obj_set_style_pad_all(card_track, 0, 0);
        lv_obj_set_style_radius(card_track, 0, 0);
        lv_obj_t * card_progress = lv_obj_create(card_track);
        lv_obj_set_name(card_progress, "card_progress");
        lv_obj_set_x(card_progress, 0);
        lv_obj_set_y(card_progress, 0);
        lv_obj_set_width(card_progress, 12);
        lv_obj_set_height(card_progress, 3);
        lv_obj_set_flag(card_progress, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(card_progress, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(card_progress, COUNTDOWN_PROGRESS, 0);
        lv_obj_set_style_bg_opa(card_progress, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(card_progress, 0, 0);
        lv_obj_set_style_pad_all(card_progress, 0, 0);
        lv_obj_set_style_radius(card_progress, 0, 0);

        the_root = card_container_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

