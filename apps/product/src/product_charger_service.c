#include "product_charger.h"
#include "aw32001_manual.h"
#include "product_power.h"
#include "product_charger_detect.h"
#include "product_charger_bus.h"
#include "product_awake.h"
#include "product_pm.h"
#include <rtthread.h>
#include <rthw.h>
#include <rtdevice.h>
#include <string.h>
#include "wristflow_board.h"

#ifndef RT_USING_PM
#error "Manual charge sessions require the Product PM constraint"
#endif
_Static_assert(RT_TICK_PER_SECOND == 1000, "manual charge clock requires millisecond ticks");

static struct rt_event commands;
static wristflow_charge_session_t session, cached;
static bool ready, busy, start_pending, stop_pending, status_pending, idle_held;
static bool stop_report_pending;
static unsigned start_seconds;
static uint32_t accepted_ms;
static bool detect_pending, input_known, input_good, auto_blocked;
static bool cached_input_known, cached_input_good, cached_auto_blocked;
static uint32_t input_epoch, session_input_epoch, cached_input_epoch;
static bool insertion_armed;
static uint32_t input_insertions, cached_input_insertions;
static uint32_t detect_after_ms;
static bool auto_preparing;
static volatile bool handoff_hold;
static bool shutdown_hold, shutdown_unconfirmed, shutdown_verified;
static uint32_t shutdown_epoch, retry_at;
static uint32_t presentation_cycle, cached_presentation_cycle;
static bool usb_wake_pending;
static wristflow_charge_display_t published_charge;
#define INPUT_SETTLE_MS 150u

static void input_changed(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    ++input_epoch;
    /* PA44 is the board's VBUS divider. Qualify insertion with charger PG
     * after a fixed settling window measured from the first edge. */
    if (!detect_pending) detect_after_ms = rt_tick_get() + INPUT_SETTLE_MS;
    detect_pending = true;
    rt_hw_interrupt_enable(level);
    rt_event_send(&commands, 1);
}

static uint32_t clock_ms(void *context) { (void)context; return rt_tick_get(); }
static bool cancelled(void *context)
{
    (void)context;
    rt_base_t level = rt_hw_interrupt_disable();
    bool value = stop_pending || handoff_hold || (auto_preparing && input_epoch != session_input_epoch);
    rt_hw_interrupt_enable(level);
    return value;
}

/* The fixed RT mutex is recursive. Acquire it with a bounded wait before the
 * registered API's recursive FOREVER take. Preserve the SDK transfer timeout:
 * one HAL operation can still take ~5s (plus BUSY/recovery), not a hard cutoff. */
static bool transfer(bool write, uint8_t reg, uint8_t *value)
{
    uint32_t started = clock_ms(RT_NULL);
    struct rt_i2c_bus_device *bus = rt_i2c_bus_device_find(WF_BOARD_CHARGER_I2C_NAME);
    if (!bus || rt_mutex_take(&bus->lock, rt_tick_from_millisecond(50)) != RT_EOK) {
        rt_kprintf("[charger-io] %s REG%02x phase=%s elapsed_ms=%lu\n", write ? "write" : "read",
            reg, bus ? "lock" : "missing_bus", (unsigned long)(clock_ms(RT_NULL) - started));
        return false;
    }
    if (!wristflow_product_charger_bus_prepare_locked()) {
        rt_kprintf("[charger-io] %s REG%02x phase=prepare elapsed_ms=%lu\n", write ? "write" : "read",
            reg, (unsigned long)(clock_ms(RT_NULL) - started));
        rt_mutex_release(&bus->lock);
        return false;
    }
    /* Recheck after both lock acquisition and any board-rail settling. Stop
     * and deadline must prevent enable; inhibition must always remain allowed. */
    if (write && reg == 1 && !(*value & 8) &&
        (cancelled(RT_NULL) || (int32_t)(clock_ms(RT_NULL) - session.deadline_ms) >= 0)) {
        rt_mutex_release(&bus->lock);
        return false;
    }
    bool ok = (write ? rt_i2c_mem_write(bus, 0x49, reg, 8, value, 1) :
                       rt_i2c_mem_read(bus, 0x49, reg, 8, value, 1)) == 1;
    rt_mutex_release(&bus->lock);
    if (!ok) rt_kprintf("[charger-io] %s REG%02x phase=transfer elapsed_ms=%lu\n",
        write ? "write" : "read", reg, (unsigned long)(clock_ms(RT_NULL) - started));
    return ok;
}
static bool read_reg(void *context, uint8_t reg, uint8_t *value)
{ (void)context; return transfer(false, reg, value); }
static bool write_reg(void *context, uint8_t reg, uint8_t value)
{ (void)context; return transfer(true, reg, &value); }
static bool voltage(void *context, uint16_t *mv)
{
    (void)context;
    wristflow_power_snapshot_t value = wristflow_product_power_voltage();
    *mv = value.millivolts;
    return value.voltage_valid;
}
static void wait_ms(void *context, unsigned milliseconds)
{ (void)context; rt_thread_mdelay(milliseconds); }
static const wristflow_charge_port_t port = {
    { RT_NULL, read_reg, write_reg }, clock_ms, cancelled, voltage, wait_ms
};

