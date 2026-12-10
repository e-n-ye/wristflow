#include "product_audio.h"
#include "product_power.h"
#include <rtdevice.h>
#include <rthw.h>
#include <string.h>
#include "audio_server.h"
#include "bf0_hal.h"
#include "drv_gpio.h"
#include "wristflow_board.h"

#if !defined(AUDIO_USING_MANAGER) || !defined(AUDIO_SPEAKER_USING_CODEC) || \
    defined(PA_USING_AW8155) || defined(PA_USING_AW87390) || defined(PA_USING_AW882XX) || \
    defined(PA_USING_ANT3825) || defined(AUDIO_BT_AUDIO) || defined(SOFTWARE_TX_MIX_ENABLE) || \
    defined(PKG_USING_3MICS) || defined(PKG_USING_SOUNDPLUS)
#error "The fixed Product PCM route requires the on-chip DAC and no SDK PA owner or alternate TX format"
#endif

enum {
    BEEP_RATE = 16000, BEEP_HZ = 1000, BEEP_MS = 300, BEEP_VOLUME = 1,
    BEEP_SAMPLES = BEEP_RATE * BEEP_MS / 1000, FADE_SAMPLES = BEEP_RATE / 100,
    SESSION_MS = 1000,
    /* The locked speaker path uses 960-byte (30 ms) DMA halves at 16 kHz.
     * Allow for the queued halves and the next DMA refill. */
    DRAIN_MS = BEEP_MS + 90, LOAD_SAMPLE_MS = 150,
    /* Alarm/countdown tone: one fixed 50% beep per second for up to 30 s. */
    REMINDER_PERCENT = 50, REMINDER_PERIOD_MS = 1000, REMINDER_MS = 30000,
    REMINDER_RETRY_MS = 50,
    PLAY_REQUEST = 1, REMINDER_WAKE = 2
};

typedef enum {
    END_NONE, END_DONE, END_STOP, END_DEADLINE, END_FAILED, END_EXIT
} audio_end_t;

static struct rt_timer deadline;
static struct rt_event request;
static int16_t pcm[BEEP_SAMPLES];
static rt_tick_t started;
/* Every access to session state and PA output is under the same IRQ lock. */
static bool ready, active, exit_held, pa_on, fault;
static audio_end_t end_reason;
static unsigned preview_percent;
static bool preview_observe;
static uint32_t preview_sequence;
/* Reminder session state shares the same IRQ lock as the beep session. */
static bool reminder_on, reminder_beep;
static uint32_t reminder_id;
static rt_tick_t reminder_started, reminder_next;

typedef struct {
    unsigned valid, mv;
    rt_tick_t begin, end;
} voltage_observation_t;

typedef struct {
    voltage_observation_t before, load, after;
    rt_tick_t queued, muted;
} preview_observation_t;

static preview_observation_t preview_observation;

int __real_rt_pm_run_enter(uint8_t mode);

int __wrap_rt_pm_run_enter(uint8_t mode)
{
    /* The locked SDK's audiosvr requests Medium when the last client closes.
     * Keep the current clocks, including the board's boot MPI dividers. Let
     * the SDK finish clearing its audio scenario and DeepWFI clock override. */
    if (mode == PM_RUN_MODE_MEDIUM_SPEED && mode > rt_pm_run_mode_get() &&
        rt_interrupt_get_nest() == 0) {
        rt_thread_t caller = rt_thread_self();
        if (caller && strncmp(caller->name, "audiosvr", RT_NAME_MAX) == 0)
            return RT_EOK;
    }
    return __real_rt_pm_run_enter(mode);
}

static bool set_pa_locked(bool on)
{
    unsigned value = on ? WF_BOARD_AUDIO_PA_ON_LEVEL : WF_BOARD_AUDIO_PA_OFF_LEVEL;
    HAL_GPIO_WritePin(WF_BOARD_AUDIO_PA_GPIO_INSTANCE, WF_BOARD_AUDIO_PA_EN_NUMBER, (GPIO_PinState)value);
    unsigned latch = HAL_GPIO_ReadPin(WF_BOARD_AUDIO_PA_GPIO_INSTANCE, WF_BOARD_AUDIO_PA_EN_NUMBER);
    pa_on = latch != WF_BOARD_AUDIO_PA_OFF_LEVEL;
    return latch == value;
}

static void end_locked(audio_end_t reason)
{
    if (end_reason == END_NONE && active) end_reason = reason;
    if (!set_pa_locked(false)) fault = true;
}

/* A hard timer can cut CTRL while the audio worker is blocked inside the SDK.
 * It never invokes the server, scheduler-facing IPC or audio resource cleanup. */
