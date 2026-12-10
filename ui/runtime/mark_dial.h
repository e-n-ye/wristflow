#ifndef WRISTFLOW_MARK_DIAL_H
#define WRISTFLOW_MARK_DIAL_H

#include "lvgl.h"
#include <stdbool.h>

/* 12/10 UI-8d 「刻」: the dial is drawn at runtime and scaled from 390×450
 * to the object's size, so the face, its AOD and both thumbnails share it. */
typedef enum {
    WRISTFLOW_MARK_DIAL_MAIN, /* 60 radial ticks on a rounded rectangle, white and blue hands. */
    WRISTFLOW_MARK_DIAL_AOD   /* Four quarter ticks, outlined grey hands and centre ring. */
} wristflow_mark_dial_style_t;

/* Binds the draw callback once and shows hands at hour:minute, or none when
 * the time is unknown. */
void wristflow_mark_dial_set(lv_obj_t *dial, wristflow_mark_dial_style_t style,
                             bool valid, unsigned hour, unsigned minute);

#endif
