#include "product_imu_diag.h"
#ifdef WF_POWER_DIAG_PAIRED
#include "power_diagnostic.h"
#endif
#include "imu_pedometer.h"
#include "imu_wrist_tilt.h"
#include "product_steps.h"
#include "product_wrist.h"
#include "product_runtime_health.h"
#include "product_wrist_irq.h"
#include "product_pm.h"
#include "product_services.h"
#include "steps_store.h"
#include "ltr303_diag.h"
#include "product_light.h"
#include "auto_brightness.h"
#include "mmc5603_diag.h"
#include "product_compass.h"
#include "compass_probe.h"
#include <rtthread.h>
#include <rthw.h>
#include <rtdevice.h>
#include <board.h>
#include "drv_gpio.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include "wristflow_board.h"

#ifndef BSP_USING_I2C3
#error "Product native IMU diagnostic requires BSP_USING_I2C3"
#endif

enum { EV_COMMAND = 1, EV_STOP = 2, EV_DAILY_START = 4, EV_SCREEN = 8, EV_SAVE = 16,
    EV_WRIST = 32, EV_WRIST_STOP = 64, EV_WRIST_POLICY = 128, EV_WRIST_IRQ = 256,
    EV_LIGHT = 512, EV_LIGHT_STOP = 1024, EV_AUTO_LIGHT = 2048,
    EV_MAG = 4096, EV_MAG_STOP = 8192, EV_COMPASS = 16384, EV_CPROBE = 32768,
    EV_OTA_HOLD = 65536, EV_OTA_RESUME = 131072, EV_POWER_COMPARE = 262144 };
enum command { CMD_NONE, CMD_PROBE, CMD_STEPS };
static struct rt_event work;
static struct rt_i2c_bus_device *bus;
static wf_imu_pedometer_t device;
static wf_imu_steps_snapshot_t cached;
typedef struct {
    uint32_t failures, started_ms, completed_ms, requested, returned;
    uint8_t address, reg;
    bool write;
} imu_io_failure_t;
static imu_io_failure_t io_failure, io_failure_cached;
static bool io_failure_in_cycle;
static enum command pending;
static unsigned seconds;
static uint8_t address;
static bool ready, occupied, hold;
static volatile bool cancel_requested;
static bool daily_mode, daily_retry_pending, daily_lit = true;
static wristflow_daily_steps_t daily;
static wristflow_steps_snapshot_t daily_cached;
static wristflow_steps_store_t checkpoint, checkpoint_cached;
static bool checkpoint_initialized, checkpoint_enabled;
static uint32_t handoff_sequence, handoff_requested, handoff_saved;
static uint32_t handoff_unsaved; /* Worker only: request still waiting for its checkpoint. */
static bool handoff_shutdown, handoff_restart, handoff_auto_light;
#ifdef WF_POWER_DIAG_SENSOR
static bool sensor_rail_parked;
#endif
static wf_imu_wrist_tilt_t wrist;
static wf_imu_wrist_snapshot_t wrist_cached;
static bool wrist_pending, wrist_busy;
static bool wrist_route;
static bool wrist_requested, wrist_runtime, wrist_wake_pending;
static bool wrist_suspended_cached, wrist_failed_cached;
static uint32_t wrist_wakes;
static volatile bool wrist_cancel_requested;
static unsigned wrist_seconds;
static uint8_t wrist_mask, wrist_latency;
static wf_ltr303_t light;
static wf_ltr303_snapshot_t light_cached;
static bool light_pending, light_busy;
static volatile bool light_cancel_requested;
static unsigned light_seconds;
static bool auto_requested, auto_active, auto_owner, auto_runtime;
static bool auto_retry, auto_fault;
static volatile bool auto_cancel;
static uint32_t auto_generation, auto_applied_generation, auto_cached_generation, auto_started_ms, auto_sequence;
static wf_auto_brightness_t auto_filter;
static wristflow_product_light_snapshot_t auto_value, auto_cached;
static wf_mmc5603_t mag;
static wf_mmc5603_snapshot_t mag_cached;
static bool mag_pending, mag_busy;
static volatile bool mag_cancel_requested;
static unsigned mag_seconds;
static bool mag_selftest_only;
static wf_mag_threshold_t mag_threshold_mode;
static bool compass_requested, compass_owner, compass_retry, compass_fault;
static volatile bool compass_cancel;
static uint32_t compass_generation, compass_applied_generation, compass_cached_generation;
static wf_compass_snapshot_t compass_value, compass_cached;
static wf_compass_probe_t cprobe;
static wf_compass_probe_snapshot_t cprobe_cached;
static bool cprobe_pending, cprobe_algorithm, cprobe_stop_requested, cprobe_freeze_requested;
static unsigned cprobe_seconds;
static uint32_t cprobe_generation;
static int8_t cprobe_acc_axes[3], cprobe_mag_axes[3];
static bool prepare_bus(void);
static bool probe(void);
static wristflow_steps_clock_t daily_clock(void);
static void light_work(rt_uint32_t events);
static void mag_work(rt_uint32_t events);
static uint32_t now_ms(void);
static void cprobe_report(const wf_compass_probe_snapshot_t *);
static void cprobe_control(rt_uint32_t);
static void cprobe_capture(const wf_mmc5603_snapshot_t *);

#ifdef WF_POWER_DIAG_PAIRED
static volatile wf_power_apply_t compare_status;
static wf_power_mode_t compare_requested;
static volatile wf_power_mode_t compare_active;
static uint8_t saved_light_control;
static uint8_t saved_imu[5];

wf_power_apply_t wf_power_sensor_status(void) { return compare_status; }

bool wf_power_sensor_select(wf_power_mode_t mode)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = ready && daily_mode && !handoff_requested &&
        compare_status == WF_POWER_APPLIED && cached.phase == WF_IMU_RUNNING &&
        !cancel_requested && !daily_retry_pending && !wrist_pending && !wrist_cancel_requested &&
        !auto_requested && !light_busy && !light_pending && !light_cancel_requested &&
        !auto_cached.cleanup_pending && !compass_requested && !compass_owner && !compass_retry &&
        !mag_busy && !mag_pending && !mag_cancel_requested;
    if (accepted) {
        compare_requested = mode;
        compare_status = WF_POWER_APPLYING;
        accepted = rt_event_send(&work, EV_POWER_COMPARE) == RT_EOK;
        if (!accepted) compare_status = WF_POWER_APPLIED;
    }
    rt_hw_interrupt_enable(level);
    return accepted;
}

static bool compare_blocks(wf_power_mode_t mode)
{
    return compare_active == mode || (compare_status != WF_POWER_APPLIED && compare_requested == mode);
}

static volatile unsigned compare_fifo_words;
unsigned wf_power_sensor_fifo_words(void) { return compare_fifo_words; }
#endif

bool wristflow_product_compass_active(bool active)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = ready && daily_mode && (!active || compass_requested ||
        (cached.phase == WF_IMU_RUNNING && !daily_retry_pending && !cancel_requested &&
         !compass_cached.cleanup_pending &&
         !mag_pending && (!mag_busy || compass_owner) && !mag_cancel_requested &&
         !wrist_cancel_requested && wrist_cached.phase != WF_IMU_FAULT &&
         !wrist_pending && (!wrist_busy || (wrist_runtime && wrist_cached.continuous)) &&
         !light_pending && !light_cancel_requested && !auto_cached.cleanup_pending &&
         (!light_busy || auto_owner)));
#ifdef WF_POWER_DIAG_PAIRED
    if (active && compare_blocks(WF_POWER_MAG_STANDBY)) accepted = false;
#endif
    if (accepted && compass_requested != active) {
        compass_requested = active; compass_retry = true; compass_cancel = true;
        ++compass_generation;
        rt_event_send(&work, EV_COMPASS);
    }
    rt_hw_interrupt_enable(level);
    return accepted;
}

wf_compass_snapshot_t wristflow_product_compass_snapshot(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wf_compass_snapshot_t value = compass_cached;
    value.requested = compass_requested;
    bool current = compass_requested && compass_cached_generation == compass_generation && !compass_cancel;
    value.active = value.active && current;
    value.valid = value.valid && current;
    rt_hw_interrupt_enable(level);
    if (value.valid && now_ms() - value.sampled_ms >= 1000U) {
        value.valid = false; value.reason = WF_COMPASS_STALE;
    }
    return value;
}

bool wristflow_product_light_enable(bool enabled)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = ready && daily_mode && (!enabled ||
        (!light_pending && (!light_busy || auto_cached.cleanup_pending || auto_requested) &&
         !wrist_pending && (!wrist_busy || (wrist_runtime && wrist_cached.continuous))));
#ifdef WF_POWER_DIAG_PAIRED
    if (enabled && compare_blocks(WF_POWER_LIGHT_STANDBY)) accepted = false;
#endif
    if (accepted && (auto_requested != enabled || (enabled && auto_fault) || (!enabled && auto_cached.cleanup_pending))) {
        auto_requested = enabled; auto_fault = false; auto_retry = true;
        ++auto_generation; auto_cancel = true;
        rt_event_send(&work, EV_AUTO_LIGHT);
    }
    rt_hw_interrupt_enable(level);
    return accepted;
}
void wristflow_product_light_active(bool active)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (auto_active != active) {
        auto_active = active; ++auto_generation; auto_cancel = true;
        if (ready && daily_mode && (auto_requested || auto_cached.cleanup_pending)) rt_event_send(&work, EV_AUTO_LIGHT);
    }
    rt_hw_interrupt_enable(level);
}
wristflow_product_light_snapshot_t wristflow_product_light_snapshot(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wristflow_product_light_snapshot_t value = auto_cached;
    value.enabled = auto_requested; value.active = auto_requested && auto_active;
    value.fault = auto_fault;
    value.valid = value.valid && value.active && auto_cached_generation == auto_generation && !auto_cancel;
    rt_hw_interrupt_enable(level);
    if (value.valid && now_ms() - value.sampled_ms >= 5000U) value.valid = false;
    return value;
}

static void wrist_irq_signal(void)
{ if (ready) rt_event_send(&work, EV_WRIST_IRQ); }

void wristflow_product_wrist_enable(bool enabled)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (ready && daily_mode && wrist_requested != enabled) {
        wrist_requested = enabled;
        wrist_wake_pending = false;
        if (!enabled && wrist_runtime) wrist_cancel_requested = true;
        rt_event_send(&work, EV_WRIST_POLICY);
    }
    rt_hw_interrupt_enable(level);
}

bool wristflow_product_wrist_take_wake(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool wake = wrist_requested && wrist_wake_pending;
    wrist_wake_pending = false;
    rt_hw_interrupt_enable(level);
    return wake;
}
bool wristflow_product_wrist_suspended(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool value = ready && !wrist_requested && wrist_suspended_cached;
    rt_hw_interrupt_enable(level); return value;
}
bool wristflow_product_wrist_failed(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool value = wrist_failed_cached;
    rt_hw_interrupt_enable(level); return value;
}
wf_product_runtime_health_t wf_product_runtime_health(void)
{
    rt_base_t level=rt_hw_interrupt_disable();
    wf_product_runtime_health_t value={
        .imu_fault=cached.phase==WF_IMU_FAULT,
        .imu_known=cached.phase==WF_IMU_FAULT || (cached.phase==WF_IMU_RUNNING && cached.counter_valid),
        .wrist_fault=wrist_cached.phase==WF_IMU_FAULT,
        .wrist_known=wrist_cached.phase==WF_IMU_FAULT || wrist_cached.phase==WF_IMU_RUNNING,
        .retries=cached.poll_retries,.recoveries=cached.poll_recoveries};
    rt_hw_interrupt_enable(level);return value;
}

