/* Batch 5 home cards: exported layout contract and preview renders. Runtime
 * data binding is a separate change; this only fills the exported objects. */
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

static lv_obj_t *named(lv_obj_t *parent, const char *name)
{
    lv_obj_t *obj = lv_obj_find_by_name(parent, name);
    assert(obj);
    return obj;
}

static void baked_icon(lv_obj_t *card, const void *src)
{
    lv_image_set_src(named(card, "icon_image"), src);
    lv_obj_remove_flag(named(card, "icon_image"), LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(named(card, "icon_label"), LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *status_card(lv_obj_t *screen, int x, int y, const void *icon, const char *title,
    const char *value, const char *status, int progress)
{
    lv_obj_t *card = card_status_quarter_create(screen, title, value, status);
    assert(card);
    lv_obj_set_pos(card, x, y);
    baked_icon(card, icon);
    if (progress < 0) lv_obj_add_flag(named(card, "card_track"), LV_OBJ_FLAG_HIDDEN);
    else lv_obj_set_width(named(card, "card_progress"), progress);
    return card;
}

static lv_obj_t *page(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    return screen;
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    lv_init();
    lv_display_t *display = lv_display_create(390, 450);
    assert(display);
    lv_display_set_theme(display, lv_theme_simple_init(display));
    wristflow_ui_init("");

    /* Steps 1/2 over countdown (running) and breathing 1/4. */
    lv_obj_t *first = page();
    lv_obj_t *steps = steps_half_card_create(first);
    assert(steps);
    lv_obj_set_pos(steps, 24, 28);
    lv_obj_update_layout(first);
    assert(lv_obj_get_width(steps) == 342 && lv_obj_get_height(steps) == 174);
    for (unsigned i = 0; i < 24; ++i) {
        char name[16];
        snprintf(name, sizeof name, "steps_bar_%u", i);
        lv_obj_t *bar = named(steps, name);
        lv_area_t area;
        lv_obj_get_coords(bar, &area);
        assert(lv_obj_get_width(bar) == 8 && area.x1 == 24 + 20 + (int32_t)i * 12);
        /* Every bar sits on the shared baseline at card y 150. */
        assert(area.y2 + 1 == 28 + 150);
    }
    assert(strcmp(lv_label_get_text(named(steps, "value_label")), "6,284") == 0);
    named(steps, "goal_label");
    named(steps, "title_label");

    lv_obj_t *countdown = status_card(first, 24, 216, card_icon_countdown, "倒计时", "04:32", "运行中", 12);
    lv_obj_t *breathing = status_card(first, 201, 216, card_icon_breathing, "上次1分钟", "2次", "今日", -1);
    lv_obj_update_layout(first);
    assert(lv_obj_get_width(countdown) == 165 && lv_obj_get_height(countdown) == 174);
    assert(lv_obj_get_width(named(countdown, "card_track")) == 133);
    assert(strcmp(lv_label_get_text(named(breathing, "card_status")), "今日") == 0);
    lv_screen_load(first);
    snapshot(first, argv[1], "home_cards_steps_countdown_breathing");

    /* Weather 1/4 with a long city name; countdown idle shows the last duration. */
    lv_obj_t *second = page();
    lv_obj_t *weather = weather_quarter_card_create(second);
    assert(weather);
    lv_obj_set_pos(weather, 24, 28);
    lv_label_set_text(named(weather, "caption_label"), "乌鲁木齐");
    status_card(second, 201, 28, card_icon_countdown, "倒计时", "05:00", "上次", -1);
    lv_obj_t *colour = status_card(second, 24, 216, card_icon_breathing_white, "上次1分钟", "2次", "今日", -1);
    lv_obj_set_style_bg_color(colour, lv_color_hex(0x0867c6), 0);
    lv_obj_set_style_text_color(named(colour, "card_status"), lv_color_white(), 0);
    lv_obj_set_style_text_color(named(colour, "caption_label"), lv_color_white(), 0);
    lv_screen_load(second);
    snapshot(second, argv[1], "home_cards_weather_countdown_idle");

    puts("home_cards_ui ok");
    return 0;
}
