#include "components.h"
#include "app_registry.h"
#include "wristflow_ui.h"
#include "activity_view.h"
#include "alarm_schedule.h"
#include "face_date.h"
#include <string.h>
#include <stdio.h>

struct wristflow_components {
    wristflow_ui_shell_t *shell;
    wristflow_countdown_port_t countdown;
    wristflow_layout_t layout;
    wristflow_layout_page_t draft_page;
    unsigned page, slot, insertion;
    bool draft, template_chosen, discard_home, deleting;
    bool dragged, confirmation_suspended;
    lv_point_t press;
    lv_obj_t *screens[3], *confirmation, *failure;
    wristflow_layout_request_cb_t request;
    wristflow_layout_status_cb_t status;
    void *context;
    uint32_t request_id;
    wristflow_save_state_t save_state;
    lv_timer_t *timer;
    void (*leave_accepted)(void *);
    void *leave_context;
};

static const char *const slot_names[] = {"slot_0", "slot_1", "slot_2", "slot_3"};
static const char *const template_names[] = {"quarters", "top_half", "bottom_half", "full"};
static lv_obj_t *named(lv_obj_t *root, const char *name)
{
    lv_obj_t *obj = lv_obj_find_by_name(root, name);
    LV_ASSERT(obj);
    return obj;
}

static void touch(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    if (code != LV_EVENT_PRESSED && code != LV_EVENT_PRESSING) return;
    lv_indev_t *input = lv_indev_active(); if (!input) return;
    lv_point_t point; lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) { c->press = point; c->dragged = false; }
    else {
        int dx = point.x - c->press.x, dy = point.y - c->press.y;
        if (dx * dx + dy * dy > 100) c->dragged = true;
    }
}

static const wristflow_app_descriptor_t *supported_app(const wristflow_component_t *component)
{
    const wristflow_app_descriptor_t *app = wristflow_app_find(component->app_id);
    return app && (app->card_sizes & component->size) ? app : NULL;
}

bool wristflow_components_supported(const wristflow_layout_t *layout)
{
    if (!wristflow_layout_valid(layout)) return false;
    for (unsigned p = 0; p < layout->count; ++p)
        for (unsigned s = 0; s < wristflow_template_slots(layout->pages[p].template_id); ++s) {
            const wristflow_component_t *slot = &layout->pages[p].slots[s];
            if (!supported_app(slot)) return false;
        }
    return true;
}

/* R5 card icons (UI batch 6b): neutral cards show the finished UI-3 icon,
   colour cards a white plate-less symbol baked onto the app colour. */
typedef struct {
    const char *id;
    const void *const *neutral;
    const void *const *white;
    const void *const *neutral_small, *const *white_small; /* 28 px, component editor (12/10). */
} card_icon_t;

static const card_icon_t card_icons[] = {
    {"countdown", &card_icon_countdown, &card_icon_countdown_white, &card_icon_countdown_28, &card_icon_countdown_white_28},
    {"breathing", &card_icon_breathing, &card_icon_breathing_white, &card_icon_breathing_28, &card_icon_breathing_white_28},
    {"heart_rate", &card_icon_heart_rate, &card_icon_heart_rate_white, &card_icon_heart_rate_28, &card_icon_heart_rate_white_28},
    {"battery", &card_icon_battery, &card_icon_battery_white, &card_icon_battery_28, &card_icon_battery_white_28},
    {"blood_oxygen", &card_icon_blood_oxygen, &card_icon_blood_oxygen_white, &card_icon_blood_oxygen_28, &card_icon_blood_oxygen_white_28},
    {"stress", &card_icon_stress, &card_icon_stress_white, &card_icon_stress_28, &card_icon_stress_white_28},
    {"steps", &card_icon_steps, &card_icon_steps_white, &card_icon_steps_28, &card_icon_steps_white_28},
    {"standing", &card_icon_standing, &card_icon_standing_white, &card_icon_standing_28, &card_icon_standing_white_28},
    {"calories", &card_icon_calories, &card_icon_calories_white, &card_icon_calories_28, &card_icon_calories_white_28},
    {"active_minutes", &card_icon_active_minutes, &card_icon_active_minutes_white, &card_icon_active_minutes_28, &card_icon_active_minutes_white_28},
    {"weather", &card_icon_weather, &card_icon_weather_white, &card_icon_weather_28, &card_icon_weather_white_28},
    {"sleep", &card_icon_sleep, &card_icon_sleep_white, &card_icon_sleep_28, &card_icon_sleep_white_28},
    {"alarm", &card_icon_alarm, &card_icon_alarm_white, &card_icon_alarm_28, &card_icon_alarm_white_28},
};

static const void *card_icon(const char *id, bool colour, bool small)
{
    for (size_t i = 0; id && i < sizeof card_icons / sizeof card_icons[0]; ++i) {
        if (strcmp(id, card_icons[i].id)) continue;
        if (small) return colour ? *card_icons[i].white_small : *card_icons[i].neutral_small;
        return colour ? *card_icons[i].white : *card_icons[i].neutral;
    }
    return NULL;
}