static uint32_t now_ms(void)
{ return (uint32_t)((uint64_t)rt_tick_get() * 1000U / RT_TICK_PER_SECOND); }
static uint32_t io_clock(void *context) { (void)context; return now_ms(); }
static bool io_cancelled(void *context) { (void)context; return cancel_requested; }
static bool wrist_cancelled(void *context)
{ (void)context; return wrist_cancel_requested || cancel_requested; }
static void wrist_delay(void *context, uint32_t ms)
{ (void)context; rt_thread_mdelay((rt_int32_t)ms); }
static int wrist_int1_read(void *context)
{ (void)context; return rt_pin_read(WF_BOARD_IMU_INT1_PIN); }
static bool wrist_int1_prepare(void)
{
    if (!rt_device_find("pin")) return false;
    /* Board V1.2 schematic: IMU INT1 -> PA31. Passive input only; this
     * diagnostic never attaches an IRQ/AON source or drives the line. */
    HAL_PIN_Set(WF_BOARD_IMU_INT1_PAD, WF_BOARD_IMU_INT1_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A);
    rt_pin_mode(WF_BOARD_IMU_INT1_PIN, PIN_MODE_INPUT);
    return true;
}
static void record_io_failure(bool write, uint8_t reg, size_t requested,
    size_t returned, uint32_t started)
{
    uint32_t failures = io_failure.failures + 1U;
    /* Keep the first failure in this worker turn, before cleanup can obscure
     * the original operation. Status only reads the published copy. */
    if (!io_failure_in_cycle) {
        io_failure = (imu_io_failure_t){.started_ms = started, .completed_ms = now_ms(),
            .requested = (uint32_t)requested, .returned = (uint32_t)returned,
            .address = address, .reg = reg, .write = write};
        io_failure_in_cycle = true;
    }
    io_failure.failures = failures;
}
static bool read_reg(void *context, uint8_t reg, uint8_t *data, size_t size)
{
    (void)context;
    uint32_t started = now_ms();
    size_t returned = rt_i2c_mem_read(bus, address, reg, 8, data, size);
    if (returned != size) record_io_failure(false, reg, size, returned, started);
    return returned == size;
}
static bool write_reg(void *context, uint8_t reg, uint8_t value)
{
    (void)context;
    uint32_t started = now_ms();
    size_t returned = rt_i2c_mem_write(bus, address, reg, 8, &value, 1);
    if (returned != 1) record_io_failure(true, reg, 1, returned, started);
    return returned == 1;
}
static bool light_read(void *context, uint8_t reg, uint8_t *value)
{ (void)context; return rt_i2c_mem_read(bus, 0x29, reg, 8, value, 1) == 1; }
static bool light_write(void *context, uint8_t reg, uint8_t value)
{ (void)context; return rt_i2c_mem_write(bus, 0x29, reg, 8, &value, 1) == 1; }
static bool light_cancelled(void *context)
{ (void)context; return light_cancel_requested || cancel_requested || (auto_owner && auto_cancel); }
static bool mag_read(void *context, uint8_t reg, uint8_t *data, size_t size)
{ (void)context; return rt_i2c_mem_read(bus, 0x30, reg, 8, data, size) == size; }
static bool mag_write(void *context, uint8_t reg, uint8_t value)
{ (void)context; return rt_i2c_mem_write(bus, 0x30, reg, 8, &value, 1) == 1; }
static bool mag_cancelled(void *context)
{ (void)context; return mag_cancel_requested || cancel_requested || (compass_owner && compass_cancel); }
static void gate(bool take)
{
#ifdef RT_USING_PM
    if (take && !hold) rt_pm_request(PM_SLEEP_MODE_IDLE);
    if (!take && hold) rt_pm_release(PM_SLEEP_MODE_IDLE);
#endif
    hold = take;
}
static void publish(void)
{
    bool active = device.snapshot.phase == WF_IMU_RUNNING;
    /* A failed stop keeps ownership/IDLE until an explicit successful stop. */
    bool unresolved = device.identified && !device.snapshot.stop_verified &&
        device.snapshot.phase == WF_IMU_FAULT;
    bool wrist_unresolved = wrist.changed && !wrist.snapshot.stop_verified;
    wristflow_wrist_irq_snapshot_t irq_state = wristflow_product_wrist_irq_snapshot();
    gate((active && !daily_mode) || unresolved ||
        (wrist.snapshot.phase == WF_IMU_RUNNING && !wrist.snapshot.continuous) ||
        (wrist_unresolved && wrist.snapshot.phase != WF_IMU_RUNNING) || (irq_state.owned && !irq_state.armed) ||
        light.snapshot.phase == WF_LIGHT_RUNNING || light.snapshot.owned ||
        mag.snapshot.phase == WF_MAG_RUNNING || mag.snapshot.owned);
    rt_base_t level = rt_hw_interrupt_disable();
    cached = device.snapshot;
    io_failure_cached = io_failure;
    wrist_cached = wrist.snapshot;
    light_cached = light.snapshot;
    mag_cached = mag.snapshot;
    compass_cached = compass_value;
    cprobe_cached = cprobe.snapshot;
    compass_cached_generation = compass_applied_generation;
    mag_busy = mag_pending || mag.snapshot.phase == WF_MAG_RUNNING || mag.snapshot.owned;
    auto_cached = auto_value;
    auto_cached_generation = auto_applied_generation;
    auto_cached.cleanup_pending = auto_owner && light.snapshot.owned && !auto_runtime;
    light_busy = light_pending || light.snapshot.phase == WF_LIGHT_RUNNING || light.snapshot.owned;
    wrist_failed_cached = wrist.snapshot.phase == WF_IMU_FAULT;
    wrist_suspended_cached = !wrist_runtime && !wrist.changed && !wrist_unresolved &&
        !irq_state.owned && !irq_state.armed && !wrist_failed_cached;
    wrist_busy = wrist_pending || wrist.snapshot.phase == WF_IMU_RUNNING || wrist_unresolved;
    if (daily_mode) {
        daily_cached = daily.snapshot;
        checkpoint_cached = checkpoint;
        daily_retry_pending = false;
    }
    occupied = active || unresolved || pending != CMD_NONE;
    rt_hw_interrupt_enable(level);
}

wristflow_steps_snapshot_t wristflow_product_steps_snapshot(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wristflow_steps_snapshot_t value = daily_cached;
    rt_hw_interrupt_enable(level);
    if (value.observation.native_source) {
        wristflow_steps_clock_t clock = daily_clock();
        if (!clock.valid || clock.monotonic_ms < value.observation.sampled_ms ||
            clock.monotonic_ms - value.observation.sampled_ms > WRISTFLOW_STEPS_MAX_GAP_MS ||
            clock.revision != value.observation.clock_revision ||
            ((uint64_t)clock.utc + 28800U) / 86400U != value.observation.local_day)
        {
            value.metric.total_valid = false;
            value.metric.hours_valid = 0;
        }
    }
    return value;
}

void wristflow_product_steps_screen(bool visible)
{
    rt_base_t level = rt_hw_interrupt_disable();
    daily_lit = visible;
    if (ready && daily_mode) rt_event_send(&work, EV_SCREEN);
    rt_hw_interrupt_enable(level);
}

void wristflow_product_steps_clock_changed(void)
{ if (ready && daily_mode) rt_event_send(&work, EV_SCREEN); }

static wristflow_steps_clock_t daily_clock(void)
{
    wristflow_alarm_clock_t clock = wristflow_product_services_time();
    return (wristflow_steps_clock_t){.monotonic_ms = clock.monotonic_ms,
        .utc = clock.utc, .revision = clock.revision, .valid = clock.valid};
}

static void wrist_frame_report(const char *stage, const wf_imu_wrist_frame_t *f)
{
    rt_kprintf("[imu-wrist-frame] stage=%s attempted=%u valid=0x%03x begin=%lu end=%lu\n",
        stage, f->attempted, f->valid, (unsigned long)f->started_ms, (unsigned long)f->completed_ms);
    rt_kprintf("[imu-wrist-regs] stage=%s bank=%02x who=%02x xl=%02x ctrl3=%02x ctrl10=%02x pulse=%02x tap=%02x\n",
        stage, f->bank, f->who, f->xl, f->ctrl3, f->ctrl10, f->pulse, f->tap);
    rt_kprintf("[imu-wrist-source] stage=%s status=%02x axes=%02x source=%02x ready=%u xyz_valid=%u\n",
        stage, f->status, f->axes, f->source, f->data_ready, f->xyz_valid);
    rt_kprintf("[imu-wrist-xyz] stage=%s raw=%02x,%02x,%02x,%02x,%02x,%02x x=%d y=%d z=%d; counts, not mg\n",
        stage, f->raw[0], f->raw[1], f->raw[2], f->raw[3], f->raw[4], f->raw[5],
        f->xyz[0], f->xyz[1], f->xyz[2]);
    rt_kprintf("[imu-wrist-pin] stage=%s ctrl4=%02x valid=%u pre=%u post=%u pre_ms=%lu post_ms=%lu; PA31 raw levels\n",
        stage, f->ctrl4, f->pin_valid, f->pin_before, f->pin_after,
        (unsigned long)f->pin_before_ms, (unsigned long)f->pin_after_ms);
    rt_kprintf("[imu-wrist-other-routes] stage=%s int1=%02x int2=%02x md1=%02x md2=%02x\n",
        stage, f->int1, f->int2, f->md1, f->md2);
}
static void wrist_report(bool frames)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wf_imu_wrist_snapshot_t s = wrist_cached;
    bool requested = wrist_requested;
    uint32_t wakes = wrist_wakes;
    rt_hw_interrupt_enable(level);
    wristflow_wrist_irq_snapshot_t irq_state = wristflow_product_wrist_irq_snapshot();
    rt_kprintf("[imu-wrist] phase=%u end=%u configured=%u source_valid=%u stop_verified=%u\n",
        s.phase, s.ended, s.configured, s.source_valid, s.stop_verified);
    rt_kprintf("[imu-wrist] mask=0x%02x latency=%u ths=%u source=0x%02x axes=0x%02x observations=%lu errors=%lu\n",
        s.mask, s.latency, s.threshold, s.source, s.axes,
        (unsigned long)s.observations, (unsigned long)s.io_errors);
    rt_kprintf("[imu-wrist] start=%lu duration=%lu sample=%lu; latched source observations, not gestures\n",
        (unsigned long)s.started_ms, (unsigned long)s.duration_ms, (unsigned long)s.sampled_ms);
    if (frames) {
        rt_kprintf("[imu-wrist-route] int1=%u; event is last accepted source bit0 frame\n", s.route_int1);
        rt_kprintf("[wrist-wake] requested=%u continuous=%u armed=%u owned=%u irqs=%lu wakes=%lu; software counts, not physical DEEP proof\n",
            requested, s.continuous, irq_state.armed, irq_state.owned,
            (unsigned long)irq_state.irqs, (unsigned long)wakes);
        wrist_frame_report("before", &s.before);
        wrist_frame_report("running", &s.running);
        wrist_frame_report("after", &s.after);
        wrist_frame_report("event", &s.event);
    }
}
static void wrist_stop(bool keep_steps)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wrist_wake_pending = false;
    rt_hw_interrupt_enable(level);
    bool irq_stopped = wristflow_product_wrist_irq_stop();
    if (wrist.changed && !prepare_bus()) {
        wrist.snapshot.phase = WF_IMU_FAULT;
        wrist.snapshot.ended = WF_IMU_IO_FAILURE;
        wrist.snapshot.source_valid = wrist.snapshot.configured = wrist.snapshot.stop_verified = false;
    } else (void)wf_imu_wrist_stop(&wrist, now_ms(), WF_IMU_USER_STOP, keep_steps);
    device.wrist_enabled = false;
    wrist_runtime = false;
    if (!irq_stopped) {
        wrist.snapshot.phase = WF_IMU_FAULT;
        wrist.snapshot.ended = WF_IMU_IO_FAILURE;
        wrist.snapshot.stop_verified = false;
    }
}
static void wrist_work(rt_uint32_t events)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool begin = wrist_pending;
    unsigned span = wrist_seconds;
    uint8_t mask = wrist_mask, latency = wrist_latency;
    bool route = wrist_route;
    bool requested = wrist_requested;
    wrist_pending = false;
    rt_hw_interrupt_enable(level);
    if (events & EV_STOP) return; /* Shared shutdown was handled first. */
    if (requested && (events & EV_WRIST_POLICY) && !wrist_runtime && wrist.snapshot.phase == WF_IMU_RUNNING)
        wrist_stop(device.snapshot.phase == WF_IMU_RUNNING);
    if ((events & EV_WRIST_STOP) || (!requested && wrist_runtime) ||
        ((events & EV_WRIST_POLICY) && !requested)) {
        wrist_stop(device.snapshot.phase == WF_IMU_RUNNING);
        wrist_cancel_requested = false;
        /* A prior uncertain wrist transaction faults the shared device. Explicit
         * cleanup may stop it safely; only wf_steps retry restarts its baseline. */
        if (!wrist.changed && device.snapshot.phase == WF_IMU_FAULT && !device.snapshot.stop_verified)
            (void)wf_imu_pedometer_stop(&device, now_ms(), WF_IMU_IO_FAILURE);
    } else if (requested && !wrist_runtime && !wrist.changed &&
        wrist.snapshot.phase != WF_IMU_FAULT && device.snapshot.phase == WF_IMU_RUNNING) {
        wrist_cancel_requested = false;
        bool ok = prepare_bus() && wristflow_product_wrist_irq_start(wrist_irq_signal);
        if (ok) ok = wf_imu_wrist_wake_begin(&wrist, 0x40, 15);
        if (ok) {
            wrist_runtime = true;
            /* A high latched before IRQ enable cannot produce another edge. */
            if (wrist_int1_read(NULL) == 1) rt_event_send(&work, EV_WRIST_IRQ);
        } else {
            wrist_stop(true);
            wrist.snapshot.phase = WF_IMU_FAULT;
            wrist.snapshot.ended = WF_IMU_IO_FAILURE;
        }
        rt_kprintf("[wrist-wake] enable=%u; native xneg600ms/30deg\n", ok);
    } else if (begin && !requested && device.snapshot.phase == WF_IMU_RUNNING) {
        bool ok = prepare_bus() && (!route || wrist_int1_prepare());
        if (ok) ok = route ? wf_imu_wrist_route_begin(&wrist, span * 1000U, mask, latency) :
            wf_imu_wrist_begin(&wrist, span * 1000U, mask, latency);
        rt_kprintf("[imu-wrist] accepted=%u\n", ok);
    } else if (wrist.snapshot.phase == WF_IMU_RUNNING) {
        if (device.snapshot.phase != WF_IMU_RUNNING) wrist_stop(false);
        else if (prepare_bus()) {
            uint32_t observed = wrist.snapshot.observations;
            wf_imu_wrist_poll(&wrist, now_ms());
            if (wrist_runtime && wrist.snapshot.phase == WF_IMU_RUNNING &&
                wrist.snapshot.observations != observed && wrist.snapshot.event.pin_after == 0) {
                rt_base_t wake_level = rt_hw_interrupt_disable();
                if (wrist_requested && !wrist_cancel_requested && !cancel_requested) {
                    wrist_wake_pending = true;
                    ++wrist_wakes;
                    wristflow_product_event_send(WF_EVENT_WRIST);
                }
                rt_hw_interrupt_enable(wake_level);
            }
        }
        else {
            wrist.snapshot.phase = WF_IMU_FAULT;
            wrist.snapshot.ended = WF_IMU_IO_FAILURE;
            wrist.snapshot.source_valid = wrist.snapshot.configured = wrist.snapshot.stop_verified = false;
        }
    }
    if (wrist_runtime && wrist.snapshot.phase != WF_IMU_RUNNING) {
        bool fault = wrist.snapshot.phase == WF_IMU_FAULT;
        wrist_stop(device.snapshot.phase == WF_IMU_RUNNING);
        if (fault) {
            wrist.snapshot.phase = WF_IMU_FAULT;
            wrist.snapshot.ended = WF_IMU_IO_FAILURE;
        }
    }
    /* Latched high after a successful clear is unsafe to leave armed: retain a
     * visible fault instead of a tight retry loop or an unverified wake. */
    if (wrist_runtime && wrist.snapshot.running.attempted && wrist.snapshot.running.pin_after) {
        wrist_stop(true);
        wrist.snapshot.phase = WF_IMU_FAULT;
        wrist.snapshot.ended = WF_IMU_IO_FAILURE;
    }
    device.wrist_enabled = wrist.snapshot.phase == WF_IMU_RUNNING && wrist.snapshot.configured;
    if (wrist.changed && !wrist.snapshot.stop_verified && wrist.snapshot.phase == WF_IMU_FAULT) {
        device.snapshot.phase = WF_IMU_FAULT;
        device.snapshot.counter_valid = device.snapshot.stop_verified = false;
    }
}
#ifdef WF_POWER_DIAG_PAIRED
enum { FIFO_CTRL2 = 0x07, FIFO_CTRL3, FIFO_CTRL4, FIFO_CTRL5,
       IMU_CTRL6 = 0x15, FIFO_STATUS1 = 0x3a };
