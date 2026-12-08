#include <assert.h>
#include <rtthread.h>
#include <stdarg.h>
#include <stdio.h>

#define rt_snprintf snprintf
void rt_kputs(const char *text);

enum { RT_TIMER_FLAG_ONE_SHOT = 0, RT_TIMER_FLAG_HARD_TIMER = 0 };
struct rt_timer {
    void (*callback)(void *);
    rt_tick_t period, expires;
};
void rt_timer_init(struct rt_timer *, const char *, void (*)(void *), void *, rt_tick_t, unsigned);
int rt_timer_start(struct rt_timer *);
int rt_timer_stop(struct rt_timer *);

/* The rest of the PM declarations come from the shared Product host double. */
enum {
    PM_RUN_MODE_HIGH_SPEED, PM_RUN_MODE_NORMAL_SPEED,
    PM_RUN_MODE_MEDIUM_SPEED, PM_RUN_MODE_LOW_SPEED
};
uint8_t rt_pm_run_mode_get(void);
rt_err_t rt_thread_delay(rt_tick_t ticks);

#include "../apps/product/src/product_audio.c"

typedef enum {
    NORMAL, TIMER_IN_OPEN, TIMER_IN_WRITE, TIMER_IN_CLOSE, STOP_IN_START,
    EXIT_IN_WRITE, FAIL_VOLUME, FAIL_OPEN, FAIL_WRITE, FAIL_CLOSE, FAIL_PA_LOW
} test_case_t;

static GPIO_TypeDef gpio;
GPIO_TypeDef *hwp_gpio1 = &gpio;
static rt_tick_t now;
static test_case_t test_case;
static unsigned irq, idle, writes, opens, closes, enable_count;
static bool timer_armed, output, event_error;

rt_base_t rt_hw_interrupt_disable(void) { return irq++; }
void rt_hw_interrupt_enable(rt_base_t level) { assert(irq == (unsigned)level + 1); --irq; }
rt_tick_t rt_tick_get(void) { return now; }
rt_tick_t rt_tick_from_millisecond(unsigned ms) { return ms; }

static void advance(rt_tick_t ticks)
{
    if (timer_armed && deadline.expires - now <= ticks) {
        ticks -= deadline.expires - now;
        now = deadline.expires;
        timer_armed = false;
        deadline.callback(NULL);
    }
    now += ticks;
}

rt_err_t rt_thread_delay(rt_tick_t ticks)
{
    assert(!irq && idle && ticks);
    advance(ticks);
    return RT_EOK;
}

wristflow_power_snapshot_t wristflow_product_power_voltage(void)
{
    assert(!irq && idle);
    advance(10);
    return (wristflow_power_snapshot_t){.voltage_valid = true, .millivolts = gpio.latch ? 4050 : 4100};
}

void rt_timer_init(struct rt_timer *timer, const char *name, void (*callback)(void *),
                   void *context, rt_tick_t ticks, unsigned flags)
{
    (void)name;
    assert(!context && ticks == 1000 && flags == 0);
    timer->callback = callback;
    timer->period = ticks;
}
int rt_timer_start(struct rt_timer *timer)
{
    assert(irq && timer == &deadline && !timer_armed);
    timer_armed = true;
    timer->expires = now + timer->period;
    return RT_EOK;
}
int rt_timer_stop(struct rt_timer *timer)
{ assert(irq && timer == &deadline); timer_armed = false; return RT_EOK; }
int rt_event_init(struct rt_event *event, const char *name, unsigned flags)
{ (void)name; (void)flags; event->bits = 0; return RT_EOK; }
int rt_event_detach(struct rt_event *event) { (void)event; return RT_EOK; }
int rt_event_send(struct rt_event *event, unsigned bits)
{
    assert(irq && event == &request && (bits == PLAY_REQUEST || bits == REMINDER_WAKE));
    if (event_error) return -RT_ERROR;
    event->bits |= bits;
    return RT_EOK;
}
int rt_event_recv(struct rt_event *event, unsigned bits, unsigned flags, int wait, rt_uint32_t *seen)
{ (void)event; (void)bits; (void)flags; (void)wait; (void)seen; return -RT_ERROR; }
static struct rt_thread worker;
rt_thread_t rt_thread_create(const char *name, void (*entry)(void *), void *context,
                            unsigned stack, unsigned priority, unsigned slice)
{ (void)name; (void)stack; (void)priority; (void)slice; worker.entry = entry; worker.context = context; return &worker; }
int rt_thread_startup(rt_thread_t thread) { assert(thread == &worker); return RT_EOK; }
int rt_thread_delete(rt_thread_t thread) { assert(thread == &worker); return RT_EOK; }
static struct rt_thread server = { .name = "audiosvr" };
static rt_thread_t caller = &worker;
static unsigned irq_nest, run_changes;
static uint8_t run_mode = PM_RUN_MODE_HIGH_SPEED;

