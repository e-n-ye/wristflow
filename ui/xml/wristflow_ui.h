/**
 * @file wristflow_ui.h
 */

#ifndef WRISTFLOW_UI_H
#define WRISTFLOW_UI_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#include "wristflow_ui_gen.h"

/*********************
 *      DEFINES
 *********************/

/* component_confirm: accept-button state for destructive actions (soft grey, red check). */
#define WRISTFLOW_CONFIRM_DANGER LV_STATE_USER_1

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/**
 * Initialize the component library
 */
void wristflow_ui_init(const char * asset_path);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*WRISTFLOW_UI_H*/