/* Editor cards declare a 28 px icon slot; home cards use 56 px. */
static bool small_icon_slot(lv_obj_t *card)
{
    lv_obj_t *image = lv_obj_find_by_name(card, "icon_image");
    return image && lv_obj_get_style_width(image, LV_PART_MAIN) < 56;
}

/* Show the baked icon when the app has one; otherwise keep the font glyph. */
static void set_card_icon(lv_obj_t *card, const void *src)
{
    lv_obj_t *image = lv_obj_find_by_name(card, "icon_image");
    lv_obj_t *glyph = lv_obj_find_by_name(card, "icon_label");
    if (image) {
        if (src && src != lv_image_get_src(image)) lv_image_set_src(image, src);
        lv_obj_set_flag(image, LV_OBJ_FLAG_HIDDEN, src == NULL);
    }
    if (glyph) lv_obj_set_flag(glyph, LV_OBJ_FLAG_HIDDEN, src != NULL && image != NULL);
}

/* Avoid invalidating a visible label at every timer poll. */
static void card_text(lv_obj_t *label, const char *text)
{
    if (strcmp(lv_label_get_text(label), text)) lv_label_set_text(label, text);
}

static void paint_steps(lv_obj_t *card, const wristflow_component_t *slot,
                        const wristflow_watch_snapshot_t *snapshot)
{
    const wristflow_activity_metric_t *steps = &snapshot->activity.metrics[WRISTFLOW_ACTIVITY_STEPS];
    char goal[32];
    if (!steps->goal_valid || !steps->goal) strcpy(goal, "--");
    else if (!steps->total_valid) snprintf(goal, sizeof goal, "-- / %lu", (unsigned long)steps->goal);
    else snprintf(goal, sizeof goal, "%llu%% / %lu",
        (unsigned long long)steps->total * 100 / steps->goal, (unsigned long)steps->goal);
    card_text(named(card, "goal_label"), goal);
    lv_obj_set_style_text_color(named(card, "goal_label"), slot->variant ? lv_color_white() : FG_SECONDARY, 0);
    lv_obj_set_style_text_font(named(card, "value_label"), steps->total > 999999 ? value_36 : metric_56, 0);

    lv_obj_t *plot = named(card, "steps_bars");
    uint32_t mask = snapshot->time_unavailable ? 0 :
        steps->hours_valid & ((1U << (snapshot->hour_24 + 1)) - 1U);
    uint32_t peak = 0;
    for (unsigned h = 0; h < 24; ++h)
        if ((mask & (1U << h)) && steps->hourly[h] > peak) peak = steps->hourly[h];
    for (unsigned h = 0; h < 24; ++h) {
        char name[16]; snprintf(name, sizeof name, "steps_bar_%u", h);
        lv_obj_t *bar = named(plot, name);
        bool measured = (mask & (1U << h)) != 0;
        lv_obj_set_flag(bar, LV_OBJ_FLAG_HIDDEN, !measured);
        if (!measured) continue;
        int height = peak ? (int)((uint64_t)steps->hourly[h] * 36 / peak) : 0;
        if (height < 2) height = 2; /* A measured zero has a baseline mark. */
        lv_obj_set_height(bar, height);
        lv_obj_set_y(bar, 36 - height);
        lv_obj_set_style_bg_color(bar, slot->variant ? lv_color_white() : ACTIVITY_STEPS, 0);
    }
}

static void paint_countdown(lv_obj_t *card, const wristflow_countdown_port_t *port)
{
    wristflow_countdown_t task = {0};
    if (port && port->read && port->now) port->read(port->context, &task);
    bool running = task.phase == WRISTFLOW_COUNTDOWN_RUNNING;
    bool paused = task.phase == WRISTFLOW_COUNTDOWN_PAUSED;
    bool active = (running || paused) && task.duration_ms;
    const char *status = running ? "运行中" : paused ? "已暂停" : "上次";
    uint32_t remaining = active ? wristflow_countdown_remaining(&task,
        running ? port->now(port->context) : 0) : 0;
    uint32_t seconds = active ? (remaining + 999U) / 1000U : task.last_duration_ms / 1000U;
    char text[24] = "--";
    if (seconds >= 3600U) snprintf(text, sizeof text, "%02u:%02u:%02u",
        (unsigned)(seconds / 3600U), (unsigned)(seconds / 60U % 60U), (unsigned)(seconds % 60U));
    else if (active || seconds) snprintf(text, sizeof text, "%02u:%02u",
        (unsigned)(seconds / 60U), (unsigned)(seconds % 60U));
    lv_obj_t *value = named(card, "value_label");
    const lv_font_t *font = seconds >= 3600U ? title_24 : value_36;
    if (lv_obj_get_style_text_font(value, 0) != font) lv_obj_set_style_text_font(value, font, 0);
    card_text(value, text);
    card_text(named(card, "card_status"), status);
    lv_obj_t *track = named(card, "card_track");
    lv_obj_set_flag(track, LV_OBJ_FLAG_HIDDEN, !active);
    if (active) {
        int elapsed_width = (int)((uint64_t)(task.duration_ms - remaining) * 133 / task.duration_ms);
        lv_obj_set_width(named(track, "card_progress"), elapsed_width);
    }
}

