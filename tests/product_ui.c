#include "product_ui.h"
#include "wristflow_ui.h"
#include "ui_demo.h"
#include "app_registry.h"
#include "src/indev/lv_indev_private.h"
#include "src/indev/lv_indev_scroll.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t ticks;
static uint8_t pixels[390 * 40 * 4];
static unsigned brightness;
static lv_indev_data_t pointer;
static void read_pointer(lv_indev_t *input, lv_indev_data_t *data) { (void)input; *data = pointer; }
static uint32_t tick(void) { return ticks; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p)
{ (void)a; (void)p; lv_display_flush_ready(d); }
static void set_brightness(uint8_t value, void *context)
{ assert(context == &brightness); brightness = value; }
static void advance_ms(unsigned duration)
{
    for (unsigned i = 0; i < duration; i += 16) { ticks += 16; lv_timer_handler(); }
    lv_obj_update_layout(lv_screen_active());
}
static void advance(void) { advance_ms(480); }
static void sample(int x, int y, bool down)
{
    pointer.point = (lv_point_t){x, y};
    pointer.state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    advance_ms(16);
}
static void click(lv_obj_t *obj)
{
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    int x = (a.x1 + a.x2) / 2, y = (a.y1 + a.y2) / 2;
    assert(x >= 0 && x < 390 && y >= 0 && y < 450);
    sample(x, y, true); sample(x, y, false); advance();
}
static void swipe(int x1, int y1, int x2, int y2)
{
    sample(x1, y1, true);
    for (int i = 1; i <= 12; ++i)
        sample(x1 + (x2 - x1) * i / 12, y1 + (y2 - y1) * i / 12, true);
    sample(x2, y2, false); advance_ms(800);
}
static lv_obj_t *named(lv_obj_t *root, const char *name)
{
    lv_obj_t *obj = lv_obj_find_by_name(root, name);
    assert(obj);
    return obj;
}
static void text(lv_obj_t *root, const char *name, const char *value)
{
    const char *actual = lv_label_get_text(named(root, name));
    if (strcmp(actual, value)) fprintf(stderr, "%s: expected [%s], got [%s]\n", name, value, actual);
    assert(strcmp(actual, value) == 0);
}
static void glyphs(const lv_font_t *font, const char *string)
{
    const unsigned char *c = (const unsigned char *)string;
    while (*c) {
        uint32_t cp = *c++;
        if (cp >= 0xe0) { cp = ((cp & 15) << 12) | ((c[0] & 63) << 6) | (c[1] & 63); c += 2; }
        else if (cp >= 0xc0) { cp = ((cp & 31) << 6) | (*c++ & 63); }
        lv_font_glyph_dsc_t glyph;
        if (!lv_font_get_glyph_dsc(font, &glyph, cp, 0) || glyph.is_placeholder) {
            fprintf(stderr, "missing glyph U+%04X\n", cp);
            assert(0);
        }
    }
}
static void snapshot(const char *directory, const char *name)
{
    lv_draw_buf_t *buffer = lv_snapshot_take(lv_screen_active(), LV_COLOR_FORMAT_RGB888);
    assert(buffer);
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.ppm", directory, name);
    FILE *file = fopen(path, "wb");
    assert(file);
    fprintf(file, "P6\n390 450\n255\n");
    for (unsigned y = 0; y < 450; ++y) {
        const unsigned char *row = buffer->data + y * buffer->header.stride;
        for (unsigned x = 0; x < 390; ++x) {
            unsigned char rgb[] = {row[x*3+2], row[x*3+1], row[x*3]};
            assert(fwrite(rgb, 1, 3, file) == 3);
        }
    }
    assert(fclose(file) == 0);
    lv_draw_buf_destroy(buffer);
}

static void check_menu_image(const void *const *source, int size)
{
    lv_image_header_t header;
    assert(source && *source && lv_image_decoder_get_info(*source, &header) == LV_RESULT_OK);
    assert(header.w == size && header.h == size && header.cf == LV_COLOR_FORMAT_RGB565);
}

static void check_menu_press(const char *directory, lv_obj_t *menu, bool grid)
{
    lv_obj_t *button = named(menu, "launch_breathing");
    lv_obj_t *slot = grid ? button : named(button, "menu_icon_slot");
    const void *normal = grid ? menu_breathing_88 : menu_breathing_56;
    const void *pressed = grid ? menu_breathing_88_pressed : menu_breathing_56_pressed;
    lv_area_t area;
    lv_obj_get_coords(slot, &area);
    int x = (area.x1 + area.x2) / 2, y = (area.y1 + area.y2) / 2;
    assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == normal);
    assert(lv_obj_get_style_bg_opa(slot, LV_PART_MAIN) == LV_OPA_TRANSP);
    sample(x, y, true);
    assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == pressed);
    snapshot(directory, grid ? "product_grid_pressed" : "product_list_pressed");
    for (int dy = 12; dy <= 48; dy += 12) sample(x, y - dy, true);
    assert(lv_obj_get_scroll_y(menu) > 0);
    assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == normal);
    sample(x, y - 48, false);
    for (unsigned elapsed = 0; elapsed < 2048 && lv_obj_is_scrolling(menu); elapsed += 32)
        advance_ms(32);
    assert(!lv_obj_is_scrolling(menu));
    assert(lv_screen_active() == lv_obj_get_screen(menu));
    assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == normal);
    lv_obj_scroll_to_y(menu, 0, LV_ANIM_OFF); advance();
    assert(lv_obj_get_scroll_y(menu) == 0);
    snapshot(directory, grid ? "product_grid_canceled" : "product_list_canceled");
    lv_obj_scroll_to_y(menu, LV_COORD_MAX, LV_ANIM_OFF); advance();
    assert(lv_obj_get_scroll_bottom(menu) == 0);
    snapshot(directory, grid ? "product_grid_tail" : "product_list_tail");
    lv_obj_scroll_to_y(menu, 0, LV_ANIM_OFF); advance();
}

