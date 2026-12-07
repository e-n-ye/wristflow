/* Exercise the real adapter against counted RTOS/PM calls, not a second policy. */
#include <stdarg.h>
#include <stdio.h>
#include "../apps/product/src/product_pm.c"
#include "../apps/product/src/product_charger_detect.h"
#include "aod_policy.h"

static int irq_masked, idle_requests, logs;
static uint32_t test_tick, test_mode = PM_SLEEP_MODE_DEEP;
static bool vbus_present, vbus_irq_enabled;
static unsigned charger_notices;
static void (*vbus_irq)(void *);
static void (*notify_callback)(uint8_t, uint8_t, void *);
static void vbus_edge(bool present);
static int vbus_edge_during_wait;
static uint8_t (*sleep_selector)(rt_tick_t);
static struct {
    bool active, light_selector;
    int idle, timeout;
    uint32_t events;
} aod_wait;
void rt_pm_override_mode_select(uint8_t (*select_mode)(rt_tick_t))
{
    assert(irq_masked && idle_requests >= 1);
    sleep_selector = select_mode;
}
rt_base_t rt_hw_interrupt_disable(void) { int old = irq_masked; irq_masked = 1; return old; }
void rt_hw_interrupt_enable(rt_base_t old) { irq_masked = old; }
rt_tick_t rt_tick_get(void) { return test_tick; }
rt_tick_t rt_tick_from_millisecond(int ms) { return (uint32_t)ms; }
rt_err_t rt_event_init(struct rt_event *e, const char *n, unsigned f) { (void)n; (void)f; e->pending=0; return 0; }
rt_err_t rt_event_send(struct rt_event *e, uint32_t mask) { e->pending |= mask; return 0; }
rt_err_t rt_event_recv(struct rt_event *e, uint32_t mask, unsigned f, int32_t t, uint32_t *out)
{
    if (aod_wait.active) {
        assert(!irq_masked && idle_requests == aod_wait.idle && t == aod_wait.timeout);
        assert((sleep_selector != NULL) == aod_wait.light_selector);
        if (sleep_selector) {
            assert(sleep_selector(29) == PM_SLEEP_MODE_IDLE);
            assert(sleep_selector(30) == PM_SLEEP_MODE_LIGHT);
            assert(sleep_selector(UINT32_MAX) == PM_SLEEP_MODE_LIGHT);
        }
        if (vbus_edge_during_wait) {
            vbus_edge(vbus_edge_during_wait > 0);
            vbus_edge_during_wait = 0;
        } else {
            wristflow_product_event_send(aod_wait.events);
        }
        aod_wait.active = false;
    }
    *out = e->pending & mask;
    if (f & RT_EVENT_FLAG_CLEAR) e->pending &= ~*out;
    return *out ? 0 : -RT_ETIMEOUT;
}
void rt_timer_init(struct rt_timer *t, const char *n, void (*cb)(void *), void *ctx, uint32_t ticks, unsigned f)
{ (void)n; (void)f; t->callback=cb; t->context=ctx; t->ticks=ticks; }
rt_err_t rt_timer_start(struct rt_timer *t) { assert(t->ticks==5000); return 0; }
void rt_kprintf(const char *f, ...)
{
    assert(!irq_masked);
    char buffer[128];
    va_list args; va_start(args,f);
    int size=vsnprintf(buffer,sizeof buffer,f,args);
    va_end(args);
    assert(size>=0 && size<(int)sizeof buffer);
    ++logs;
}
int8_t HAL_HPAON_QueryWakeupPin(int port, int pin)
{
    assert(port == WF_BOARD_GPIO_PORT_A);
    assert(pin == WF_BOARD_SIDE_KEY_PIN || pin == WF_BOARD_CHARGE_PRESENT_PIN);
    return pin == WF_BOARD_SIDE_KEY_PIN ? WF_BOARD_SIDE_KEY_AON_INDEX : WF_BOARD_CHARGE_PRESENT_AON_INDEX;
}
rt_err_t pm_enable_pin_wakeup(uint8_t pin, int mode)
{
    assert(pin == WF_BOARD_SIDE_KEY_AON_INDEX || pin == WF_BOARD_CHARGE_PRESENT_AON_INDEX);
    assert(mode == AON_PIN_MODE_DOUBLE_EDGE);
    return RT_EOK;
}
rt_err_t pm_disable_pin_wakeup(uint8_t pin) { assert(pin == WF_BOARD_CHARGE_PRESENT_AON_INDEX); return RT_EOK; }
void rt_pin_mode(int pin, int mode) { assert(pin == WF_BOARD_CHARGE_PRESENT_PIN && mode == PIN_MODE_INPUT); }
int rt_pin_read(int pin)
{
    assert(pin == WF_BOARD_CHARGE_PRESENT_PIN && irq_masked);
    return vbus_present ? PIN_HIGH : 0;
}
int rt_pin_attach_irq(int pin, unsigned mode, void (*callback)(void *), void *arg)
{
    assert(pin == WF_BOARD_CHARGE_PRESENT_PIN && mode == PIN_IRQ_MODE_RISING_FALLING && !arg);
    vbus_irq = callback;
    return RT_EOK;
}
int rt_pin_detach_irq(int pin)
{
    assert(pin == WF_BOARD_CHARGE_PRESENT_PIN && !vbus_irq_enabled);
    vbus_irq = NULL;
    return RT_EOK;
}
int rt_pin_irq_enable(int pin, unsigned enabled)
{
    assert(pin == WF_BOARD_CHARGE_PRESENT_PIN);
    vbus_irq_enabled = enabled;
    return RT_EOK;
}
static void charger_notice(void)
{
    ++charger_notices;
    if (aod_wait.active) wristflow_product_event_send(WF_EVENT_CHARGER);
}
static void vbus_edge(bool present)
{
    assert(vbus_irq_enabled && vbus_irq);
    vbus_present = present;
    vbus_irq(NULL);
}
void rt_pm_request(uint8_t mode) { assert(irq_masked && mode==PM_SLEEP_MODE_IDLE); ++idle_requests; }
void rt_pm_release(uint8_t mode) { assert(irq_masked && mode==PM_SLEEP_MODE_IDLE && idle_requests>0); --idle_requests; }
void rt_pm_notify_set(void (*cb)(uint8_t,uint8_t,void *), void *ctx) { assert(!ctx); notify_callback=cb; }
uint8_t rt_pm_sleep_mode_state_get(uint8_t mode) { assert(mode==PM_SLEEP_MODE_IDLE); return idle_requests; }
uint32_t pm_get_power_mode(void) { return test_mode; }
uint32_t pm_get_wakeup_src(void) { return 0x20; }
static void command(char *name) { char *args[]={"wf_pm",name}; assert(wf_pm(2,args)==0); }
static void sleep_return(uint32_t delta, uint8_t exit_mode)
{
    int before=logs;
    rt_base_t level=rt_hw_interrupt_disable();
    notify_callback(RT_PM_ENTER_SLEEP, PM_SLEEP_MODE_DEEP, NULL);
    test_tick += delta;
    notify_callback(RT_PM_EXIT_SLEEP, exit_mode, NULL);
    rt_hw_interrupt_enable(level);
    assert(logs==before); /* No I/O from the IRQ-disabled PM callback. */
}