static void paint_alarm(lv_obj_t *card, const wristflow_watch_snapshot_t *snapshot, uint32_t next_utc)
{
    const char *caption = "下一次闹钟";
    char text[24] = "--";
    wristflow_watch_snapshot_t next = wristflow_product_snapshot(true, next_utc);
    wristflow_face_date_t date;
    if (wristflow_face_date(&next, &date)) {
        uint32_t today = wristflow_alarm_local_day(snapshot->utc_seconds);
        uint32_t due = wristflow_alarm_local_day(next_utc);
        caption = due == today ? "今天" : due == today + 1 ? "明天" : date.weekday;
        snprintf(text, sizeof text, "%02u:%02u", next.hour_24, next.minute);
    }
    card_text(named(card, "value_label"), text);
    card_text(named(card, "caption_label"), caption);
}

static void paint_breathing(lv_obj_t *card, wristflow_ui_shell_t *shell,
                            const wristflow_watch_snapshot_t *snapshot)
{
    char value[24] = "--", caption[32] = "上次--";
    wristflow_breathing_summary_t summary;
    if (wristflow_ui_shell_breathing_summary(shell, &summary)) {
        if (summary.last_minutes) snprintf(caption, sizeof caption, "上次%u分钟", summary.last_minutes);
        if (summary.local_day && !snapshot->time_unavailable &&
            snapshot->utc_seconds >= WRISTFLOW_TIME_MIN && snapshot->utc_seconds <= WRISTFLOW_TIME_MAX) {
            uint32_t day = wristflow_alarm_local_day(snapshot->utc_seconds);
            snprintf(value, sizeof value, "%u次", day == summary.local_day ? (unsigned)summary.count : 0U);
        }
    }
    card_text(named(card, "value_label"), value);
    card_text(named(card, "caption_label"), caption);
    card_text(named(card, "card_status"), "今日");
    lv_obj_add_flag(named(card, "card_track"), LV_OBJ_FLAG_HIDDEN);
}

static void paint(lv_obj_t *card, const wristflow_component_t *component,
                  const wristflow_watch_snapshot_t *snapshot, wristflow_ui_shell_t *shell)
{
    const wristflow_app_descriptor_t *app = supported_app(component);
    if (!app) {
        lv_obj_t *caption = named(card, "caption_label");
        lv_label_set_text(caption, "不可用");
        if (notification_22) lv_obj_set_style_text_font(caption, notification_22, 0);
        lv_label_set_text(named(card, "value_label"), "--");
        lv_obj_set_style_bg_color(card, BG_SURFACE, 0);
        lv_obj_set_style_text_color(caption, FG_SECONDARY, 0);
        lv_obj_set_style_text_color(named(card, "value_label"), FG_SECONDARY, 0);
        lv_obj_t *icon = lv_obj_find_by_name(card, "icon_label");
        if (icon) lv_label_set_text(icon, "");
        set_card_icon(card, NULL);
        lv_obj_t *detail = lv_obj_find_by_name(card, "detail_label");
        if (detail) {
            lv_label_set_text(detail, "请选择其他组件");
            if (notification_22) lv_obj_set_style_text_font(detail, notification_22, 0);
            lv_obj_set_style_text_color(detail, FG_SECONDARY, 0);
        }
        return;
    }
    wristflow_app_data_t data;
    if (!wristflow_app_read(app, snapshot, &data)) return;
    lv_obj_t *caption = lv_obj_find_by_name(card, "caption_label");
    lv_obj_t *status = lv_obj_find_by_name(card, "card_status");
    bool steps_half = !caption && !strcmp(app->id, "steps");
    bool weather_quarter = component->size == WRISTFLOW_CARD_QUARTER && !strcmp(app->id, "weather");
    bool small = small_icon_slot(card);
    if (steps_half) caption = named(card, "title_label");
    const char *title = steps_half ? "今日步数" : app->title;
    if (!strcmp(app->id, "alarm")) title = "下一次闹钟";
    if (component->size == WRISTFLOW_CARD_QUARTER && !strcmp(app->id, "active_minutes")) title = "中高强度";
    if (weather_quarter && !small) title = data.city[0] ? data.city : "--";
    card_text(caption, title);
    card_text(named(card, "value_label"), data.value);
    lv_color_t fg = component->variant ? lv_color_white() : lv_color_hex(app->color);
    lv_color_t secondary = component->variant ? lv_color_white() : FG_SECONDARY;
    lv_obj_t *icon = lv_obj_find_by_name(card, "icon_label");
    if (icon) { lv_label_set_text(icon, app->icon); lv_obj_set_style_text_color(icon, fg, 0); }
    const void *image = weather_quarter && !small ? data.weather_icon : NULL;
    set_card_icon(card, image ? image : card_icon(app->id, component->variant != 0, small));
    lv_obj_set_style_bg_color(card, component->variant ? lv_color_hex(app->color) : BG_SURFACE, 0);
    lv_obj_set_style_text_color(caption, weather_quarter && !small && data.weather_expired ? STATUS_WARNING : secondary, 0);
    if (status) {
        lv_obj_set_style_text_color(status, secondary, 0);
        if (!strcmp(app->id, "countdown")) paint_countdown(card, NULL);
        else paint_breathing(card, shell, snapshot);
    } else if (steps_half) paint_steps(card, component, snapshot);
    lv_obj_t *detail = lv_obj_find_by_name(card, "detail_label");
    if (detail) {
        if ((!strcmp(app->id, "weather") || !strcmp(app->id, "battery")) && notification_22) {
            lv_obj_set_style_text_font(detail, notification_22, 0);
        }
        lv_label_set_text(detail, data.reason);
        lv_obj_set_style_text_color(detail, component->variant ? lv_color_white() : FG_SECONDARY, 0);
    }
    wristflow_activity_card(card, component, snapshot);
}