static const uint8_t compare_imu_regs[] = {IMU_CTRL6, FIFO_CTRL2, FIFO_CTRL3, FIFO_CTRL4, FIFO_CTRL5};

static bool compare_imu_write(uint8_t reg, uint8_t value)
{
    uint8_t actual;
    return write_reg(NULL, reg, value) && read_reg(NULL, reg, &actual, 1) && actual == value;
}

static bool compare_imu_restore(void)
{
    /* Stop sampling before changing the FIFO layout. Attempt every restore. */
    bool ok = compare_imu_write(FIFO_CTRL5, saved_imu[4]);
    for (unsigned i = 0; i < 4; ++i)
        ok = compare_imu_write(compare_imu_regs[i], saved_imu[i]) && ok;
    return ok;
}

static bool compare_imu_start(void)
{
    uint8_t bank;
    if (!read_reg(NULL, 0x01, &bank, 1) || bank != 0) return false;
    for (unsigned i = 0; i < sizeof compare_imu_regs; ++i)
        if (!read_reg(NULL, compare_imu_regs[i], &saved_imu[i], 1)) return false;
    if (saved_imu[4] != 0 || (saved_imu[0] & 0x10U)) return false;
    /* ST AN5130 table 53: FIFO_CTRL3[2:0] selects accelerometer decimation,
     * [5:3] selects gyro. Keep gyro out and buffer one XL sample per 32. */
    const uint8_t values[] = {saved_imu[0] | 0x10U, 0, 7U, 0, (2U << 3) | 6U};
    for (unsigned i = 0; i < sizeof compare_imu_regs; ++i) {
        if (!compare_imu_write(compare_imu_regs[i], values[i])) {
            (void)compare_imu_restore();
            return false;
        }
    }
    compare_fifo_words = 0;
    return true;
}

static bool compare_apply(wf_power_mode_t mode)
{
    if (mode == WF_POWER_MAG_STANDBY) {
        uint8_t id;
        if (!mag_read(NULL, 0x39, &id, 1) || id != 0x10) return false;
        /* Reuse the production owner’s device-local reset and OTP check.
         * Keep its application snapshot independent of this experiment. */
        wf_mmc5603_t standby = mag;
        standby.snapshot.owned = true;
        return wf_mmc5603_stop(&standby, WF_MAG_CANCELLED);
    }
    if (mode == WF_POWER_LIGHT_STANDBY) {
        uint8_t part, manufacturer, control;
        return light_read(NULL, 0x86, &part) && part == 0xa0U &&
            light_read(NULL, 0x87, &manufacturer) && manufacturer == 0x05U &&
            light_read(NULL, 0x80, &saved_light_control) && !(saved_light_control & 3U) &&
            light_write(NULL, 0x80, saved_light_control & ~3U) &&
            light_read(NULL, 0x80, &control) && control == saved_light_control;
    }
    if (mode == WF_POWER_IMU_FIFO) return compare_imu_start();
    if (compare_active == WF_POWER_IMU_FIFO) {
        uint8_t status[2];
        const bool valid = read_reg(NULL, FIFO_STATUS1, status, sizeof status);
        if (valid) compare_fifo_words = status[0] | (unsigned)(status[1] & 7U) << 8;
        return compare_imu_restore() && valid && compare_fifo_words != 0;
    }
    return true; /* The idle magnetometer and standby ALS need no restart. */
}

static void compare_work(void)
{
    wf_power_mode_t mode = compare_requested;
    bool ok = device.snapshot.phase == WF_IMU_RUNNING && prepare_bus() && compare_apply(mode);
    if (ok) compare_active = mode;
    compare_status = ok ? WF_POWER_APPLIED : WF_POWER_FAILED;
    rt_kprintf("[power-compare] mode=%u applied=%u fifo_words=%u\n", mode, ok, compare_fifo_words);
}
#endif

static bool start_daily_pedometer(void)
{
    bool prepared = !light.snapshot.owned && !mag.snapshot.owned && prepare_bus();
    if (prepared && device.identified && device.snapshot.phase == WF_IMU_FAULT)
        prepared = wf_imu_pedometer_stop(&device, now_ms(), WF_IMU_USER_STOP);
    return prepared && !wrist.changed && !wristflow_product_wrist_irq_snapshot().owned &&
        probe() && wf_imu_pedometer_begin_continuous(&device);
}

