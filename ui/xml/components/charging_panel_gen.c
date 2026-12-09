/**
 * @file charging_panel_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "charging_panel_gen.h"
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

lv_obj_t * charging_panel_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * charging_panel = lv_obj_create(parent);
        lv_obj_set_name_static(charging_panel, "charging_panel_#");
        lv_obj_set_name(charging_panel, "charging_panel");
        lv_obj_set_width(charging_panel, 390);
        lv_obj_set_height(charging_panel, 450);
        lv_obj_set_flag(charging_panel, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_panel, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_style_bg_color(charging_panel, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(charging_panel, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_panel, 0, 0);
        lv_obj_set_style_pad_all(charging_panel, 0, 0);
        lv_obj_set_style_radius(charging_panel, 0, 0);
        lv_obj_set_style_text_color(charging_panel, FG_PRIMARY, 0);

        lv_obj_t * lv_obj_0 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_0, 37);
        lv_obj_set_y(lv_obj_0, 30);
        lv_obj_set_width(lv_obj_0, 12);
        lv_obj_set_height(lv_obj_0, 2);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_1, 37);
        lv_obj_set_y(lv_obj_1, 30);
        lv_obj_set_width(lv_obj_1, 2);
        lv_obj_set_height(lv_obj_1, 20);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_1, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_style_radius(lv_obj_1, 0, 0);

        lv_obj_t * lv_obj_2 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_2, 341);
        lv_obj_set_y(lv_obj_2, 30);
        lv_obj_set_width(lv_obj_2, 12);
        lv_obj_set_height(lv_obj_2, 2);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_2, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_radius(lv_obj_2, 0, 0);

        lv_obj_t * lv_obj_3 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_3, 351);
        lv_obj_set_y(lv_obj_3, 30);
        lv_obj_set_width(lv_obj_3, 2);
        lv_obj_set_height(lv_obj_3, 20);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_3, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);
        lv_obj_set_style_radius(lv_obj_3, 0, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_4, 37);
        lv_obj_set_y(lv_obj_4, 415);
        lv_obj_set_width(lv_obj_4, 12);
        lv_obj_set_height(lv_obj_4, 2);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_4, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);
        lv_obj_set_style_radius(lv_obj_4, 0, 0);

        lv_obj_t * lv_obj_5 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_5, 37);
        lv_obj_set_y(lv_obj_5, 397);
        lv_obj_set_width(lv_obj_5, 2);
        lv_obj_set_height(lv_obj_5, 20);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_5, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_5, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_5, 0, 0);
        lv_obj_set_style_radius(lv_obj_5, 0, 0);

        lv_obj_t * lv_obj_6 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_6, 341);
        lv_obj_set_y(lv_obj_6, 415);
        lv_obj_set_width(lv_obj_6, 12);
        lv_obj_set_height(lv_obj_6, 2);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_6, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_6, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_6, 0, 0);
        lv_obj_set_style_radius(lv_obj_6, 0, 0);

        lv_obj_t * lv_obj_7 = lv_obj_create(charging_panel);
        lv_obj_set_x(lv_obj_7, 351);
        lv_obj_set_y(lv_obj_7, 397);
        lv_obj_set_width(lv_obj_7, 2);
        lv_obj_set_height(lv_obj_7, 20);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_7, FG_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_7, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_7, 0, 0);
        lv_obj_set_style_radius(lv_obj_7, 0, 0);

        lv_obj_t * charging_seg_0 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_0, "charging_seg_0");
        lv_obj_set_x(charging_seg_0, 52);
        lv_obj_set_y(charging_seg_0, 31);
        lv_obj_set_width(charging_seg_0, 38);
        lv_obj_set_height(charging_seg_0, 5);
        lv_obj_set_flag(charging_seg_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_0, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_0, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_0, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_0, 0, 0);
        lv_obj_set_style_radius(charging_seg_0, 0, 0);

        lv_obj_t * charging_seg_1 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_1, "charging_seg_1");
        lv_obj_set_x(charging_seg_1, 100);
        lv_obj_set_y(charging_seg_1, 31);
        lv_obj_set_width(charging_seg_1, 38);
        lv_obj_set_height(charging_seg_1, 5);
        lv_obj_set_flag(charging_seg_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_1, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_1, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_1, 0, 0);
        lv_obj_set_style_radius(charging_seg_1, 0, 0);

        lv_obj_t * charging_seg_2 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_2, "charging_seg_2");
        lv_obj_set_x(charging_seg_2, 148);
        lv_obj_set_y(charging_seg_2, 31);
        lv_obj_set_width(charging_seg_2, 38);
        lv_obj_set_height(charging_seg_2, 5);
        lv_obj_set_flag(charging_seg_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_2, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_2, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_2, 0, 0);
        lv_obj_set_style_radius(charging_seg_2, 0, 0);

        lv_obj_t * charging_seg_3 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_3, "charging_seg_3");
        lv_obj_set_x(charging_seg_3, 196);
        lv_obj_set_y(charging_seg_3, 31);
        lv_obj_set_width(charging_seg_3, 38);
        lv_obj_set_height(charging_seg_3, 5);
        lv_obj_set_flag(charging_seg_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_3, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_3, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_3, 0, 0);
        lv_obj_set_style_radius(charging_seg_3, 0, 0);

        lv_obj_t * charging_seg_4 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_4, "charging_seg_4");
        lv_obj_set_x(charging_seg_4, 244);
        lv_obj_set_y(charging_seg_4, 31);
        lv_obj_set_width(charging_seg_4, 38);
        lv_obj_set_height(charging_seg_4, 5);
        lv_obj_set_flag(charging_seg_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_4, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_4, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_4, 0, 0);
        lv_obj_set_style_radius(charging_seg_4, 0, 0);

        lv_obj_t * charging_seg_5 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_5, "charging_seg_5");
        lv_obj_set_x(charging_seg_5, 292);
        lv_obj_set_y(charging_seg_5, 31);
        lv_obj_set_width(charging_seg_5, 38);
        lv_obj_set_height(charging_seg_5, 5);
        lv_obj_set_flag(charging_seg_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_5, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_5, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_5, 0, 0);
        lv_obj_set_style_radius(charging_seg_5, 0, 0);

        lv_obj_t * charging_seg_6 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_6, "charging_seg_6");
        lv_obj_set_x(charging_seg_6, 348);
        lv_obj_set_y(charging_seg_6, 69);
        lv_obj_set_width(charging_seg_6, 5);
        lv_obj_set_height(charging_seg_6, 41);
        lv_obj_set_flag(charging_seg_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_6, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_6, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_6, 0, 0);
        lv_obj_set_style_radius(charging_seg_6, 0, 0);

        lv_obj_t * charging_seg_7 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_7, "charging_seg_7");
        lv_obj_set_x(charging_seg_7, 348);
        lv_obj_set_y(charging_seg_7, 124);
        lv_obj_set_width(charging_seg_7, 5);
        lv_obj_set_height(charging_seg_7, 41);
        lv_obj_set_flag(charging_seg_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_7, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_7, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_7, 0, 0);
        lv_obj_set_style_radius(charging_seg_7, 0, 0);

        lv_obj_t * charging_seg_8 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_8, "charging_seg_8");
        lv_obj_set_x(charging_seg_8, 348);
        lv_obj_set_y(charging_seg_8, 179);
        lv_obj_set_width(charging_seg_8, 5);
        lv_obj_set_height(charging_seg_8, 41);
        lv_obj_set_flag(charging_seg_8, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_8, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_8, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_8, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_8, 0, 0);
        lv_obj_set_style_radius(charging_seg_8, 0, 0);

        lv_obj_t * charging_seg_9 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_9, "charging_seg_9");
        lv_obj_set_x(charging_seg_9, 348);
        lv_obj_set_y(charging_seg_9, 234);
        lv_obj_set_width(charging_seg_9, 5);
        lv_obj_set_height(charging_seg_9, 41);
        lv_obj_set_flag(charging_seg_9, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_9, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_9, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_9, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_9, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_9, 0, 0);
        lv_obj_set_style_radius(charging_seg_9, 0, 0);

        lv_obj_t * charging_seg_10 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_10, "charging_seg_10");
        lv_obj_set_x(charging_seg_10, 348);
        lv_obj_set_y(charging_seg_10, 289);
        lv_obj_set_width(charging_seg_10, 5);
        lv_obj_set_height(charging_seg_10, 41);
        lv_obj_set_flag(charging_seg_10, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_10, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_10, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_10, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_10, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_10, 0, 0);
        lv_obj_set_style_radius(charging_seg_10, 0, 0);

        lv_obj_t * charging_seg_11 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_11, "charging_seg_11");
        lv_obj_set_x(charging_seg_11, 348);
        lv_obj_set_y(charging_seg_11, 344);
        lv_obj_set_width(charging_seg_11, 5);
        lv_obj_set_height(charging_seg_11, 41);
        lv_obj_set_flag(charging_seg_11, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_11, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_11, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_11, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_11, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_11, 0, 0);
        lv_obj_set_style_radius(charging_seg_11, 0, 0);

        lv_obj_t * charging_seg_12 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_12, "charging_seg_12");
        lv_obj_set_x(charging_seg_12, 292);
        lv_obj_set_y(charging_seg_12, 411);
        lv_obj_set_width(charging_seg_12, 38);
        lv_obj_set_height(charging_seg_12, 5);
        lv_obj_set_flag(charging_seg_12, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_12, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_12, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_12, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_12, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_12, 0, 0);
        lv_obj_set_style_radius(charging_seg_12, 0, 0);

        lv_obj_t * charging_seg_13 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_13, "charging_seg_13");
        lv_obj_set_x(charging_seg_13, 244);
        lv_obj_set_y(charging_seg_13, 411);
        lv_obj_set_width(charging_seg_13, 38);
        lv_obj_set_height(charging_seg_13, 5);
        lv_obj_set_flag(charging_seg_13, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_13, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_13, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_13, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_13, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_13, 0, 0);
        lv_obj_set_style_radius(charging_seg_13, 0, 0);

        lv_obj_t * charging_seg_14 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_14, "charging_seg_14");
        lv_obj_set_x(charging_seg_14, 196);
        lv_obj_set_y(charging_seg_14, 411);
        lv_obj_set_width(charging_seg_14, 38);
        lv_obj_set_height(charging_seg_14, 5);
        lv_obj_set_flag(charging_seg_14, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_14, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_14, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_14, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_14, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_14, 0, 0);
        lv_obj_set_style_radius(charging_seg_14, 0, 0);

        lv_obj_t * charging_seg_15 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_15, "charging_seg_15");
        lv_obj_set_x(charging_seg_15, 148);
        lv_obj_set_y(charging_seg_15, 411);
        lv_obj_set_width(charging_seg_15, 38);
        lv_obj_set_height(charging_seg_15, 5);
        lv_obj_set_flag(charging_seg_15, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_15, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_15, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_15, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_15, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_15, 0, 0);
        lv_obj_set_style_radius(charging_seg_15, 0, 0);

        lv_obj_t * charging_seg_16 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_16, "charging_seg_16");
        lv_obj_set_x(charging_seg_16, 100);
        lv_obj_set_y(charging_seg_16, 411);
        lv_obj_set_width(charging_seg_16, 38);
        lv_obj_set_height(charging_seg_16, 5);
        lv_obj_set_flag(charging_seg_16, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_16, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_16, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_16, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_16, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_16, 0, 0);
        lv_obj_set_style_radius(charging_seg_16, 0, 0);

        lv_obj_t * charging_seg_17 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_17, "charging_seg_17");
        lv_obj_set_x(charging_seg_17, 52);
        lv_obj_set_y(charging_seg_17, 411);
        lv_obj_set_width(charging_seg_17, 38);
        lv_obj_set_height(charging_seg_17, 5);
        lv_obj_set_flag(charging_seg_17, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_17, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_17, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_17, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_17, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_17, 0, 0);
        lv_obj_set_style_radius(charging_seg_17, 0, 0);

        lv_obj_t * charging_seg_18 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_18, "charging_seg_18");
        lv_obj_set_x(charging_seg_18, 37);
        lv_obj_set_y(charging_seg_18, 344);
        lv_obj_set_width(charging_seg_18, 5);
        lv_obj_set_height(charging_seg_18, 41);
        lv_obj_set_flag(charging_seg_18, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_18, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_18, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_18, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_18, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_18, 0, 0);
        lv_obj_set_style_radius(charging_seg_18, 0, 0);

        lv_obj_t * charging_seg_19 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_19, "charging_seg_19");
        lv_obj_set_x(charging_seg_19, 37);
        lv_obj_set_y(charging_seg_19, 289);
        lv_obj_set_width(charging_seg_19, 5);
        lv_obj_set_height(charging_seg_19, 41);
        lv_obj_set_flag(charging_seg_19, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_19, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_19, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_19, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_19, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_19, 0, 0);
        lv_obj_set_style_radius(charging_seg_19, 0, 0);

        lv_obj_t * charging_seg_20 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_20, "charging_seg_20");
        lv_obj_set_x(charging_seg_20, 37);
        lv_obj_set_y(charging_seg_20, 234);
        lv_obj_set_width(charging_seg_20, 5);
        lv_obj_set_height(charging_seg_20, 41);
        lv_obj_set_flag(charging_seg_20, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_20, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_20, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_20, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_20, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_20, 0, 0);
        lv_obj_set_style_radius(charging_seg_20, 0, 0);

        lv_obj_t * charging_seg_21 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_21, "charging_seg_21");
        lv_obj_set_x(charging_seg_21, 37);
        lv_obj_set_y(charging_seg_21, 179);
        lv_obj_set_width(charging_seg_21, 5);
        lv_obj_set_height(charging_seg_21, 41);
        lv_obj_set_flag(charging_seg_21, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_21, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_21, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_21, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_21, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_21, 0, 0);
        lv_obj_set_style_radius(charging_seg_21, 0, 0);

        lv_obj_t * charging_seg_22 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_22, "charging_seg_22");
        lv_obj_set_x(charging_seg_22, 37);
        lv_obj_set_y(charging_seg_22, 124);
        lv_obj_set_width(charging_seg_22, 5);
        lv_obj_set_height(charging_seg_22, 41);
        lv_obj_set_flag(charging_seg_22, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_22, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_22, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_22, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_22, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_22, 0, 0);
        lv_obj_set_style_radius(charging_seg_22, 0, 0);

        lv_obj_t * charging_seg_23 = lv_obj_create(charging_panel);
        lv_obj_set_name(charging_seg_23, "charging_seg_23");
        lv_obj_set_x(charging_seg_23, 37);
        lv_obj_set_y(charging_seg_23, 69);
        lv_obj_set_width(charging_seg_23, 5);
        lv_obj_set_height(charging_seg_23, 41);
        lv_obj_set_flag(charging_seg_23, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(charging_seg_23, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(charging_seg_23, CONTROL_OFF, 0);
        lv_obj_set_style_bg_opa(charging_seg_23, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(charging_seg_23, 0, 0);
        lv_obj_set_style_pad_all(charging_seg_23, 0, 0);
        lv_obj_set_style_radius(charging_seg_23, 0, 0);

        lv_obj_t * charging_bolt = lv_image_create(charging_panel);
        lv_obj_set_name(charging_bolt, "charging_bolt");
        lv_image_set_src(charging_bolt, charging_bolt);
        lv_obj_set_x(charging_bolt, 172);
        lv_obj_set_y(charging_bolt, 66);
        lv_obj_set_width(charging_bolt, 50);
        lv_obj_set_height(charging_bolt, 62);

        lv_obj_t * charging_clock = lv_label_create(charging_panel);
        lv_obj_set_name(charging_clock, "charging_clock");
        lv_obj_set_x(charging_clock, 40);
        lv_obj_set_y(charging_clock, 151);
        lv_obj_set_width(charging_clock, 310);
        lv_obj_set_height(charging_clock, 100);
        lv_label_set_text(charging_clock, "21:10");
        lv_obj_set_style_text_font(charging_clock, clock_80, 0);
        lv_obj_set_style_text_align(charging_clock, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * charging_percent = lv_label_create(charging_panel);
        lv_obj_set_name(charging_percent, "charging_percent");
        lv_obj_set_x(charging_percent, 40);
        lv_obj_set_y(charging_percent, 233);
        lv_obj_set_width(charging_percent, 310);
        lv_obj_set_height(charging_percent, 64);
        lv_label_set_text(charging_percent, "~59%");
        lv_obj_set_style_text_font(charging_percent, metric_56, 0);
        lv_obj_set_style_text_align(charging_percent, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * charging_state = lv_label_create(charging_panel);
        lv_obj_set_name(charging_state, "charging_state");
        lv_obj_set_x(charging_state, 60);
        lv_obj_set_y(charging_state, 320);
        lv_obj_set_width(charging_state, 270);
        lv_label_set_text(charging_state, "充电中");
        lv_obj_set_style_text_font(charging_state, notification_22, 0);
        lv_obj_set_style_text_align(charging_state, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(charging_state, STATUS_SUCCESS, 0);

        lv_obj_t * charging_hint = lv_label_create(charging_panel);
        lv_obj_set_name(charging_hint, "charging_hint");
        lv_obj_set_x(charging_hint, 60);
        lv_obj_set_y(charging_hint, 354);
        lv_obj_set_width(charging_hint, 270);
        lv_label_set_text(charging_hint, "估算电量");
        lv_obj_set_style_text_font(charging_hint, notification_22, 0);
        lv_obj_set_style_text_align(charging_hint, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(charging_hint, FG_SECONDARY, 0);

        the_root = charging_panel;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