static lv_obj_t *make_card(lv_obj_t *parent, const wristflow_component_t *slot,
                          const wristflow_watch_snapshot_t *snapshot, wristflow_ui_shell_t *shell)
{
    lv_obj_t *card;
    if (slot->size == WRISTFLOW_CARD_QUARTER && !strcmp(slot->app_id, "weather"))
        card = weather_quarter_card_create(parent);
    else if (slot->size == WRISTFLOW_CARD_QUARTER &&
             (!strcmp(slot->app_id, "countdown") || !strcmp(slot->app_id, "breathing")))
        card = card_status_quarter_create(parent, "", "--", "");
    else if (slot->size == WRISTFLOW_CARD_HALF && !strcmp(slot->app_id, "steps"))
        card = steps_half_card_create(parent);
    else if (slot->size == WRISTFLOW_CARD_QUARTER)
        card = card_container_create(parent, "", "--", "", BG_SURFACE,
            lv_color_white(), lv_color_white(), lv_color_white());
    else if (slot->size == WRISTFLOW_CARD_FULL) card = supported_app(slot) && !strcmp(slot->app_id, "activity")
        ? activity_full_create(parent) : product_metric_full_create(parent);
    else if (supported_app(slot) && !strcmp(slot->app_id, "activity")) card = activity_summary_create(parent);
    else card = metric_half_create(parent, "", "--", "", "", BG_SURFACE, lv_color_white(), lv_color_white());
    paint(card, slot, snapshot, shell);
    return card;
}

static void place(lv_obj_t *card, wristflow_template_t type, unsigned slot)
{
    unsigned col = 0, row = 0;
    wristflow_card_size_t size = wristflow_template_size(type, slot);
    if (type == WRISTFLOW_LAYOUT_QUARTERS || type == WRISTFLOW_LAYOUT_BOTTOM_HALF) {
        col = slot % 2; row = slot / 2;
    } else if (type == WRISTFLOW_LAYOUT_TOP_HALF && slot) { col = slot - 1; row = 1; }
    lv_obj_set_grid_cell(card, LV_GRID_ALIGN_START, col, size == WRISTFLOW_CARD_QUARTER ? 1 : 2,
        LV_GRID_ALIGN_START, row, size == WRISTFLOW_CARD_FULL ? 2 : 1);
}

static lv_obj_t *make_page(const wristflow_layout_page_t *page,
                           const wristflow_watch_snapshot_t *snapshot, wristflow_ui_shell_t *shell)
{
    lv_obj_t *root = screen_component_page_create();
    lv_obj_t *tiles = named(root, "tile_slots");
    for (unsigned s = 0; s < wristflow_template_slots(page->template_id); ++s) {
        lv_obj_t *card = make_card(tiles, &page->slots[s], snapshot, shell);
        lv_obj_set_name(card, slot_names[s]);
        place(card, page->template_id, s);
    }
    return root;
}

void wristflow_component_page_dots(lv_obj_t *indicator, unsigned count, unsigned selected)
{
    const int width = (int)(count - 1) * 18 + 6;
    lv_obj_clean(indicator);
    lv_obj_set_width(indicator, width);
    lv_obj_set_x(indicator, (390 - width) / 2);
    lv_obj_remove_flag(indicator, LV_OBJ_FLAG_CLICKABLE);
    for (unsigned i = 0; i < count; ++i) {
        lv_obj_t *dot = page_dot_create(indicator);
        lv_obj_set_x(dot, (int)i * 18);
        lv_obj_set_style_bg_color(dot, lv_color_hex(i == selected ? 0xffffff : 0x334155), 0);
        lv_obj_remove_flag(dot, LV_OBJ_FLAG_CLICKABLE);
    }
}

lv_obj_t *wristflow_components_page(wristflow_components_t *c, unsigned index)
{
    return make_page(&c->layout.pages[index], wristflow_ui_shell_snapshot(c->shell), c->shell);
}

static lv_obj_t *preview_page(unsigned index)
{
    wristflow_layout_t defaults = wristflow_layout_default();
    wristflow_watch_snapshot_t snapshot = wristflow_product_snapshot(false, 0);
    lv_obj_t *page = make_page(&defaults.pages[index], &snapshot, NULL);
    wristflow_component_page_dots(named(page, "page_dots_0"), defaults.count, index);
    return page;
}

static lv_obj_t *preview_first(void) { return preview_page(0); }
static lv_obj_t *preview_second(void) { return preview_page(1); }
static lv_obj_t *preview_third(void) { return preview_page(2); }