static void daily_work(rt_uint32_t events)
{
    gate(true);
    if (events & (EV_STOP | EV_DAILY_START)) { light_work(events); mag_work(events); }
    wf_imu_wrist_snapshot_t before_wrist = wrist.snapshot;
    if (events & (EV_STOP | EV_DAILY_START)) {
        if (wrist.changed || wrist.snapshot.phase == WF_IMU_RUNNING ||
            wristflow_product_wrist_irq_snapshot().owned) wrist_stop(false);
        wrist_cancel_requested = false;
    }
    bool boot_seed = handoff_restart && (events & EV_DAILY_START);
    if (boot_seed) handoff_restart = false;
    bool initial_start = !checkpoint_initialized;
    if (initial_start) {
        checkpoint_enabled = wristflow_product_services_storage_ready();
        boot_seed = checkpoint_enabled && wristflow_steps_store_restore(&checkpoint,
            wristflow_product_services_steps_read, NULL);
        checkpoint_initialized = true;
        rt_kprintf("[steps-store] available=%u restore=%u day=%lu total=%lu generation=%lu\n",
            checkpoint_enabled, boot_seed, (unsigned long)checkpoint.saved.local_day,
            (unsigned long)checkpoint.saved.total, (unsigned long)checkpoint.generation);
    }
    if (events & EV_STOP) {
        if (device.identified && (!prepare_bus() ||
            !wf_imu_pedometer_stop(&device, now_ms(), WF_IMU_USER_STOP))) {
            device.snapshot.phase = WF_IMU_FAULT;
            device.snapshot.stop_verified = false;
        }
        wristflow_daily_steps_invalidate(&daily);
        cancel_requested = false;
    } else if (events & EV_DAILY_START) {
        /* A new session uses a fresh native baseline. The boot retry happens
         * before any observation and uses the same verified stop and setup. */
        uint32_t version = daily.snapshot.observation.version;
        wristflow_daily_steps_init(&daily);
        daily.snapshot.observation.version = version;
        if (boot_seed) (void)wristflow_daily_steps_seed(&daily, &checkpoint.saved);
        uint32_t failures = io_failure.failures;
        bool ok = start_daily_pedometer();
        if (!ok && initial_start && io_failure.failures != failures && !cancel_requested) {
            rt_thread_mdelay(20);
            if (!cancel_requested) {
                ok = start_daily_pedometer();
                rt_kprintf("[imu-start] retry=1 recovered=%u\n", ok);
            }
        }
        if (!ok) wristflow_daily_steps_invalidate(&daily);
    } else if (device.snapshot.phase == WF_IMU_RUNNING) {
        if (prepare_bus()) wf_imu_pedometer_poll(&device, now_ms());
        else {
            device.snapshot.phase = WF_IMU_FAULT;
            device.snapshot.counter_valid = device.snapshot.stop_verified = false;
        }
    }
    wrist_work(events);
#ifdef WF_POWER_DIAG_PAIRED
    if (events & EV_POWER_COMPARE) compare_work();
#endif
    if (device.snapshot.phase == WF_IMU_RUNNING && device.snapshot.counter_valid) {
        if (!wristflow_daily_steps_observe(&daily, device.snapshot.steps, daily_clock()))
            (void)wf_imu_pedometer_stop(&device, now_ms(), WF_IMU_IO_FAILURE);
    } else if (daily.snapshot.metric.total_valid) wristflow_daily_steps_invalidate(&daily);
    if (device.snapshot.phase != WF_IMU_RUNNING &&
        (wrist.snapshot.phase == WF_IMU_RUNNING || wristflow_product_wrist_irq_snapshot().owned))
        wrist_stop(false);
    if (checkpoint_enabled) {
        uint64_t now = daily_clock().monotonic_ms;
        wristflow_steps_store_offer(&checkpoint, &daily.snapshot, now);
        if (events & EV_SAVE) wristflow_steps_store_flush(&checkpoint, now);
    }
    if (!(events & EV_STOP)) {
        if (boot_seed && handoff_auto_light) {
            rt_base_t level = rt_hw_interrupt_disable();
            auto_requested = auto_retry = true;
            handoff_auto_light = false;
            rt_hw_interrupt_enable(level);
        }
        light_work(events & ~EV_DAILY_START);
        mag_work(events & ~EV_DAILY_START);
    }
    publish(); /* Releases this owner's IDLE unless stopping remains unconfirmed. */
    if (wrist.snapshot.phase != before_wrist.phase || wrist.snapshot.observations != before_wrist.observations ||
        (events & (EV_WRIST | EV_WRIST_STOP | EV_WRIST_POLICY | EV_WRIST_IRQ))) wrist_report(false);
    if (checkpoint_enabled) {
        uint64_t now = daily_clock().monotonic_ms;
        if (wristflow_steps_store_wait(&checkpoint, now) == 0) {
            gate(true); /* Flash never runs under the snapshot critical section. */
            (void)wristflow_steps_store_process(&checkpoint, now,
                wristflow_product_services_steps_read, wristflow_product_services_steps_write, NULL);
            rt_kprintf("[steps-store] verified=%u dirty=%u failed=%u attempts=%u day=%lu total=%lu generation=%lu\n",
                checkpoint.saved_valid, checkpoint.dirty, checkpoint.failed, checkpoint.attempts,
                (unsigned long)checkpoint.saved.local_day, (unsigned long)checkpoint.saved.total,
                (unsigned long)checkpoint.generation);
            publish();
        }
    }
}
static bool prepare_bus(void)
{
    bus = rt_i2c_bus_device_find(WF_BOARD_SENSOR_I2C_NAME);
    if (!bus) {
        rt_kprintf("[imu-steps] bus i2c3 unavailable\n");
        return false;
    }
    HAL_PIN_Set(WF_BOARD_SENSOR_SDA_PAD, WF_BOARD_SENSOR_SDA_MUX, PIN_PULLUP, WF_BOARD_GPIO_PORT_A);
    HAL_PIN_Set(WF_BOARD_SENSOR_SCL_PAD, WF_BOARD_SENSOR_SCL_MUX, PIN_PULLUP, WF_BOARD_GPIO_PORT_A);
    /* Shared LTR/MMC/IMU supply: enable for I/O, never power-cycle on exit. */
    BSP_GPIO_Set(WF_BOARD_SENSOR_EN_NUMBER, 1, WF_BOARD_GPIO_PORT_A);
    rt_thread_mdelay(10);
    struct rt_i2c_configuration config = {0, 0, 50, 100000};
    int result = rt_i2c_configure(bus, &config);
    if (result != RT_EOK) rt_kprintf("[imu-steps] bus configure failed=%d\n", result);
    return result == RT_EOK;
}
static bool probe(void)
{
    if (!prepare_bus()) return false;
    unsigned found = 0;
    uint8_t selected = 0;
    for (uint8_t candidate = 0x6a; candidate <= 0x6b; ++candidate) {
        uint8_t who = 0;
        bool match = rt_i2c_mem_read(bus, candidate, 0x0f, 8, &who, 1) == 1 && who == 0x6a;
        rt_kprintf("[imu-steps] probe addr=0x%02x who=0x%02x match=%u\n", candidate, who, match);
        if (match) { ++found; selected = candidate; }
    }
    if (found != 1) {
        device.identified = false;
        device.snapshot.phase = WF_IMU_UNPROBED;
        device.snapshot.counter_valid = device.snapshot.stop_verified = false;
        return false;
    }
    address = selected;
    return wf_imu_pedometer_probe(&device);
}
static void light_report(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wf_ltr303_snapshot_t s = light_cached;
    bool queued = light_pending;
    rt_hw_interrupt_enable(level);
    rt_kprintf("[light] session=%lu phase=%u end=%u queued=%u owned=%u restored=%u errors=%lu\n",
        (unsigned long)s.session, s.phase, s.ended, queued, s.owned, s.restored, (unsigned long)s.io_errors);
    rt_kprintf("[light-config] id_valid=%u part=%02x manufacturer=%02x before_valid=%u ctrl=%02x rate=%02x\n",
        s.identity_valid, s.part, s.manufacturer, s.before_valid, s.before_ctrl, s.before_rate);
    rt_kprintf("[light-config] entered_valid=%u ctrl=%02x rate=%02x after_valid=%u ctrl=%02x rate=%02x\n",
        s.entered_valid, s.entered_ctrl, s.entered_rate, s.after_valid, s.after_ctrl, s.after_rate);
    rt_kprintf("[light-sample] session=%lu seq=%lu ms=%lu age=%lu status=%02x ch0=%u ch1=%u valid=%u saturated=%u; raw counts, not lux\n",
        (unsigned long)s.session, (unsigned long)s.samples, (unsigned long)s.sampled_ms,
        (unsigned long)(s.samples ? now_ms() - s.sampled_ms : 0), s.status, s.ch0, s.ch1, s.sample_valid, s.saturated);
    rt_kprintf("[light-time] start=%lu duration=%lu not_ready=%lu; 1x/100ms integration/500ms repeat, raw channels\n",
        (unsigned long)s.started_ms, (unsigned long)s.duration_ms, (unsigned long)s.not_ready);
    wristflow_product_light_snapshot_t a = wristflow_product_light_snapshot();
    rt_kprintf("[auto-light] enabled=%u active=%u valid=%u fault=%u cleanup=%u brightness=%u mlux=%lu ms=%lu session=%lu seq=%lu; uncalibrated\n",
        a.enabled, a.active, a.valid, a.fault, a.cleanup_pending, a.brightness,
        (unsigned long)a.millilux, (unsigned long)a.sampled_ms, (unsigned long)a.session, (unsigned long)a.sequence);
}
static bool auto_stop(void)
{
    auto_value.valid = false;
    if (light.snapshot.phase == WF_LIGHT_RUNNING || light.snapshot.owned) {
        if (!light.snapshot.owned || prepare_bus()) (void)wf_ltr303_stop(&light, WF_LIGHT_CANCELLED);
        else wf_ltr303_bus_fault(&light);
    }
    auto_runtime = false;
    auto_owner = light.snapshot.owned;
    return !auto_owner;
}
static void auto_fail(uint32_t generation)
{
    auto_value.valid = false;
    rt_base_t level = rt_hw_interrupt_disable();
    if (auto_generation == generation) {
        auto_requested = false; auto_fault = true; auto_cancel = true; ++auto_generation;
    }
    rt_hw_interrupt_enable(level);
    rt_kprintf("[auto-light] fault; manual fallback, explicit retry required\n");
}
static void auto_light_work(rt_uint32_t events)
{
    rt_base_t level = rt_hw_interrupt_disable();
    uint32_t generation = auto_generation;
    bool enabled = auto_requested, active = auto_active, retry = auto_retry;
    auto_retry = false;
    rt_hw_interrupt_enable(level);
    bool stop = events & (EV_STOP | EV_DAILY_START | EV_LIGHT_STOP);
    if (stop && (auto_runtime || auto_owner || (events & (EV_STOP | EV_LIGHT_STOP)))) {
        rt_base_t lock = rt_hw_interrupt_disable();
        auto_requested = false; auto_cancel = true; ++auto_generation;
        rt_hw_interrupt_enable(lock);
        (void)auto_stop();
        light_cancel_requested = false;
        return;
    }
    if (events & EV_DAILY_START) return; /* New daily owner is not prepared yet. */
    if (auto_runtime && (!enabled || !active || generation != auto_applied_generation)) {
        if (!auto_stop()) { auto_fail(generation); return; }
    }
    if (!enabled || !active) {
        auto_value.valid = false;
        if (auto_owner && retry && !auto_stop()) auto_fail(generation);
        return;
    }
    if (!auto_runtime) {
        /* Failed cleanup is only retried by a user command, never by a timer
         * or an OFF/ACTIVE transition. Never steal a diagnostic ALS owner. */
        if (auto_owner && (!retry || !auto_stop())) { auto_fail(generation); return; }
        if (light.snapshot.phase == WF_LIGHT_RUNNING || light.snapshot.owned ||
            device.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.phase == WF_IMU_FAULT ||
            (wrist.snapshot.phase == WF_IMU_RUNNING && !wrist.snapshot.continuous)) {
            auto_fail(generation); return;
        }
        auto_applied_generation = generation;
        auto_started_ms = now_ms(); auto_sequence = 0;
        auto_filter = (wf_auto_brightness_t){0}; auto_value = (wristflow_product_light_snapshot_t){0};
        rt_base_t lock = rt_hw_interrupt_disable();
        if (auto_generation == generation) auto_cancel = false;
        rt_hw_interrupt_enable(lock);
        auto_owner = auto_runtime = wf_ltr303_begin_continuous(&light, auto_started_ms);
        if (!auto_runtime) { auto_fail(generation); return; }
    }
    if (device.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.phase == WF_IMU_FAULT) {
        (void)auto_stop(); auto_fail(generation); return;
    }
    if (wf_ltr303_wait_ms(&light, now_ms()) == 0 || auto_cancel) {
        if (!light.snapshot.owned && auto_cancel) wf_ltr303_poll(&light);
        else if (prepare_bus()) wf_ltr303_poll(&light);
        else wf_ltr303_bus_fault(&light);
    }
    /* Recheck the generation after I/O. A cancelled old frame must never be
     * published as the result of a newer enable/ACTIVE request. */
    rt_base_t lock = rt_hw_interrupt_disable();
    bool current = auto_generation == generation;
    rt_hw_interrupt_enable(lock);
    if (!current) {
        if (light.snapshot.phase == WF_LIGHT_RUNNING) (void)auto_stop();
        else {
            auto_value.valid = false;
            auto_runtime = false; auto_owner = light.snapshot.owned;
        }
        if (light.snapshot.phase == WF_LIGHT_FAULT || auto_owner) {
            /* poll may already have attempted cancellation/restore. Never
             * repeat that uncertain transaction on this generation change. */
            rt_base_t state = rt_hw_interrupt_disable();
            uint32_t failed_generation = auto_generation;
            auto_retry = false;
            rt_hw_interrupt_enable(state);
            auto_fail(failed_generation);
        }
        return;
    }
    if (light.snapshot.phase != WF_LIGHT_RUNNING) {
        /* poll already attempted restoration once. Keep unresolved ownership
         * and IDLE; don't hide the failure by retrying in the same cycle. */
        auto_runtime = false; auto_owner = light.snapshot.owned;
        auto_fail(generation); return;
    }
    if (light.snapshot.samples != auto_sequence) {
        auto_sequence = light.snapshot.samples;
        uint32_t mlux;
        if (light.snapshot.sample_valid && wf_light_millilux(light.snapshot.ch0, light.snapshot.ch1, &mlux)) {
            auto_value = (wristflow_product_light_snapshot_t){.valid=true,
                .brightness=wf_auto_brightness_observe(&auto_filter, mlux), .millilux=mlux,
                .sampled_ms=light.snapshot.sampled_ms, .session=light.snapshot.session, .sequence=auto_sequence};
        }
    }
    uint32_t last = auto_value.valid ? auto_value.sampled_ms : auto_started_ms;
    if (now_ms() - last >= 5000U) {
        (void)auto_stop(); auto_fail(generation);
    }
}
static void light_work(rt_uint32_t events)
{
    if (auto_requested || auto_runtime || auto_owner) { auto_light_work(events); return; }
    rt_base_t level = rt_hw_interrupt_disable();
    bool begin = light_pending;
    unsigned span = light_seconds;
    light_pending = false;
    rt_hw_interrupt_enable(level);
    wf_ltr303_snapshot_t before = light.snapshot;
    bool stopping = (events & (EV_STOP | EV_DAILY_START | EV_LIGHT_STOP)) || light_cancel_requested;
    if (stopping && (light.snapshot.phase == WF_LIGHT_RUNNING || light.snapshot.owned ||
        begin || light_cancel_requested || (events & EV_LIGHT_STOP))) {
        if (!light.snapshot.owned || prepare_bus()) (void)wf_ltr303_stop(&light, WF_LIGHT_CANCELLED);
        else wf_ltr303_bus_fault(&light);
        light_cancel_requested = false;
    } else if (!stopping && begin) {
        /* One I2C3 owner. A finite wrist diagnostic and LTR diagnostic never
         * overlap; the persistent IRQ-driven wrist preference is preserved. */
        bool available = device.snapshot.phase == WF_IMU_RUNNING && !cancel_requested &&
            wrist.snapshot.phase != WF_IMU_FAULT &&
            (wrist.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.continuous);
        uint32_t started = now_ms();
        if (available) {
            bool prepared = prepare_bus();
            if (wf_ltr303_begin(&light, started, span * 1000U) && !prepared) wf_ltr303_bus_fault(&light);
        }
        rt_kprintf("[light] accepted=%u\n", light.snapshot.phase == WF_LIGHT_RUNNING);
    } else if (light.snapshot.phase == WF_LIGHT_RUNNING) {
        if (device.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.phase == WF_IMU_FAULT) {
            if (!light.snapshot.owned || prepare_bus()) (void)wf_ltr303_stop(&light, WF_LIGHT_IO_FAILURE);
            else wf_ltr303_bus_fault(&light);
        } else if (light_cancelled(NULL) || wf_ltr303_wait_ms(&light, now_ms()) == 0) {
            if (!light.snapshot.owned && (light_cancelled(NULL) ||
                now_ms() - light.snapshot.started_ms >= light.snapshot.duration_ms)) wf_ltr303_poll(&light);
            else if (prepare_bus()) wf_ltr303_poll(&light);
            else wf_ltr303_bus_fault(&light);
        }
    }
    if (light.snapshot.samples != before.samples) {
        wf_ltr303_snapshot_t *s = &light.snapshot;
        rt_kprintf("[light-data] session=%lu seq=%lu ms=%lu status=%02x ch0=%u ch1=%u valid=%u saturated=%u\n",
            (unsigned long)s->session, (unsigned long)s->samples, (unsigned long)s->sampled_ms,
            s->status, s->ch0, s->ch1, s->sample_valid, s->saturated);
    }
    if (light.snapshot.phase != before.phase || (events & EV_LIGHT_STOP)) {
        rt_kprintf("[light-state] session=%lu phase=%u end=%u owned=%u restored=%u errors=%lu\n",
            (unsigned long)light.snapshot.session, light.snapshot.phase, light.snapshot.ended,
            light.snapshot.owned, light.snapshot.restored, (unsigned long)light.snapshot.io_errors);
    }
}
static void mag_trace_report(const wf_mmc5603_snapshot_t *s)
{
    rt_kprintf("[mag-mode] session=%lu selftest_only=%u threshold=%s experimental=%u\n",
        (unsigned long)s->session, s->selftest_only,
        s->threshold_mode == WF_MAG_THRESHOLD_RAW80 ? "raw80" : "encoded",
        s->threshold_mode == WF_MAG_THRESHOLD_ENCODED_EXPERIMENTAL);
    rt_kprintf("[mag-selftest-time] session=%lu trace=%02x reset=%02x@%lu command=%lu ack=%lu polls=%lu\n",
        (unsigned long)s->session, s->selftest_trace, s->reset_status, (unsigned long)s->reset_observed_ms,
        (unsigned long)s->selftest_command_ms, (unsigned long)s->selftest_ack_ms, (unsigned long)s->selftest_polls);
    rt_kprintf("[mag-selftest-state] session=%lu observed=%02x@%lu post=%02x@%lu data_ms=%lu; software observation\n",
        (unsigned long)s->session, s->selftest_status, (unsigned long)s->selftest_status_ms,
        s->selftest_post_status, (unsigned long)s->selftest_post_ms, (unsigned long)s->selftest_data_ms);
    rt_kprintf("[mag-selftest-raw] session=%lu trace=%02x bytes=%02x/%02x/%02x/%02x/%02x/%02x/%02x/%02x/%02x; response only\n",
        (unsigned long)s->session, s->selftest_trace,
        s->selftest_raw[0], s->selftest_raw[1], s->selftest_raw[2], s->selftest_raw[3], s->selftest_raw[4],
        s->selftest_raw[5], s->selftest_raw[6], s->selftest_raw[7], s->selftest_raw[8]);
}
static long cprobe_scaled(float value, float scale)
{
    double v=(double)value*scale;
    if (!isfinite(v) || v>INT32_MAX || v<INT32_MIN) return 0;
    return (long)(v<0 ? v-.5 : v+.5);
}
static void cprobe_report(const wf_compass_probe_snapshot_t *s)
{
    rt_kprintf("[cp-state] id=%lu gen=%lu active=%u algo=%u frozen=%u end=%u frames=%lu drop=%lu\n",
        (unsigned long)s->session,(unsigned long)s->generation,s->active,s->algorithm,s->frozen,s->ended,
        (unsigned long)s->frames,(unsigned long)s->rejected);
    rt_kprintf("[cp-window] id=%lu start=%lu duration=%lu\n", (unsigned long)s->session,
        (unsigned long)s->started_ms,(unsigned long)s->duration_ms);
    rt_kprintf("[cp-map] id=%lu a=%d/%d/%d m=%d/%d/%d verified=0; experimental axis hypothesis\n",
        (unsigned long)s->session,s->acc_axes[0],s->acc_axes[1],s->acc_axes[2],
        s->mag_axes[0],s->mag_axes[1],s->mag_axes[2]);
    const wf_compass_probe_frame_t *f=&s->frame;
    rt_kprintf("[cp-time] id=%lu seq=%lu mag=%lu begin=%lu end=%lu src=%u mask=%u\n",
        (unsigned long)s->session,(unsigned long)s->frames,(unsigned long)f->mag_ms,
        (unsigned long)f->acc_begin_ms,(unsigned long)f->acc_end_ms,f->source,f->transfers);
    rt_kprintf("[cp-raw] id=%lu seq=%lu a=%d/%d/%d m=%ld/%ld/%ld\n",
        (unsigned long)s->session,(unsigned long)s->frames,f->acceleration[0],f->acceleration[1],f->acceleration[2],
        (long)f->magnetic[0],(long)f->magnetic[1],(long)f->magnetic[2]);
    rt_kprintf("[cp-quality] id=%lu seq=%lu bank=%02x xl=%02x ctrl3=%02x status=%02x accuracy=%d saturation=%d\n",
        (unsigned long)s->session,(unsigned long)s->frames,f->bank,f->xl,f->ctrl3,f->status,s->accuracy,s->saturation);
    rt_kprintf("[cp-field] id=%lu seq=%lu corrected_uG=%ld/%ld/%ld valid=%u\n",
        (unsigned long)s->session,(unsigned long)s->frames,cprobe_scaled(s->corrected_gauss[0],1e6f),
        cprobe_scaled(s->corrected_gauss[1],1e6f),cprobe_scaled(s->corrected_gauss[2],1e6f),s->output_valid);
    rt_kprintf("[cp-angle] id=%lu seq=%lu vendor_mdeg=%ld front_mdeg=%ld output=%u projected=%u\n",
        (unsigned long)s->session,(unsigned long)s->frames,cprobe_scaled(s->orientation[0],1000),
        cprobe_scaled(s->projected_degrees,1000),s->output_valid,s->projected_valid);
    rt_kprintf("[cp-param] id=%lu updates=%lu valid=%u uG=%ld/%ld/%ld/%ld; RAM only\n",
        (unsigned long)s->session,(unsigned long)s->updates,s->parameters_valid,
        cprobe_scaled(s->parameters[0],1e6f),cprobe_scaled(s->parameters[1],1e6f),
        cprobe_scaled(s->parameters[2],1e6f),cprobe_scaled(s->parameters[3],1e6f));
}
static bool cprobe_current(void)
{
    rt_base_t level=rt_hw_interrupt_disable();
    bool current=cprobe.snapshot.active && compass_requested && !compass_cancel &&
        !cancel_requested && !mag_cancel_requested && !cprobe_stop_requested &&
        cprobe.snapshot.generation==compass_generation &&
        now_ms()-cprobe.snapshot.started_ms<cprobe.snapshot.duration_ms;
    rt_hw_interrupt_enable(level);
    return current;
}
static void cprobe_control(rt_uint32_t events)
{
    rt_base_t level=rt_hw_interrupt_disable();
    bool begin=cprobe_pending, algorithm=cprobe_algorithm;
    bool stop=cprobe_stop_requested, freeze=cprobe_freeze_requested;
    bool eligible=compass_requested && !compass_cancel && !cancel_requested && !mag_cancel_requested;
    uint32_t generation=compass_generation, requested_generation=cprobe_generation;
    unsigned span=cprobe_seconds;
    int8_t a[3],m[3]; memcpy(a,cprobe_acc_axes,3); memcpy(m,cprobe_mag_axes,3);
    cprobe_pending=cprobe_stop_requested=cprobe_freeze_requested=false;
    rt_hw_interrupt_enable(level);
    bool was_active=cprobe.snapshot.active;
    if (stop || !eligible || cprobe.snapshot.generation!=generation ||
        (events&(EV_STOP|EV_DAILY_START|EV_MAG_STOP)))
        wf_compass_probe_stop(&cprobe,WF_PROBE_CANCELLED);
    if (device.snapshot.phase!=WF_IMU_RUNNING || mag.snapshot.phase!=WF_MAG_RUNNING || compass_fault)
        wf_compass_probe_stop(&cprobe,WF_PROBE_IO);
    wf_compass_probe_tick(&cprobe,now_ms());
    if (begin) {
        bool accepted=!stop && eligible && requested_generation==generation && compass_owner &&
            !compass_fault && device.snapshot.phase==WF_IMU_RUNNING && mag.snapshot.phase==WF_MAG_RUNNING &&
            !(events&(EV_STOP|EV_DAILY_START|EV_MAG_STOP)) &&
            wf_compass_probe_begin(&cprobe,generation,now_ms(),span,algorithm,a,m);
        wf_compass_probe_tick(&cprobe,now_ms());
        if (!cprobe_current()) wf_compass_probe_stop(&cprobe,WF_PROBE_CANCELLED);
        rt_kprintf("[cp-command] start=%u id=%lu\n",accepted && cprobe.snapshot.active,(unsigned long)cprobe.snapshot.session);
    }
    if (freeze) {
        bool accepted=cprobe_current() && wf_compass_probe_freeze(&cprobe);
        wf_compass_probe_tick(&cprobe,now_ms());
        rt_kprintf("[cp-command] freeze=%u\n",accepted && cprobe.snapshot.active);
    }
    if (begin || freeze || stop || (was_active && !cprobe.snapshot.active)) cprobe_report(&cprobe.snapshot);
}
static void cprobe_capture(const wf_mmc5603_snapshot_t *mag_sample)
{
    if (!cprobe_current()) return;
    wf_compass_probe_tick(&cprobe,now_ms());
    if (!cprobe.snapshot.active) { cprobe_report(&cprobe.snapshot); return; }
    wf_compass_probe_frame_t frame={.mag_ms=mag_sample->sampled_ms,
        .magnetic={mag_sample->x,mag_sample->y,mag_sample->z}};
    /* Reuse a genuinely fresh frame already read by the wrist owner. Reading
     * another XYZ would otherwise see XLDA cleared by that legitimate read.
     * The probe never requests wrist capture or reads its source registers. */
    const wf_imu_wrist_frame_t *w=&wrist.snapshot.running;
    unsigned needed=WF_WRIST_BANK|WF_WRIST_XL|WF_WRIST_CTRL3|WF_WRIST_STATUS|WF_WRIST_RAW;
    if (w->xyz_valid && w->data_ready && (w->valid&needed)==needed &&
        now_ms()-w->completed_ms<=50U && w->completed_ms-w->started_ms<=50U) {
        frame.acc_begin_ms=w->started_ms; frame.acc_end_ms=w->completed_ms;
        frame.bank=w->bank; frame.xl=w->xl; frame.ctrl3=w->ctrl3; frame.status=w->status;
        frame.transfers=31U; frame.source=2;
        memcpy(frame.acceleration,w->xyz,sizeof(frame.acceleration));
    } else {
        frame.acc_begin_ms=now_ms(); frame.source=1;
        uint8_t raw[6]={0};
        if (prepare_bus() && cprobe_current() && read_reg(NULL,0x01,&frame.bank,1)) {
            frame.transfers|=1U;
            if (frame.bank==0 && cprobe_current() && read_reg(NULL,0x10,&frame.xl,1)) {
                frame.transfers|=2U;
                if (cprobe_current() && read_reg(NULL,0x12,&frame.ctrl3,1)) {
                    frame.transfers|=4U;
                    if (cprobe_current() && read_reg(NULL,0x1e,&frame.status,1)) {
                        frame.transfers|=8U;
                        if (cprobe_current() && read_reg(NULL,0x28,raw,6)) frame.transfers|=16U;
                    }
                }
            }
        }
        for (unsigned i=0;i<3;++i) frame.acceleration[i]=(int16_t)((uint16_t)raw[2*i]|(uint16_t)raw[2*i+1]<<8);
        frame.acc_end_ms=now_ms();
    }
    wf_compass_probe_tick(&cprobe,now_ms());
    if (!cprobe_current()) wf_compass_probe_stop(&cprobe,WF_PROBE_CANCELLED);
    else {
        (void)wf_compass_probe_feed(&cprobe,&frame,now_ms());
        /* Library calls can span a deadline or a foreground cancellation. */
        wf_compass_probe_tick(&cprobe,now_ms());
        if (!cprobe_current()) wf_compass_probe_stop(&cprobe,WF_PROBE_CANCELLED);
    }
    cprobe_report(&cprobe.snapshot);
}
static void compass_work(rt_uint32_t events)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool requested = compass_requested, retry = compass_retry;
    uint32_t generation = compass_generation;
    compass_retry = false;
    rt_hw_interrupt_enable(level);
    bool explicit_stop = (events & (EV_STOP | EV_DAILY_START | EV_MAG_STOP)) || mag_cancel_requested;
    if (retry || generation != compass_applied_generation || explicit_stop) {
        /* A lifecycle cancellation invalidates data, but must not retry an
         * already failed cleanup. Only an explicit diagnostic stop/recovery
         * may touch that retained hardware ownership again. */
        if (compass_owner && mag.snapshot.phase != WF_MAG_RUNNING && !explicit_stop) {
            compass_value.valid = compass_value.active = false;
            compass_value.generation = generation;
            compass_applied_generation = generation;
            level = rt_hw_interrupt_disable();
            if (generation == compass_generation) compass_cancel = false;
            rt_hw_interrupt_enable(level);
            return;
        }
        bool stopped = true;
        bool was_owner = compass_owner;
        if (compass_owner && (mag.snapshot.phase == WF_MAG_RUNNING || mag.snapshot.owned)) {
            if (!mag.snapshot.owned || prepare_bus()) stopped = wf_mmc5603_stop(&mag, WF_MAG_CANCELLED);
            else { wf_mmc5603_bus_fault(&mag); stopped = false; }
        }
        compass_owner = compass_owner && mag.snapshot.owned;
        compass_value = (wf_compass_snapshot_t){.generation = generation,
            .session = mag.snapshot.session, .cleanup_pending = compass_owner,
            .stopped = mag.snapshot.stopped, .io_errors = mag.snapshot.io_errors,
            .fault = !stopped || (requested && explicit_stop),
            .reason = !stopped ? WF_COMPASS_IO_FAILURE : (explicit_stop ? WF_COMPASS_BUSY : WF_COMPASS_WAITING)};
        compass_applied_generation = generation;
        compass_fault = !stopped || explicit_stop;
        if (was_owner) rt_kprintf("[compass] stop generation=%lu session=%lu stopped=%u owned=%u errors=%lu\n",
            (unsigned long)generation, (unsigned long)mag.snapshot.session, mag.snapshot.stopped,
            mag.snapshot.owned, (unsigned long)mag.snapshot.io_errors);
        if (explicit_stop) mag_cancel_requested = false;
        level = rt_hw_interrupt_disable();
        bool current = generation == compass_generation;
        if (current) compass_cancel = false;
        rt_hw_interrupt_enable(level);
        if (!current || !requested || compass_fault) return;
        bool available = device.snapshot.phase == WF_IMU_RUNNING && !cancel_requested &&
            !mag_pending && wrist.snapshot.phase != WF_IMU_FAULT &&
            (wrist.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.continuous) &&
            (light.snapshot.phase != WF_LIGHT_RUNNING || auto_owner);
        if (!available) {
            compass_fault = compass_value.fault = true;
            compass_value.reason = WF_COMPASS_BUSY;
            return;
        }
        bool prepared = prepare_bus();
        level = rt_hw_interrupt_disable();
        current = generation == compass_generation && compass_requested && !compass_cancel && !cancel_requested;
        rt_hw_interrupt_enable(level);
        if (!current) return;
        compass_owner = wf_mmc5603_begin_foreground(&mag, now_ms());
        if (!compass_owner) {
            compass_fault = compass_value.fault = true;
            compass_value.reason = WF_COMPASS_BUSY;
            return;
        }
        if (!prepared) wf_mmc5603_bus_fault(&mag);
        rt_kprintf("[compass] start generation=%lu session=%lu; uncalibrated XY, no tilt compensation\n",
            (unsigned long)generation, (unsigned long)mag.snapshot.session);
    }
    if (!requested || !compass_owner || compass_fault) return;
    uint32_t previous = mag.snapshot.samples;
    if (device.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.phase == WF_IMU_FAULT) {
        if (!mag.snapshot.owned || prepare_bus()) (void)wf_mmc5603_stop(&mag, WF_MAG_IO_FAILURE);
        else wf_mmc5603_bus_fault(&mag);
    } else if (wf_mmc5603_wait_ms(&mag, now_ms()) == 0) {
        if (prepare_bus()) wf_mmc5603_poll(&mag);
        else wf_mmc5603_bus_fault(&mag);
    }
    wf_mmc5603_snapshot_t *s = &mag.snapshot;
    compass_value.active = s->phase == WF_MAG_RUNNING;
    compass_value.session = s->session;
    compass_value.sequence = s->samples;
    compass_value.sampled_ms = s->sampled_ms;
    compass_value.x = s->x; compass_value.y = s->y; compass_value.z = s->z;
    compass_value.selftest_passed = s->selftest_valid && s->selftest_passed;
    compass_value.stopped = s->stopped;
    compass_value.io_errors = s->io_errors;
    compass_value.cleanup_pending = s->owned && s->phase != WF_MAG_RUNNING;
    if (s->samples != previous) {
        compass_value.valid = s->sample_valid && compass_value.selftest_passed &&
            wf_compass_raw_heading(s->x, s->y, &compass_value.heading_degrees);
        compass_value.reason = compass_value.valid ? WF_COMPASS_WAITING : WF_COMPASS_INVALID_FIELD;
        if (s->sample_valid && compass_value.selftest_passed) cprobe_capture(s);
    }
    if (s->phase != WF_MAG_RUNNING) {
        if (cprobe.snapshot.active) {
            wf_compass_probe_stop(&cprobe,WF_PROBE_IO);
            cprobe_report(&cprobe.snapshot);
        }
        compass_value.valid = false;
        compass_fault = compass_value.fault = true;
        compass_value.reason = s->ended == WF_MAG_SELFTEST_FAILED ? WF_COMPASS_SELFTEST_FAILURE : WF_COMPASS_IO_FAILURE;
        compass_owner = s->owned;
        rt_kprintf("[compass] ended generation=%lu session=%lu end=%u owned=%u stopped=%u errors=%lu\n",
            (unsigned long)generation, (unsigned long)s->session, s->ended, s->owned, s->stopped,
            (unsigned long)s->io_errors);
    }
}