static void hold(void)
{
    if (!idle_held) { rt_pm_request(PM_SLEEP_MODE_IDLE); idle_held = true; }
}
static wristflow_charge_display_t display_state(const wristflow_charge_session_t *value,
    bool known, bool good, bool changing)
{
    if (value->state == WF_CHARGE_UNCONFIRMED) return WF_POWER_CHARGE_FAULT;
    if (changing || !known) return WF_POWER_CHARGE_UNKNOWN;
    if (value->state == WF_CHARGE_ENABLED) {
        unsigned status = (value->status >> 3) & 3;
        return good && value->sample_valid && !(value->power & 8) && (status == 1 || status == 2) ?
            WF_POWER_CHARGE_ACTIVE : WF_POWER_CHARGE_UNKNOWN;
    }
    if (value->state == WF_CHARGE_STOPPED) {
        if (good && value->reason == WF_CHARGE_COMPLETE && value->millivolts >= WF_CHARGE_AUTO_MIN_MV)
            return WF_POWER_CHARGE_FULL;
        if (value->reason == WF_CHARGE_MANUAL || value->reason == WF_CHARGE_TIMEOUT || value->reason == WF_CHARGE_INPUT)
            return WF_POWER_CHARGE_STOPPED;
        if (value->reason != WF_CHARGE_COMPLETE) return WF_POWER_CHARGE_FAULT;
    }
    return WF_POWER_CHARGE_IDLE;
}
static void publish(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool pending = detect_pending;
    rt_hw_interrupt_enable(level);
    bool retain = session.state == WF_CHARGE_ENABLED || session.state == WF_CHARGE_UNCONFIRMED || pending;
    if (retain) hold();
    if (!retain && !wristflow_product_charger_bus_release()) retain = true;
    if (!retain && idle_held) { rt_pm_release(PM_SLEEP_MODE_IDLE); idle_held = false; }
    level = rt_hw_interrupt_disable();
    bool input_updated = cached_input_known != input_known || cached_input_good != input_good ||
        cached_input_insertions != input_insertions;
    cached = session;
    busy = retain || start_pending || stop_pending || detect_pending;
    cached_input_known = input_known;
    cached_input_good = input_good;
    cached_auto_blocked = auto_blocked;
    cached_input_epoch = input_epoch;
    cached_input_insertions = input_insertions;
    wristflow_charge_display_t charge = display_state(&cached, input_known, input_good, detect_pending);
    /* Ordinary boots need a PG low/high transition and automatic charging. */
    if (charge == WF_POWER_CHARGE_ACTIVE && session.automatic && !presentation_cycle && !stop_pending)
        presentation_cycle = input_insertions;
    bool notify = input_updated || charge != published_charge || cached_presentation_cycle != presentation_cycle;
    cached_presentation_cycle = presentation_cycle;
    published_charge = charge;
    rt_hw_interrupt_enable(level);
    /* The mailbox is a hint; the synchronized cycle survives coalesced events.
     * FULL/fault/unplug update an existing view without requesting a new wake. */
    if (notify) wristflow_product_event_send(WF_EVENT_CHARGER);
}