const wristflow_card_page_t *wristflow_product_default_page(unsigned index)
{
    static wristflow_card_page_t pages[WRISTFLOW_PRODUCT_DEFAULT_PAGES];
    static lv_obj_t *(*const factories[])(void) = {preview_first, preview_second, preview_third};
    if (index >= WRISTFLOW_PRODUCT_DEFAULT_PAGES) return NULL;
    wristflow_layout_t defaults = wristflow_layout_default();
    pages[index].create = factories[index];
    pages[index].count = wristflow_template_slots(defaults.pages[index].template_id);
    memcpy(pages[index].slots, defaults.pages[index].slots, sizeof pages[index].slots);
    return &pages[index];
}

void wristflow_components_update(wristflow_components_t *c, lv_obj_t *root,
    unsigned index, const wristflow_watch_snapshot_t *snapshot)
{
    const wristflow_layout_page_t *page = &c->layout.pages[index];
    for (unsigned s = 0; s < wristflow_template_slots(page->template_id); ++s) {
        const wristflow_component_t *slot = &page->slots[s];
        if (supported_app(slot) && (!strcmp(slot->app_id, "countdown") || !strcmp(slot->app_id, "alarm"))) continue;
        paint(named(root, slot_names[s]), slot, snapshot, c->shell);
    }
}

bool wristflow_components_have_timers(wristflow_components_t *c, unsigned index)
{
    const wristflow_layout_page_t *page = &c->layout.pages[index];
    for (unsigned s = 0; s < wristflow_template_slots(page->template_id); ++s) {
        const wristflow_component_t *slot = &page->slots[s];
        if (supported_app(slot) && (!strcmp(slot->app_id, "alarm") ||
            (!strcmp(slot->app_id, "countdown") && c->countdown.read && c->countdown.now))) return true;
    }
    return false;
}

void wristflow_components_update_timers(wristflow_components_t *c, lv_obj_t *root, unsigned index)
{
    const wristflow_layout_page_t *page = &c->layout.pages[index];
    for (unsigned s = 0; s < wristflow_template_slots(page->template_id); ++s) {
        const wristflow_component_t *slot = &page->slots[s];
        if (!supported_app(slot)) continue;
        if (!strcmp(slot->app_id, "countdown")) paint_countdown(named(root, slot_names[s]), &c->countdown);
        else if (!strcmp(slot->app_id, "alarm")) paint_alarm(named(root, slot_names[s]),
            wristflow_ui_shell_snapshot(c->shell), wristflow_ui_shell_next_alarm(c->shell));
    }
}

wristflow_surface_t wristflow_components_target(wristflow_components_t *c, unsigned page, unsigned slot)
{
    if (!c || page >= c->layout.count ||
        slot >= wristflow_template_slots(c->layout.pages[page].template_id)) return WRISTFLOW_SURFACE_COUNT;
    const wristflow_app_descriptor_t *app = supported_app(&c->layout.pages[page].slots[slot]);
    return app ? app->surface : WRISTFLOW_SURFACE_COUNT;
}

static void save_status(wristflow_components_t *c)
{
    const char *message = c->save_state == WRISTFLOW_SAVE_PENDING ? "保存中" :
        c->save_state == WRISTFLOW_SAVE_DONE ? "已保存" : "";
    if (c->screens[0]) lv_label_set_text(named(c->screens[0], "edit_save"), c->draft ? "" : message);
    lv_obj_set_flag(c->failure, LV_OBJ_FLAG_HIDDEN, c->save_state != WRISTFLOW_SAVE_FAILED);
}

static void poll(lv_timer_t *timer)
{
    wristflow_components_t *c = lv_timer_get_user_data(timer);
    if (c->request_id && c->status) {
        wristflow_save_state_t state = c->status(c->request_id, c->context);
        if (state != c->save_state) { c->save_state = state; save_status(c); }
        if (state == WRISTFLOW_SAVE_DONE || state == WRISTFLOW_SAVE_FAILED) lv_timer_pause(timer);
    }
}

static void persist(wristflow_components_t *c)
{
    c->request_id = c->request ? c->request(&c->layout, c->context) : 0;
    c->save_state = c->request_id ? WRISTFLOW_SAVE_PENDING : WRISTFLOW_SAVE_FAILED;
    if (c->request_id) { lv_timer_reset(c->timer); lv_timer_resume(c->timer); }
    else lv_timer_pause(c->timer);
    save_status(c);
}

static void retry_layout_save(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->save_state == WRISTFLOW_SAVE_FAILED) persist(c);
}

static void render_editor(wristflow_components_t *c);
static void choose_slot(lv_event_t *event);

static void select_component(lv_event_t *event, uint8_t variant)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    const wristflow_app_descriptor_t *app = lv_obj_get_user_data(lv_event_get_current_target_obj(event));
    if (!app || c->dragged) return;
    if (c->draft) {
        wristflow_component_t *slot = &c->draft_page.slots[c->slot];
        strcpy(slot->app_id, app->id); slot->variant = variant;
        slot->size = wristflow_template_size(c->draft_page.template_id, c->slot);
    } else {
        if (!wristflow_layout_replace(&c->layout, c->page, c->slot, app->id, variant)) return;
        persist(c);
        wristflow_ui_shell_rebuild_components(c->shell, c->page + 1);
    }
    render_editor(c);
    wristflow_ui_shell_back(c->shell);
}