rt_thread_t rt_thread_self(void) { return caller; }
unsigned rt_interrupt_get_nest(void) { return irq_nest; }
uint8_t rt_pm_run_mode_get(void) { return run_mode; }
int __real_rt_pm_run_enter(uint8_t mode)
{
    ++run_changes;
    run_mode = mode;
    return RT_EOK;
}
static bool emit_wire;
void rt_kputs(const char *text)
{
    assert(!irq);
    if (emit_wire) fputs(text, stdout);
}

void rt_kprintf(const char *fmt, ...)
{
    assert(!irq);
    if (!emit_wire) return;
    va_list arguments;
    va_start(arguments, fmt);
    vprintf(fmt, arguments);
    va_end(arguments);
}
rt_device_t rt_device_find(const char *name) { assert(!strcmp(name, "pin")); return &gpio; }
void rt_pm_request(unsigned mode) { assert(!irq && mode == PM_SLEEP_MODE_IDLE && !idle++); }
void rt_pm_release(unsigned mode) { assert(!irq && mode == PM_SLEEP_MODE_IDLE && idle-- == 1); }
void rt_pin_mode(rt_base_t pin, rt_base_t mode)
{ assert(pin == WF_BOARD_AUDIO_PA_EN_PIN && !gpio.latch); output = mode == PIN_MODE_OUTPUT; }
void rt_pin_write(rt_base_t pin, rt_base_t level)
{ assert(pin == WF_BOARD_AUDIO_PA_EN_PIN && !output && level == 0); gpio.latch = (unsigned)level; }
int rt_pin_read(rt_base_t pin) { assert(pin == WF_BOARD_AUDIO_PA_EN_PIN && output); return (int)gpio.latch; }
int HAL_PIN_Set(int pad, int mux, int pull, int port)
{
    assert(pad == WF_BOARD_AUDIO_PA_EN_PAD && mux == WF_BOARD_AUDIO_PA_EN_GPIO);
    assert(pull == PIN_PULLDOWN && port == WF_BOARD_GPIO_PORT_A && !output);
    return RT_EOK;
}
void HAL_GPIO_WritePin(GPIO_TypeDef *instance, uint16_t pin, GPIO_PinState level)
{
    assert(irq && output && instance == &gpio && pin == WF_BOARD_AUDIO_PA_EN_NUMBER);
    if (level) {
        assert(timer_armed && idle && !exit_held && end_reason == END_NONE);
        ++enable_count;
    }
    if (level || test_case != FAIL_PA_LOW) gpio.latch = level;
}
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *instance, uint16_t pin)
{ assert(irq && instance == &gpio && pin == WF_BOARD_AUDIO_PA_EN_NUMBER); return gpio.latch; }

static int command(char *verb)
{
    char name[] = "wf_audio";
    char *argv[] = { name, verb };
    return wf_audio(2, argv);
}
int rt_thread_mdelay(rt_int32_t ms)
{
    assert(!irq && idle && ms > 0);
    if (ms == WF_BOARD_AUDIO_PA_START_MS && test_case == STOP_IN_START) {
        char stop[] = "stop";
        assert(gpio.latch && command(stop) == 0 && !gpio.latch);
    }
    advance((rt_tick_t)ms);
    return RT_EOK;
}
int audio_server_set_private_volume(int type, uint8_t volume)
{
    assert(!irq && type == AUDIO_TYPE_ALARM && volume == 1 && !gpio.latch);
    return test_case == FAIL_VOLUME ? -1 : 0;
}
audio_client_t audio_open2(int type, int mode, audio_parameter_t *format,
                           void *callback, void *context, int device)
{
    ++opens;
    assert(!irq && type == AUDIO_TYPE_ALARM && mode == AUDIO_TX && device == AUDIO_DEVICE_SPEAKER);
    assert(!gpio.latch && !callback && !context && idle);
    assert(format->write_bits_per_sample == 16 && format->write_channnel_num == 1);
    assert(format->write_samplerate == 16000 && format->write_cache_size > 9600);
    if (test_case == TIMER_IN_OPEN) {
        advance(1000);
        assert(!gpio.latch && end_reason == END_DEADLINE && !beep(0));
    }
    return test_case == FAIL_OPEN ? NULL : &gpio;
}
int audio_write(audio_client_t client, uint8_t *data, uint32_t size)
{
    ++writes;
    assert(!irq && gpio.latch && client == &gpio && data == (uint8_t *)pcm && size == 9600);
    if (test_case == TIMER_IN_WRITE) {
        advance(850);
        assert(!gpio.latch && now - started == 1000 && !beep(0));
    }
    if (test_case == EXIT_IN_WRITE) {
        wf_product_audio_hold_for_exit();
        assert(!gpio.latch && !beep(0) && !wf_product_audio_exit_ready());
    }
    return test_case == FAIL_WRITE ? (int)size / 2 : (int)size;
}
int audio_close(audio_client_t client)
{
    ++closes;
    assert(!irq && client == &gpio && idle && !beep(0));
    assert(!gpio.latch || test_case == FAIL_PA_LOW);
    if (test_case == TIMER_IN_CLOSE) {
        advance(1000);
        assert(!gpio.latch && active && !beep(0));
    }
    if (test_case == FAIL_CLOSE) return -1;
    /* The last client's SDK cleanup requests Medium in the server thread. */
    caller = &server;
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED) == RT_EOK);
    caller = &worker;
    return 0;
}