static void mag_work(rt_uint32_t events)
{
    cprobe_control(events);
    if (compass_requested || compass_owner || compass_retry) { compass_work(events); return; }
    rt_base_t level = rt_hw_interrupt_disable();
    bool begin = mag_pending;
    unsigned span = mag_seconds;
    bool selftest_only = mag_selftest_only;
    wf_mag_threshold_t threshold_mode = mag_threshold_mode;
    mag_pending = false;
    rt_hw_interrupt_enable(level);
    wf_mmc5603_snapshot_t before = mag.snapshot;
    bool stopping = (events & (EV_STOP | EV_DAILY_START | EV_MAG_STOP)) || mag_cancel_requested;
    if (stopping && (mag.snapshot.phase == WF_MAG_RUNNING || mag.snapshot.owned ||
        begin || mag_cancel_requested || (events & EV_MAG_STOP))) {
        if (!mag.snapshot.owned || prepare_bus()) (void)wf_mmc5603_stop(&mag, WF_MAG_CANCELLED);
        else wf_mmc5603_bus_fault(&mag);
        mag_cancel_requested = false;
    } else if (!stopping && begin) {
        bool available = device.snapshot.phase == WF_IMU_RUNNING && !cancel_requested &&
            wrist.snapshot.phase != WF_IMU_FAULT &&
            (wrist.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.continuous) &&
            (light.snapshot.phase != WF_LIGHT_RUNNING || auto_owner);
        uint32_t started = now_ms();
        if (available) {
            bool prepared = prepare_bus();
            bool began;
            if (selftest_only) began = wf_mmc5603_begin_selftest(&mag, started, threshold_mode);
            else if (threshold_mode == WF_MAG_THRESHOLD_ENCODED_EXPERIMENTAL)
                began = wf_mmc5603_begin_encoded(&mag, started, span * 1000U);
            else began = wf_mmc5603_begin(&mag, started, span * 1000U);
            if (began && !prepared) wf_mmc5603_bus_fault(&mag);
        }
        rt_kprintf("[mag] accepted=%u\n", mag.snapshot.phase == WF_MAG_RUNNING);
    } else if (mag.snapshot.phase == WF_MAG_RUNNING) {
        if (device.snapshot.phase != WF_IMU_RUNNING || wrist.snapshot.phase == WF_IMU_FAULT) {
            if (!mag.snapshot.owned || prepare_bus()) (void)wf_mmc5603_stop(&mag, WF_MAG_IO_FAILURE);
            else wf_mmc5603_bus_fault(&mag);
        } else if (mag_cancelled(NULL) || wf_mmc5603_wait_ms(&mag, now_ms()) == 0) {
            if (!mag.snapshot.owned && (mag_cancelled(NULL) ||
                now_ms() - mag.snapshot.started_ms >= mag.snapshot.duration_ms)) wf_mmc5603_poll(&mag);
            else if (prepare_bus()) wf_mmc5603_poll(&mag);
            else wf_mmc5603_bus_fault(&mag);
        }
    }
    if (mag.snapshot.selftest_valid && !before.selftest_valid) {
        wf_mmc5603_snapshot_t *s = &mag.snapshot;
        rt_kprintf("[mag-selftest] session=%lu factory=%02x/%02x/%02x threshold=%02x/%02x/%02x status=%02x passed=%u\n",
            (unsigned long)s->session, s->selftest_factory[0], s->selftest_factory[1], s->selftest_factory[2],
            s->selftest_threshold[0], s->selftest_threshold[1], s->selftest_threshold[2],
            s->selftest_status, s->selftest_passed);
    }
    if (mag.snapshot.samples != before.samples) {
        wf_mmc5603_snapshot_t *s = &mag.snapshot;
        rt_kprintf("[mag-data] session=%lu seq=%lu ms=%lu status=%02x xyz=%ld/%ld/%ld valid=%u saturated=%u; raw counts\n",
            (unsigned long)s->session, (unsigned long)s->samples, (unsigned long)s->sampled_ms,
            s->status, (long)s->x, (long)s->y, (long)s->z, s->sample_valid, s->saturated);
    }
    if (mag.snapshot.phase != before.phase || (events & EV_MAG_STOP)) {
        if (!mag.snapshot.selftest_valid && mag.snapshot.selftest_trace &&
            mag.snapshot.phase != WF_MAG_RUNNING && before.phase == WF_MAG_RUNNING) mag_trace_report(&mag.snapshot);
        rt_kprintf("[mag-state] session=%lu phase=%u end=%u owned=%u stopped=%u errors=%lu\n",
            (unsigned long)mag.snapshot.session, mag.snapshot.phase, mag.snapshot.ended,
            mag.snapshot.owned, mag.snapshot.stopped, (unsigned long)mag.snapshot.io_errors);
    }
    if (mag.snapshot.selftest_valid && !before.selftest_valid) mag_trace_report(&mag.snapshot);
}
static void report(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    wf_imu_steps_snapshot_t s = cached;
    imu_io_failure_t f = io_failure_cached;
    rt_hw_interrupt_enable(level);
    rt_kprintf("[imu-steps] phase=%u end=%u counter_valid=%u steps=%u stop_verified=%u\n",
        s.phase, s.ended, s.counter_valid, s.steps, s.stop_verified);
    rt_kprintf("[imu-steps] who=0x%02x ths=0x%02x deb=0x%02x start=%lu duration=%lu sample=%lu\n",
        s.who, s.threshold, s.debounce, (unsigned long)s.started_ms,
        (unsigned long)s.duration_ms, (unsigned long)s.sampled_ms);
    rt_kprintf("[imu-steps] io_errors=%lu incoherent=%lu; native counter, not daily steps\n",
        (unsigned long)s.io_errors, (unsigned long)s.incoherent_reads);
    rt_kprintf("[imu-recovery] retries=%lu recovered=%lu last_failure=%u reg=0x%02x ms=%lu\n",
        (unsigned long)s.poll_retries, (unsigned long)s.poll_recoveries,
        s.poll_failure, s.failure_reg, (unsigned long)s.failure_ms);
    rt_kprintf("[imu-io] failures=%lu write=%u addr=0x%02x reg=0x%02x requested=%lu returned=%lu begin=%lu end=%lu\n",
        (unsigned long)f.failures, f.write, f.address, f.reg, (unsigned long)f.requested,
        (unsigned long)f.returned, (unsigned long)f.started_ms, (unsigned long)f.completed_ms);
}
bool wf_product_steps_hold(bool shutdown)
{
    rt_base_t level = rt_hw_interrupt_disable();
#ifdef WF_POWER_DIAG_SENSOR
    if (sensor_rail_parked && !handoff_requested) {
        /* No worker or mutable checkpoint exists in this build. */
        handoff_requested = handoff_saved = 1;
        rt_hw_interrupt_enable(level);
        return true;
    }
#endif
    if (!ready || !daily_mode || handoff_requested) { rt_hw_interrupt_enable(level); return false; }
    if (!++handoff_sequence) ++handoff_sequence;
    handoff_requested = handoff_sequence;
    handoff_saved = 0;
    handoff_shutdown = shutdown;
    bool ok = rt_event_send(&work, EV_OTA_HOLD) == RT_EOK;
    if (!ok) handoff_requested = 0;
    rt_hw_interrupt_enable(level);
    return ok;
}
bool wf_product_steps_held(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool held = handoff_requested && handoff_saved == handoff_requested;
    rt_hw_interrupt_enable(level);
    return held;
}
void wf_product_steps_resume(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    handoff_requested = handoff_saved = 0;
#ifdef WF_POWER_DIAG_SENSOR
    if (sensor_rail_parked) { rt_hw_interrupt_enable(level); return; }
#endif
    rt_event_send(&work, EV_OTA_RESUME);
    rt_hw_interrupt_enable(level);
}
static void hold_checkpoint(uint32_t id)
{
    /* The worker has already offered/flushed the last valid sample. A broken
     * counter cannot produce a new checkpoint, but an outstanding write still
     * has to succeed before allowing an exit. */
    handoff_unsaved = checkpoint_enabled && (checkpoint.dirty || checkpoint.failed) ? id : 0;
    if (handoff_unsaved) return;
    rt_base_t level = rt_hw_interrupt_disable();
    bool active = handoff_requested == id;
    bool shutdown = handoff_shutdown;
    rt_hw_interrupt_enable(level);
    if (!active) return;
    bool running = device.snapshot.phase == WF_IMU_RUNNING && device.snapshot.counter_valid;
    if (shutdown && running) {
        /* The same worker owns the bus. Persist the last valid total first,
         * then perform the normal explicit stop sequence before parking. */
        handoff_restart = true;
        level = rt_hw_interrupt_disable();
        handoff_auto_light = auto_requested;
        rt_hw_interrupt_enable(level);
        daily_work(EV_STOP);
    }
    if (shutdown && ((running && (!device.snapshot.stop_verified || wrist.changed)) ||
        wristflow_product_wrist_irq_snapshot().owned || light.snapshot.owned ||
        mag.snapshot.owned || cprobe.snapshot.active)) {
        if (running) rt_event_send(&work, EV_DAILY_START);
        return;
    }
    rt_tick_t start = rt_tick_get(), limit = rt_tick_from_millisecond(16000);
    for (;;) {
        level = rt_hw_interrupt_disable();
        active = handoff_requested == id;
        rt_tick_t elapsed = rt_tick_get() - start;
        if (active) handoff_saved = elapsed < limit ? id : 0;
        rt_hw_interrupt_enable(level);
        if (!active || elapsed >= limit) break;
        rt_uint32_t events;
        /* All ordinary sensor requests stay on the event object until release. */
        rt_event_recv(&work, EV_OTA_RESUME, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, limit - elapsed, &events);
    }
    if (shutdown && running) rt_event_send(&work, EV_DAILY_START);
}
static void worker(void *context)
{
    (void)context;
    for (;;) {
        rt_tick_t wait = RT_WAITING_FOREVER;
        if (device.snapshot.phase == WF_IMU_RUNNING) {
            if (daily_mode) {
                rt_base_t level = rt_hw_interrupt_disable();
                unsigned interval = daily_lit ? 1000U : 60000U;
                rt_hw_interrupt_enable(level);
                wristflow_steps_clock_t clock = daily_clock();
                if (clock.valid) {
                    uint32_t boundary = (86400U - (clock.utc + 28800U) % 86400U) * 1000U;
                    if (boundary < interval) interval = boundary;
                }
                wait = rt_tick_from_millisecond(interval);
            } else {
                uint32_t elapsed = now_ms() - device.snapshot.started_ms;
                uint32_t remaining = elapsed >= device.snapshot.duration_ms ? 1 : device.snapshot.duration_ms - elapsed;
                wait = rt_tick_from_millisecond(remaining < 1000 ? remaining : 1000);
            }
            if (!wait) wait = 1;
        }
        if (daily_mode && checkpoint_enabled) {
            int32_t left = wristflow_steps_store_wait(&checkpoint, daily_clock().monotonic_ms);
            if (left >= 0) {
                rt_tick_t save_wait = rt_tick_from_millisecond((unsigned)left);
                if (!save_wait) save_wait = 1;
                if (wait == (rt_tick_t)RT_WAITING_FOREVER || save_wait < wait) wait = save_wait;
            }
        }
        if (daily_mode && wrist.snapshot.phase == WF_IMU_RUNNING && !wrist.snapshot.continuous) {
            uint32_t elapsed = now_ms() - wrist.snapshot.started_ms;
            uint32_t left = elapsed >= wrist.snapshot.duration_ms ? 1 : wrist.snapshot.duration_ms - elapsed;
            rt_tick_t wrist_wait = rt_tick_from_millisecond(left < 100U ? left : 100U);
            if (!wrist_wait) wrist_wait = 1;
            if (wait == (rt_tick_t)RT_WAITING_FOREVER || wrist_wait < wait) wait = wrist_wait;
        }
        if (cprobe.snapshot.active) {
            uint32_t elapsed=now_ms()-cprobe.snapshot.started_ms;
            uint32_t left=elapsed>=cprobe.snapshot.duration_ms ? 1U : cprobe.snapshot.duration_ms-elapsed;
            rt_tick_t probe_wait=rt_tick_from_millisecond(left);
            if (!probe_wait) probe_wait=1;
            if (wait==(rt_tick_t)RT_WAITING_FOREVER || probe_wait<wait) wait=probe_wait;
        }
        int32_t light_left = wf_ltr303_wait_ms(&light, now_ms());
        if (light_left >= 0) {
            rt_tick_t light_wait = rt_tick_from_millisecond((unsigned)light_left);
            if (!light_wait) light_wait = 1;
            if (wait == (rt_tick_t)RT_WAITING_FOREVER || light_wait < wait) wait = light_wait;
        }
        int32_t mag_left = wf_mmc5603_wait_ms(&mag, now_ms());
        if (mag_left >= 0) {
            rt_tick_t mag_wait = rt_tick_from_millisecond((unsigned)mag_left);
            if (!mag_wait) mag_wait = 1;
            if (wait == (rt_tick_t)RT_WAITING_FOREVER || mag_wait < wait) wait = mag_wait;
        }
        rt_uint32_t events = 0;
        rt_event_recv(&work, EV_COMMAND | EV_STOP | EV_DAILY_START | EV_SCREEN | EV_SAVE | EV_WRIST | EV_WRIST_STOP |
            EV_WRIST_POLICY | EV_WRIST_IRQ | EV_LIGHT | EV_LIGHT_STOP | EV_AUTO_LIGHT | EV_MAG | EV_MAG_STOP | EV_COMPASS | EV_CPROBE | EV_OTA_HOLD | EV_POWER_COMPARE,
            RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, wait, &events);
        io_failure_in_cycle = false;
        if (daily_mode) {
            rt_base_t level = rt_hw_interrupt_disable();
            bool fresh = (events & EV_OTA_HOLD) != 0;
            /* A store retry may finish the save after the request event was consumed. */
            uint32_t id = fresh || handoff_unsaved == handoff_requested ? handoff_requested : 0;
            rt_hw_interrupt_enable(level);
            daily_work(id && fresh ? events | EV_SAVE : events);
            if (id) hold_checkpoint(id);
            continue;
        }
        rt_base_t level = rt_hw_interrupt_disable();
        enum command command = pending;
        unsigned span = seconds;
        pending = CMD_NONE;
        if (events & EV_STOP) cancel_requested = false;
        rt_hw_interrupt_enable(level);
        if (events & EV_STOP) {
            if (device.identified) {
                gate(true);
                if (prepare_bus()) (void)wf_imu_pedometer_stop(&device, now_ms(), WF_IMU_USER_STOP);
                else {
                    device.snapshot.phase = WF_IMU_FAULT;
                    device.snapshot.counter_valid = device.snapshot.stop_verified = false;
                }
            }
        } else if (command != CMD_NONE) {
            gate(true);
            bool ok = command == CMD_PROBE ? probe() : prepare_bus() &&
                wf_imu_pedometer_begin(&device, now_ms(), span * 1000U);
            rt_kprintf("[imu-steps] command=%u accepted=%u\n", command, ok);
        }
        wf_imu_pedometer_poll(&device, now_ms());
        publish();
        if (events || device.snapshot.phase != WF_IMU_RUNNING) report();
    }
}
static void wf_imu(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "status")) { report(); return; }
    if (daily_mode) {
        rt_kprintf("[imu-steps] daily owner active; diagnostics cannot reset or stop it; wf_steps status|stop|retry\n");
        return;
    }
    if (!ready) { rt_kprintf("[imu-steps] worker unavailable\n"); return; }
    if (argc == 2 && !strcmp(argv[1], "stop")) {
        rt_base_t level = rt_hw_interrupt_disable();
        pending = CMD_NONE;
        occupied = true;
        cancel_requested = true;
        rt_event_send(&work, EV_STOP);
        rt_hw_interrupt_enable(level);
        return;
    }
    enum command command = CMD_NONE;
    unsigned span = 0;
    if (argc == 2 && !strcmp(argv[1], "probe")) command = CMD_PROBE;
    if (argc == 3 && !strcmp(argv[1], "steps")) {
        char *end = NULL;
        unsigned long parsed = strtoul(argv[2], &end, 10);
        if (argv[2][0] && end && !*end && parsed >= 1 && parsed <= 120) {
            command = CMD_STEPS; span = (unsigned)parsed;
        }
    }
    if (command == CMD_NONE) { rt_kprintf("wf_imu probe | steps <1..120 seconds> | stop | status\n"); return; }
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = !occupied && !cancel_requested && cached.phase != WF_IMU_FAULT &&
        (command == CMD_PROBE || cached.phase == WF_IMU_READY || cached.phase == WF_IMU_DONE);
    if (accepted) {
        occupied = true; pending = command; seconds = span;
        rt_event_send(&work, EV_COMMAND);
    }
    rt_hw_interrupt_enable(level);
    if (!accepted) rt_kprintf("[imu-steps] rejected: probe first, stop active/fault experiment\n");
}
MSH_CMD_EXPORT(wf_imu, bounded native step-counter diagnostic);