static void select_neutral(lv_event_t *event) { select_component(event, 0); }
static void select_color(lv_event_t *event) { select_component(event, 1); }

static void populate_picker(wristflow_components_t *c, lv_obj_t *root)
{
    lv_obj_t *list = named(root, "component_choices");
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    wristflow_layout_page_t *page = c->draft ? &c->draft_page : &c->layout.pages[c->page];
    wristflow_card_size_t size = wristflow_template_size(page->template_id, c->slot);
    int y = 0;
    for (size_t i = 0; i < wristflow_app_count(); ++i) {
        const wristflow_app_descriptor_t *app = wristflow_app_at(i);
        if (!(app->card_sizes & size)) continue;
        lv_obj_t *heading = component_group_create(list, app->title);
        lv_obj_set_y(heading, y); y += 36;
        for (unsigned variant = 0; variant < 2; ++variant) {
            wristflow_component_t slot = {.size = size, .variant = (uint8_t)variant};
            strcpy(slot.app_id, app->id);
            lv_obj_t *card = make_card(list, &slot, wristflow_ui_shell_snapshot(c->shell), c->shell);
            lv_obj_set_pos(card, size == WRISTFLOW_CARD_QUARTER ? variant * 177 : 0, y);
            char name[40]; snprintf(name, sizeof name, "choose_%s_%u", app->id, variant);
            lv_obj_set_name(card, name);
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            /* Descriptors are static. The event belongs to the card; no bounded
               parallel array or heap-owned choice record outlives the picker. */
            lv_obj_set_user_data(card, (void *)app);
            lv_obj_add_event_cb(card, variant ? select_color : select_neutral, LV_EVENT_SHORT_CLICKED, c);
            if (size != WRISTFLOW_CARD_QUARTER) y += (size == WRISTFLOW_CARD_FULL ? 362 : 174) + 14;
        }
        if (size == WRISTFLOW_CARD_QUARTER) y += 188;
        y += 16;
    }
}

static void choose_slot(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged) return;
    lv_obj_t *card = lv_event_get_current_target_obj(event);
    for (unsigned s = 0; s < 4; ++s) if (!strcmp(lv_obj_get_name(card), slot_names[s])) c->slot = s;
    wristflow_ui_shell_open(c->shell, WRISTFLOW_SURFACE_COMPONENT_PICKER);
}

static void render_editor(wristflow_components_t *c)
{
    lv_obj_t *root = c->screens[0];
    if (!root) return;
    lv_obj_t *canvas = named(root, "edit_canvas"); lv_obj_clean(canvas);
    const wristflow_layout_page_t *page = c->draft ? &c->draft_page : &c->layout.pages[c->page];
    for (unsigned s = 0; s < wristflow_template_slots(page->template_id); ++s) {
        lv_obj_t *card = editor_card_create(canvas);
        lv_obj_add_flag(card, LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_set_name(card, slot_names[s]);
        wristflow_card_size_t size = wristflow_template_size(page->template_id, s);
        lv_obj_set_size(card, size == WRISTFLOW_CARD_QUARTER ? 126 : 264, size == WRISTFLOW_CARD_FULL ? 266 : 126);
        place(card, page->template_id, s);
        if (page->slots[s].app_id[0]) paint(card, &page->slots[s], wristflow_ui_shell_snapshot(c->shell), c->shell);
        else { lv_label_set_text(named(card, "icon_label"), "+"); lv_obj_set_style_text_font(named(card, "icon_label"), body_20, 0); }
        lv_obj_add_event_cb(card, choose_slot, LV_EVENT_SHORT_CLICKED, c);
    }
    bool can_add = !c->draft && c->layout.count < WRISTFLOW_LAYOUT_MAX_PAGES;
    lv_obj_set_state(named(root, "edit_left"), LV_STATE_DISABLED, !can_add);
    lv_obj_set_state(named(root, "edit_right"), LV_STATE_DISABLED, !can_add);
    lv_label_set_text(named(root, "edit_action_icon"), c->draft ? "\xef\x80\x8c" : "\xef\x87\xb8");
    lv_obj_set_state(named(root, "edit_action"), LV_STATE_DISABLED,
        c->draft ? !wristflow_layout_page_complete(page) : c->layout.count == 1);
    save_status(c);
}

static void hide_confirmation(wristflow_components_t *c)
{
    if (c->confirmation) lv_obj_add_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN);
}

static void confirmed(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged) return;
    bool accept = lv_event_get_current_target_obj(event) == named(c->confirmation, "confirm_accept");
    void (*leave)(void *) = c->leave_accepted;
    c->leave_accepted = NULL;
    hide_confirmation(c);
    if (!accept) return;
    if (c->deleting) {
        if (!wristflow_layout_delete(&c->layout, c->page)) return;
        c->page = c->page ? c->page - 1 : 0;
        persist(c); wristflow_ui_shell_rebuild_components(c->shell, c->page + 1);
    }
    c->draft = false;
    if (leave && !c->deleting) { leave(c->leave_context); return; }
    wristflow_ui_shell_finish_edit(c->shell, c->discard_home ? 0 : c->page + 1);
}

