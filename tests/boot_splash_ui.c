#include "boot_splash.h"
#include "wristflow_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void snapshot(lv_obj_t *screen, const char *directory, const char *name)
{
    lv_obj_update_layout(screen);
    lv_draw_buf_t *buffer = lv_snapshot_take(screen, LV_COLOR_FORMAT_RGB888);
    assert(buffer && buffer->header.w == 390 && buffer->header.h == 450);
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s.ppm", directory, name);
    FILE *file = fopen(path, "wb");
    assert(file);
    fprintf(file, "P6\n390 450\n255\n");
    for (unsigned int y = 0; y < 450; ++y) {
        const unsigned char *row = buffer->data + y * buffer->header.stride;
        for (unsigned int x = 0; x < 390; ++x) {
            unsigned char rgb[] = {row[x * 3 + 2], row[x * 3 + 1], row[x * 3]};
            assert(fwrite(rgb, 1, 3, file) == 3);
        }
    }
    assert(fclose(file) == 0);
    lv_draw_buf_destroy(buffer);
}

static lv_obj_t *part(lv_obj_t *splash, const char *name)
{
    lv_obj_t *obj = lv_obj_get_child_by_name(splash, name);
    assert(obj);
    return obj;
}

int main(int argc, char **argv)
{
    /* Optional argv[2]: dump the whole animation every 40 ms (README GIF source). */
    assert(argc == 2 || argc == 3);
    lv_init();
    lv_display_t *display = lv_display_create(390, 450);
    assert(display);
    lv_display_set_theme(display, lv_theme_simple_init(display));
    wristflow_ui_init("");

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    lv_obj_t *splash = wristflow_boot_splash_create(screen, 2026121005U);
    assert(splash);
    lv_obj_update_layout(splash);
    assert(lv_obj_get_width(splash) == 390 && lv_obj_get_height(splash) == 450);
    lv_obj_t *mark = part(splash, "boot_splash_mark");
    lv_obj_t *line = part(splash, "boot_splash_line");
    lv_obj_t *version = part(splash, "boot_splash_version");
    assert(strcmp(lv_label_get_text(mark), "WristFlow") == 0);
    assert(strcmp(lv_label_get_text(version), "2026121005") == 0);

    /* Starts dark with no line, so the first panel frame matches the fade start. */
    assert(lv_obj_get_style_text_opa(mark, 0) == LV_OPA_TRANSP);
    assert(lv_obj_get_width(line) == 0);

    static const struct { uint32_t ms; const char *name; } frames[] = {
        {120, "boot_splash_120ms"}, {400, "boot_splash_400ms"},
        {700, "boot_splash_hold"}, {1350, "boot_splash_1350ms"},
    };
    for (size_t i = 0; i < sizeof frames / sizeof frames[0]; ++i) {
        wristflow_boot_splash_seek(splash, frames[i].ms);
        snapshot(splash, argv[1], frames[i].name);
    }
    if (argc == 3) {
        for (uint32_t ms = 0; ms <= WRISTFLOW_BOOT_SPLASH_MS; ms += 40) {
            char name[32];
            snprintf(name, sizeof name, "frame_%04u", (unsigned)ms);
            wristflow_boot_splash_seek(splash, ms);
            snapshot(splash, argv[2], name);
        }
    }

    /* Text is fully in by 400 ms while the line is still opening from the centre. */
    wristflow_boot_splash_seek(splash, 400);
    lv_obj_update_layout(splash);
    assert(lv_obj_get_style_text_opa(mark, 0) == LV_OPA_COVER);
    assert(lv_obj_get_style_text_opa(version, 0) == LV_OPA_COVER);
    assert(lv_obj_get_width(line) == 100 && lv_obj_get_x(line) == 145);

    wristflow_boot_splash_seek(splash, 900);
    lv_obj_update_layout(splash);
    assert(lv_obj_get_width(line) == 120 && lv_obj_get_x(line) == 135);

    wristflow_boot_splash_seek(splash, WRISTFLOW_BOOT_SPLASH_MS + 200);
    assert(lv_obj_get_style_text_opa(mark, 0) == LV_OPA_TRANSP);
    assert(lv_obj_get_style_bg_opa(line, 0) == LV_OPA_TRANSP);

    /* Unknown release: hide the version rather than show a placeholder. */
    lv_obj_t *bare = wristflow_boot_splash_create(screen, 0);
    assert(lv_obj_has_flag(part(bare, "boot_splash_version"), LV_OBJ_FLAG_HIDDEN));

    lv_obj_t *visible = wristflow_boot_splash_create_visible(screen, 2026121005U);
    lv_obj_t *visible_mark = part(visible, "boot_splash_mark");
    lv_opa_t first_opacity = lv_obj_get_style_text_opa(visible_mark, 0);
    assert(first_opacity >= LV_OPA_40 && first_opacity < LV_OPA_COVER);
    lv_tick_inc(290);
    lv_timer_handler();
    assert(lv_obj_get_style_text_opa(visible_mark, 0) > first_opacity);

    /* Deleting the splash must stop its animation before the next timer tick. */
    lv_obj_delete(visible);
    lv_obj_delete(bare);
    lv_obj_delete(splash);
    lv_tick_inc(100);
    lv_timer_handler();
    puts("boot_splash_ui ok");
    return 0;
}