static void wf_mag(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "status")) {
        rt_base_t level = rt_hw_interrupt_disable();
        wf_mmc5603_snapshot_t s = mag_cached;
        rt_hw_interrupt_enable(level);
        rt_kprintf("[mag] session=%lu phase=%u end=%u id=%02x identity_valid=%u owned=%u stopped=%u errors=%lu\n",
            (unsigned long)s.session, s.phase, s.ended, s.identity, s.identity_valid,
            s.owned, s.stopped, (unsigned long)s.io_errors);
        rt_kprintf("[mag] start=%lu duration=%lu ms=%lu seq=%lu status=%02x after=%02x xyz=%ld/%ld/%ld valid=%u saturated=%u\n",
            (unsigned long)s.started_ms, (unsigned long)s.duration_ms, (unsigned long)s.sampled_ms,
            (unsigned long)s.samples, s.status, s.after_status, (long)s.x, (long)s.y, (long)s.z,
            s.sample_valid, s.saturated);
        rt_kprintf("[mag] selftest_valid=%u passed=%u status=%02x factory=%02x/%02x/%02x threshold=%02x/%02x/%02x; uncalibrated counts, no heading\n",
            s.selftest_valid, s.selftest_passed, s.selftest_status,
            s.selftest_factory[0], s.selftest_factory[1], s.selftest_factory[2],
            s.selftest_threshold[0], s.selftest_threshold[1], s.selftest_threshold[2]);
        mag_trace_report(&s);
        return;
    }
    if (!ready || !daily_mode) { rt_kprintf("[mag] shared sensor worker unavailable\n"); return; }
    if (argc == 2 && !strcmp(argv[1], "stop")) {
        rt_base_t level = rt_hw_interrupt_disable();
        mag_pending = false; mag_cancel_requested = true;
        rt_event_send(&work, EV_MAG_STOP);
        rt_hw_interrupt_enable(level);
        return;
    }
    unsigned span = 0;
    bool selftest_only = false;
    wf_mag_threshold_t threshold_mode = WF_MAG_THRESHOLD_RAW80;
    const char *seconds = NULL;
    if (argc == 3 && !strcmp(argv[1], "start")) seconds = argv[2];
    else if (argc == 4 && !strcmp(argv[1], "sample") && !strcmp(argv[2], "encoded")) {
        seconds = argv[3]; threshold_mode = WF_MAG_THRESHOLD_ENCODED_EXPERIMENTAL;
    }
    if (seconds) {
        char *end;
        unsigned long value = strtoul(seconds, &end, 10);
        if (seconds[0] >= '0' && seconds[0] <= '9' && !*end && value >= 1 && value <= 120) span = (unsigned)value;
    } else if (argc == 3 && !strcmp(argv[1], "selftest")) {
        if (!strcmp(argv[2], "raw80") || !strcmp(argv[2], "encoded")) {
            selftest_only = true;
            threshold_mode = !strcmp(argv[2], "encoded") ? WF_MAG_THRESHOLD_ENCODED_EXPERIMENTAL : WF_MAG_THRESHOLD_RAW80;
            span = WF_MAG_SELFTEST_TIMEOUT_MS / 1000U;
        }
    }
    if (!span) {
        rt_kprintf("wf_mag start <1..120 seconds> | sample encoded <1..120 seconds> | selftest raw80|encoded | stop | status\n");
        rt_kprintf("selftest: 10s total limit, no XYZ; encoded is an experimental threshold hypothesis, not a validated correction\n");
        return;
    }
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = cached.phase == WF_IMU_RUNNING && !daily_retry_pending && !cancel_requested &&
        !compass_requested && !compass_owner && !compass_retry &&
        !mag_busy && !mag_pending && !mag_cancel_requested && !mag_cached.owned &&
        !wrist_cancel_requested && wrist_cached.phase != WF_IMU_FAULT &&
        !wrist_pending && (!wrist_busy || (wrist_runtime && wrist_cached.continuous)) &&
        !light_pending && !light_cancel_requested && !auto_cached.cleanup_pending &&
        (!light_busy || auto_owner);
    if (accepted) {
        mag_pending = mag_busy = true; mag_seconds = span;
        mag_selftest_only = selftest_only; mag_threshold_mode = threshold_mode;
        rt_event_send(&work, EV_MAG);
    }
    rt_hw_interrupt_enable(level);
    rt_kprintf("[mag] queued=%u\n", accepted);
}
MSH_CMD_EXPORT(wf_mag, bounded MMC5603 native selftest and raw XYZ on shared sensor worker);