static void run_play(test_case_t scenario, audio_end_t reason, unsigned playback, unsigned en_count)
{
    test_case = scenario;
    unsigned prev_writes = writes, prev_enables = enable_count;
    assert(beep(0) && !beep(0) && !gpio.latch);
    assert(request.bits == PLAY_REQUEST);
    request.bits = 0;
    uint8_t before = run_mode;
    unsigned before_changes = run_changes;
    play(0, false);
    assert(run_mode == before && run_changes == before_changes);
    assert(end_reason == reason && !active && !idle && !timer_armed);
    assert(writes - prev_writes == playback && enable_count - prev_enables == en_count);
    if (scenario != FAIL_PA_LOW) assert(!gpio.latch);
}

static int preview_wire(void)
{
    char name[] = "wf_audio", verb[] = "beep";
    char *levels[] = {"5", "15", "30", "50"};
    const unsigned percents[] = {5, 15, 30, 50};
    emit_wire = true;
    assert(wf_product_audio_start());
    preview_sequence = UINT32_MAX - 1;
    preview_percent = 50;
    preview_observation.queued = preview_observation.muted = UINT32_MAX;
    for (unsigned i = 0; i < sizeof percents / sizeof percents[0]; ++i) {
        puts(">>> wf_audio preview");
        if (command("preview") != 0) return 1;
        char *argv[] = {name, verb, levels[i]};
        printf(">>> wf_audio beep %s\n", levels[i]);
        if (wf_audio(3, argv) != 0) return 1;
        puts(">>> wf_audio preview");
        if (command("preview") != 0) return 1;
        request.bits = 0;
        play(percents[i], true);
        puts(">>> wf_audio preview");
        if (command("preview") != 0) return 1;
    }
    return 0;
}

