#include "imu_pedometer.h"

enum { BANK = 0x01, FIFO_CTRL5 = 0x0a, INT1 = 0x0d, INT2 = 0x0e, WHO = 0x0f,
    XL = 0x10, GYRO = 0x11, CTRL3 = 0x12, CTRL6_C = 0x15, CTRL10 = 0x19,
    STEP_L = 0x4b, STEP_H = 0x4c, MD1 = 0x5e, MD2 = 0x5f, XL_HM_MODE = 1U << 4 };

static bool read_byte(wf_imu_pedometer_t *d, uint8_t reg, uint8_t *value)
{
    bool ok = d->io.read && d->io.read(d->io.context, reg, value, 1);
    if (!ok) { ++d->snapshot.io_errors; d->failed_reg = reg; }
    return ok;
}

static bool set(wf_imu_pedometer_t *d, uint8_t reg, uint8_t value)
{
    uint8_t actual = 0xff;
    bool written = d->io.write && d->io.write(d->io.context, reg, value);
    if (!written) ++d->snapshot.io_errors;
    /* Attempt readback even after a failed write; never infer success from it. */
    bool read = read_byte(d, reg, &actual);
    if (written && read && actual != value) ++d->snapshot.io_errors;
    return written && read && actual == value;
}

static bool counter(wf_imu_pedometer_t *d, uint32_t now)
{
    d->snapshot.counter_valid = false;
    /* BDU documents XL/G outputs, not this counter. Bound H-L-H retries. */
    for (unsigned i = 0; i < 3; ++i) {
        uint8_t high, low, again;
        if (!read_byte(d, STEP_H, &high) || !read_byte(d, STEP_L, &low) ||
            !read_byte(d, STEP_H, &again)) return false;
        if (high == again) {
            d->snapshot.steps = (uint16_t)((uint16_t)high << 8 | low);
            d->snapshot.sampled_ms = now;
            d->snapshot.counter_valid = true;
            return true;
        }
    }
    ++d->snapshot.incoherent_reads;
    return false;
}

static bool stop_hardware(wf_imu_pedometer_t *d)
{
    /* Never write user-register addresses while bank recovery is unconfirmed. */
    if (!set(d, BANK, 0)) return false;
    const uint8_t regs[] = {INT1, INT2, MD1, MD2, CTRL10, XL, GYRO};
    bool ok = true;
    for (size_t i = 0; i < sizeof regs; ++i) {
        bool stopped = set(d, regs[i], 0);
        ok = stopped && ok; /* Attempt every stop, even after an earlier failure. */
    }
    if (ok) d->wrist_enabled = false;
    return ok;
}

static bool continuing(wf_imu_pedometer_t *d)
{
    if (d->io.cancelled && d->io.cancelled(d->io.context)) {
        d->snapshot.ended = WF_IMU_USER_STOP;
        return false;
    }
    if (d->budget_active && d->io.now_ms(d->io.context) - d->snapshot.started_ms >= d->snapshot.duration_ms) {
        d->snapshot.ended = WF_IMU_DEADLINE;
        return false;
    }
    return true;
}

static bool configure(wf_imu_pedometer_t *d, uint8_t reg, uint8_t value)
{ return continuing(d) && set(d, reg, value); }

void wf_imu_pedometer_init(wf_imu_pedometer_t *d, wf_imu_io_t io)
{ *d = (wf_imu_pedometer_t){.io = io}; }

bool wf_imu_pedometer_probe(wf_imu_pedometer_t *d)
{
    if (d->snapshot.phase == WF_IMU_RUNNING || d->snapshot.phase == WF_IMU_FAULT) return false;
    uint8_t who = 0;
    d->identified = read_byte(d, WHO, &who) && who == 0x6a;
    d->snapshot.who = who;
    d->snapshot.counter_valid = d->snapshot.stop_verified = false;
    d->snapshot.phase = d->identified ? WF_IMU_READY : WF_IMU_UNPROBED;
    return d->identified;
}

bool wf_imu_pedometer_stop(wf_imu_pedometer_t *d, uint32_t now, wf_imu_end_t reason)
{
    if (!d->identified) return false;
    d->budget_active = false;
    d->continuous = false;
    d->snapshot.ended = reason;
    d->snapshot.stop_verified = stop_hardware(d);
    bool valid = d->snapshot.stop_verified && counter(d, now);
    if (!valid) d->snapshot.counter_valid = false;
    d->snapshot.phase = !d->snapshot.stop_verified || !valid || reason == WF_IMU_IO_FAILURE
        ? WF_IMU_FAULT : reason == WF_IMU_DEADLINE ? WF_IMU_DONE : WF_IMU_READY;
    return d->snapshot.stop_verified;
}