static void wf_compass(int argc, char **argv)
{
    if (argc != 2 || strcmp(argv[1], "status")) { rt_kprintf("wf_compass status (cache only)\n"); return; }
    wf_compass_snapshot_t s = wristflow_product_compass_snapshot();
    rt_kprintf("[compass] requested=%u active=%u valid=%u fault=%u cleanup=%u generation=%lu session=%lu seq=%lu ms=%lu heading=%u reason=%u\n",
        s.requested, s.active, s.valid, s.fault, s.cleanup_pending,
        (unsigned long)s.generation, (unsigned long)s.session, (unsigned long)s.sequence,
        (unsigned long)s.sampled_ms, s.heading_degrees, s.reason);
    rt_kprintf("[compass-raw] xyz=%ld/%ld/%ld selftest=%u stopped=%u errors=%lu; uncalibrated XY, mounting zero/tilt unverified\n",
        (long)s.x, (long)s.y, (long)s.z, s.selftest_passed, s.stopped, (unsigned long)s.io_errors);
}
MSH_CMD_EXPORT(wf_compass, foreground compass cache only);

static bool cprobe_parse_axes(const char *text, int8_t axes[3])
{
    for (unsigned i=0;i<3;++i) {
        int sign=1;
        if (*text=='-') { sign=-1; ++text; }
        if (*text<'1' || *text>'3') return false;
        axes[i]=(int8_t)(sign*(*text++-'0'));
        if (i<2 && *text++!=',') return false;
    }
    return !*text && wf_compass_probe_axes_valid(axes);
}
static void wf_cprobe(int argc, char **argv)
{
    if (argc==2 && !strcmp(argv[1],"status")) {
        rt_base_t level=rt_hw_interrupt_disable();
        wf_compass_probe_snapshot_t s=cprobe_cached;
        rt_hw_interrupt_enable(level); cprobe_report(&s); return;
    }
    if (!ready || !daily_mode) { rt_kprintf("[cp-command] worker unavailable\n"); return; }
    if (argc==2 && !strcmp(argv[1],"stop")) {
        rt_base_t level=rt_hw_interrupt_disable();
        cprobe_pending=cprobe_freeze_requested=false; cprobe_stop_requested=true;
        rt_event_send(&work,EV_CPROBE); rt_hw_interrupt_enable(level);
        rt_kprintf("[cp-command] stop=1\n"); return;
    }
    if (argc==2 && !strcmp(argv[1],"freeze")) {
        rt_base_t level=rt_hw_interrupt_disable();
        bool accepted=cprobe_cached.active && cprobe_cached.algorithm && cprobe_cached.parameters_valid &&
            !cprobe_cached.frozen && !cprobe_stop_requested && !cprobe_pending && !cprobe_freeze_requested;
        if (accepted) { cprobe_freeze_requested=true; rt_event_send(&work,EV_CPROBE); }
        rt_hw_interrupt_enable(level); rt_kprintf("[cp-command] queued=%u\n",accepted); return;
    }
    unsigned span=0;
    bool algorithm=argc==5 && !strcmp(argv[1],"start");
    int8_t a[3]={1,2,3},m[3]={1,2,3};
    if ((argc==3 && !strcmp(argv[1],"inputs")) || algorithm) {
        char *end;
        unsigned long value=strtoul(argv[2],&end,10);
        if (argv[2][0]>='0' && argv[2][0]<='9' && !*end && value>=1 && value<=120 &&
            (!algorithm || (cprobe_parse_axes(argv[3],a) && cprobe_parse_axes(argv[4],m)))) span=(unsigned)value;
    }
    if (!span) {
        rt_kprintf("wf_cprobe inputs <1..120> | start <1..120> <a-map> <m-map> | freeze | stop | status\n");
        rt_kprintf("map example: 1,2,3; explicit proper rotations, experimental axes, no Flash\n"); return;
    }
    rt_base_t level=rt_hw_interrupt_disable();
    bool accepted=compass_requested && !compass_cancel && !cancel_requested && !mag_cancel_requested &&
        compass_cached.active && compass_cached.valid && !compass_cached.fault &&
        !compass_cached.cleanup_pending && now_ms()-compass_cached.sampled_ms<1000U &&
        !cprobe_cached.active && !cprobe_pending && !cprobe_stop_requested;
    if (accepted) {
        cprobe_pending=true; cprobe_algorithm=algorithm; cprobe_seconds=span; cprobe_generation=compass_generation;
        memcpy(cprobe_acc_axes,a,3); memcpy(cprobe_mag_axes,m,3);
        rt_event_send(&work,EV_CPROBE);
    }
    rt_hw_interrupt_enable(level);
    rt_kprintf("[cp-command] queued=%u; visible compass required, experimental only\n",accepted);
}
MSH_CMD_EXPORT(wf_cprobe, bounded paired-input and MEMSIC experiment while compass visible);