static void report(void)
{
    static const char *states[] = { "idle", "enabled", "inhibited", "UNCONFIRMED" };
    static const char *reasons[] = { "none", "manual", "timeout", "chip_complete",
        "io", "profile", "input", "fault", "voltage", "regulation" };
    rt_base_t level = rt_hw_interrupt_disable();
    wristflow_charge_session_t value = cached;
    bool pending = busy;
    bool known = cached_input_known, good = cached_input_good, blocked = cached_auto_blocked;
    uint32_t insertions = cached_input_insertions;
    rt_hw_interrupt_enable(level);
    rt_kprintf("[charger] state=%s reason=%s busy=%u sampled=%u at_ms=%lu deadline_ms=%lu\n",
        states[value.state], reasons[value.reason], pending, value.sample_valid,
        (unsigned long)value.observed_ms, (unsigned long)value.deadline_ms);
    rt_kprintf("[charger] REG01=%02x REG05=%02x REG02=%02x REG04=%02x REG0b=%02x REG08=%02x REG09=%02x VBAT=%umV\n",
        value.power, value.timer, value.current, value.voltage, value.individual,
        value.status, value.fault, value.millivolts);
    rt_kprintf("[charger] cause=%u/REG%02x stop=%u/REG%02x; hold_required=%u\n",
        value.cause_error, value.cause_reg, value.stop_error, value.stop_reg,
        value.state == WF_CHARGE_ENABLED || value.state == WF_CHARGE_UNCONFIRMED);
    rt_kprintf("[charger] enabled means CEB readback, not measured current; no cell temperature or SOC\n");
    rt_kprintf("[charger] auto_usb=1 input_valid=%u good=%u cycle_locked=%u automatic=%u ITERM_REG03=%02x\n",
        known, good, blocked, value.automatic, value.termination);
    rt_kprintf("[charger] input_insertions=%lu; confirmed PG low/high, not charging cycles\n", (unsigned long)insertions);
    rt_kprintf("[charger] entry_fault=%02x input_qualified=%u\n", value.entry_fault, value.input_qualified);
}

void wristflow_product_charger_display(wristflow_power_snapshot_t *power)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wristflow_charge_session_t value = cached;
    bool known = cached_input_known, good = cached_input_good;
    bool changing = detect_pending || input_epoch != cached_input_epoch;
    power->charge_cycle = cached_presentation_cycle;
    power->input_observation = (wristflow_input_observation_t){
        .valid = ready && known && !changing, .good = good, .insertions = cached_input_insertions};
    rt_hw_interrupt_enable(level);
    power->charge = WF_POWER_CHARGE_UNKNOWN;
    /* The service/core reason orders are a checked wire mapping, not enum identity. */
    static const wristflow_charge_display_reason_t reasons[] = {
        WF_POWER_CHARGE_REASON_NONE, WF_POWER_CHARGE_REASON_MANUAL, WF_POWER_CHARGE_REASON_TIMEOUT,
        WF_POWER_CHARGE_REASON_COMPLETE, WF_POWER_CHARGE_REASON_IO, WF_POWER_CHARGE_REASON_PROFILE,
        WF_POWER_CHARGE_REASON_INPUT, WF_POWER_CHARGE_REASON_FAULT, WF_POWER_CHARGE_REASON_VOLTAGE,
        WF_POWER_CHARGE_REASON_REGULATION
    };
    power->charge_reason = (unsigned)value.reason < sizeof reasons / sizeof *reasons ?
        reasons[value.reason] : WF_POWER_CHARGE_REASON_NONE;
    if (!ready) return;
    power->charge = display_state(&value, known, good, changing);
    if (changing && value.state != WF_CHARGE_UNCONFIRMED) power->charge_reason = WF_POWER_CHARGE_REASON_NONE;
}

