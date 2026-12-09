/**
 * @file screen_battery_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_battery_gen.h"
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

lv_obj_t * screen_battery_create(void)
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
        lv_obj_t * battery_page = lv_obj_create(NULL);
        lv_obj_set_name_static(battery_page, "screen_battery_#");
        lv_obj_set_name(battery_page, "battery_page");
        lv_obj_set_width(battery_page, 390);
        lv_obj_set_height(battery_page, 450);
        lv_obj_set_flag(battery_page, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(battery_page, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(battery_page, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(battery_page, 0, 0);
        lv_obj_set_style_pad_all(battery_page, 0, 0);
        lv_obj_set_style_radius(battery_page, 0, 0);
        lv_obj_set_style_text_color(battery_page, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(battery_page, notification_22, 0);

        app_header_create(battery_page, "电池");

        lv_obj_t * battery_time = lv_label_create(battery_page);
        lv_obj_set_name(battery_time, "battery_time");
        lv_obj_set_x(battery_time, 260);
        lv_obj_set_y(battery_time, 30);
        lv_obj_set_width(battery_time, 106);
        lv_obj_set_height(battery_time, 28);
        lv_label_set_text(battery_time, "21:12");
        lv_obj_set_style_text_font(battery_time, body_20, 0);
        lv_obj_set_style_text_align(battery_time, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * battery_scroll = lv_obj_create(battery_page);
        lv_obj_set_name(battery_scroll, "battery_scroll");
        lv_obj_set_x(battery_scroll, 0);
        lv_obj_set_y(battery_scroll, 66);
        lv_obj_set_width(battery_scroll, 390);
        lv_obj_set_height(battery_scroll, 364);
        lv_obj_set_scrollbar_mode(battery_scroll, LV_SCROLLBAR_MODE_OFF);
        lv_obj_set_style_bg_opa(battery_scroll, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(battery_scroll, 0, 0);
        lv_obj_set_style_pad_all(battery_scroll, 0, 0);
        lv_obj_set_style_radius(battery_scroll, 0, 0);
        lv_obj_set_style_text_color(battery_scroll, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(battery_scroll, notification_22, 0);
        lv_obj_t * battery_percent = lv_label_create(battery_scroll);
        lv_obj_set_name(battery_percent, "battery_percent");
        lv_obj_set_x(battery_percent, 24);
        lv_obj_set_y(battery_percent, 0);
        lv_obj_set_width(battery_percent, 342);
        lv_obj_set_height(battery_percent, 65);
        lv_label_set_text(battery_percent, "~91%");
        lv_obj_set_style_text_font(battery_percent, metric_56, 0);
        lv_obj_set_style_text_align(battery_percent, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * battery_status = lv_label_create(battery_scroll);
        lv_obj_set_name(battery_status, "battery_status");
        lv_obj_set_x(battery_status, 24);
        lv_obj_set_y(battery_status, 59);
        lv_obj_set_width(battery_status, 342);
        lv_obj_set_height(battery_status, 31);
        lv_label_set_text(battery_status, "充电中");
        lv_obj_set_style_text_align(battery_status, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(battery_status, STATUS_SUCCESS, 0);

        lv_obj_t * battery_line = lv_obj_create(battery_scroll);
        lv_obj_set_name(battery_line, "battery_line");
        lv_obj_set_align(battery_line, LV_ALIGN_TOP_MID);
        lv_obj_set_y(battery_line, 90);
        lv_obj_set_width(battery_line, LV_SIZE_CONTENT);
        lv_obj_set_height(battery_line, 31);
        lv_obj_set_flag(battery_line, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(battery_line, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_layout(battery_line, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(battery_line, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_bg_opa(battery_line, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(battery_line, 0, 0);
        lv_obj_set_style_pad_all(battery_line, 0, 0);
        lv_obj_set_style_radius(battery_line, 0, 0);
        lv_obj_set_style_text_color(battery_line, FG_SECONDARY, 0);
        lv_obj_t * battery_voltage = lv_label_create(battery_line);
        lv_obj_set_name(battery_voltage, "battery_voltage");
        lv_label_set_text(battery_voltage, "4.04V");

        lv_obj_t * lv_label_0 = lv_label_create(battery_line);
        lv_label_set_text(lv_label_0, " · ");

        lv_obj_t * battery_input = lv_label_create(battery_line);
        lv_obj_set_name(battery_input, "battery_input");
        lv_label_set_text(battery_input, "USB 输入有效");

        lv_obj_t * battery_reason = lv_label_create(battery_scroll);
        lv_obj_set_name(battery_reason, "battery_reason");
        lv_obj_set_x(battery_reason, 24);
        lv_obj_set_y(battery_reason, 121);
        lv_obj_set_width(battery_reason, 342);
        lv_obj_set_height(battery_reason, 31);
        lv_label_set_text(battery_reason, "");
        lv_obj_set_style_text_align(battery_reason, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(battery_reason, FG_SECONDARY, 0);

        lv_obj_t * battery_endurance = lv_button_create(battery_scroll);
        lv_obj_set_name(battery_endurance, "battery_endurance");
        lv_obj_set_x(battery_endurance, 24);
        lv_obj_set_y(battery_endurance, 152);
        lv_obj_set_width(battery_endurance, 342);
        lv_obj_set_height(battery_endurance, 96);
        lv_obj_set_style_bg_color(battery_endurance, BG_SURFACE, 0);
        lv_obj_set_style_border_width(battery_endurance, 0, 0);
        lv_obj_set_style_radius(battery_endurance, 12, 0);
        lv_obj_set_style_shadow_width(battery_endurance, 0, 0);
        lv_obj_set_style_pad_all(battery_endurance, 0, 0);
        lv_obj_add_style(battery_endurance, &row_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_1 = lv_label_create(battery_endurance);
        lv_obj_set_x(lv_label_1, 16);
        lv_obj_set_align(lv_label_1, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_1, "长续航模式");
        lv_obj_set_style_text_font(lv_label_1, title_24, 0);
        lv_obj_set_style_text_color(lv_label_1, FG_PRIMARY, 0);

        lv_obj_t * lv_label_2 = lv_label_create(battery_endurance);
        lv_obj_set_x(lv_label_2, -16);
        lv_obj_set_align(lv_label_2, LV_ALIGN_RIGHT_MID);
        lv_label_set_text(lv_label_2, "");
        lv_obj_set_style_text_font(lv_label_2, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_2, FG_SECONDARY, 0);

        lv_obj_t * battery_optimize = lv_button_create(battery_scroll);
        lv_obj_set_name(battery_optimize, "battery_optimize");
        lv_obj_set_x(battery_optimize, 24);
        lv_obj_set_y(battery_optimize, 260);
        lv_obj_set_width(battery_optimize, 342);
        lv_obj_set_height(battery_optimize, 96);
        lv_obj_set_style_bg_color(battery_optimize, BG_SURFACE, 0);
        lv_obj_set_style_border_width(battery_optimize, 0, 0);
        lv_obj_set_style_radius(battery_optimize, 12, 0);
        lv_obj_set_style_shadow_width(battery_optimize, 0, 0);
        lv_obj_set_style_pad_all(battery_optimize, 0, 0);
        lv_obj_add_style(battery_optimize, &row_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_3 = lv_label_create(battery_optimize);
        lv_obj_set_x(lv_label_3, 16);
        lv_obj_set_align(lv_label_3, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_3, "续航优化");
        lv_obj_set_style_text_font(lv_label_3, title_24, 0);
        lv_obj_set_style_text_color(lv_label_3, FG_PRIMARY, 0);

        lv_obj_t * lv_label_4 = lv_label_create(battery_optimize);
        lv_obj_set_x(lv_label_4, -16);
        lv_obj_set_align(lv_label_4, LV_ALIGN_RIGHT_MID);
        lv_label_set_text(lv_label_4, "");
        lv_obj_set_style_text_font(lv_label_4, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_4, FG_SECONDARY, 0);

        lv_obj_t * battery_info = lv_button_create(battery_scroll);
        lv_obj_set_name(battery_info, "battery_info");
        lv_obj_set_x(battery_info, 161);
        lv_obj_set_y(battery_info, 368);
        lv_obj_set_width(battery_info, 68);
        lv_obj_set_height(battery_info, 54);
        lv_obj_set_style_bg_color(battery_info, BG_SURFACE, 0);
        lv_obj_set_style_border_width(battery_info, 0, 0);
        lv_obj_set_style_radius(battery_info, 27, 0);
        lv_obj_set_style_shadow_width(battery_info, 0, 0);
        lv_obj_set_style_pad_all(battery_info, 0, 0);
        lv_obj_add_style(battery_info, &row_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_5 = lv_label_create(battery_info);
        lv_obj_set_align(lv_label_5, LV_ALIGN_CENTER);
        lv_label_set_text(lv_label_5, "");
        lv_obj_set_style_text_font(lv_label_5, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_5, FG_PRIMARY, 0);

        lv_obj_t * battery_source = lv_label_create(battery_scroll);
        lv_obj_set_name(battery_source, "battery_source");
        lv_obj_set_x(battery_source, 24);
        lv_obj_set_y(battery_source, 434);
        lv_obj_set_width(battery_source, 342);
        lv_obj_set_height(battery_source, 31);
        lv_label_set_text(battery_source, "演示数据");
        lv_obj_set_flag(battery_source, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_style_text_align(battery_source, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(battery_source, FG_SECONDARY, 0);

        the_root = battery_page;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

