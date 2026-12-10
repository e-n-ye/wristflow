#include "boot_splash.h"
#include "wristflow_ui.h"
#include <stdio.h>

#define FADE_IN_MS 350U
#define FADE_OUT_MS 350U
#define LINE_GROW_MS 900U
#define LINE_WIDTH 120

/* Cubic ease-out on [0, span], scaled to [0, scale]. */
static int32_t ease_out(uint32_t elapsed, uint32_t span, int32_t scale)
{
    if (elapsed >= span) return scale;
    int64_t rest = (int64_t)(span - elapsed);
    int64_t span3 = (int64_t)span * span * span;
    return (int32_t)(scale - scale * rest * rest * rest / span3);
}

static lv_opa_t opacity_at(uint32_t ms)
{
    if (ms < FADE_IN_MS) return (lv_opa_t)ease_out(ms, FADE_IN_MS, LV_OPA_COVER);
    if (ms < WRISTFLOW_BOOT_SPLASH_MS - FADE_OUT_MS) return LV_OPA_COVER;
    return (lv_opa_t)(LV_OPA_COVER * (WRISTFLOW_BOOT_SPLASH_MS - ms) / FADE_OUT_MS);
}

void wristflow_boot_splash_seek(lv_obj_t *splash, uint32_t elapsed_ms)
{
    if (!splash) return;
    uint32_t ms = LV_MIN(elapsed_ms, WRISTFLOW_BOOT_SPLASH_MS);
    lv_opa_t opa = opacity_at(ms);
    /* Fade the parts, not the screen-sized root, so no full-screen layer is needed. */
    lv_obj_t *mark = lv_obj_get_child_by_name(splash, "boot_splash_mark");
    lv_obj_t *line = lv_obj_get_child_by_name(splash, "boot_splash_line");
    lv_obj_t *version = lv_obj_get_child_by_name(splash, "boot_splash_version");
    if (mark) lv_obj_set_style_text_opa(mark, opa, 0);
    if (version) lv_obj_set_style_text_opa(version, opa, 0);
    if (line) {
        int32_t half = ease_out(ms, LINE_GROW_MS, LINE_WIDTH / 2);
        lv_obj_set_width(line, half * 2);
        lv_obj_set_style_bg_opa(line, opa, 0);
    }
}

static void step(void *splash, int32_t elapsed_ms)
{
    wristflow_boot_splash_seek(splash, (uint32_t)elapsed_ms);
}

static lv_obj_t *create(lv_obj_t *parent, uint32_t version, uint32_t initial_ms)
{
    lv_obj_t *splash = boot_splash_create(parent);
    if (!splash) return NULL;
    lv_obj_t *label = lv_obj_get_child_by_name(splash, "boot_splash_version");
    if (label && version) {
        char text[12];
        snprintf(text, sizeof text, "%lu", (unsigned long)version);
        lv_label_set_text(label, text);
    } else if (label) lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
    wristflow_boot_splash_seek(splash, initial_ms);

    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, splash);
    lv_anim_set_exec_cb(&anim, step);
    lv_anim_set_values(&anim, initial_ms, WRISTFLOW_BOOT_SPLASH_MS);
    lv_anim_set_duration(&anim, WRISTFLOW_BOOT_SPLASH_MS);
    lv_anim_start(&anim);
    return splash;
}

lv_obj_t *wristflow_boot_splash_create(lv_obj_t *parent, uint32_t version)
{
    return create(parent, version, 0);
}

lv_obj_t *wristflow_boot_splash_create_visible(lv_obj_t *parent, uint32_t version)
{
    /* A visible mark on the first flush cues KEY1 release before sound or haptics. */
    return create(parent, version, 60);
}