static void cutoff(void *context)
{
    (void)context;
    rt_base_t level = rt_hw_interrupt_disable();
    if (active && (end_reason == END_NONE || pa_on)) end_locked(END_DEADLINE);
    rt_hw_interrupt_enable(level);
}

static bool continuing(bool enable)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (active && end_reason == END_NONE && rt_tick_get() - started >= rt_tick_from_millisecond(SESSION_MS))
        end_locked(END_DEADLINE);
    bool allowed = active && end_reason == END_NONE;
    if (allowed && enable && !set_pa_locked(true)) {
        end_locked(END_FAILED);
        allowed = false;
    }
    rt_hw_interrupt_enable(level);
    return allowed;
}

static void render_pcm(unsigned percent)
{
    /* One 1 kHz period at 16 kHz, normalized to a peak of 1638 at 5%. */
    static const int16_t sine[] = {
        0, 627, 1158, 1513, 1638, 1513, 1158, 627,
        0, -627, -1158, -1513, -1638, -1513, -1158, -627
    };
    for (unsigned i = 0; i < BEEP_SAMPLES; ++i) {
        unsigned edge = i < BEEP_SAMPLES / 2 ? i : BEEP_SAMPLES - 1 - i;
        unsigned gain = edge < FADE_SAMPLES ? edge : FADE_SAMPLES;
        pcm[i] = (int16_t)((int32_t)sine[i % (BEEP_RATE / BEEP_HZ)] * (int32_t)gain * (int32_t)percent / (5 * FADE_SAMPLES));
    }
}

static voltage_observation_t observe_vbat(void)
{
    rt_tick_t begin = rt_tick_get() - started;
    wristflow_power_snapshot_t sample = wristflow_product_power_voltage();
    return (voltage_observation_t){sample.voltage_valid, sample.millivolts, begin, rt_tick_get() - started};
}

static void play(unsigned percent, bool observe)
{
    audio_parameter_t format = {
        .write_bits_per_sample = 16,
        .write_channnel_num = 1,
        .write_samplerate = BEEP_RATE,
        .write_cache_size = sizeof pcm + 32
    };
    audio_client_t client = RT_NULL;
    bool complete = false;
    bool attempted_enable = false;

    preview_observation_t observation = {0};
    observe = observe && percent;
    render_pcm(percent ? percent : 5);
    rt_pm_request(PM_SLEEP_MODE_IDLE);
    if (observe && continuing(false)) observation.before = observe_vbat();
    if (continuing(false) && audio_server_set_private_volume(AUDIO_TYPE_ALARM, BEEP_VOLUME) == 0 &&
        continuing(false)) {
        /* SDK starts the DAC with an empty, zero-filled speaker path. The
         * no-op SDK PA hooks leave CTRL low until this call returns. */
        client = audio_open2(AUDIO_TYPE_ALARM, AUDIO_TX, &format, RT_NULL, RT_NULL, AUDIO_DEVICE_SPEAKER);
        if (client) {
            attempted_enable = true;
            if (continuing(true)) {
                rt_thread_mdelay(WF_BOARD_AUDIO_PA_START_MS);
                if (continuing(false) && audio_write(client, (uint8_t *)pcm, sizeof pcm) == (int)sizeof pcm) {
                    if (observe) {
                        observation.queued = rt_tick_get() - started;
                        rt_thread_mdelay(LOAD_SAMPLE_MS);
                        if (continuing(false)) observation.load = observe_vbat();
                        rt_tick_t elapsed = rt_tick_get() - started - observation.queued;
                        rt_tick_t drain = rt_tick_from_millisecond(DRAIN_MS);
                        if (elapsed < drain && continuing(false)) rt_thread_delay(drain - elapsed);
                    } else {
                        rt_thread_mdelay(DRAIN_MS);
                    }
                    complete = continuing(false);
                }
            }
        }
    }

    rt_base_t level = rt_hw_interrupt_disable();
    end_locked(complete ? END_DONE : END_FAILED);
    observation.muted = rt_tick_get() - started;
    rt_hw_interrupt_enable(level);
    if (attempted_enable) rt_thread_mdelay(WF_BOARD_AUDIO_PA_STOP_MS);
    bool closed = !client || audio_close(client) == 0;
    if (observe && complete && closed) observation.after = observe_vbat();
    rt_pm_release(PM_SLEEP_MODE_IDLE);

    level = rt_hw_interrupt_disable();
    rt_timer_stop(&deadline);
    if (!closed) {
        end_reason = END_FAILED;
        fault = true;
    }
    if (observe) preview_observation = observation;
    active = false;
    reminder_beep = false;
    rt_hw_interrupt_enable(level);
}

