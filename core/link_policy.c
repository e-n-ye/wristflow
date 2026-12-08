#include "link_policy.h"
#include <string.h>

static bool pending(const wf_link_policy_t *p)
{ return p->state == WF_LINK_REQUESTING || p->state == WF_LINK_RESTORING; }
static bool low_params(uint16_t interval, uint16_t latency)
{ return interval >= WF_LINK_LOW_MIN && interval <= WF_LINK_LOW_MAX && latency == WF_LINK_LOW_LATENCY; }
static bool want_low(const wf_link_policy_t *p) { return p->enabled && p->idle; }
static bool candidate(const wf_link_policy_t *p)
{
    if (want_low(p))
        return p->state == WF_LINK_PHONE && !p->low_done && p->failures < WF_LINK_MAX_FAILURES &&
               p->interval >= WF_LINK_BALANCED_MIN; /* Leave faster phone-chosen links alone. */
    return p->state == WF_LINK_LOW;
}
static void hold(wf_link_policy_t *p, uint32_t now, uint32_t ms) { p->retry_at = now + ms; p->hold = true; }
static uint32_t backoff(unsigned failures)
{
    uint32_t ms = 1000u << (failures > 6 ? 6 : failures);
    return ms > WF_LINK_BACKOFF_MAX_MS ? WF_LINK_BACKOFF_MAX_MS : ms;
}
static void fail(wf_link_policy_t *p, uint32_t now)
{
    if (p->state == WF_LINK_REQUESTING) {
        p->state = WF_LINK_PHONE;
        hold(p, now, backoff(++p->failures));
    } else if (p->state == WF_LINK_RESTORING) {
        p->state = WF_LINK_LOW; /* Still our LOW link; restore again later. */
        hold(p, now, backoff(++p->restore_failures));
    }
}

void wf_link_init(wf_link_policy_t *p, bool enabled)
{
    memset(p, 0, sizeof *p);
    p->enabled = enabled;
}
void wf_link_enable(wf_link_policy_t *p, bool enabled)
{
    if (p->enabled == enabled) return;
    p->enabled = enabled;
    p->low_done = false; p->failures = 0; p->hold = false;
}
void wf_link_connected(wf_link_policy_t *p, uint16_t interval, uint16_t latency)
{
    ++p->epoch;
    p->connected = true; p->state = WF_LINK_PHONE;
    p->low_done = p->requested_low = p->hold = false;
    p->failures = p->restore_failures = 0;
    p->interval = interval; p->latency = latency;
}
void wf_link_disconnected(wf_link_policy_t *p)
{
    ++p->epoch;
    p->connected = false; p->state = WF_LINK_PHONE;
    p->requested_low = p->hold = false;
}
void wf_link_idle(wf_link_policy_t *p, bool idle)
{
    if (p->idle == idle) return;
    p->idle = idle;
    p->hold = false; /* A display edge acts at once. */
    if (idle) { p->low_done = false; p->failures = 0; }
}
void wf_link_params(wf_link_policy_t *p, uint16_t interval, uint16_t latency)
{
    p->interval = interval; p->latency = latency;
    bool low = low_params(interval, latency);
    if (p->state == WF_LINK_REQUESTING) {
        /* A different answer is the phone's choice: do not ask again this
         * idle period. A late LOW answer to our request is still ours. */
        p->state = low ? WF_LINK_LOW : WF_LINK_PHONE;
        p->low_done = true;
        if (low) p->failures = 0;
    } else if (p->state == WF_LINK_LOW) {
        if (!low) { p->state = WF_LINK_PHONE; p->requested_low = false; }
    } else if (p->state == WF_LINK_RESTORING) {
        p->state = WF_LINK_PHONE; p->restore_failures = 0;
    } else if (low && p->requested_low) {
        p->state = WF_LINK_LOW; /* Confirmation after a timeout. */
    }
}
void wf_link_rejected(wf_link_policy_t *p, uint32_t now)
{
    if (p->state == WF_LINK_REQUESTING) p->requested_low = false;
    fail(p, now);
}
wf_link_action_t wf_link_next(wf_link_policy_t *p, uint32_t now, uint32_t *epoch)
{
    *epoch = p->epoch;
    if (!p->connected) return WF_LINK_NONE;
    if (pending(p) && now - p->sent >= WF_LINK_TIMEOUT_MS) fail(p, now);
    if (pending(p) || !candidate(p)) return WF_LINK_NONE;
    if (p->hold && (int32_t)(now - p->retry_at) < 0) return WF_LINK_NONE;
    p->hold = false;
    return want_low(p) ? WF_LINK_REQUEST_LOW : WF_LINK_REQUEST_BALANCED;
}
void wf_link_result(wf_link_policy_t *p, wf_link_action_t action, uint32_t epoch,
                    wf_link_submit_t result, uint32_t now)
{
    if (epoch != p->epoch || !p->connected || action == WF_LINK_NONE) return;
    bool low = action == WF_LINK_REQUEST_LOW;
    if (result == WF_LINK_SENT) {
        p->state = low ? WF_LINK_REQUESTING : WF_LINK_RESTORING;
        p->sent = now;
        p->requested_low = low;
    } else if (result == WF_LINK_SAME) {
        /* Already there: a LOW link we did not request is not ours to undo. */
        if (low) p->low_done = true;
        else { p->state = WF_LINK_PHONE; p->requested_low = false; }
    } else if (result == WF_LINK_BUSY) {
        hold(p, now, WF_LINK_BUSY_MS);
    } else if (low) {
        hold(p, now, backoff(++p->failures));
    } else {
        hold(p, now, backoff(++p->restore_failures));
    }
}
uint32_t wf_link_wait(const wf_link_policy_t *p, uint32_t now)
{
    if (!p->connected) return 0;
    if (pending(p)) {
        uint32_t elapsed = now - p->sent;
        return elapsed >= WF_LINK_TIMEOUT_MS ? 1 : WF_LINK_TIMEOUT_MS - elapsed;
    }
    if (!candidate(p)) return 0;
    int32_t left = p->hold ? (int32_t)(p->retry_at - now) : 0;
    return left > 0 ? (uint32_t)left : 1;
}
