/* Batch 5: exported geometry, preview renders and real shell card bindings. */
#include "wristflow_ui.h"
#include "ui_shell.h"
#include "weather.h"
#include "weather_screen.h"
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

static uint32_t ticks, monotonic;
static wristflow_countdown_t task;
static wristflow_alarm_snapshot_t alarm;
static wristflow_breathing_summary_t history;
static wristflow_weather_time_t weather_time;
static unsigned timer_reads, timer_commands, sync_requests;

static uint32_t tick(void) { return ticks; }
static uint32_t now(void *context) { (void)context; return monotonic; }
static void timer_read(void *context, wristflow_countdown_t *result)
{ (void)context; ++timer_reads; *result = task; }
static bool timer_command(void *context, wristflow_countdown_command_t op, uint32_t seconds)
{ (void)context; (void)op; (void)seconds; ++timer_commands; return false; }
static void alarm_read(void *context, wristflow_alarm_snapshot_t *result)
{ (void)context; *result = alarm; }
static bool read_history(wristflow_breathing_summary_t *result)
{ *result = history; return true; }
static wristflow_weather_time_t weather_clock(void *context)
{ (void)context; return weather_time; }
static bool weather_send(uint32_t request, void *context)
{ (void)request; (void)context; ++sync_requests; return true; }
static uint32_t weather_peer(void *context) { (void)context; return 1; }

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{ (void)area; (void)pixels; lv_display_flush_ready(display); }

static void advance(unsigned milliseconds)
{
    for (unsigned elapsed = 0; elapsed < milliseconds; elapsed += 20) {
        ticks += 20;
        lv_timer_handler();
    }
}

static void text(lv_obj_t *card, const char *name, const char *expected)
{
    const char *actual = lv_label_get_text(named(card, name));
    if (strcmp(actual, expected)) fprintf(stderr, "%s: expected [%s], got [%s]\n", name, expected, actual);
    assert(!strcmp(actual, expected));
}

static void show_page(wristflow_ui_shell_t *shell, lv_obj_t *carousel, unsigned index)
{
    lv_obj_scroll_to_x(carousel, (int32_t)(index + 1) * 390, LV_ANIM_OFF);
    advance(320);
    assert(wristflow_ui_shell_navigation(shell)->page_index == index);
}