static bool begin_locked(unsigned percent)
{
    if (!ready || active || exit_held || fault) return false;
    active = true;
    end_reason = END_NONE;
    started = rt_tick_get();
    if (rt_timer_start(&deadline) != RT_EOK) {
        end_locked(END_FAILED);
        active = false;
        return false;
    }
    (void)percent;
    return true;
}

/* Starts a due reminder beep (returns 0) or returns the ticks to wait. */
static rt_int32_t reminder_schedule(bool *start)
{
    *start = false;
    rt_int32_t wait = RT_WAITING_FOREVER;
    rt_base_t level = rt_hw_interrupt_disable();
    if (reminder_on && (exit_held || fault)) reminder_on = false;
    if (reminder_on) {
        rt_tick_t now = rt_tick_get();
        if (now - reminder_started >= (rt_tick_t)rt_tick_from_millisecond(REMINDER_MS)) {
            reminder_on = false;
        } else if ((rt_int32_t)(now - reminder_next) < 0) {
            wait = (rt_int32_t)(reminder_next - now);
        } else if (begin_locked(REMINDER_PERCENT)) {
            reminder_beep = true;
            reminder_next = now + rt_tick_from_millisecond(REMINDER_PERIOD_MS);
            *start = true;
            wait = 0;
        } else {
            /* A preview beep owns the speaker; its queued request runs first. */
            wait = rt_tick_from_millisecond(REMINDER_RETRY_MS);
        }
    }
    rt_hw_interrupt_enable(level);
    return wait;
}

static void audio_worker(void *context)
{
    (void)context;
    for (;;) {
        bool start;
        rt_int32_t wait = reminder_schedule(&start);
        if (start) {
            play(REMINDER_PERCENT, false);
            continue;
        }
        rt_uint32_t events = 0;
        if (rt_event_recv(&request, PLAY_REQUEST | REMINDER_WAKE, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                          wait, &events) == RT_EOK && (events & PLAY_REQUEST)) {
            rt_base_t level = rt_hw_interrupt_disable();
            unsigned percent = preview_percent;
            bool observe = preview_observe;
            rt_hw_interrupt_enable(level);
            play(percent, observe);
        }
    }
}

bool wf_product_audio_start(void)
{
    if (!rt_device_find("pin")) return false;
    rt_pin_mode(WF_BOARD_AUDIO_PA_EN_PIN, PIN_MODE_INPUT);
    rt_pin_write(WF_BOARD_AUDIO_PA_EN_PIN, WF_BOARD_AUDIO_PA_OFF_LEVEL);
    if (HAL_PIN_Set(WF_BOARD_AUDIO_PA_EN_PAD, WF_BOARD_AUDIO_PA_EN_GPIO, PIN_PULLDOWN,
                    WF_BOARD_GPIO_PORT_A) != 0) {
        fault = true;
        return false;
    }
    rt_pin_mode(WF_BOARD_AUDIO_PA_EN_PIN, PIN_MODE_OUTPUT);
    pa_on = rt_pin_read(WF_BOARD_AUDIO_PA_EN_PIN) != WF_BOARD_AUDIO_PA_OFF_LEVEL;
    if (pa_on) {
        fault = true;
        return false;
    }
    rt_timer_init(&deadline, "audcut", cutoff, RT_NULL, rt_tick_from_millisecond(SESSION_MS),
                  RT_TIMER_FLAG_ONE_SHOT | RT_TIMER_FLAG_HARD_TIMER);
    if (rt_event_init(&request, "audreq", RT_IPC_FLAG_PRIO) != RT_EOK) return false;
    rt_thread_t worker = rt_thread_create("wf_audio", audio_worker, RT_NULL, 3072, 20, 10);
    if (worker && rt_thread_startup(worker) == RT_EOK) {
        ready = true;
        return true;
    }
    if (worker) rt_thread_delete(worker);
    rt_event_detach(&request);
    return false;
}

static bool queue_beep(unsigned percent, bool observe)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool accepted = begin_locked(percent);
    if (accepted) {
        preview_percent = percent;
        preview_observe = observe;
        preview_observation = (preview_observation_t){0};
        if (rt_event_send(&request, PLAY_REQUEST) != RT_EOK) {
            end_locked(END_FAILED);
            active = false;
            rt_timer_stop(&deadline);
            accepted = false;
        }
    }
    if (accepted) ++preview_sequence;
    rt_hw_interrupt_enable(level);
    return accepted;
}

static bool beep(unsigned percent) { return queue_beep(percent, true); }
bool wf_product_audio_boot_tone(void) { return queue_beep(REMINDER_PERCENT, false); }

