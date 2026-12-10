/**
 * @file weather_quarter_card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "weather_quarter_card_gen.h"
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

lv_obj_t * weather_quarter_card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if WRISTFLOW_UI_CHECK_COMPILE_TARGET(WRISTFLOW_UI_TARGET_ALL)
    if (wristflow_ui_check_target(WRISTFLOW_UI_TARGET_ALL)) {
        lv_obj_t * tile_quarter_0 = tile_quarter_create(parent, BG_SURFACE);
        lv_obj_set_name_static(tile_quarter_0, "weather_quarter_card_#");

        lv_obj_t * icon_image = lv_image_create(tile_quarter_0);
        lv_obj_set_name(icon_image, "icon_image");
        lv_obj_set_x(icon_image, 14);
        lv_obj_set_y(icon_image, 14);
        lv_obj_set_width(icon_image, 56);
        lv_obj_set_height(icon_image, 56);
        lv_image_set_src(icon_image, card_icon_weather);
        lv_obj_set_flag(icon_image, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * value_label = lv_label_create(tile_quarter_0);
        lv_obj_set_name(value_label, "value_label");
        lv_obj_set_x(value_label, 20);
        lv_obj_set_y(value_label, 84);
        lv_obj_set_width(value_label, 125);
        lv_label_set_long_mode(value_label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(value_label, "23°");
        lv_obj_set_style_text_font(value_label, value_36, 0);
        lv_obj_set_style_text_color(value_label, FG_PRIMARY, 0);

        lv_obj_t * caption_label = lv_label_create(tile_quarter_0);
        lv_obj_set_name(caption_label, "caption_label");
        lv_obj_set_x(caption_label, 20);
        lv_obj_set_y(caption_label, 134);
        lv_obj_set_width(caption_label, 125);
        lv_label_set_long_mode(caption_label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_text(caption_label, "深圳");
        lv_obj_set_style_text_font(caption_label, notification_22, 0);
        lv_obj_set_style_text_color(caption_label, FG_SECONDARY, 0);

        the_root = tile_quarter_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