static void runtime_cards(lv_display_t *display, const char *directory)
{
    static uint8_t buffer[390 * 20 * 4];
    lv_tick_set_cb(tick);
    lv_display_set_buffers(display, buffer, NULL, sizeof buffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);
    const wristflow_countdown_port_t countdown_port = {.command = timer_command, .read = timer_read, .now = now};
    const wristflow_alarm_port_t alarm_port = {.read = alarm_read};
    wristflow_layout_t layout = wristflow_layout_default();
    assert(wristflow_layout_replace(&layout, 0, 1, "weather", 0));
    assert(wristflow_layout_replace(&layout, 1, 0, "steps", 0));
    wristflow_watch_snapshot_t state = wristflow_product_snapshot(false, 0);
    wristflow_ui_shell_config_t config = {.watchface = &wristflow_simple_watchface,
        .controls = screen_control_center_create, .initial_snapshot = state, .enable_apps = true,
        .product_apps = true, .initial_layout = &layout, .countdown = &countdown_port, .alarm = &alarm_port};
    wristflow_weather_reset();
    wristflow_weather_set_clock(weather_clock, NULL);
    wristflow_weather_set_peer(weather_peer, NULL);
    wristflow_weather_set_sender(weather_send, NULL);
    wristflow_ui_shell_t *shell = wristflow_ui_shell_create(&config);
    assert(shell);
    wristflow_ui_shell_bind_breathing_completion(shell, NULL, read_history);
    lv_obj_t *home = lv_screen_active(), *carousel = named(home, "demo_carousel");
    lv_obj_t *weather = named(lv_obj_get_child(carousel, 2), "slot_1");
    lv_obj_t *alarm_card = named(lv_obj_get_child(carousel, 2), "slot_3");
    lv_obj_t *steps = named(lv_obj_get_child(carousel, 3), "slot_0");
    lv_obj_t *daily = lv_obj_get_child(carousel, 4);
    lv_obj_t *countdown = named(daily, "slot_1"), *breathing = named(daily, "slot_2");
    lv_obj_t *track = named(countdown, "card_track"), *progress = named(track, "card_progress");
    advance(320);
    unsigned reads = timer_reads;
    show_page(shell, carousel, 1);
    assert(timer_reads == reads);
    text(weather, "value_label", "--");
    assert(lv_image_get_src(named(weather, "icon_image")) == card_icon_weather);
    const uint32_t utc = WRISTFLOW_TIME_MIN + 3600U;
    alarm = (wristflow_alarm_snapshot_t){.time_valid = true, .next_utc = utc + 60};
    advance(320);
    text(alarm_card, "value_label", "--"); /* A cached schedule does not make the RTC valid. */
    state = wristflow_product_snapshot(true, utc);
    assert(wristflow_ui_shell_update(shell, &state));
    advance(320);
    text(alarm_card, "value_label", "09:01");
    text(alarm_card, "caption_label", "今天");
    alarm.next_utc += 86400U; advance(320);
    text(alarm_card, "caption_label", "明天");
    alarm.next_utc += 86400U; advance(320);
    assert(!strncmp(lv_label_get_text(named(alarm_card, "caption_label")), "周", strlen("周")));
    alarm.next_utc = 0; advance(320);
    text(alarm_card, "value_label", "--");

    wristflow_phone_weather_t report = {.city = "乌鲁木齐", .temp = 0, .code = 800};
    weather_time.monotonic_ms = 1000;
    wristflow_weather_update(&report, 0);
    assert(wristflow_ui_shell_update(shell, &state));
    text(weather, "value_label", "0°");
    text(weather, "caption_label", "乌鲁木齐");
    assert(lv_image_get_src(named(weather, "icon_image")) == wristflow_weather_icon_src("sun", true));
    weather_time.monotonic_ms += WRISTFLOW_WEATHER_EXPIRY_MS + 1;
    assert(wristflow_ui_shell_update(shell, &state));
    text(weather, "value_label", "0°");
    text(weather, "caption_label", "乌鲁木齐");
    assert(lv_color_eq(lv_obj_get_style_text_color(named(weather, "caption_label"), 0), STATUS_WARNING));
    lv_obj_send_event(weather, LV_EVENT_SHORT_CLICKED, NULL);
    advance(400);
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_WEATHER && !sync_requests);
    assert(wristflow_ui_shell_back(shell)); advance(400);
    assert(wristflow_ui_shell_open(shell, WRISTFLOW_SURFACE_WEATHER)); advance(400);
    assert(sync_requests == 1); /* Direct open still requests stale data. */
    assert(wristflow_ui_shell_back(shell)); advance(400);

    show_page(shell, carousel, 2);
    text(steps, "value_label", "--");
    text(steps, "goal_label", "--");
    lv_obj_t *zero = named(steps, "steps_bar_2"), *unmeasured = named(steps, "steps_bar_3");
    lv_obj_t *current = named(steps, "steps_bar_9"), *future = named(steps, "steps_bar_10");
    assert(lv_obj_has_flag(current, LV_OBJ_FLAG_HIDDEN));
    state.activity.metrics[WRISTFLOW_ACTIVITY_STEPS] = (wristflow_activity_metric_t){
        .total_valid = true, .goal_valid = true, .total = 6300, .goal = 10000,
        .hours_valid = (1U << 2) | (1U << 9) | (1U << 10), .hourly = {[9] = 500, [10] = UINT32_MAX}};
    assert(wristflow_ui_shell_update(shell, &state));
    lv_obj_update_layout(home);
    text(steps, "value_label", "6300");
    text(steps, "goal_label", "63% / 10000");
    assert(lv_obj_get_height(current) == 36 && lv_obj_get_y(current) == 0);
    assert(!lv_obj_has_flag(zero, LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_height(zero) == 2 && lv_obj_get_y(zero) == 34);
    assert(lv_obj_has_flag(unmeasured, LV_OBJ_FLAG_HIDDEN) && lv_obj_has_flag(future, LV_OBJ_FLAG_HIDDEN));
    assert(timer_reads == reads);
    snapshot(home, directory, "batch5_runtime_steps");

    show_page(shell, carousel, 3);
    text(countdown, "value_label", "--");
    text(breathing, "value_label", "--");
    text(breathing, "caption_label", "上次--");
    assert(lv_obj_has_flag(track, LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_has_flag(named(breathing, "card_track"), LV_OBJ_FLAG_HIDDEN));
    assert(wristflow_countdown_start(&task, 60, monotonic));
    monotonic += 15000; advance(320);
    text(countdown, "value_label", "00:45");
    text(countdown, "card_status", "运行中");
    assert(!lv_obj_has_flag(track, LV_OBJ_FLAG_HIDDEN) && lv_obj_get_width(progress) == 33);
    assert(wristflow_countdown_pause(&task, monotonic));
    monotonic += 90000; advance(320);
    text(countdown, "value_label", "00:45");
    text(countdown, "card_status", "已暂停");
    assert(lv_obj_get_width(progress) == 33);
    wristflow_countdown_cancel(&task); advance(320);
    text(countdown, "value_label", "01:00");
    text(countdown, "card_status", "上次");
    assert(lv_obj_has_flag(track, LV_OBJ_FLAG_HIDDEN));
    assert(wristflow_countdown_start(&task, 86399, monotonic)); advance(320);
    text(countdown, "value_label", "23:59:59");
    lv_obj_t *value = named(countdown, "value_label");
    const lv_text_attributes_t attributes = {0};
    assert(lv_text_get_width("23:59:59", 8, lv_obj_get_style_text_font(value, 0), &attributes) <= lv_obj_get_width(value));
    monotonic += 86399000; advance(320);
    text(countdown, "value_label", "00:00");
    assert(task.phase == WRISTFLOW_COUNTDOWN_RUNNING && !task.expiry_pending && !timer_commands);
    lv_obj_send_event(countdown, LV_EVENT_SHORT_CLICKED, NULL); advance(400);
    assert(wristflow_ui_shell_navigation(shell)->surface == WRISTFLOW_SURFACE_COUNTDOWN && !timer_commands);
    wristflow_countdown_cancel(&task);
    assert(wristflow_countdown_start(&task, 120, monotonic));
    assert(wristflow_ui_shell_update(shell, &state));
    advance(500);
    text(countdown, "value_label", "00:00"); /* Off-home card does not update. */
    assert(wristflow_ui_shell_back(shell)); advance(400);
    text(countdown, "value_label", "02:00");

    wristflow_breathing_summary_complete(&history, wristflow_alarm_local_day(utc), 4);
    assert(wristflow_ui_shell_update(shell, &state));
    text(breathing, "value_label", "1次");
    text(breathing, "caption_label", "上次4分钟");
    state = wristflow_product_snapshot(false, 0);
    wristflow_breathing_summary_complete(&history, 0, 2);
    assert(wristflow_ui_shell_update(shell, &state));
    text(breathing, "value_label", "--");
    text(breathing, "caption_label", "上次2分钟");
    state = wristflow_product_snapshot(true, utc + 86400U);
    assert(wristflow_ui_shell_update(shell, &state));
    text(breathing, "value_label", "0次");
    text(breathing, "caption_label", "上次2分钟");
    snapshot(home, directory, "batch5_runtime_daily");
    wristflow_ui_shell_display_force_off(shell);
    reads = timer_reads;
    advance(500);
    assert(timer_reads == reads);
    wristflow_ui_shell_destroy(shell);
    wristflow_weather_set_sender(NULL, NULL);
    wristflow_weather_set_peer(NULL, NULL);
    wristflow_weather_set_clock(NULL, NULL);
    wristflow_weather_reset();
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

    runtime_cards(display, argv[1]);
    puts("home_cards_ui ok");
    return 0;
}
