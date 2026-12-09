/**
 * @file screen_game_2048_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_game_2048_gen.h"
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

lv_obj_t * screen_game_2048_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t surface_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&surface_pressed);

        lv_style_set_bg_color(&surface_pressed, BG_SURFACE_PRESSED);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * game_page = lv_obj_create(NULL);
        lv_obj_set_name_static(game_page, "screen_game_2048_#");
        lv_obj_set_name(game_page, "game_page");
        lv_obj_set_width(game_page, 390);
        lv_obj_set_height(game_page, 450);
        lv_obj_set_flag(game_page, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(game_page, BG_BLACK, 0);
        lv_obj_set_style_bg_opa(game_page, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(game_page, 0, 0);
        lv_obj_set_style_pad_all(game_page, 0, 0);
        lv_obj_set_style_radius(game_page, 0, 0);
        lv_obj_set_style_text_color(game_page, FG_PRIMARY, 0);
        lv_obj_set_style_text_font(game_page, notification_22, 0);

        app_header_create(game_page, "2048");

        lv_obj_t * game_restart = lv_button_create(game_page);
        lv_obj_set_name(game_restart, "game_restart");
        lv_obj_set_x(game_restart, 286);
        lv_obj_set_y(game_restart, 22);
        lv_obj_set_width(game_restart, 80);
        lv_obj_set_height(game_restart, 42);
        lv_obj_set_style_bg_color(game_restart, BG_SURFACE_SUBTLE, 0);
        lv_obj_set_style_bg_opa(game_restart, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(game_restart, 0, 0);
        lv_obj_set_style_shadow_width(game_restart, 0, 0);
        lv_obj_set_style_radius(game_restart, 21, 0);
        lv_obj_set_style_pad_all(game_restart, 0, 0);
        lv_obj_add_style(game_restart, &surface_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_0 = lv_label_create(game_restart);
        lv_obj_set_align(lv_label_0, LV_ALIGN_CENTER);
        lv_label_set_text(lv_label_0, "重来");
        lv_obj_set_style_text_color(lv_label_0, GAME_TEAL, 0);

        lv_obj_t * game_score = lv_label_create(game_page);
        lv_obj_set_name(game_score, "game_score");
        lv_obj_set_x(game_score, 35);
        lv_obj_set_y(game_score, 73);
        lv_obj_set_width(game_score, 158);
        lv_obj_set_height(game_score, 34);
        lv_label_set_text(game_score, "得分 0");
        lv_obj_set_style_text_color(game_score, FG_PRIMARY, 0);

        lv_obj_t * game_best = lv_label_create(game_page);
        lv_obj_set_name(game_best, "game_best");
        lv_obj_set_x(game_best, 199);
        lv_obj_set_y(game_best, 73);
        lv_obj_set_width(game_best, 156);
        lv_obj_set_height(game_best, 34);
        lv_label_set_text(game_best, "最高 0");
        lv_obj_set_style_text_align(game_best, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_text_color(game_best, FG_SECONDARY, 0);

        lv_obj_t * game_board = lv_obj_create(game_page);
        lv_obj_set_name(game_board, "game_board");
        lv_obj_set_x(game_board, 35);
        lv_obj_set_y(game_board, 112);
        lv_obj_set_width(game_board, 320);
        lv_obj_set_height(game_board, 320);
        lv_obj_set_flag(game_board, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(game_board, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_style_bg_opa(game_board, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(game_board, 0, 0);
        lv_obj_set_style_pad_all(game_board, 0, 0);
        lv_obj_set_style_radius(game_board, 0, 0);
        lv_obj_t * game_tile_0 = game_tile_create(game_board, "2", GAME_TILE_2, FG_PRIMARY);
        lv_obj_set_name(game_tile_0, "game_tile_0");
        lv_obj_set_x(game_tile_0, 0);
        lv_obj_set_y(game_tile_0, 0);

        lv_obj_t * game_tile_1 = game_tile_create(game_board, "", BG_SURFACE_SUBTLE, FG_PRIMARY);
        lv_obj_set_name(game_tile_1, "game_tile_1");
        lv_obj_set_x(game_tile_1, 82);
        lv_obj_set_y(game_tile_1, 0);

        lv_obj_t * game_tile_2 = game_tile_create(game_board, "4", GAME_TILE_4, FG_PRIMARY);
        lv_obj_set_name(game_tile_2, "game_tile_2");
        lv_obj_set_x(game_tile_2, 164);
        lv_obj_set_y(game_tile_2, 0);

        lv_obj_t * game_tile_3 = game_tile_create(game_board, "8", GAME_TILE_8, FG_PRIMARY);
        lv_obj_set_name(game_tile_3, "game_tile_3");
        lv_obj_set_x(game_tile_3, 246);
        lv_obj_set_y(game_tile_3, 0);

        lv_obj_t * game_tile_4 = game_tile_create(game_board, "16", GAME_TILE_16, FG_PRIMARY);
        lv_obj_set_name(game_tile_4, "game_tile_4");
        lv_obj_set_x(game_tile_4, 0);
        lv_obj_set_y(game_tile_4, 82);

        lv_obj_t * game_tile_5 = game_tile_create(game_board, "32", GAME_TILE_32, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_5, "game_tile_5");
        lv_obj_set_x(game_tile_5, 82);
        lv_obj_set_y(game_tile_5, 82);

        lv_obj_t * game_tile_6 = game_tile_create(game_board, "64", GAME_TILE_64, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_6, "game_tile_6");
        lv_obj_set_x(game_tile_6, 164);
        lv_obj_set_y(game_tile_6, 82);

        lv_obj_t * game_tile_7 = game_tile_create(game_board, "128", GAME_TILE_128, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_7, "game_tile_7");
        lv_obj_set_x(game_tile_7, 246);
        lv_obj_set_y(game_tile_7, 82);

        lv_obj_t * game_tile_8 = game_tile_create(game_board, "256", GAME_TILE_256, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_8, "game_tile_8");
        lv_obj_set_x(game_tile_8, 0);
        lv_obj_set_y(game_tile_8, 164);

        lv_obj_t * game_tile_9 = game_tile_create(game_board, "512", GAME_TILE_512, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_9, "game_tile_9");
        lv_obj_set_x(game_tile_9, 82);
        lv_obj_set_y(game_tile_9, 164);

        lv_obj_t * game_tile_10 = game_tile_create(game_board, "1024", GAME_TILE_1024, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_10, "game_tile_10");
        lv_obj_set_x(game_tile_10, 164);
        lv_obj_set_y(game_tile_10, 164);
        lv_obj_set_style_text_font(game_tile_10, title_24, 0);

        lv_obj_t * game_tile_11 = game_tile_create(game_board, "2048", GAME_TILE_2048, GAME_DIGIT_DARK);
        lv_obj_set_name(game_tile_11, "game_tile_11");
        lv_obj_set_x(game_tile_11, 246);
        lv_obj_set_y(game_tile_11, 164);
        lv_obj_set_style_text_font(game_tile_11, title_24, 0);

        lv_obj_t * game_tile_12 = game_tile_create(game_board, "", BG_SURFACE_SUBTLE, FG_PRIMARY);
        lv_obj_set_name(game_tile_12, "game_tile_12");
        lv_obj_set_x(game_tile_12, 0);
        lv_obj_set_y(game_tile_12, 246);

        lv_obj_t * game_tile_13 = game_tile_create(game_board, "2", GAME_TILE_2, FG_PRIMARY);
        lv_obj_set_name(game_tile_13, "game_tile_13");
        lv_obj_set_x(game_tile_13, 82);
        lv_obj_set_y(game_tile_13, 246);

        lv_obj_t * game_tile_14 = game_tile_create(game_board, "", BG_SURFACE_SUBTLE, FG_PRIMARY);
        lv_obj_set_name(game_tile_14, "game_tile_14");
        lv_obj_set_x(game_tile_14, 164);
        lv_obj_set_y(game_tile_14, 246);

        lv_obj_t * game_tile_15 = game_tile_create(game_board, "4", GAME_TILE_4, FG_PRIMARY);
        lv_obj_set_name(game_tile_15, "game_tile_15");
        lv_obj_set_x(game_tile_15, 246);
        lv_obj_set_y(game_tile_15, 246);

        lv_obj_t * game_overlay = lv_obj_create(game_page);
        lv_obj_set_name(game_overlay, "game_overlay");
        lv_obj_set_width(game_overlay, 390);
        lv_obj_set_height(game_overlay, 450);
        lv_obj_set_flag(game_overlay, LV_OBJ_FLAG_HIDDEN, true);
        lv_obj_set_flag(game_overlay, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(game_overlay, LV_OBJ_FLAG_CLICKABLE, true);
        lv_obj_set_style_bg_opa(game_overlay, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(game_overlay, 0, 0);
        lv_obj_set_style_radius(game_overlay, 0, 0);
        lv_obj_set_style_pad_all(game_overlay, 0, 0);
        lv_obj_t * game_panel = lv_obj_create(game_overlay);
        lv_obj_set_name(game_panel, "game_panel");
        lv_obj_set_x(game_panel, 12);
        lv_obj_set_y(game_panel, 236);
        lv_obj_set_width(game_panel, 366);
        lv_obj_set_height(game_panel, 202);
        lv_obj_set_flag(game_panel, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_color(game_panel, BG_SURFACE, 0);
        lv_obj_set_style_bg_opa(game_panel, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(game_panel, 0, 0);
        lv_obj_set_style_radius(game_panel, 28, 0);
        lv_obj_set_style_pad_all(game_panel, 0, 0);
        lv_obj_t * game_message = lv_label_create(game_panel);
        lv_obj_set_name(game_message, "game_message");
        lv_obj_set_x(game_message, 16);
        lv_obj_set_y(game_message, 22);
        lv_obj_set_width(game_message, 334);
        lv_label_set_text(game_message, "重新开始？");
        lv_obj_set_style_text_align(game_message, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * game_detail = lv_label_create(game_panel);
        lv_obj_set_name(game_detail, "game_detail");
        lv_obj_set_x(game_detail, 16);
        lv_obj_set_y(game_detail, 62);
        lv_obj_set_width(game_detail, 334);
        lv_label_set_text(game_detail, "本局进度将清空");
        lv_obj_set_style_text_align(game_detail, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(game_detail, FG_SECONDARY, 0);

        lv_obj_t * game_cancel = lv_button_create(game_panel);
        lv_obj_set_name(game_cancel, "game_cancel");
        lv_obj_set_x(game_cancel, 16);
        lv_obj_set_y(game_cancel, 122);
        lv_obj_set_width(game_cancel, 159);
        lv_obj_set_height(game_cancel, 58);
        lv_obj_set_style_bg_color(game_cancel, BG_SURFACE_SUBTLE, 0);
        lv_obj_set_style_bg_opa(game_cancel, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(game_cancel, 0, 0);
        lv_obj_set_style_shadow_width(game_cancel, 0, 0);
        lv_obj_set_style_radius(game_cancel, 29, 0);
        lv_obj_add_style(game_cancel, &surface_pressed, LV_STATE_PRESSED);
        lv_obj_t * game_cancel_text = lv_label_create(game_cancel);
        lv_obj_set_name(game_cancel_text, "game_cancel_text");
        lv_obj_set_align(game_cancel_text, LV_ALIGN_CENTER);
        lv_label_set_text(game_cancel_text, "继续");
        lv_obj_set_style_text_color(game_cancel_text, FG_PRIMARY, 0);

        lv_obj_t * game_confirm = lv_button_create(game_panel);
        lv_obj_set_name(game_confirm, "game_confirm");
        lv_obj_set_x(game_confirm, 191);
        lv_obj_set_y(game_confirm, 122);
        lv_obj_set_width(game_confirm, 159);
        lv_obj_set_height(game_confirm, 58);
        lv_obj_set_style_bg_color(game_confirm, GAME_TEAL, 0);
        lv_obj_set_style_bg_opa(game_confirm, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(game_confirm, 0, 0);
        lv_obj_set_style_shadow_width(game_confirm, 0, 0);
        lv_obj_set_style_radius(game_confirm, 29, 0);
        lv_obj_t * game_confirm_text = lv_label_create(game_confirm);
        lv_obj_set_name(game_confirm_text, "game_confirm_text");
        lv_obj_set_align(game_confirm_text, LV_ALIGN_CENTER);
        lv_label_set_text(game_confirm_text, "重来");
        lv_obj_set_style_text_color(game_confirm_text, GAME_DIGIT_DARK, 0);

        the_root = game_page;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