static bool begin(wf_imu_pedometer_t *d, uint32_t now, uint32_t duration, bool continuous)
{
    if (!d->identified || !d->io.now_ms || d->snapshot.phase == WF_IMU_RUNNING ||
        d->snapshot.phase == WF_IMU_FAULT || (!continuous && (duration < 1000 || duration > 120000))) return false;
    d->continuous = continuous;
    uint32_t initial_errors = d->snapshot.io_errors;
    d->snapshot.started_ms = now;
    d->snapshot.duration_ms = duration;
    d->snapshot.ended = WF_IMU_NO_END;
    d->budget_active = false;
    d->snapshot.counter_valid = d->snapshot.stop_verified = false;
    if (!continuing(d) || !stop_hardware(d) || !configure(d, CTRL3, 0x44)) goto fail;
    /* AN5130: explicit reference threshold/debounce, not a custom step algorithm.
     * BANK_A=4 in FUNC_CFG_EN[7:5]. Always attempt to restore user bank. */
    bool configured = configure(d, BANK, 0x80);
    if (configured) configured = configure(d, 0x0f, 0x10) && configure(d, 0x14, 0x6e);
    if (configured) configured = read_byte(d, 0x0f, &d->snapshot.threshold) &&
        read_byte(d, 0x14, &d->snapshot.debounce);
    bool restored = set(d, BANK, 0);
    if (!configured || !restored) goto fail;
#ifndef WF_POWER_DIAG_PAIRED
    /* The daily owner uses the native low-power accelerometer. Its consumers
     * read registers directly, so keep FIFO in bypass. Bounded probes retain
     * high performance even when they follow a stopped daily session. */
    uint8_t ctrl6;
    if (!continuing(d) || !read_byte(d, CTRL6_C, &ctrl6)) goto fail;
    uint8_t mode = continuous ? ctrl6 | XL_HM_MODE : ctrl6 & ~XL_HM_MODE;
    if ((continuous && !configure(d, FIFO_CTRL5, 0)) ||
        (mode != ctrl6 && !configure(d, CTRL6_C, mode))) goto fail;
#endif
    /* Preparation precedes the experiment's active budget. From the first ODR
     * write onward, check the live deadline and cancellation between stages. */
    d->snapshot.started_ms = d->io.now_ms(d->io.context);
    d->budget_active = !continuous;
    /* 26Hz +/-2g; FUNC_EN + PEDO_EN. Reset bit is NOT self-clearing. */
    if (!configure(d, XL, 0x20) || !configure(d, CTRL10, 0x14) ||
        !configure(d, CTRL10, 0x16) || !configure(d, CTRL10, 0x14) ||
        !continuing(d) || !counter(d, d->io.now_ms(d->io.context)) ||
        !continuing(d) || d->snapshot.steps != 0) goto fail;
    d->snapshot.phase = WF_IMU_RUNNING;
    return true;
fail:
    /* A later cancellation/deadline must not erase an observed I/O failure. */
    (void)wf_imu_pedometer_stop(d, d->io.now_ms(d->io.context),
        d->snapshot.io_errors != initial_errors || d->snapshot.ended == WF_IMU_NO_END
            ? WF_IMU_IO_FAILURE : d->snapshot.ended);
    return false;
}

bool wf_imu_pedometer_begin(wf_imu_pedometer_t *d, uint32_t now, uint32_t duration)
{ return begin(d, now, duration, false); }

bool wf_imu_pedometer_begin_continuous(wf_imu_pedometer_t *d)
{ return d->io.now_ms && begin(d, d->io.now_ms(d->io.context), 0, true); }

static wf_imu_poll_failure_t observe(wf_imu_pedometer_t *d, uint32_t now)
{
    /* These registers do not clear latched wrist events. Never retry the
     * generic bus callback: other readers include destructive source reads. */
    if (d->continuous) {
        const uint8_t regs[] = {BANK, XL, CTRL10};
        const uint8_t values[] = {0, 0x20, d->wrist_enabled ? 0x94 : 0x14};
        for (size_t i = 0; i < sizeof regs; ++i) {
            uint8_t value;
            if (!read_byte(d, regs[i], &value)) return WF_IMU_POLL_TRANSFER;
            if (value != values[i]) { d->failed_reg = regs[i]; return WF_IMU_POLL_CONFIG; }
        }
    }
    uint32_t errors = d->snapshot.io_errors;
    if (counter(d, now)) {
        if (d->continuous) d->snapshot.sampled_ms = d->io.now_ms(d->io.context);
        return WF_IMU_POLL_OK;
    }
    if (d->snapshot.io_errors != errors) return WF_IMU_POLL_TRANSFER;
    d->failed_reg = STEP_H;
    return WF_IMU_POLL_INCOHERENT;
}

static void poll_failure(wf_imu_pedometer_t *d, wf_imu_poll_failure_t reason)
{
    d->snapshot.poll_failure = reason;
    d->snapshot.failure_reg = d->failed_reg;
    d->snapshot.failure_ms = d->io.now_ms(d->io.context);
    d->snapshot.counter_valid = false;
}

void wf_imu_pedometer_poll(wf_imu_pedometer_t *d, uint32_t now)
{
    if (d->snapshot.phase != WF_IMU_RUNNING) return;
    if (d->io.cancelled && d->io.cancelled(d->io.context))
        (void)wf_imu_pedometer_stop(d, now, WF_IMU_USER_STOP);
    else if (!d->continuous && now - d->snapshot.started_ms >= d->snapshot.duration_ms)
        (void)wf_imu_pedometer_stop(d, now, WF_IMU_DEADLINE);
    else {
        wf_imu_poll_failure_t failure = observe(d, now);
        if (failure == WF_IMU_POLL_OK) return;
        poll_failure(d, failure);
        if (d->continuous && failure == WF_IMU_POLL_TRANSFER && d->retry_delay_ms) {
            ++d->snapshot.poll_retries;
            d->retry_delay_ms(d->io.context, 20);
            if (!continuing(d)) {
                (void)wf_imu_pedometer_stop(d, d->io.now_ms(d->io.context), d->snapshot.ended);
                return;
            }
            /* One complete recheck, without begin/reset/configuration writes.
             * Lost configuration is never interpreted as counter wraparound. */
            failure = observe(d, d->io.now_ms(d->io.context));
            if (failure == WF_IMU_POLL_OK) { ++d->snapshot.poll_recoveries; return; }
            poll_failure(d, failure);
        }
        (void)wf_imu_pedometer_stop(d, d->io.now_ms(d->io.context), WF_IMU_IO_FAILURE);
    }
}
