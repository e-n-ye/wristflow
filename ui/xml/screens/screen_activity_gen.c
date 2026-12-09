/**
 * @file screen_activity_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_activity_gen.h"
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

lv_obj_t * screen_activity_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_activity_#");
        lv_obj_set_width(lv_obj_0, 390);
        lv_obj_set_height(lv_obj_0, 450);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(lv_obj_0, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_text_font(lv_obj_0, notification_22, 0);
        lv_obj_set_style_text_color(lv_obj_0, FG_PRIMARY, 0);

        lv_obj_t * activity_scroll = lv_obj_create(lv_obj_0);
        lv_obj_set_name(activity_scroll, "activity_scroll");
        lv_obj_set_width(activity_scroll, 390);
        lv_obj_set_height(activity_scroll, 450);
        lv_obj_set_scrollbar_mode(activity_scroll, LV_SCROLLBAR_MODE_OFF);
        lv_obj_set_style_bg_opa(activity_scroll, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(activity_scroll, 0, 0);
        lv_obj_set_style_pad_all(activity_scroll, 0, 0);
        lv_obj_set_style_pad_bottom(activity_scroll, 24, 0);
        lv_obj_set_style_radius(activity_scroll, 0, 0);
        lv_obj_set_style_text_color(activity_scroll, FG_PRIMARY, 0);
        app_header_create(activity_scroll, "活力指标");

        lv_obj_t * activity_time = lv_label_create(activity_scroll);
        lv_obj_set_name(activity_time, "activity_time");
        lv_obj_set_x(activity_time, 284);
        lv_obj_set_y(activity_time, 30);
        lv_obj_set_width(activity_time, 82);
        lv_label_set_text(activity_time, "--:--");
        lv_obj_set_style_text_font(activity_time, body_20, 0);
        lv_obj_set_style_text_align(activity_time, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * activity_overview = lv_obj_create(activity_scroll);
        lv_obj_set_name(activity_overview, "activity_overview");
        lv_obj_set_x(activity_overview, 24);
        lv_obj_set_y(activity_overview, 82);
        lv_obj_set_width(activity_overview, 342);
        lv_obj_set_height(activity_overview, 352);
        lv_obj_set_flag(activity_overview, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(activity_overview, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(activity_overview, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(activity_overview, 0, 0);
        lv_obj_set_style_pad_all(activity_overview, 0, 0);
        lv_obj_set_style_text_color(activity_overview, FG_PRIMARY, 0);
        lv_obj_t * overview_rings = activity_rings_create(activity_overview);
        lv_obj_set_name(overview_rings, "overview_rings");

        lv_obj_t * lv_label_0 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_0, 0);
        lv_obj_set_y(lv_label_0, 166);
        lv_obj_set_width(lv_label_0, 160);
        lv_label_set_text(lv_label_0, "卡路里");
        lv_obj_set_style_text_font(lv_label_0, title_24, 0);
        lv_obj_set_style_text_color(lv_label_0, ACCENT_ORANGE, 0);

        lv_obj_t * lv_label_1 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_1, 0);
        lv_obj_set_y(lv_label_1, 194);
        lv_obj_set_width(lv_label_1, 160);
        lv_label_set_text(lv_label_1, "千卡");
        lv_obj_set_style_text_font(lv_label_1, body_20, 0);
        lv_obj_set_style_text_color(lv_label_1, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(activity_overview);
        lv_obj_set_x(lv_obj_1, 150);
        lv_obj_set_y(lv_obj_1, 164);
        lv_obj_set_width(lv_obj_1, 192);
        lv_obj_set_height(lv_obj_1, 56);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_style_radius(lv_obj_1, 0, 0);
        lv_obj_set_style_layout(lv_obj_1, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(lv_obj_1, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(lv_obj_1, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_t * overview_calories = lv_label_create(lv_obj_1);
        lv_obj_set_name(overview_calories, "overview_calories");
        lv_label_set_text(overview_calories, "--");
        lv_obj_set_style_text_font(overview_calories, value_36, 0);

        lv_obj_t * overview_goal_0 = lv_label_create(lv_obj_1);
        lv_obj_set_name(overview_goal_0, "overview_goal_0");
        lv_label_set_text(overview_goal_0, " / --");
        lv_obj_set_style_text_font(overview_goal_0, value_36, 0);

        lv_obj_t * lv_obj_2 = lv_obj_create(activity_overview);
        lv_obj_set_x(lv_obj_2, 0);
        lv_obj_set_y(lv_obj_2, 224);
        lv_obj_set_width(lv_obj_2, 342);
        lv_obj_set_height(lv_obj_2, 1);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_2, BG_SURFACE_SUBTLE, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_radius(lv_obj_2, 0, 0);

        lv_obj_t * lv_label_2 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_2, 0);
        lv_obj_set_y(lv_label_2, 228);
        lv_obj_set_width(lv_label_2, 160);
        lv_label_set_text(lv_label_2, "步数");
        lv_obj_set_style_text_font(lv_label_2, title_24, 0);
        lv_obj_set_style_text_color(lv_label_2, ACTIVITY_STEPS, 0);

        lv_obj_t * lv_label_3 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_3, 0);
        lv_obj_set_y(lv_label_3, 256);
        lv_obj_set_width(lv_label_3, 160);
        lv_label_set_text(lv_label_3, "步");
        lv_obj_set_style_text_font(lv_label_3, body_20, 0);
        lv_obj_set_style_text_color(lv_label_3, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_3 = lv_obj_create(activity_overview);
        lv_obj_set_x(lv_obj_3, 150);
        lv_obj_set_y(lv_obj_3, 226);
        lv_obj_set_width(lv_obj_3, 192);
        lv_obj_set_height(lv_obj_3, 56);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);
        lv_obj_set_style_radius(lv_obj_3, 0, 0);
        lv_obj_set_style_layout(lv_obj_3, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(lv_obj_3, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(lv_obj_3, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_t * overview_steps = lv_label_create(lv_obj_3);
        lv_obj_set_name(overview_steps, "overview_steps");
        lv_label_set_text(overview_steps, "--");
        lv_obj_set_style_text_font(overview_steps, value_36, 0);

        lv_obj_t * overview_goal_1 = lv_label_create(lv_obj_3);
        lv_obj_set_name(overview_goal_1, "overview_goal_1");
        lv_label_set_text(overview_goal_1, " / --");
        lv_obj_set_style_text_font(overview_goal_1, value_36, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(activity_overview);
        lv_obj_set_x(lv_obj_4, 0);
        lv_obj_set_y(lv_obj_4, 286);
        lv_obj_set_width(lv_obj_4, 342);
        lv_obj_set_height(lv_obj_4, 1);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_color(lv_obj_4, BG_SURFACE_SUBTLE, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);
        lv_obj_set_style_radius(lv_obj_4, 0, 0);

        lv_obj_t * lv_label_4 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_4, 0);
        lv_obj_set_y(lv_label_4, 290);
        lv_obj_set_width(lv_label_4, 160);
        lv_label_set_text(lv_label_4, "中高强度");
        lv_obj_set_style_text_font(lv_label_4, title_24, 0);
        lv_obj_set_style_text_color(lv_label_4, ACCENT_BLUE, 0);

        lv_obj_t * lv_label_5 = lv_label_create(activity_overview);
        lv_obj_set_x(lv_label_5, 0);
        lv_obj_set_y(lv_label_5, 318);
        lv_obj_set_width(lv_label_5, 160);
        lv_label_set_text(lv_label_5, "分钟");
        lv_obj_set_style_text_font(lv_label_5, body_20, 0);
        lv_obj_set_style_text_color(lv_label_5, FG_SECONDARY, 0);

        lv_obj_t * lv_obj_5 = lv_obj_create(activity_overview);
        lv_obj_set_x(lv_obj_5, 150);
        lv_obj_set_y(lv_obj_5, 288);
        lv_obj_set_width(lv_obj_5, 192);
        lv_obj_set_height(lv_obj_5, 56);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_5, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_5, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_5, 0, 0);
        lv_obj_set_style_radius(lv_obj_5, 0, 0);
        lv_obj_set_style_layout(lv_obj_5, LV_LAYOUT_FLEX, 0);
        lv_obj_set_style_flex_flow(lv_obj_5, LV_FLEX_FLOW_ROW, 0);
        lv_obj_set_style_flex_main_place(lv_obj_5, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_t * overview_minutes = lv_label_create(lv_obj_5);
        lv_obj_set_name(overview_minutes, "overview_minutes");
        lv_label_set_text(overview_minutes, "--");
        lv_obj_set_style_text_font(overview_minutes, value_36, 0);

        lv_obj_t * overview_goal_2 = lv_label_create(lv_obj_5);
        lv_obj_set_name(overview_goal_2, "overview_goal_2");
        lv_label_set_text(overview_goal_2, " / --");
        lv_obj_set_style_text_font(overview_goal_2, value_36, 0);

        lv_obj_t * activity_calories = activity_metric_create(activity_scroll, "卡路里", "", ACCENT_ORANGE, "千卡");
        lv_obj_set_name(activity_calories, "activity_calories");
        lv_obj_set_x(activity_calories, 24);
        lv_obj_set_y(activity_calories, 450);

        lv_obj_t * activity_steps = activity_metric_create(activity_scroll, "步数", "", ACTIVITY_STEPS, "步");
        lv_obj_set_name(activity_steps, "activity_steps");
        lv_obj_set_x(activity_steps, 24);
        lv_obj_set_y(activity_steps, 876);

        lv_obj_t * activity_minutes = activity_metric_create(activity_scroll, "中高强度活动", "", ACCENT_BLUE, "分钟");
        lv_obj_set_name(activity_minutes, "activity_minutes");
        lv_obj_set_x(activity_minutes, 24);
        lv_obj_set_y(activity_minutes, 1302);

        lv_obj_t * activity_standing = activity_metric_create(activity_scroll, "站立", "", ACTIVITY_STAND, "小时");
        lv_obj_set_name(activity_standing, "activity_standing");
        lv_obj_set_x(activity_standing, 24);
        lv_obj_set_y(activity_standing, 1728);

        lv_obj_t * activity_info = lv_button_create(activity_scroll);
        lv_obj_set_name(activity_info, "activity_info");
        lv_obj_set_x(activity_info, 24);
        lv_obj_set_y(activity_info, 2154);
        lv_obj_set_width(activity_info, 342);
        lv_obj_set_height(activity_info, 76);
        lv_obj_set_style_bg_color(activity_info, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(activity_info, (255 * 100 / 100), 0);
        lv_obj_set_style_radius(activity_info, 12, 0);
        lv_obj_set_style_border_width(activity_info, 0, 0);
        lv_obj_set_style_shadow_width(activity_info, 0, 0);
        lv_obj_set_style_pad_all(activity_info, 0, 0);
        lv_obj_t * lv_label_6 = lv_label_create(activity_info);
        lv_obj_set_x(lv_label_6, 24);
        lv_obj_set_align(lv_label_6, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_6, "");
        lv_obj_set_style_text_font(lv_label_6, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_6, ACCENT_BLUE, 0);

        lv_obj_t * lv_label_7 = lv_label_create(activity_info);
        lv_obj_set_x(lv_label_7, 66);
        lv_obj_set_align(lv_label_7, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_7, "数据说明");
        lv_obj_set_style_text_font(lv_label_7, title_24, 0);

        lv_obj_t * lv_label_8 = lv_label_create(activity_info);
        lv_obj_set_x(lv_label_8, 298);
        lv_obj_set_align(lv_label_8, LV_ALIGN_LEFT_MID);
        lv_label_set_text(lv_label_8, "");
        lv_obj_set_style_text_font(lv_label_8, icons_20, 0);
        lv_obj_set_style_text_color(lv_label_8, FG_SECONDARY, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