static void detect_input(uint32_t generation)
{
    hold();
    /* PA44 wakes the worker; only confirmed PG=0 rearms a charge cycle. */
    if (session.state == WF_CHARGE_UNCONFIRMED) return;
    uint8_t id, status;
    if (!read_reg(RT_NULL, 0x0a, &id) || id != 0x49 || !read_reg(RT_NULL, 8, &status)) {
        input_known = false;
        auto_blocked = true;
        if (session.state == WF_CHARGE_ENABLED)
            wristflow_charge_stop(&session, &port, WF_CHARGE_IO);
        rt_kprintf("[charger] input unknown; cycle locked, no automatic retry\n");
        return;
    }
    rt_base_t level = rt_hw_interrupt_disable();
    bool stale = input_epoch != generation || stop_pending;
    rt_hw_interrupt_enable(level);
    if (stale) {
        /* Keep the newer event, but input changes must not starve active fault,
         * voltage and deadline monitoring while input qualification is stale. */
        if (session.state == WF_CHARGE_ENABLED) wristflow_charge_poll(&session, &port);
        return;
    }
    input_known = true;
    input_good = (status & 2) != 0;
    if (usb_wake_pending) {
        usb_wake_pending = false;
        if (input_good) presentation_cycle = WF_CHARGE_CYCLE_USB_WAKE;
    }
    if (!input_good) insertion_armed = true;
    else if (insertion_armed) {
        if (++input_insertions == WF_CHARGE_CYCLE_USB_WAKE || !input_insertions)
            input_insertions = 1;
        insertion_armed = false;
    }
    if (!input_good) {
        presentation_cycle = 0;
        if (session.state == WF_CHARGE_ENABLED)
            wristflow_charge_stop(&session, &port, WF_CHARGE_INPUT);
        auto_blocked = session.state == WF_CHARGE_UNCONFIRMED;
        return;
    }
    if (session.state == WF_CHARGE_ENABLED) {
        wristflow_charge_poll(&session, &port);
        return;
    }
    if (auto_blocked || handoff_hold) return;
    auto_blocked = true; /* One attempt per confirmed input cycle. */
    session_input_epoch = generation;
    if (((status >> 3) & 3) == 3) {
        wristflow_power_snapshot_t voltage = wristflow_product_power_voltage();
        session.millivolts = voltage.millivolts;
        wristflow_charge_stop(&session, &port, voltage.voltage_valid &&
            voltage.millivolts >= WF_CHARGE_AUTO_MIN_MV && voltage.millivolts < WF_CHARGE_AUTO_STOP_MV ?
            WF_CHARGE_COMPLETE : WF_CHARGE_VOLTAGE);
        return;
    }
    auto_preparing = true;
    wristflow_charge_begin_auto(&session, &port, clock_ms(RT_NULL));
    auto_preparing = false;
}

static void raw_snapshot(void)
{
    uint8_t values[13];
    /* Only while inactive. Active status uses the monitoring sample, so it
     * cannot add a second fault-register reader or delay cutoff by a full dump. */
    for (unsigned reg = 0; reg < sizeof values; ++reg) {
        if (cancelled(RT_NULL)) return;
        if (!read_reg(RT_NULL, reg, &values[reg])) {
            rt_kprintf("[charger] raw REG%02x read failed; snapshot incomplete\n", reg);
            return;
        }
    }
    for (unsigned reg = 0; reg < sizeof values; ++reg)
        rt_kprintf("[charger] REG%02x=0x%02x\n", reg, values[reg]);
    rt_kprintf("[charger] sequential raw snapshot; REG09 may clear exited fault latches\n");
}

static void shutdown_stop(uint32_t epoch)
{
    wristflow_aw32001_result_t result = {0};
    uint8_t id = 0;
    bool id_read = read_reg(RT_NULL, 0x0a, &id);
    bool verified = id_read && id == 0x49 &&
        wristflow_aw32001_inhibit(&port.io, &result) == WF_AW32001_OK;
    session.sample_valid = false;
    session.reason = WF_CHARGE_MANUAL;
    session.state = verified ? WF_CHARGE_STOPPED : WF_CHARGE_UNCONFIRMED;
    session.id = id;
    session.power = result.power_on;
    session.timer = result.timer;
    session.stop_error = verified ? WF_AW32001_OK :
        (!id_read ? WF_AW32001_READ_FAILED :
         id != 0x49 ? WF_AW32001_ID_MISMATCH : result.error);
    session.stop_reg = id_read && id == 0x49 ? result.error_reg : 0x0a;
    session.observed_ms = clock_ms(RT_NULL);
    rt_base_t level = rt_hw_interrupt_disable();
    shutdown_verified = verified;
    shutdown_epoch = epoch;
    shutdown_unconfirmed = !verified;
    retry_at = clock_ms(RT_NULL) + 2000;
    rt_hw_interrupt_enable(level);
    rt_kprintf("[shutdown] charger verified=%u CEB=%02x timer=%02x epoch=%u\n",
        verified, result.power_on, result.timer, epoch);
}

