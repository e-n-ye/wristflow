#ifndef WRISTFLOW_BOOT_SPLASH_H
#define WRISTFLOW_BOOT_SPLASH_H

#include "lvgl.h"
#include <stdint.h>

#define WRISTFLOW_BOOT_SPLASH_MS 1500U

/* Builds the exported boot splash on parent (normally lv_layer_top()) and
 * starts its fade: in over 350 ms, hold, out over the last 350 ms, while the
 * line grows over 900 ms. Version 0 hides the version line. The caller deletes
 * the object after WRISTFLOW_BOOT_SPLASH_MS; deleting it stops the animation. */
lv_obj_t *wristflow_boot_splash_create(lv_obj_t *parent, uint32_t version);
/* Start at a visible fade-in frame and still play for WRISTFLOW_BOOT_SPLASH_MS. */
lv_obj_t *wristflow_boot_splash_create_visible(lv_obj_t *parent, uint32_t version);

/* Shows the frame at elapsed_ms, clamped to the splash duration. */
void wristflow_boot_splash_seek(lv_obj_t *splash, uint32_t elapsed_ms);

#endif