static void confirm(wristflow_components_t *c, bool deleting, bool home)
{
    c->leave_accepted = NULL;
    c->deleting = deleting; c->discard_home = home;
    /* A top-layer modal also covers a selector when KEY1 requests home. */
    if (!c->confirmation) {
        c->confirmation = component_confirm_create(lv_layer_top());
        lv_obj_add_flag(named(c->confirmation, "confirm_accept"), LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_flag(named(c->confirmation, "confirm_cancel"), LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_event_cb(c->confirmation, touch, LV_EVENT_ALL, c);
        lv_obj_add_event_cb(named(c->confirmation, "confirm_accept"), confirmed, LV_EVENT_SHORT_CLICKED, c);
        lv_obj_add_event_cb(named(c->confirmation, "confirm_cancel"), confirmed, LV_EVENT_SHORT_CLICKED, c);
    }
    lv_label_set_text(named(c->confirmation, "confirm_text"), deleting ? "是否删除当前小组件？" :
        "组件编辑未完成，退出将不再保存，确认退出？");
    lv_obj_set_state(named(c->confirmation, "confirm_accept"), WRISTFLOW_CONFIRM_DANGER, deleting);
    lv_obj_remove_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(c->confirmation);
}

bool wristflow_components_confirm_leave(wristflow_components_t *c,
    void (*accepted)(void *), void *context)
{
    if (!c || !c->draft) return false;
    confirm(c, false, true);
    c->leave_accepted = accepted; c->leave_context = context;
    return true;
}

void wristflow_components_suspend_confirm(wristflow_components_t *c, bool suspend)
{
    if (!c || !c->confirmation) return;
    if (suspend) {
        c->confirmation_suspended = !lv_obj_has_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN);
    } else if (c->confirmation_suspended) {
        c->confirmation_suspended = false;
        /* Draft and request still belong to the retained editor. */
        if (c->draft || c->deleting) {
            lv_obj_remove_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(c->confirmation);
        }
    }
}

static void add_page(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged || c->draft || c->layout.count >= WRISTFLOW_LAYOUT_MAX_PAGES) return;
    c->insertion = c->page + (lv_event_get_current_target_obj(event) == named(c->screens[0], "edit_right"));
    c->draft = true; c->template_chosen = false;
    memset(&c->draft_page, 0, sizeof c->draft_page);
    wristflow_ui_shell_open(c->shell, WRISTFLOW_SURFACE_COMPONENT_TEMPLATES);
}

static void choose_template(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged) return;
    for (unsigned i = 0; i < WRISTFLOW_LAYOUT_COUNT; ++i)
        if (lv_event_get_current_target_obj(event) == named(c->screens[2], template_names[i]))
            c->draft_page.template_id = (wristflow_template_t)i;
    c->template_chosen = true;
    render_editor(c);
    wristflow_ui_shell_back(c->shell);
}

static void action(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged) return;
    if (!c->draft) { if (c->layout.count > 1) confirm(c, true, false); return; }
    if (!wristflow_layout_insert(&c->layout, c->insertion, &c->draft_page)) return;
    c->draft = false; c->page = c->insertion;
    persist(c); wristflow_ui_shell_rebuild_components(c->shell, c->page + 1);
    wristflow_ui_shell_finish_edit(c->shell, c->page + 1);
}

static void blank(lv_event_t *event)
{
    wristflow_components_t *c = lv_event_get_user_data(event);
    if (c->dragged) return;
    lv_obj_t *target = lv_event_get_target_obj(event);
    if (target != c->screens[0] && target != named(c->screens[0], "edit_canvas")) return;
    lv_indev_t *input = lv_indev_active();
    if (input) {
        lv_point_t point; lv_indev_get_point(input, &point);
        static const char *const controls[] = {"edit_left", "edit_right", "edit_action"};
        for (unsigned i = 0; i < 3; ++i) {
            lv_area_t area; lv_obj_get_click_area(named(c->screens[0], controls[i]), &area);
            if (point.x >= area.x1 - 8 && point.x <= area.x2 + 8 &&
                point.y >= area.y1 - 8 && point.y <= area.y2 + 8) return;
        }
    }
    wristflow_ui_shell_back(c->shell);
}