static void step(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool stop = stop_pending, start = start_pending, status = status_pending;
    bool stop_report = stop_report_pending;
    bool pending = detect_pending;
    bool detect = pending && (int32_t)(clock_ms(RT_NULL) - detect_after_ms) >= 0 && (!start || stop);
    bool full_stop = (shutdown_hold && (stop || detect)) ||
        (shutdown_unconfirmed && (detect || (int32_t)(clock_ms(RT_NULL) - retry_at) >= 0));
    uint32_t generation = input_epoch;
    if (detect) detect_pending = false;
    unsigned seconds = start_seconds;
    uint32_t accepted = accepted_ms;
    start_pending = status_pending = false;
    stop_report_pending = false;
    if (stop || start || detect || full_stop || session.state == WF_CHARGE_ENABLED) busy = true;
    /* Stop requests coalesce; no queued start survives a stop. */
    if (stop) stop_pending = false;
    rt_hw_interrupt_enable(level);
    if (pending) hold();
    if (full_stop) {
        auto_blocked = true;
        hold();
        shutdown_stop(generation);
        if (detect) detect_input(generation);
    } else if (stop) {
        auto_blocked = true;
        hold();
        wristflow_charge_stop(&session, &port, WF_CHARGE_MANUAL);
        if (detect) detect_input(generation); /* Confirm a simultaneous unplug, never re-enable. */
    } else if (start) {
        auto_blocked = true;
        hold();
        wristflow_charge_begin(&session, &port, seconds, accepted);
        if (session.reason == WF_CHARGE_MANUAL) {
            level = rt_hw_interrupt_disable();
            if (!shutdown_hold) stop_pending = false;
            rt_hw_interrupt_enable(level);
        }
        /* Pending input is left for the next turn and cannot extend this request. */
    } else if (detect) {
        detect_input(generation);
    } else if (!pending && session.state == WF_CHARGE_ENABLED) {
        wristflow_charge_poll(&session, &port);
        if (session.reason == WF_CHARGE_MANUAL) {
            level = rt_hw_interrupt_disable();
            if (!shutdown_hold) stop_pending = false;
            rt_hw_interrupt_enable(level);
        }
    }
    if (status && session.state != WF_CHARGE_ENABLED && !stop && !start) {
        hold();
        raw_snapshot();
    }
    publish();
    /* Keep explicit shell readbacks, including legacy installer's charger stop. */
    if (start || status || stop_report ||
        (!wf_product_awake_active() && (stop || detect || session.state != WF_CHARGE_ENABLED))) report();
}

static rt_int32_t worker_wait(void)
{
    rt_int32_t wait = session.state == WF_CHARGE_ENABLED ? 1000 : RT_WAITING_FOREVER;
    rt_base_t level = rt_hw_interrupt_disable();
    if (shutdown_unconfirmed) {
        wait = (int32_t)(retry_at - clock_ms(RT_NULL));
        if (wait < 0) wait = 0;
    }
    if (detect_pending) {
        int32_t remaining = (int32_t)(detect_after_ms - clock_ms(RT_NULL));
        if (remaining < 0) remaining = 0;
        if (wait == RT_WAITING_FOREVER || remaining < wait) wait = remaining;
    }
    rt_hw_interrupt_enable(level);
    return wait;
}

static void worker(void *context)
{
    (void)context;
    for (;;) {
        rt_uint32_t bits;
        rt_event_recv(&commands, 1, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
            worker_wait(), &bits);
        step();
    }
}

static bool request_start(unsigned seconds)
{
    if (!ready || !seconds || seconds > WF_CHARGE_MAX_SECONDS) return false;
    rt_base_t level = rt_hw_interrupt_disable();
    if (busy || detect_pending || handoff_hold) { rt_hw_interrupt_enable(level); return false; }
    busy = start_pending = true;
    start_seconds = seconds;
    accepted_ms = clock_ms(RT_NULL);
    rt_hw_interrupt_enable(level);
    if (rt_event_send(&commands, 1) == RT_EOK) return true;
    level = rt_hw_interrupt_disable();
    start_pending = false;
    busy = stop_pending;
    rt_hw_interrupt_enable(level);
    return false;
}
static bool request_stop(bool report_result)
{
    if (!ready) return false;
    rt_base_t level = rt_hw_interrupt_disable();
    stop_pending = busy = true;
    stop_report_pending |= report_result;
    start_pending = false;
    rt_hw_interrupt_enable(level);
    return rt_event_send(&commands, 1) == RT_EOK;
}