uint32_t wf_product_audio_reminder_start(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    uint32_t id = 0;
    if (ready && !exit_held && !fault) {
        id = ++reminder_id ? reminder_id : ++reminder_id;
        reminder_on = true;
        reminder_started = reminder_next = rt_tick_get();
        if (rt_event_send(&request, REMINDER_WAKE) != RT_EOK) {
            reminder_on = false;
            id = 0;
        }
    }
    rt_hw_interrupt_enable(level);
    return id;
}

void wf_product_audio_reminder_stop(uint32_t id)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (id && id == reminder_id && reminder_on) {
        reminder_on = false;
        if (active && reminder_beep) end_locked(END_STOP);
    }
    rt_hw_interrupt_enable(level);
}

#ifdef WF_POWER_DIAG_PAIRED
bool wf_product_audio_diag_beep(unsigned percent) { return beep(percent); }

void wf_product_audio_diag_clear(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (!active) preview_observation = (preview_observation_t){0};
    rt_hw_interrupt_enable(level);
}

bool wf_product_audio_diag_vbat(unsigned millivolts[3])
{
    rt_base_t level = rt_hw_interrupt_disable();
    preview_observation_t o = preview_observation;
    bool idle = !active;
    rt_hw_interrupt_enable(level);
    millivolts[0] = o.before.valid ? o.before.mv : 0;
    millivolts[1] = o.load.valid ? o.load.mv : 0;
    millivolts[2] = o.after.valid ? o.after.mv : 0;
    return idle && (millivolts[0] || millivolts[1] || millivolts[2]);
}
#endif

void wf_product_audio_hold_for_exit(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    exit_held = true;
    reminder_on = false;
    if (ready) end_locked(END_EXIT);
    rt_hw_interrupt_enable(level);
}

bool wf_product_audio_exit_ready(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    bool confirmed = exit_held && !active && !pa_on && !fault;
    rt_hw_interrupt_enable(level);
    return confirmed;
}

void wf_product_audio_release_exit(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    exit_held = false;
    rt_hw_interrupt_enable(level);
}

static void print_observation(const char *phase, voltage_observation_t value)
{
    rt_kprintf("[audio-vbat] phase=%s valid=%u mv=%u begin=%u end=%u\n", phase,
               value.valid, value.mv, (unsigned)value.begin, (unsigned)value.end);
}

static int wf_audio(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "preview")) {
        rt_base_t level = rt_hw_interrupt_disable();
        unsigned sequence = preview_sequence, percent = preview_percent;
        unsigned busy = active, failed = fault, latch = pa_on, ended = end_reason;
        preview_observation_t observation = preview_observation;
        rt_hw_interrupt_enable(level);
        /* Full-width tick and sequence values can fill the SDK console buffer. */
        char summary[160];
        rt_snprintf(summary, sizeof summary,
                    "[audio-preview] seq=%u percent=%u active=%u fault=%u pa_on_latch=%u end=%u queued=%u muted=%u tick_hz=%u\n",
                    sequence, percent, busy, failed, latch, ended, (unsigned)observation.queued,
                    (unsigned)observation.muted, (unsigned)RT_TICK_PER_SECOND);
        rt_kputs(summary);
        print_observation("before", observation.before);
        print_observation("load", observation.load);
        print_observation("after", observation.after);
        return 0;
    }
    if ((argc == 2 || argc == 3) && !strcmp(argv[1], "beep")) {
        unsigned percent = 0;
        if (argc == 3) {
            if (!strcmp(argv[2], "5")) percent = 5;
            else if (!strcmp(argv[2], "15")) percent = 15;
            else if (!strcmp(argv[2], "30")) percent = 30;
            else if (!strcmp(argv[2], "50")) percent = 50;
            else return -RT_EINVAL;
        }
        bool accepted = beep(percent);
        rt_kprintf("[audio] beep accepted=%u\n", (unsigned)accepted);
        return accepted ? 0 : -RT_ERROR;
    }
    if (argc == 2 && (!strcmp(argv[1], "stop") || !strcmp(argv[1], "status"))) {
        rt_base_t level = rt_hw_interrupt_disable();
        if (!strcmp(argv[1], "stop") && ready) end_locked(END_STOP);
        unsigned available = ready, busy = active, latch = pa_on, held = exit_held, failed = fault;
        unsigned ended = end_reason;
        rt_hw_interrupt_enable(level);
        rt_kprintf("[audio] ready=%u active=%u pa_on_latch=%u exit_hold=%u fault=%u end=%u\n",
                   available, busy, latch, held, failed, ended);
        return failed ? -RT_ERROR : 0;
    }
    rt_kprintf("wf_audio beep [5|15|30|50] | preview | status | stop\n");
    return -RT_EINVAL;
}
MSH_CMD_EXPORT(wf_audio, Bounded local speaker diagnostic);
