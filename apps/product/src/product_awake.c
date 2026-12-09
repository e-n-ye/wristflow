#include "product_awake.h"
#include "product_pm.h"
#include "ui_shell.h"
#include <rthw.h>
#include <string.h>
#ifdef RT_USING_FINSH
#include <finsh.h>
#endif

#define AWAKE_MAX_SECONDS 1200u
#define AWAKE_REQUEST_MS 1500u

typedef struct {
    uint32_t token;
    unsigned seconds;
    rt_tick_t queued_at;
    bool start, renew;
} awake_request_t;

/* The shell only writes this mailbox. The UI thread owns the display lease. */
static awake_request_t pending;
static volatile uint32_t owner_token;
static uint32_t wake_ack;
static rt_tick_t owner_started;
static char owner;

bool wf_product_awake_active(void)
{
    return owner_token != 0;
}

static void reply(uint32_t token, const char *result)
{
    rt_kprintf("[wf-awake] token=%08lx result=%s\n", (unsigned long)token, result);
}

#ifdef RT_USING_FINSH
static uint32_t decode_token(const char *text)
{
    if (strlen(text) != 8) return 0;
    uint32_t token = 0;
    for (; *text; ++text) {
        unsigned digit;
        if (*text >= '0' && *text <= '9') digit = *text - '0';
        else if (*text >= 'a' && *text <= 'f') digit = *text - 'a' + 10;
        else return 0;
        token = (token << 4) | digit;
    }
    return token;
}

static unsigned decode_seconds(const char *text)
{
    unsigned seconds = 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return 0;
        seconds = seconds * 10 + (*text - '0');
        if (seconds > AWAKE_MAX_SECONDS) return 0;
    }
    return seconds;
}

static int wf_awake(int argc, char **argv)
{
    bool start = argc == 4 && !strcmp(argv[1], "start");
    bool renew = argc == 4 && !strcmp(argv[1], "renew");
    bool stop = argc == 3 && !strcmp(argv[1], "stop");
    uint32_t token = start || renew || stop ? decode_token(argv[2]) : 0;
    unsigned seconds = start || renew ? decode_seconds(argv[3]) : 0;
    if (!token || ((start || renew) && !seconds)) {
        rt_kprintf("wf_awake start|renew <8 hex digits> <1..1200 seconds> | stop <8 hex digits>\n");
        return -RT_EINVAL;
    }
    rt_base_t level = rt_hw_interrupt_disable();
    bool busy = pending.token != 0;
    if (!busy) pending = (awake_request_t){token, seconds, rt_tick_get(), start, renew};
    rt_hw_interrupt_enable(level);
    if (busy) reply(token, "busy");
    else wristflow_product_event_send(WF_EVENT_LAB_AWAKE);
    return RT_EOK;
}
MSH_CMD_EXPORT(wf_awake, Start or stop one temporary screen hold over UART);
#endif

static void active(uint32_t token)
{
    rt_kprintf("[wf-awake] token=%08lx renew=1\n", (unsigned long)token);
    reply(token, "active");
}

static void expired(void *context)
{
    (void)context;
    owner_token = 0;
    wake_ack = 0;
}

bool wf_product_awake_apply(wristflow_ui_shell_t *shell, bool eligible, bool screen_off)
{
    rt_base_t level = rt_hw_interrupt_disable();
    awake_request_t request = pending;
    pending.token = 0;
    rt_hw_interrupt_enable(level);
    if (!request.token) return false;

    if (!request.start && !request.renew) {
        if (owner_token == request.token) {
            wristflow_ui_shell_release_awake(shell, &owner);
            expired(NULL);
            reply(request.token, "stopped");
        } else reply(request.token, owner_token ? "other_owner" : "inactive");
        return false;
    }
    if (rt_tick_get() - request.queued_at > rt_tick_from_millisecond(AWAKE_REQUEST_MS)) {
        reply(request.token, "expired");
        return false;
    }
    if (request.renew && owner_token != request.token) {
        reply(request.token, owner_token ? "other_owner" : "inactive");
        return false;
    }
    if (!eligible || (owner_token && !request.renew) || wristflow_ui_shell_endurance(shell) ||
        wristflow_ui_shell_reminder_active(shell)) {
        reply(request.token, "busy");
        return false;
    }
    rt_tick_t now = rt_tick_get();
    rt_tick_t maximum = rt_tick_from_millisecond(AWAKE_MAX_SECONDS * 1000u);
    rt_tick_t elapsed = request.renew ? now - owner_started : 0;
    unsigned seconds_left = elapsed < maximum ? (maximum - elapsed) / RT_TICK_PER_SECOND : 0;
    if (request.seconds > seconds_left) {
        reply(request.token, "expired");
        return false;
    }
    uint32_t duration = request.seconds * 1000u;
    if (request.renew) {
        reply(request.token, wristflow_ui_shell_renew_awake(shell, &owner, duration) ? "renewed" : "expired");
        return false;
    }
    if (!wristflow_ui_shell_acquire_awake(shell, &owner, "serial-lab", duration, expired)) {
        reply(request.token, "busy");
        return false;
    }
    owner_started = now;
    owner_token = request.token;
    if (screen_off) wake_ack = request.token;
    else active(request.token);
    return screen_off;
}

void wf_product_awake_screen_on(void)
{
    if (wake_ack) active(wake_ack);
    wake_ack = 0;
}