lv_obj_t *wristflow_components_screen(wristflow_components_t *c, wristflow_surface_t surface, bool *created)
{
    *created = false;
    if (!c || surface < WRISTFLOW_SURFACE_COMPONENT_EDITOR || surface > WRISTFLOW_SURFACE_COMPONENT_TEMPLATES) return NULL;
    unsigned index = surface - WRISTFLOW_SURFACE_COMPONENT_EDITOR;
    if (c->screens[index]) return c->screens[index];
    lv_obj_t *root = index == 0 ? screen_component_editor_create() :
        index == 1 ? screen_component_picker_create() : screen_component_templates_create();
    c->screens[index] = root; *created = true;
    lv_obj_add_event_cb(root, touch, LV_EVENT_ALL, c);
    if (!index) {
        lv_obj_set_pos(named(root, "edit_left"), 1, 170);
        lv_obj_set_size(named(root, "edit_left"), 62, 104);
        lv_obj_set_pos(named(root, "edit_right"), 327, 170);
        lv_obj_set_size(named(root, "edit_right"), 62, 104);
        lv_obj_set_ext_click_area(named(root, "edit_action"), 18);
        lv_obj_set_style_opa(named(root, "edit_left"), LV_OPA_30, LV_STATE_DISABLED);
        lv_obj_set_style_opa(named(root, "edit_right"), LV_OPA_30, LV_STATE_DISABLED);
        lv_obj_set_style_opa(named(root, "edit_action"), LV_OPA_30, LV_STATE_DISABLED);
        render_editor(c);
        lv_obj_add_event_cb(named(root, "edit_left"), add_page, LV_EVENT_SHORT_CLICKED, c);
        lv_obj_add_event_cb(named(root, "edit_right"), add_page, LV_EVENT_SHORT_CLICKED, c);
        lv_obj_add_event_cb(named(root, "edit_action"), action, LV_EVENT_SHORT_CLICKED, c);
        lv_obj_add_event_cb(root, blank, LV_EVENT_SHORT_CLICKED, c);
    } else if (index == 1) populate_picker(c, root);
    else for (unsigned i = 0; i < WRISTFLOW_LAYOUT_COUNT; ++i) {
        lv_obj_t *option = named(root, template_names[i]);
        lv_obj_add_flag(option, LV_OBJ_FLAG_CLICKABLE);
        /* Diagram blocks must not steal taps from the enclosing option. */
        for (unsigned j = 0; j < lv_obj_get_child_count(option); ++j)
            lv_obj_remove_flag(lv_obj_get_child(option, j), LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(option, choose_template, LV_EVENT_SHORT_CLICKED, c);
    }
    return root;
}

bool wristflow_components_enter(wristflow_components_t *c, unsigned page)
{
    if (!c || page >= c->layout.count) return false;
    c->page = page; c->draft = false;
    return wristflow_ui_shell_open(c->shell, WRISTFLOW_SURFACE_COMPONENT_EDITOR);
}

bool wristflow_components_back(wristflow_components_t *c, bool home)
{
    if (!c) return false;
    wristflow_surface_t surface = wristflow_ui_shell_navigation(c->shell)->surface;
    if (surface < WRISTFLOW_SURFACE_COMPONENT_EDITOR || surface > WRISTFLOW_SURFACE_COMPONENT_TEMPLATES) return false;
    if (c->confirmation && !lv_obj_has_flag(c->confirmation, LV_OBJ_FLAG_HIDDEN)) {
        c->leave_accepted = NULL;
        hide_confirmation(c); return true;
    }
    if (c->draft && (home || surface == WRISTFLOW_SURFACE_COMPONENT_EDITOR ||
        (surface == WRISTFLOW_SURFACE_COMPONENT_TEMPLATES && !c->template_chosen))) {
        confirm(c, false, home); return true;
    }
    if (home || surface == WRISTFLOW_SURFACE_COMPONENT_EDITOR)
        return wristflow_ui_shell_finish_edit(c->shell, home ? 0 : c->page + 1);
    return false;
}

void wristflow_components_collect(wristflow_components_t *c, const wristflow_navigation_t *navigation)
{
    if (!c) return;
    for (unsigned i = 0; i < 3; ++i)
        if (c->screens[i] && !wristflow_navigation_contains(navigation, WRISTFLOW_SURFACE_COMPONENT_EDITOR + i)) {
            lv_obj_delete(c->screens[i]); c->screens[i] = NULL;
        }
}

wristflow_components_t *wristflow_components_create(wristflow_ui_shell_t *shell,
    const wristflow_layout_t *initial, wristflow_layout_request_cb_t request,
    wristflow_layout_status_cb_t status, void *context, const wristflow_countdown_port_t *countdown)
{
    wristflow_components_t *c = lv_malloc_zeroed(sizeof(*c)); LV_ASSERT_MALLOC(c);
    c->shell = shell;
    if (countdown) c->countdown = *countdown;
    /* Registry availability does not invalidate a structurally sound saved layout. */
    c->layout = wristflow_layout_valid(initial) ? *initial : wristflow_layout_default();
    c->request = request; c->status = status; c->context = context;
    c->failure = layout_save_status_create(lv_layer_top());
    lv_obj_set_name(c->failure, "layout_save_retry");
    lv_label_set_text(c->failure, "保存失败，点击重试");
    lv_obj_set_style_text_font(c->failure, notification_22, 0);
    lv_obj_add_flag(c->failure, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(c->failure, retry_layout_save, LV_EVENT_SHORT_CLICKED, c);
    c->timer = lv_timer_create(poll, 200, c);
    lv_timer_pause(c->timer);
    return c;
}

const wristflow_layout_t *wristflow_components_layout(const wristflow_components_t *c)
{ return c ? &c->layout : NULL; }

void wristflow_components_destroy(wristflow_components_t *c)
{
    if (!c) return;
    lv_timer_delete(c->timer);
    for (unsigned i = 0; i < 3; ++i) if (c->screens[i]) lv_obj_delete(c->screens[i]);
    if (c->confirmation) lv_obj_delete(c->confirmation);
    lv_obj_delete(c->failure); lv_free(c);
}