static void check_aod_wait(const wf_aod_display_t *aod, int32_t timeout, bool allow_light,
    bool light_selector, int idle_while_blocked, uint32_t events)
{
    int before = idle_requests;
    aod_wait.active = true;
    aod_wait.light_selector = light_selector;
    aod_wait.idle = idle_while_blocked;
    aod_wait.timeout = timeout;
    aod_wait.events = events;
    assert(wristflow_product_pm_aod_wait(timeout, aod, allow_light) == events);
    assert(!aod_wait.active && !sleep_selector && idle_requests == before && !irq_masked);
    assert(wristflow_product_event_wait(0) == 0);
}

static void aod_resident_waits(void)
{
    wristflow_settings_t settings = wristflow_settings_default();
    settings.aod_mode = WRISTFLOW_AOD_SCHEDULED;
    settings.aod_start_minute = 480;
    settings.aod_end_minute = 482;
    wristflow_watch_snapshot_t clock = wristflow_product_snapshot(true, WRISTFLOW_TIME_MIN + 59);
    clock.hour_24 = 7;
    clock.minute = 59;
    wf_aod_display_t aod = {0};
    assert(!wristflow_settings_aod_active(&settings, &clock));
    check_aod_wait(&aod, wristflow_aod_wait_ms(&settings, &clock, 0), true, false, 0, 0);

    /* The schedule starts, the UI holds IDLE for the first frame, and the
     * first resident timeout returns guarded for the next minute redraw. */
    ++clock.utc_seconds;
    clock.hour_24 = 8;
    clock.minute = 0;
    assert(wristflow_settings_aod_active(&settings, &clock));
    wristflow_product_pm_screen(false);
    aod = (wf_aod_display_t){.phase = WF_AOD_PANEL_RESIDENT, .owned = true};
    check_aod_wait(&aod, wristflow_aod_wait_ms(&settings, &clock, 0), true, true, 0, 0);
    check_aod_wait(&aod, 29, true, false, 1, 0);
    check_aod_wait(&aod, 30, true, true, 0, 0);

    const uint32_t wakes[] = {WF_EVENT_KEY, WF_EVENT_WRIST, WF_EVENT_PHONE,
        WF_EVENT_ALARM, WF_EVENT_COUNTDOWN,
        WF_EVENT_KEY | WF_EVENT_ALARM | WF_EVENT_PHONE};
    for (size_t i = 0; i < sizeof wakes / sizeof wakes[0]; ++i)
        check_aod_wait(&aod, 60000, true, true, 0, wakes[i]);

    /* RTC correction wakes the same wait. Its short resample holds IDLE. */
    check_aod_wait(&aod, 60000, true, true, 0, WF_EVENT_TIME);
    check_aod_wait(&aod, 1, true, false, 1, 0);
    /* OTA pending at the boundary keeps IDLE. A prepare arriving during a
     * wait uses TIME too and returns with IDLE before its handoff. */
    check_aod_wait(&aod, 60000, false, false, 1, WF_EVENT_TIME);
    check_aod_wait(&aod, 60000, true, true, 0, WF_EVENT_TIME);

    ++idle_requests;
    check_aod_wait(&aod, 60000, true, true, 1, 0);
    --idle_requests;
    command("hold");
    check_aod_wait(&aod, 60000, true, true, 1, 0);
    command("allow");
    /* Both pin edges wake the resident wait. The development build can
     * claim its cable guard during the wait and release it on unplug. */
#ifdef WF_DEV_USB_UART
    const int cabled_idle = 1;
#else
    const int cabled_idle = 0;
#endif
    vbus_present = false;
    assert(wristflow_product_charger_detect_start(charger_notice));
    vbus_edge_during_wait = 1;
    check_aod_wait(&aod, 60000, true, true, 0, WF_EVENT_CHARGER);
    vbus_edge_during_wait = -1;
    check_aod_wait(&aod, 60000, true, true, cabled_idle, WF_EVENT_CHARGER);
    wristflow_product_charger_detect_stop();

    /* The KEY leading to the active shutdown UI leaves no AOD override.
     * A failed shutdown's charger monitor has no resident panel. */
    check_aod_wait(&aod, 60000, true, true, 0, WF_EVENT_KEY);
    assert(idle_requests == 1 && !sleep_selector);
    aod = (wf_aod_display_t){0};
    wristflow_product_pm_screen(true);
    check_aod_wait(&aod, RT_WAITING_FOREVER, false, false, 0, WF_EVENT_CHARGER);

    clock.minute = 2;
    clock.utc_seconds += 120;
    assert(!wristflow_settings_aod_active(&settings, &clock));
    check_aod_wait(&aod, wristflow_aod_wait_ms(&settings, &clock, 0), true, false, 0, 0);
    wristflow_product_pm_screen(false);
    aod = (wf_aod_display_t){.phase = WF_AOD_PANEL_FAULT, .owned = true, .failed = true};
    check_aod_wait(&aod, RT_WAITING_FOREVER, true, false, 1, WF_EVENT_KEY);
    wristflow_product_pm_screen(true);
    check_aod_wait(&aod, RT_WAITING_FOREVER, false, false, 0, WF_EVENT_KEY);
}
int main(void)
{
    wristflow_product_pm_start();
    assert(idle_requests==1); /* Initialization is protected even with auto sleep. */
#ifdef WF_DEV_USB_UART
    const int cabled_idle_requests = 1;
#else
    const int cabled_idle_requests = 0;
#endif
    vbus_present = true;
    assert(wristflow_product_charger_detect_start(charger_notice));
    wristflow_product_pm_screen(true);
    command("allow");
    assert(idle_requests == cabled_idle_requests);
    vbus_edge(true);
    assert(idle_requests == cabled_idle_requests);
    vbus_edge(false);
    vbus_edge(false);
    assert(idle_requests == 0);
    vbus_edge(true);
    assert(idle_requests == cabled_idle_requests);
    command("hold");
    vbus_edge(false);
    assert(idle_requests == 1);
    command("allow");
    assert(idle_requests == 0);
    wristflow_product_pm_screen(false);
    vbus_edge(true);
    vbus_edge(false);
    assert(idle_requests == 1);
    wristflow_product_pm_screen(true);
    vbus_edge(true);
    assert(idle_requests == cabled_idle_requests && charger_notices == 8);
    wristflow_product_charger_detect_stop();
    assert(idle_requests == 0 && !vbus_irq_enabled && !vbus_irq);
    wristflow_product_pm_screen(true);
    assert(idle_requests==0); /* The first OFF can sleep without a serial command. */
    command("hold"); assert(idle_requests==1);
    command("allow"); command("allow");
    assert(idle_requests==0);
    wristflow_product_pm_phone_event();
    wristflow_product_event_send(WF_EVENT_KEY);
    assert(wristflow_product_event_wait(0)==(WF_EVENT_PHONE|WF_EVENT_KEY));
    assert(wristflow_product_event_wait(0)==0);
    wristflow_product_event_send(WF_EVENT_ALARM | WF_EVENT_COUNTDOWN | WF_EVENT_KEY | WF_EVENT_PHONE | WF_EVENT_CHARGER);
    assert(wristflow_product_event_wait(0)==(WF_EVENT_ALARM | WF_EVENT_COUNTDOWN | WF_EVENT_KEY | WF_EVENT_PHONE | WF_EVENT_CHARGER));
    assert(wristflow_product_event_wait(0)==0);
    assert(display_off && idle_requests==0 && stats.phone_off==1);
    for (int i=0;i<10;++i) {
        wristflow_product_pm_screen(false); wristflow_product_pm_screen(false);
        assert(idle_requests==1);
        wristflow_product_pm_screen(true); wristflow_product_pm_screen(true);
        assert(idle_requests==0);
    }
    command("hold"); command("hold"); assert(idle_requests==1);
    wristflow_product_pm_screen(false); command("allow"); assert(idle_requests==1);
    wristflow_product_pm_screen(true); assert(idle_requests==0);
    sleep_return(0,PM_SLEEP_MODE_DEEP); /* Peripheral veto contributes no elapsed sleep. */
    sleep_return(0,PM_SLEEP_MODE_IDLE); /* Timer shortened between suspend and entry. */
    assert(stats.deep_elapsed==0);
    test_tick=UINT32_MAX-10;
    sleep_return(50,PM_SLEEP_MODE_DEEP); /* Tick wrap. */
    assert(stats.deep_elapsed==1 && stats.deep_ticks==50 && stats.max_deep_ticks==50);
    assert(stats.enter==stats.exit && stats.last_wake_source==0x20);
    aod_resident_waits();
#ifdef WF_POWER_DIAG_PAIRED
    wristflow_product_pm_screen(false);
    ++idle_requests; /* Simulate a separate owner's request. */
    aod_light_gate(true);
    assert(!display_off && idle_requests == 1);
    assert(sleep_selector(29) == PM_SLEEP_MODE_IDLE && sleep_selector(30) == PM_SLEEP_MODE_LIGHT);
    command("hold"); assert(idle_requests == 2);
    command("allow"); assert(idle_requests == 1);
    --idle_requests;
    rt_base_t level = rt_hw_interrupt_disable();
    notify_callback(RT_PM_ENTER_SLEEP, PM_SLEEP_MODE_LIGHT, NULL);
    test_mode = PM_SLEEP_MODE_LIGHT;
    test_tick += 42;
    notify_callback(RT_PM_EXIT_SLEEP, PM_SLEEP_MODE_LIGHT, NULL);
    rt_hw_interrupt_enable(level);
    aod_light_gate(false);
    assert(!sleep_selector && idle_requests == 1 && !display_off);
    assert(wristflow_product_pm_aod_light_ticks(true) == 42);
    assert(wristflow_product_pm_aod_light_ticks(false) == 0);
    wristflow_product_pm_screen(true);
#endif
    sample_timer.callback(sample_timer.context);
    assert(wristflow_product_event_wait(0)==WF_EVENT_PM_SAMPLE);
    assert(display_off && idle_requests==0);
    command("wake"); assert(wristflow_product_event_wait(0)==WF_EVENT_TEST_WAKE);
    command("hold"); assert(idle_requests==1);
    memset((void *)&stats,0xff,sizeof stats);
    command("status"); /* Large counters must not truncate console evidence. */
    puts("PM gate, mixed events, callback context and tick accounting passed");
    return 0;
}