/* Exercise the locked LVGL release path itself: an exactly aligned drag with
 * zero throw has no snap animation to deliver a second SCROLL_END later. */
static void release_drag(lv_indev_t *input, lv_obj_t *carousel, int32_t target_x)
{
    input->pointer.scroll_obj = carousel;
    input->pointer.scroll_dir = LV_DIR_HOR;
    input->pointer.scroll_throw_vect = (lv_point_t){0, 0};
    input->pointer.scroll_sum = (lv_point_t){0, 0};
    input->pointer.scroll_area = (lv_area_t){LV_COORD_MIN, LV_COORD_MIN, LV_COORD_MAX, LV_COORD_MAX};
    input->reset_query = 0;
    lv_obj_scroll_by_raw(carousel, lv_obj_get_scroll_x(carousel) - target_x, 0);
    assert(lv_obj_is_scrolling(carousel));
    lv_indev_scroll_throw_handler(input);
    assert(!input->pointer.scroll_obj);
}

static void check_ring(wristflow_ui_shell_t *shell, lv_obj_t *home, lv_obj_t *carousel, unsigned page)
{
    wristflow_carousel_snapshot_t state;
    assert(wristflow_ui_shell_carousel_snapshot(shell, &state));
    assert(state.settled && state.mismatch == 0 && state.page == page && state.pages == 4);
    assert(state.right == (int32_t)(4 - page) * 390);
    assert(wristflow_ui_shell_navigation(shell)->page_index == page);
    assert(lv_obj_get_scroll_x(carousel) == (int32_t)(page + 1) * 390);
    assert(lv_obj_get_scroll_left(carousel) == (int32_t)(page + 1) * 390);
    assert(lv_obj_get_scroll_right(carousel) == (int32_t)(4 - page) * 390);
    unsigned visible = 0;
    for (unsigned i = 0; i < lv_obj_get_child_count(home); ++i) {
        lv_obj_t *obj = lv_obj_get_child(home, i);
        const char *name = lv_obj_get_name(obj);
        if (!name || strncmp(name, "page_dots_", 10) || lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) continue;
        ++visible;
        assert(page && lv_obj_get_child_count(obj) == 3);
        assert(lv_color_eq(lv_obj_get_style_bg_color(lv_obj_get_child(obj, page - 1), 0), lv_color_hex(0xffffff)));
    }
    assert(visible == (page ? 1U : 0U));
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t *display = lv_display_create(390, 450);
    lv_display_set_buffers(display, pixels, NULL, sizeof pixels, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);
    wristflow_ui_init("");
    lv_indev_t *input = lv_indev_create();
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(input, display);
    lv_indev_set_read_cb(input, read_pointer);
    lv_timer_set_period(lv_indev_get_read_timer(input), 16);
    wristflow_settings_t settings = wristflow_settings_default(), chosen;
    settings.brightness = 37;
    snprintf(settings.face_id, sizeof settings.face_id, "simple");
    settings.menu_layout = WRISTFLOW_MENU_LIST;
    wristflow_watch_snapshot_t state = wristflow_product_snapshot(false, 0);
    wristflow_ui_shell_t *shell = wristflow_product_ui_create(&state, &settings, set_brightness, &brightness);
    assert(shell && brightness == 37);
    assert(wristflow_ui_shell_navigation(shell)->page_count == 4);
    advance();
    text(lv_screen_active(), "simple_time", "--:--");
    text(lv_screen_active(), "simple_battery", "--");
    snapshot(argv[1], "product_unsynced");
    state.power = (wristflow_power_snapshot_t){true, true, true, 3872};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "simple_battery", "3.87V");
    snapshot(argv[1], "power_simple_voltage");
    state.power = (wristflow_power_snapshot_t){0};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "simple_battery", "--");
    lv_obj_t *home = lv_screen_active();
    lv_obj_t *carousel = named(home, "demo_carousel");
    const unsigned released_slots[] = {1, 2, 3, 4, 0, 5};
    for (unsigned i = 0; i < sizeof released_slots / sizeof released_slots[0]; ++i) {
        assert(wristflow_ui_shell_home(shell)); advance();
        unsigned slot = released_slots[i];
        release_drag(input, carousel, (int32_t)slot * 390);
        wristflow_carousel_snapshot_t pending;
        assert(wristflow_ui_shell_carousel_snapshot(shell, &pending));
        assert(pending.settling && !pending.settled && !pending.mismatch);
        assert(pending.x == (int32_t)slot * 390); /* Reading never recenters the ring. */
        advance_ms(16);
        check_ring(shell, home, carousel, slot == 0 ? 3 : slot == 5 ? 0 : slot - 1);
    }
    assert(wristflow_ui_shell_home(shell)); advance();
    release_drag(input, carousel, 600); /* The immediate END precedes a snap animation. */
    advance_ms(16);
    assert(wristflow_ui_shell_navigation(shell)->page_index == 0);
    advance_ms(800); check_ring(shell, home, carousel, 1);
    assert(wristflow_ui_shell_home(shell)); advance();
    release_drag(input, carousel, 1560); advance_ms(16);
    swipe(320, 125, 60, 125); check_ring(shell, home, carousel, 0);
    swipe(60, 125, 320, 125); check_ring(shell, home, carousel, 3);
    lv_obj_t *last_clone = lv_obj_get_child(carousel, 5);
    lv_obj_add_flag(last_clone, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(home);
    wristflow_carousel_snapshot_t fault;
    assert(wristflow_ui_shell_carousel_snapshot(shell, &fault));
    assert(fault.settled && (fault.mismatch & 24) == 24 && fault.edge_flags[1] == 5);
    assert(fault.page == 3 && fault.x == 1560 && fault.right == 0);
    lv_obj_remove_flag(last_clone, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(home);
    check_ring(shell, home, carousel, 3);
    assert(wristflow_ui_shell_home(shell)); advance();
    const char *const expected[3][4] = {
        {"steps", "calories", "battery", "alarm"},
        {"activity", "standing", "active_minutes", NULL},
        {"weather", "countdown", "breathing", NULL}};
    const char *const slot_names[] = {"slot_0", "slot_1", "slot_2", "slot_3"};
    unsigned instances = 0;
    for (unsigned p = 0; p < 3; ++p) {
        const wristflow_card_page_t *page = wristflow_product_default_page(p);
        assert(page && page->count == (p == 0 ? 4 : 3));
        lv_obj_t *preview = page->create();
        lv_obj_update_layout(preview);
        lv_obj_t *preview_dots = named(preview, "page_dots_0");
        assert(lv_obj_get_child_count(preview_dots) == 3);
        for (unsigned i = 0; i < 3; ++i)
            assert(lv_color_eq(lv_obj_get_style_bg_color(lv_obj_get_child(preview_dots, i), 0),
                lv_color_hex(i == p ? 0xffffff : 0x334155)));
        for (unsigned s = 0; s < page->count; ++s) {
            const wristflow_component_t *slot = &page->slots[s];
            assert(strcmp(slot->app_id, expected[p][s]) == 0);
            assert(slot->instance_id == ++instances);
            assert(slot->size == (p && !s ? WRISTFLOW_CARD_HALF : WRISTFLOW_CARD_QUARTER));
            const wristflow_app_descriptor_t *app = wristflow_app_find(slot->app_id);
            assert(app);
            assert(app->capability == WRISTFLOW_CAPABILITY_READY);
            assert(app->card_sizes & slot->size);
            lv_obj_t *live = named(lv_obj_get_child(carousel, p + 2), slot_names[s]);
            lv_obj_t *sample_card = named(preview, slot_names[s]);
            text(sample_card, "caption_label", lv_label_get_text(named(live, "caption_label")));
        }
        lv_obj_delete(preview);
    }
    assert(instances == 10 && wristflow_app_count() == 20);
    assert(wristflow_app_find("game_2048")->capability == WRISTFLOW_CAPABILITY_READY);
    assert(wristflow_app_find("countdown")->demo_only);
    assert(!wristflow_app_find("breathing")->demo_only);
    assert(wristflow_app_find("countdown")->card_sizes == WRISTFLOW_CARD_QUARTER);
    assert(wristflow_app_find("breathing")->card_sizes == WRISTFLOW_CARD_QUARTER);
    assert(wristflow_app_find("weather")->card_sizes & WRISTFLOW_CARD_QUARTER);
    assert(wristflow_app_find("steps")->card_sizes & WRISTFLOW_CARD_HALF);
    const char *const health[] = {"heart_rate", "blood_oxygen", "stress", "sleep"};
    for (unsigned i = 0; i < sizeof health / sizeof health[0]; ++i) {
        const wristflow_app_descriptor_t *app = wristflow_app_find(health[i]);
        wristflow_app_data_t data;
        assert(app && app->capability == WRISTFLOW_CAPABILITY_PLACEHOLDER && app->card_sizes == WRISTFLOW_CARD_QUARTER);
        assert(wristflow_app_read(app, &state, &data) && !strcmp(data.value, "--"));
    }
    assert(!wristflow_product_default_page(3) && !wristflow_app_find("missing"));
    wristflow_app_data_t weather_data;
    assert(wristflow_app_read(wristflow_app_find("weather"), &state, &weather_data));
    assert(strcmp(weather_data.value, "--") == 0);
    assert(strcmp(weather_data.reason, "暂无天气数据") == 0);
    /* Every real/loop card has placeholders instead of demo measurements. */
    for (unsigned i = 0; i < 6; ++i) {
        unsigned index = (i + 3) % 4;
        lv_obj_t *panel = lv_obj_get_child(carousel, i);
        if (!index) continue;
        const wristflow_card_page_t *page = wristflow_product_default_page(index - 1);
        for (unsigned s = 0; s < page->count; ++s)
            text(named(panel, slot_names[s]), "value_label", "--");
    }
    state = wristflow_product_snapshot(true, WRISTFLOW_TIME_MIN + 60);
    state.uptime_seconds = 3720;
    assert(wristflow_ui_shell_update(shell, &state));
    text(home, "simple_time", "08:01");
    snapshot(argv[1], "product_time");
    /* Real pointer input: available slots route; Demo-only slots retain their card page. */
    for (unsigned p = 0; p < 3; ++p) {
        swipe(320, 125, 60, 125);
        assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_HOME);
        assert(wristflow_ui_shell_navigation(shell)->page_index == p + 1);
        lv_obj_t *panel = lv_obj_get_child(carousel, p + 2);
        char name[40]; snprintf(name, sizeof name, "product_cards_%u", p + 1);
        snapshot(argv[1], name);
        const wristflow_card_page_t *page = wristflow_product_default_page(p);
        for (unsigned s = 0; s < page->count; ++s) {
            const wristflow_app_descriptor_t *app = wristflow_app_find(expected[p][s]);
            lv_obj_t *card = named(panel, slot_names[s]);
            click(card);
            if (app->demo_only || app->surface == WRISTFLOW_SURFACE_ALARM) {
                assert(lv_screen_active() == home);
                assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_HOME);
                assert(wristflow_ui_shell_navigation(shell)->page_index == p + 1);
                assert(!wristflow_ui_shell_open(shell, app->surface));
                assert(named(panel, slot_names[s]) == card);
                continue;
            }
            assert(wristflow_ui_shell_navigation(shell)->surface == app->surface);
            if (strcmp(app->id, "weather") == 0) {
                text(lv_screen_active(), "weather_temp", "--");
                text(lv_screen_active(), "weather_state_label", "暂无天气数据");
            } else if (app->surface == WRISTFLOW_SURFACE_SYSTEM) {
                text(lv_screen_active(), "app_title", "电池");
                text(lv_screen_active(), "battery_percent", "--%");
                text(lv_screen_active(), "battery_voltage", "--");
            } else if (app->surface == WRISTFLOW_SURFACE_ACTIVITY) {
                text(lv_screen_active(), "app_title", "活力指标");
                text(lv_screen_active(), "overview_steps", "--");
            } else if (app->surface == WRISTFLOW_SURFACE_BREATHING) {
                text(lv_screen_active(), "breathing_title", "呼吸");
            } else {
                text(lv_screen_active(), "app_title", app->title);
                text(lv_screen_active(), "placeholder_label", app->reason);
            }
            if (!s) {
                if (strcmp(app->id, "weather") == 0) snprintf(name, sizeof name, "product_weather");
                else snprintf(name, sizeof name, "product_placeholder_%u", p + 1);
                snapshot(argv[1], name);
            }
            if (app->surface == WRISTFLOW_SURFACE_BREATHING) { assert(wristflow_ui_shell_back(shell)); advance(); }
            else if (strcmp(app->id, "weather") == 0) swipe(10, 40, 185, 40);
            else if (s & 1) swipe(10, 230, 185, 230);
            else click(named(lv_screen_active(), "app_back"));
            assert(lv_screen_active() == home);
            assert(wristflow_ui_shell_navigation(shell)->page_index == p + 1);
            assert(lv_obj_get_scroll_x(carousel) == (int32_t)(p + 2) * 390);
            assert(named(panel, slot_names[s]) == card);
        }
    }
    /* Both loop clones recenter without losing routing; KEY1 discards the source. */
    swipe(320, 125, 60, 125);
    assert(wristflow_ui_shell_navigation(shell)->page_index == 0);
    swipe(60, 125, 320, 125);
    assert(wristflow_ui_shell_navigation(shell)->page_index == 3);
    click(named(lv_obj_get_child(carousel, 4), "slot_1"));
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_HOME);
    assert(wristflow_ui_shell_navigation(shell)->page_index == 3);
    click(named(lv_obj_get_child(carousel, 4), "slot_0"));
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_WEATHER);
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(wristflow_ui_shell_navigation(shell)->page_index == 0);
    assert(lv_obj_get_scroll_x(carousel) == 390);
    /* Drag away and return while held must not be mistaken for a click. */
    swipe(320, 125, 60, 125);
    sample(100, 125, true); sample(155, 125, true); sample(100, 125, true);
    sample(100, 125, false); advance_ms(800);
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_HOME);
    assert(wristflow_ui_shell_home(shell)); advance();
    /* Product menu entries have both native-size states. Other UI may use glyphs. */
    for (size_t i = 0; i < wristflow_app_count(); ++i) {
        const wristflow_app_descriptor_t *app = wristflow_app_at(i);
        assert(wristflow_app_for_surface(app->surface) ==
            (app->component_only ? wristflow_app_find("activity") : app));
        for (size_t j = 0; j < i; ++j) assert(strcmp(wristflow_app_at(j)->id, app->id));
        if (!app->component_only && app->surface != WRISTFLOW_SURFACE_FACE_PICKER &&
            app->surface != WRISTFLOW_SURFACE_SYSTEM) {
            check_menu_image(app->list_icon.normal, 56);
            check_menu_image(app->list_icon.pressed, 56);
            check_menu_image(app->grid_icon.normal, 88);
            check_menu_image(app->grid_icon.pressed, 88);
        }
        if (*app->icon) {
            const unsigned char *icon = (const unsigned char *)app->icon;
            assert(strlen(app->icon) == 3);
            uint32_t cp = ((icon[0] & 15) << 12) | ((icon[1] & 63) << 6) | (icon[2] & 63);
            lv_font_glyph_dsc_t glyph;
            assert(lv_font_get_glyph_dsc(icons_44, &glyph, cp, 0) && !glyph.is_placeholder);
        }
        glyphs(body_20, app->title); glyphs(title_24, app->title);
        glyphs(body_20, app->reason);
    }
    assert(wristflow_ui_shell_key(shell)); advance();
    snapshot(argv[1], "product_launcher");
    lv_obj_t *launcher = lv_screen_active();
    assert(!lv_obj_find_by_name(launcher, "launcher_caption"));
    assert(lv_obj_get_height(named(launcher, "launcher_list")) == 450);
    for (unsigned layout = 0; layout < 2; ++layout) {
      lv_obj_t *menu = named(launcher, layout ? "launcher_grid" : "launcher_list");
      assert(!lv_obj_has_flag(menu, LV_OBJ_FLAG_HIDDEN));
      unsigned available = 0;
      for (size_t i = 0; i < wristflow_app_count(); ++i) {
          const wristflow_app_descriptor_t *app = wristflow_app_at(i);
          if (!app->demo_only && !app->component_only && app->surface != WRISTFLOW_SURFACE_FACE_PICKER &&
              app->surface != WRISTFLOW_SURFACE_SYSTEM) ++available;
      }
      assert(lv_obj_get_child_count(menu) == available);
      assert(!lv_obj_find_by_name(menu, "launch_countdown"));
      assert(!lv_obj_find_by_name(menu, "launch_alarm"));
      assert(!lv_obj_find_by_name(menu, "launch_system"));
      assert(!lv_obj_find_by_name(menu, wristflow_app_for_surface(WRISTFLOW_SURFACE_FACE_PICKER)->launcher_name));
      snapshot(argv[1], layout ? "product_grid" : "product_list");
      check_menu_press(argv[1], menu, layout != 0);
      swipe(90, 10, 300, 10);
      assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_LAUNCHER);
      sample(100, 60, true); sample(140, 60, true); sample(100, 60, true);
      sample(100, 60, false); advance();
      assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_LAUNCHER);
      swipe(30, 220, 280, 220);
      assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_HOME);
      assert(wristflow_ui_shell_key(shell)); advance();
      assert(lv_screen_active() == launcher);
      for (size_t i = 0; i < wristflow_app_count(); ++i) {
        const wristflow_app_descriptor_t *app = wristflow_app_at(i);
        if (app->component_only || app->surface == WRISTFLOW_SURFACE_FACE_PICKER ||
            app->surface == WRISTFLOW_SURFACE_SYSTEM || app->demo_only) continue;
        lv_obj_t *icon = named(menu, app->launcher_name);
        int initial_width = lv_obj_get_width(icon);
        for (unsigned tries = 0; tries < 12; ++tries) {
            lv_area_t a; lv_obj_get_coords(icon, &a);
            int x = (a.x1 + a.x2) / 2, y = (a.y1 + a.y2) / 2;
            if (x >= 45 && x <= 345 && y >= 60 && y <= 390) break;
            if (tries == 11) {
                fprintf(stderr, "menu layout=%u app=%s center=%d,%d scroll=%d\n",
                    layout, app->id, x, y, lv_obj_get_scroll_y(menu));
                snapshot(argv[1], "menu_scroll_failure");
            }
            assert(tries < 11);
            if (y < 60) swipe(195, 200, 195, 260);
            else swipe(195, 260, 195, 200);
            assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_LAUNCHER);
        }
        assert(lv_obj_get_width(icon) == initial_width);
        int saved_scroll = lv_obj_get_scroll_y(menu);
        click(icon);
        assert(wristflow_ui_shell_navigation(shell)->surface == app->surface);
        if (app->capability == WRISTFLOW_CAPABILITY_PLACEHOLDER) text(lv_screen_active(), "app_title", app->title);
        assert(wristflow_ui_shell_back(shell)); advance();
        assert(lv_screen_active() == launcher);
        assert(lv_obj_get_scroll_y(menu) == saved_scroll);
      }
      if (!layout) {
        assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_SETTINGS)); advance();
        lv_obj_scroll_to_view(named(lv_screen_active(), "settings_layout"), LV_ANIM_OFF); advance();
        click(named(lv_screen_active(), "settings_layout"));
        assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_MENU_LAYOUT);
        click(named(lv_screen_active(), "layout_grid"));
        assert(wristflow_ui_shell_get_settings(shell, &chosen) && chosen.menu_layout == WRISTFLOW_MENU_GRID);
        snapshot(argv[1], "product_menu_layout");
        click(named(lv_screen_active(), "app_back"));
        assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_SETTINGS);
        click(named(lv_screen_active(), "app_back"));
        assert(lv_screen_active() == launcher);
      }
    }
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(wristflow_ui_shell_open_controls(shell));
    advance();
    assert(!lv_obj_find_by_name(lv_screen_active(), "brightness_slider"));
    assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_SETTINGS));
    advance();
    assert(lv_obj_get_child_count(named(lv_screen_active(), "settings_scroll")) == 9);
    {
        lv_obj_t *faces = named(lv_screen_active(), "settings_faces");
        lv_obj_t *slot = named(faces, "settings_icon_slot");
        assert(lv_obj_has_flag(faces, LV_OBJ_FLAG_STATE_TRICKLE));
        assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == settings_watchfaces_56);
        lv_obj_add_state(faces, LV_STATE_PRESSED);
        assert(lv_obj_get_style_bg_image_src(slot, LV_PART_MAIN) == settings_watchfaces_56_pressed);
        lv_obj_remove_state(faces, LV_STATE_PRESSED);
        assert(lv_obj_get_style_bg_image_src(named(named(lv_screen_active(), "settings_dnd"), "settings_icon_slot"),
            LV_PART_MAIN) == settings_dnd_56);
        assert(!lv_obj_find_by_name(lv_screen_active(), "settings_keys"));
    }
    lv_obj_scroll_to_view(named(lv_screen_active(), "settings_battery"), LV_ANIM_OFF); advance();
    click(named(lv_screen_active(), "settings_battery"));
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_SYSTEM);
    advance();
    text(lv_screen_active(), "battery_percent", "--%");
    text(lv_screen_active(), "battery_voltage", "--");
    text(lv_screen_active(), "battery_status", "状态未知");
    text(lv_screen_active(), "battery_input", "USB 输入未知");
    assert(lv_obj_has_flag(named(lv_screen_active(), "battery_source"), LV_OBJ_FLAG_HIDDEN));
    assert(!lv_obj_find_by_name(lv_screen_active(), "placeholder_label"));
    assert(lv_obj_get_style_text_font(named(lv_screen_active(), "battery_percent"),0)==metric_56);
    lv_point_t battery_size;
    lv_text_get_size(&battery_size,"~100%",metric_56,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
    assert(battery_size.x<=342&&battery_size.y<=65);
    glyphs(metric_56,"~0123456789%--");
    glyphs(title_24,"长续航模式续航优化");
    lv_obj_t *endurance = named(lv_screen_active(), "battery_endurance");
    lv_obj_t *optimize = named(lv_screen_active(), "battery_optimize");
    assert(lv_color_eq(lv_obj_get_style_bg_color(endurance, 0), lv_color_hex(0x191c20)));
    assert(lv_color_eq(lv_obj_get_style_bg_color(optimize, 0), lv_color_hex(0x191c20)));
    assert(lv_obj_get_style_radius(endurance, 0) == 12 && lv_obj_get_style_radius(optimize, 0) == 12);
    glyphs(notification_22,"演示数据USB 输入有效无效未知 · ");
    lv_font_glyph_dsc_t battery_glyph;
    assert(lv_font_get_glyph_dsc(icons_20,&battery_glyph,0xf054,0)&&!battery_glyph.is_placeholder);
    state.power = (wristflow_power_snapshot_t){true, true, true, 3872};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_percent", "--%");
    text(lv_screen_active(), "battery_voltage", "3.87V");
    text(lv_screen_active(), "battery_input", "USB 输入有效");
    text(lv_screen_active(), "app_title", "电池");
    snapshot(argv[1], "power_battery_usb");
    state.power.input_good = false;
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_input", "USB 输入无效");
    snapshot(argv[1], "power_battery_no_usb");
    state.power = (wristflow_power_snapshot_t){0};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_voltage", "--");
    text(lv_screen_active(), "battery_input", "USB 输入未知");
    glyphs(notification_22, "充电中已充满未充电状态未知充电已停止充电异常手动停止充电超时通信失败参数异常输入变化芯片故障电压保护芯片调节");
    state.power = (wristflow_power_snapshot_t){.input_valid=true, .input_good=true,
        .voltage_valid=true, .millivolts=3960, .charge=WF_POWER_CHARGE_ACTIVE};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_status", "充电中");
    text(lv_screen_active(), "battery_voltage", "3.96V");
    snapshot(argv[1], "power_charging");
    state.power.charge=WF_POWER_CHARGE_FULL;
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_status", "已充满");
    text(lv_screen_active(), "battery_percent", "--%");
    snapshot(argv[1], "power_full");
    state.power.charge=WF_POWER_CHARGE_FAULT;
    state.power.charge_reason=WF_POWER_CHARGE_REASON_IO;
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "battery_status", "充电异常");
    text(lv_screen_active(), "battery_reason", "通信失败");
    assert(lv_color_eq(lv_obj_get_style_text_color(named(lv_screen_active(),"battery_status"),0),lv_color_hex(0xff4d4f)));
    snapshot(argv[1], "power_charge_fault");
    state.power.charge=WF_POWER_CHARGE_ACTIVE; state.power.charge_reason=WF_POWER_CHARGE_REASON_NONE;
    state.power.estimate_valid=true; state.power.estimated_percent=59;
    wristflow_product_apply_power(&state,&state.power);
    assert(wristflow_ui_shell_update(shell,&state));
    text(lv_screen_active(),"battery_percent","~59%");
    text(lv_screen_active(),"battery_voltage","3.96V");
    text(lv_screen_active(),"battery_status","充电中");
    text(lv_screen_active(),"battery_reason","");
    assert(lv_color_eq(lv_obj_get_style_text_color(named(lv_screen_active(),"battery_status"),0),lv_color_hex(0x22d3a6)));
    state.time_unavailable=true; assert(wristflow_ui_shell_update(shell,&state));
    assert(lv_obj_has_flag(named(lv_screen_active(),"battery_time"),LV_OBJ_FLAG_HIDDEN));
    state.time_unavailable=false; state.hour_24=21; state.minute=12;
    assert(wristflow_ui_shell_update(shell,&state));
    text(lv_screen_active(),"battery_time","21:12");
    snapshot(argv[1],"power_estimate");
    state.power.charge=WF_POWER_CHARGE_FULL; state.power.estimated_percent=100;
    wristflow_product_apply_power(&state,&state.power); assert(wristflow_ui_shell_update(shell,&state));
    text(lv_screen_active(),"battery_percent","~100%");
    text(lv_screen_active(),"battery_status","已充满");
    snapshot(argv[1],"power_estimate_full");
    state.power.charge=WF_POWER_CHARGE_ACTIVE;
    state.power.estimated_percent=61; wristflow_product_apply_power(&state,&state.power);
    assert(wristflow_ui_shell_update(shell,&state));
    text(lv_screen_active(),"battery_percent","~61%");
    text(lv_screen_active(),"battery_status","充电中");
    state.power.estimate_valid=false; wristflow_product_apply_power(&state,&state.power);
    assert(wristflow_ui_shell_update(shell,&state));
    text(lv_screen_active(),"battery_percent","--%");
    text(lv_screen_active(),"battery_voltage","3.96V");
    assert(lv_obj_has_flag(named(lv_screen_active(),"battery_source"),LV_OBJ_FLAG_HIDDEN));
    state.power=(wristflow_power_snapshot_t){0};
    wristflow_product_apply_power(&state,&state.power);
    assert(wristflow_ui_shell_update(shell, &state));
    assert(wristflow_ui_shell_back(shell));
    advance();
    assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_BRIGHTNESS_ADJUST)); advance();
    lv_obj_t *slider = named(lv_screen_active(), "settings_brightness");
    lv_slider_set_value(slider, 72, LV_ANIM_OFF);
    lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
    assert(brightness == 72);
    assert(wristflow_ui_shell_get_settings(shell, &chosen) && chosen.brightness == 72);
    assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_FLASHLIGHT));
    advance();
    assert(brightness == 100);
    assert(wristflow_ui_shell_get_settings(shell, &chosen) && chosen.brightness == 72);
    state = wristflow_product_snapshot(true, WRISTFLOW_TIME_MIN + 120);
    assert(wristflow_ui_shell_update(shell, &state));
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_FLASHLIGHT);
    assert(wristflow_ui_shell_key(shell));
    advance();
    text(lv_screen_active(), "simple_time", "08:02");
    assert(wristflow_ui_shell_set_watchface(shell, &wristflow_default_watchface));
    assert(wristflow_ui_shell_get_settings(shell, &chosen));
    assert(strcmp(chosen.face_id, "large") == 0);
    uint8_t record[WRISTFLOW_SETTINGS_BYTES];
    assert(wristflow_settings_encode(&chosen, record));
    wristflow_ui_shell_destroy(shell);
    /* Simulated restart: restore the exact committed UI preference blob. */
    settings = wristflow_settings_default();
    assert(wristflow_settings_decode(&settings, record, sizeof record));
    shell = wristflow_product_ui_create(&state, &settings, set_brightness, &brightness);
    advance();
    assert(shell && brightness == 72 && strcmp(wristflow_ui_shell_watchface_id(shell), "large") == 0);
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(!lv_obj_has_flag(named(lv_screen_active(), "launcher_grid"), LV_OBJ_FLAG_HIDDEN));
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(wristflow_ui_shell_set_watchface(shell, &wristflow_simple_watchface));
    text(lv_screen_active(), "simple_battery", "--");
    state.power = (wristflow_power_snapshot_t){true, false, true, 3872};
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "simple_battery", "3.87V");
    snapshot(argv[1], "power_simple_voltage_restored");
    state.power.charge=WF_POWER_CHARGE_ACTIVE;
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "simple_battery", "充电中");
    snapshot(argv[1], "power_simple_charging");
    state.power.charge=WF_POWER_CHARGE_FULL;
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "simple_battery", "已充满");
    assert(wristflow_ui_shell_set_watchface(shell, &wristflow_default_watchface));
    state.power.charge=WF_POWER_CHARGE_UNKNOWN;
    assert(wristflow_ui_shell_update(shell, &state));
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_ABOUT)); advance();
    text(named(lv_screen_active(), "about_power"), "row_detail", "3.87V / USB --");
    state.power = (wristflow_power_snapshot_t){true, true, true, 3872};
    assert(wristflow_ui_shell_update(shell, &state));
    text(named(lv_screen_active(), "about_power"), "row_detail", "3.87V / USB OK");
    lv_obj_scroll_to_view(named(lv_screen_active(), "about_power"), LV_ANIM_OFF); advance();
    snapshot(argv[1], "power_about");
    assert(wristflow_ui_shell_key(shell)); advance();
    assert(wristflow_ui_shell_open_controls(shell)); advance();
    text(lv_screen_active(), "connection_status", "\xef\x8a\x93");
    assert(lv_obj_get_height(named(lv_screen_active(), "connection_status")) <= 30);
    snapshot(argv[1], "power_controls");
    assert(wristflow_ui_shell_close_controls(shell)); advance();
    text(lv_screen_active(), "large_hour", "08");
    text(lv_screen_active(), "large_minute", "02");
    text(lv_screen_active(), "large_date", "1月1日 周四");
    snapshot(argv[1], "product_large");
    state = wristflow_product_snapshot(true, WRISTFLOW_TIME_MIN + 341U * 86400U + 7680U);
    assert(wristflow_ui_shell_update(shell, &state));
    text(lv_screen_active(), "large_hour", "10");
    text(lv_screen_active(), "large_minute", "08");
    text(lv_screen_active(), "large_date", "12月8日 周二");
    snapshot(argv[1], "product_large_reference_time");
    state = wristflow_product_snapshot(false, 0);
    wristflow_ui_shell_update(shell, &state);
    text(lv_screen_active(), "large_hour", "--");
    text(lv_screen_active(), "large_minute", "--");
    assert(lv_obj_has_flag(named(lv_screen_active(), "large_date"), LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_style_text_font(named(lv_screen_active(), "large_minute"), 0) == display_216);
    snapshot(argv[1], "product_large_unsynced");
    wristflow_ui_shell_destroy(shell);
    /* The visible indicators follow any supported card count, independently of XML samples. */
    wristflow_screen_factory_t factories[6];
    for (unsigned i = 0; i < 6; ++i) factories[i] = screen_product_health_create;
    for (unsigned count = 1; count <= 6; ++count) {
        wristflow_ui_shell_config_t config = {
            .watchface = &wristflow_default_watchface, .cards = factories, .card_count = count,
            .controls = screen_control_center_create, .initial_snapshot = state};
        shell = wristflow_ui_shell_create(&config); advance();
        for (unsigned page = 0; page < count; ++page) {
            swipe(320, 125, 60, 125);
            lv_obj_t *root = lv_screen_active();
            unsigned visible = 0;
            for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i) {
                lv_obj_t *dots = lv_obj_get_child(root, i);
                if (dots == named(root, "demo_carousel") || lv_obj_has_flag(dots, LV_OBJ_FLAG_HIDDEN)) continue;
                ++visible;
                assert(lv_obj_get_child_count(dots) == count);
                lv_area_t a; lv_obj_get_coords(dots, &a);
                assert(a.x1 + a.x2 == 389 && a.y1 == 423);
                for (unsigned j = 0; j < count; ++j)
                    assert(lv_color_eq(lv_obj_get_style_bg_color(lv_obj_get_child(dots, j), 0),
                        lv_color_hex(j == page ? 0xffffff : 0x334155)));
            }
            assert(visible == 1);
        }
        wristflow_ui_shell_destroy(shell);
    }
    /* The same binary's demo composition still has deterministic sample data. */
    wristflow_demo_start();
    advance();
    text(lv_screen_active(), "large_hour", "22");
    text(lv_screen_active(), "large_minute", "48");
    text(lv_screen_active(), "large_date", "1月1日 周四");
    wristflow_demo_stop();
    lv_deinit();
    return 0;
}