bool wf_product_charger_hold(bool shutdown)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (!ready || handoff_hold || (!shutdown &&
        (start_pending || (cached.state == WF_CHARGE_ENABLED && !cached.automatic)))) {
        rt_hw_interrupt_enable(level);
        return false;
    }
    handoff_hold = true;
    shutdown_hold = shutdown;
    shutdown_verified = false;
    if (shutdown) {
        stop_pending = busy = true;
        start_pending = false;
        shutdown_unconfirmed = true;
        retry_at = clock_ms(RT_NULL);
    }
    rt_hw_interrupt_enable(level);
    if (shutdown ? rt_event_send(&commands, 1) == RT_EOK : request_stop(false)) return true;
    wf_product_charger_release();
    return false;
}
bool wf_product_charger_inhibited(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool ok = handoff_hold && !busy && !stop_pending && cached.state == WF_CHARGE_STOPPED &&
        (!shutdown_hold || (shutdown_verified && shutdown_epoch == input_epoch));
    rt_hw_interrupt_enable(level);
    return ok;
}
bool wf_product_charger_shutdown_unknown(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool unknown = !shutdown_verified || shutdown_epoch != input_epoch;
    rt_hw_interrupt_enable(level);
    return unknown;
}

void wf_product_charger_release(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    handoff_hold = false;
    shutdown_hold = false;
    rt_hw_interrupt_enable(level);
    /* A stopped input cycle retains its normal no-automatic-restart policy. */
}

static int wf_charger(int argc, char **argv)
{
    if (!ready) { rt_kprintf("[charger] service unavailable; no charge command accepted\n"); return -RT_ERROR; }
    if (argc == 2 && !strcmp(argv[1], "status")) {
        report();
        rt_base_t level = rt_hw_interrupt_disable();
        status_pending = true;
        rt_hw_interrupt_enable(level);
        return rt_event_send(&commands, 1);
    }
    if (argc == 2 && !strcmp(argv[1], "stop")) return request_stop(true) ? RT_EOK : -RT_ERROR;
    if (argc == 3 && !strcmp(argv[1], "start")) {
        unsigned seconds = 0;
        const char *p = argv[2];
        if (!*p) return -RT_EINVAL;
        for (; *p; ++p) {
            if (*p < '0' || *p > '9' || seconds > WF_CHARGE_MAX_SECONDS) return -RT_EINVAL;
            seconds = seconds * 10 + (unsigned)(*p - '0');
        }
        if (!request_start(seconds)) { rt_kprintf("[charger] start rejected: busy/unconfirmed or duration outside 1..60s\n"); return -RT_ERROR; }
    rt_kprintf("[charger] manual short request queued, nominal 4170mV/80mA; await readback\n");
        return RT_EOK;
    }
    rt_kprintf("Usage: wf_charger status | stop | start <1..60 seconds>\n");
    return -RT_EINVAL;
}
MSH_CMD_EXPORT(wf_charger, supervised short charge control and readback);

bool wristflow_product_charger_service_start(bool usb_wake)
{
    if (ready) return true;
    if (!wristflow_product_power_adc_init()) return false;
    if (rt_event_init(&commands, "wf_chg", RT_IPC_FLAG_PRIO) != RT_EOK) return false;
    rt_thread_t thread = rt_thread_create("wf_charge", worker, RT_NULL, 4096, 23, 10);
    if (!thread) { rt_event_detach(&commands); return false; }
    if (!wristflow_product_charger_detect_start(input_changed)) {
        rt_thread_delete(thread);
        rt_event_detach(&commands);
        return false;
    }
    usb_wake_pending = usb_wake;
    if (rt_thread_startup(thread) != RT_EOK) {
        wristflow_product_charger_detect_stop();
        rt_thread_delete(thread);
        rt_event_detach(&commands);
        return false;
    }
    ready = true;
    input_changed(); /* USB may already be present at startup. */
    return true;
}