int main(int argc, char **options)
{
    if (argc == 2 && !strcmp(options[1], "--preview-wire")) return preview_wire();
    assert(!beep(0) && wf_product_audio_start());
    assert(!gpio.latch && !opens && !writes && !closes);
    render_pcm(5);
    assert(!pcm[0] && !pcm[BEEP_SAMPLES - 1] && pcm[4] > 0 && pcm[4] < 1638);
    assert(pcm[164] == 1638 && pcm[172] == -1638 && pcm[164 + 16] == pcm[164]);
    for (unsigned i = 0; i < BEEP_SAMPLES; ++i) assert(pcm[i] >= -1638 && pcm[i] <= 1638);

    for (unsigned percent = 5; percent <= 50; percent += 5) {
        if (percent != 5 && percent != 15 && percent != 30 && percent != 50) continue;
        assert(beep(percent));
        request.bits = 0;
        play(percent, true);
        assert(!active && !gpio.latch && end_reason == END_DONE);
        assert(pcm[164] == 1638 * (int)percent / 5 && pcm[172] == -pcm[164]);
        assert(preview_observation.before.mv == 4100 && preview_observation.after.mv == 4100);
        assert(preview_observation.load.mv == 4050 && preview_observation.load.valid);
        assert(preview_observation.load.begin >= preview_observation.queued + LOAD_SAMPLE_MS);
        assert(preview_observation.muted - preview_observation.queued == DRAIN_MS);
    }
    char name[] = "wf_audio", verb[] = "beep", invalid[] = "51";
    char *argv[] = {name, verb, invalid};
    assert(wf_audio(3, argv) == -RT_EINVAL && !active && !gpio.latch);

    /* Other threads and interrupts retain the SDK's run-mode policy. */
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED) == RT_EOK);
    assert(run_mode == PM_RUN_MODE_MEDIUM_SPEED && run_changes == 1);
    caller = &server;
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_HIGH_SPEED) == RT_EOK);
    assert(run_mode == PM_RUN_MODE_HIGH_SPEED && run_changes == 2);
    irq_nest = 1;
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED) == RT_EOK);
    assert(run_mode == PM_RUN_MODE_MEDIUM_SPEED && run_changes == 3);
    irq_nest = 0;
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_NORMAL_SPEED) == RT_EOK);
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED) == RT_EOK);
    assert(run_mode == PM_RUN_MODE_NORMAL_SPEED && run_changes == 4);
    caller = &worker;
    assert(__wrap_rt_pm_run_enter(PM_RUN_MODE_HIGH_SPEED) == RT_EOK);

    now = UINT32_MAX - 200;
    run_play(NORMAL, END_DONE, 1, 1);
    run_play(TIMER_IN_OPEN, END_DEADLINE, 0, 0);
    run_play(TIMER_IN_WRITE, END_DEADLINE, 1, 1);
    run_play(TIMER_IN_CLOSE, END_DONE, 1, 1);
    run_play(STOP_IN_START, END_STOP, 0, 1);
    run_play(EXIT_IN_WRITE, END_EXIT, 1, 1);
    assert(wf_product_audio_exit_ready() && !beep(0));
    wf_product_audio_release_exit();
    assert(!wf_product_audio_exit_ready());
    run_play(FAIL_VOLUME, END_FAILED, 0, 0);
    run_play(FAIL_OPEN, END_FAILED, 0, 0);
    run_play(FAIL_WRITE, END_FAILED, 1, 1);

    /* Reminder tone: one 50% beep per second for 30 s, without VBAT observation. */
    {
        bool start;
        test_case = NORMAL;
        uint32_t id = wf_product_audio_reminder_start();
        assert(id && request.bits == REMINDER_WAKE);
        request.bits = 0;
        rt_tick_t begin = now;
        unsigned beeps = 0, prev_writes = writes;
        preview_observation.queued = 7;
        for (;;) {
            rt_int32_t wait = reminder_schedule(&start);
            if (start) {
                assert(wait == 0 && active && reminder_beep && now - begin == beeps * 1000u);
                play(REMINDER_PERCENT, false);
                assert(end_reason == END_DONE && !active && !reminder_beep && !gpio.latch);
                ++beeps;
                continue;
            }
            if (wait == RT_WAITING_FOREVER) break;
            assert(wait > 0 && wait < 1000);
            advance((rt_tick_t)wait);
        }
        assert(beeps == 30 && writes - prev_writes == 30 && !reminder_on);
        assert(pcm[164] == 1638 * REMINDER_PERCENT / 5 && preview_observation.queued == 7);
        wf_product_audio_reminder_stop(id); /* Finished sessions ignore a late cancel. */

        /* A stale id is ignored; the live id mutes the beep it owns. */
        uint32_t next = wf_product_audio_reminder_start();
        assert(next && next != id);
        request.bits = 0;
        assert(reminder_schedule(&start) == 0 && start);
        wf_product_audio_reminder_stop(id);
        assert(reminder_on && end_reason == END_NONE);
        prev_writes = writes;
        unsigned prev_enables = enable_count;
        wf_product_audio_reminder_stop(next);
        play(REMINDER_PERCENT, false);
        assert(end_reason == END_STOP && writes == prev_writes && enable_count == prev_enables);
        assert(reminder_schedule(&start) == RT_WAITING_FOREVER && !start);

        /* A preview beep keeps the speaker; the reminder retries after it. */
        next = wf_product_audio_reminder_start();
        request.bits = 0;
        assert(beep(0));
        assert(reminder_schedule(&start) == REMINDER_RETRY_MS && !start);
        request.bits = 0;
        play(0, true);
        assert(reminder_schedule(&start) == 0 && start && reminder_beep);
        play(REMINDER_PERCENT, false);
        wf_product_audio_reminder_stop(next);
        assert(reminder_schedule(&start) == RT_WAITING_FOREVER && !start);

        /* Exit hold ends the session and refuses new ones until released. */
        next = wf_product_audio_reminder_start();
        request.bits = 0;
        wf_product_audio_hold_for_exit();
        assert(!wf_product_audio_reminder_start());
        assert(reminder_schedule(&start) == RT_WAITING_FOREVER && !start && !reminder_on);
        wf_product_audio_release_exit();
        event_error = true;
        assert(!wf_product_audio_reminder_start() && !reminder_on);
        event_error = false;
    }

    assert(beep(0));
    unsigned prev_opens = opens;
    advance(1000);
    request.bits = 0;
    play(0, false);
    assert(end_reason == END_DEADLINE && prev_opens == opens && !active);

    event_error = true;
    assert(!beep(0) && end_reason == END_FAILED && !active && !timer_armed);
    event_error = false;
    run_play(FAIL_CLOSE, END_FAILED, 1, 1);
    assert(fault && !beep(0));
    fault = false; /* Simulate reset before injecting a separate PA hardware failure. */
    run_play(FAIL_PA_LOW, END_DONE, 1, 1);
    assert(fault && !beep(0));
    test_case = NORMAL;
    char stop[] = "stop";
    assert(command(stop) < 0 && !gpio.latch && !beep(0));
    return 0;
}