static void wf_light(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "status")) { light_report(); return; }
    if (!ready || !daily_mode) { rt_kprintf("[light] shared sensor worker unavailable\n"); return; }
    if (argc == 2 && !strcmp(argv[1], "stop")) {
        rt_base_t level = rt_hw_interrupt_disable();
        light_pending = false;
        light_cancel_requested = true;
        rt_event_send(&work, EV_LIGHT_STOP);
        rt_hw_interrupt_enable(level);
        return;
    }
    unsigned span = 0;
    if (argc == 3 && !strcmp(argv[1], "start")) {
        char *end;
        unsigned long value = strtoul(argv[2], &end, 10);
        if (argv[2][0] >= '0' && argv[2][0] <= '9' && !*end && value >= 1 && value <= 120) span = (unsigned)value;
    }
    if (!span) { rt_kprintf("wf_light start <1..120 seconds> | stop | status; raw channels, not lux\n"); return; }
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = cached.phase == WF_IMU_RUNNING && !daily_retry_pending && !cancel_requested &&
        !wrist_cancel_requested && wrist_cached.phase != WF_IMU_FAULT &&
        !wrist_pending && (!wrist_busy || (wrist_runtime && wrist_cached.continuous)) &&
        !auto_requested && !compass_requested && !compass_owner && !compass_retry &&
        !mag_busy && !mag_pending && !light_busy && !light_pending && !light_cancel_requested &&
        light_cached.phase != WF_LIGHT_RUNNING && !light_cached.owned;
    if (accepted) {
        light_pending = light_busy = true; light_seconds = span;
        rt_event_send(&work, EV_LIGHT);
    }
    rt_hw_interrupt_enable(level);
    rt_kprintf("[light] queued=%u\n", accepted);
}
MSH_CMD_EXPORT(wf_light, bounded LTR303 raw channel observation on the shared sensor worker);

static void wf_wrist(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "status")) { wrist_report(true); return; }
    if (!ready || !daily_mode) { rt_kprintf("[imu-wrist] daily IMU owner unavailable\n"); return; }
    if (argc == 2 && !strcmp(argv[1], "stop")) {
        rt_base_t level = rt_hw_interrupt_disable();
        wrist_pending = false;
        wrist_requested = false; /* Explicit diagnostic stop suspends the RAM request. */
        wrist_wake_pending = false;
        wrist_cancel_requested = true;
        rt_event_send(&work, EV_WRIST_STOP);
        rt_hw_interrupt_enable(level);
        return;
    }
    unsigned span = 0, latency = 15;
    uint8_t mask = 0;
    static const char *const axes[] = {"xpos", "xneg", "ypos", "yneg", "zpos", "zneg"};
    bool route = argc >= 2 && !strcmp(argv[1], "route");
    if ((argc == 4 || argc == 5) && (!strcmp(argv[1], "start") || route)) {
        char *end;
        unsigned long value = strtoul(argv[2], &end, 10);
        if (argv[2][0] >= '0' && argv[2][0] <= '9' && !*end && value >= 1 && value <= 120) span = (unsigned)value;
        for (unsigned i = 0; i < 6; ++i) if (!strcmp(argv[3], axes[i])) mask = (uint8_t)(0x80U >> i);
        if (argc == 5) {
            value = strtoul(argv[4], &end, 10);
            latency = argv[4][0] >= '0' && argv[4][0] <= '9' && !*end && value >= 1 && value <= 255 ? (unsigned)value : 0;
        }
    }
    if (!span || !mask || !latency) {
        rt_kprintf("wf_wrist start <1..120 seconds> <xpos|xneg|ypos|yneg|zpos|zneg> [latency1..255x40ms]\n");
        rt_kprintf("wf_wrist status | stop; bounded commands do not enable display wake; stop suspends RAM request\n");
        rt_kprintf("wf_wrist route <1..120 seconds> <axis> [latency]; INT2 OR INT1 / PA31 levels\n");
        return;
    }
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = !wrist_requested && cached.phase == WF_IMU_RUNNING && !wrist_busy && !cancel_requested &&
        !wrist_cancel_requested && wrist_cached.phase != WF_IMU_FAULT &&
        !auto_requested && !compass_requested && !compass_owner && !compass_retry &&
        !mag_busy && !mag_pending && !light_busy && !light_pending && !light_cached.owned && light_cached.phase != WF_LIGHT_RUNNING;
    if (accepted) {
        wrist_busy = wrist_pending = true;
        wrist_seconds = span; wrist_mask = mask; wrist_latency = (uint8_t)latency;
        wrist_route = route;
        rt_event_send(&work, EV_WRIST);
    }
    rt_hw_interrupt_enable(level);
    if (!accepted) rt_kprintf("[imu-wrist] rejected: daily counter must run; stop active/fault diagnostic first\n");
}
MSH_CMD_EXPORT(wf_wrist, bounded embedded absolute wrist tilt observation alongside native steps);

static void wf_steps(int argc, char **argv)
{
    if (!ready || !daily_mode) { rt_kprintf("[steps] daily service unavailable\n"); return; }
    if (argc == 2 && !strcmp(argv[1], "status")) {
        wristflow_steps_snapshot_t s = wristflow_product_steps_snapshot();
        report();
        rt_kprintf("[steps] valid=%u total=%lu day=%lu utc=%lu version=%lu native=%u partial=1 restored=%u\n",
            s.metric.total_valid, (unsigned long)s.metric.total, (unsigned long)s.observation.local_day,
            (unsigned long)s.observation.utc, (unsigned long)s.observation.version,
            s.observation.native_count, s.observation.restored);
        rt_base_t level = rt_hw_interrupt_disable();
        wristflow_steps_store_t saved = checkpoint_cached;
        rt_hw_interrupt_enable(level);
        rt_kprintf("[steps-store] available=%u verified=%u dirty=%u failed=%u attempts=%u day=%lu total=%lu generation=%lu\n",
            checkpoint_enabled, saved.saved_valid, saved.dirty, saved.failed, saved.attempts,
            (unsigned long)saved.saved.local_day, (unsigned long)saved.saved.total,
            (unsigned long)saved.generation);
        uint32_t sum = 0;
        for (unsigned h = 0; h < 24; ++h)
            if (s.metric.hours_valid & (1U << h)) sum += s.metric.hourly[h];
        rt_kprintf("[steps-hours] valid=0x%06lx sum=%lu saved_valid=0x%06lx\n",
            (unsigned long)s.metric.hours_valid, (unsigned long)sum, (unsigned long)saved.saved.hours_valid);
        for (unsigned h = 0; h < 24; ++h)
            if (s.metric.hours_valid & (1U << h))
                rt_kprintf("[steps-hour] hour=%u total=%lu\n", h, (unsigned long)s.metric.hourly[h]);
        return;
    }
    rt_base_t level = rt_hw_interrupt_disable();
    if (argc == 2 && !strcmp(argv[1], "save")) {
        rt_event_send(&work, EV_SAVE);
    } else if (argc == 2 && !strcmp(argv[1], "stop")) {
        wrist_requested = false;
        wrist_wake_pending = false;
        cancel_requested = true;
        rt_event_send(&work, EV_STOP);
    } else if (argc == 2 && !strcmp(argv[1], "retry") &&
        cached.phase != WF_IMU_RUNNING && !cancel_requested && !daily_retry_pending) {
        daily_retry_pending = true;
        rt_event_send(&work, EV_DAILY_START);
    }
    rt_hw_interrupt_enable(level);
}
MSH_CMD_EXPORT(wf_steps, native daily steps status/save or stop/retry with a new baseline);

static bool start(bool daily_service)
{
    if (ready) return daily_mode == daily_service;
    if (rt_event_init(&work, "wf_imu", RT_IPC_FLAG_PRIO) != RT_EOK) return false;
    wf_imu_pedometer_init(&device, (wf_imu_io_t){NULL, read_reg, write_reg, io_clock, io_cancelled});
    device.retry_delay_ms = wrist_delay;
    io_failure = io_failure_cached = (imu_io_failure_t){0};
    io_failure_in_cycle = false;
    wf_imu_wrist_init(&wrist, (wf_imu_io_t){NULL, read_reg, write_reg, io_clock, wrist_cancelled}, wrist_delay);
    wf_ltr303_init(&light, (wf_ltr303_io_t){NULL, light_read, light_write, io_clock, light_cancelled});
    wf_mmc5603_init(&mag, (wf_mmc5603_io_t){NULL, mag_read, mag_write, io_clock, mag_cancelled, wrist_delay});
    mag_cached = mag.snapshot;
    mag_pending = mag_busy = mag_cancel_requested = false;
    mag_selftest_only = false; mag_threshold_mode = WF_MAG_THRESHOLD_RAW80; mag_seconds = 0;
    compass_requested = compass_owner = compass_retry = compass_fault = compass_cancel = false;
    compass_generation = compass_applied_generation = compass_cached_generation = 0;
    compass_value = compass_cached = (wf_compass_snapshot_t){0};
    light_cached = light.snapshot;
    light_pending = light_busy = light_cancel_requested = false;
    auto_requested = auto_active = auto_owner = auto_runtime = auto_retry = auto_fault = auto_cancel = false;
    auto_generation = auto_applied_generation = auto_cached_generation = auto_started_ms = auto_sequence = 0;
    auto_value = auto_cached = (wristflow_product_light_snapshot_t){0};
    wrist.read_int1 = wrist_int1_read;
    wrist_cached = wrist.snapshot;
    wrist_pending = wrist_busy = wrist_cancel_requested = false;
    wrist_requested = wrist_runtime = wrist_wake_pending = false;
    wrist_wakes = 0;
    daily_mode = daily_service;
    checkpoint_initialized = checkpoint_enabled = false;
    checkpoint = checkpoint_cached = (wristflow_steps_store_t){.active = -1};
    wristflow_daily_steps_init(&daily);
    rt_thread_t thread = rt_thread_create("wf_imu", worker, NULL, 6144, 24, 10);
    if (!thread) { rt_event_detach(&work); return false; }
    ready = true;
    if (daily_mode) { daily_retry_pending = true; rt_event_send(&work, EV_DAILY_START); }
    if (rt_thread_startup(thread) != RT_EOK) {
        ready = false;
        rt_thread_delete(thread); rt_event_detach(&work); return false;
    }
    return true;
}
bool wristflow_product_imu_diag_start(void) { return start(false); }
bool wristflow_product_steps_start(void)
{
#ifdef WF_POWER_DIAG_SENSOR
    /* Park upstream signal drivers before opening the dedicated U15 rail.
     * Keep the owner unstarted so I2C3 never accesses unpowered devices. */
    rt_pin_mode(WF_BOARD_IMU_INT1_PIN, PIN_MODE_INPUT);
    rt_pin_mode(GET_PIN(WF_BOARD_GPIO_PORT_A, WF_BOARD_SENSOR_SDA_NUMBER), PIN_MODE_INPUT);
    rt_pin_mode(GET_PIN(WF_BOARD_GPIO_PORT_A, WF_BOARD_SENSOR_SCL_NUMBER), PIN_MODE_INPUT);
    if (HAL_PIN_Set(WF_BOARD_IMU_INT1_PAD, WF_BOARD_IMU_INT1_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0 ||
        HAL_PIN_Set(WF_BOARD_SENSOR_SDA_PAD, WF_BOARD_SENSOR_SDA_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0 ||
        HAL_PIN_Set(WF_BOARD_SENSOR_SCL_PAD, WF_BOARD_SENSOR_SCL_GPIO, PIN_NOPULL, WF_BOARD_GPIO_PORT_A) != 0)
        return false;
    BSP_GPIO_Set(WF_BOARD_SENSOR_EN_NUMBER, 0, WF_BOARD_GPIO_PORT_A);
    sensor_rail_parked = true;
    rt_kprintf("[power-diag] U15 off, sensor worker disabled\n");
    return true;
#else
    return start(true);
#endif
}
