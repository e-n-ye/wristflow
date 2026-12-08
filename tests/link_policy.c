#include "link_policy.h"
#include <assert.h>
#include <stdint.h>

static wf_link_action_t next(wf_link_policy_t *p, uint32_t now, uint32_t *epoch)
{ return wf_link_next(p, now, epoch); }

static void owned_round_trip(void)
{
    wf_link_policy_t p; uint32_t e;
    wf_link_init(&p, true);
    assert(next(&p, 0, &e) == WF_LINK_NONE);           /* Not connected. */
    wf_link_connected(&p, 24, 0);
    assert(next(&p, 0, &e) == WF_LINK_NONE);           /* Display active. */
    wf_link_idle(&p, true);
    assert(next(&p, 1, &e) == WF_LINK_REQUEST_LOW);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 1);
    assert(next(&p, 2, &e) == WF_LINK_NONE && wf_link_wait(&p, 2) == WF_LINK_TIMEOUT_MS - 1);
    wf_link_params(&p, 96, 2);                         /* Phone confirms 120 ms / L2. */
    assert(p.state == WF_LINK_LOW && wf_link_wait(&p, 3) == 0);
    wf_link_idle(&p, false);
    assert(next(&p, 4, &e) == WF_LINK_REQUEST_BALANCED);
    wf_link_result(&p, WF_LINK_REQUEST_BALANCED, e, WF_LINK_SENT, 4);
    wf_link_params(&p, 24, 0);
    assert(p.state == WF_LINK_PHONE && next(&p, 5, &e) == WF_LINK_NONE);
}

static void phone_choice_is_kept(void)
{
    wf_link_policy_t p; uint32_t e;
    wf_link_init(&p, true);
    wf_link_connected(&p, 24, 0);
    wf_link_idle(&p, true);
    assert(next(&p, 0, &e) == WF_LINK_REQUEST_LOW);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 0);
    wf_link_params(&p, 36, 0);                         /* Phone answers with its own choice. */
    assert(p.state == WF_LINK_PHONE && next(&p, 100000, &e) == WF_LINK_NONE);
    wf_link_idle(&p, false);
    assert(next(&p, 100001, &e) == WF_LINK_NONE);       /* Nothing of ours to undo. */

    /* LOW already in place without our request: not ours on wake. */
    wf_link_connected(&p, 90, 2);
    wf_link_idle(&p, true);
    assert(next(&p, 0, &e) == WF_LINK_REQUEST_LOW);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SAME, 0);
    assert(next(&p, 1, &e) == WF_LINK_NONE && p.state == WF_LINK_PHONE);
    wf_link_idle(&p, false);
    assert(next(&p, 2, &e) == WF_LINK_NONE);

    /* A phone-chosen fast link (DFU-like 7.5 ms) is never slowed down. */
    wf_link_connected(&p, 6, 0);
    wf_link_idle(&p, true);
    assert(next(&p, 0, &e) == WF_LINK_NONE && wf_link_wait(&p, 0) == 0);
    wf_link_params(&p, 24, 0);                         /* Phone relaxes it: now eligible. */
    assert(next(&p, 1, &e) == WF_LINK_REQUEST_LOW);

    /* The phone moving our LOW link elsewhere ends our ownership. */
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 1);
    wf_link_params(&p, 80, 2);
    assert(p.state == WF_LINK_LOW);
    wf_link_params(&p, 12, 0);
    wf_link_idle(&p, false);
    assert(p.state == WF_LINK_PHONE && next(&p, 2, &e) == WF_LINK_NONE);
}

static void failures_back_off(void)
{
    wf_link_policy_t p; uint32_t e;
    wf_link_init(&p, true);
    wf_link_connected(&p, 24, 0);
    wf_link_idle(&p, true);
    /* SDK busy: one retry per second, not per worker wake. */
    assert(next(&p, 0, &e) == WF_LINK_REQUEST_LOW);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_BUSY, 0);
    assert(next(&p, 500, &e) == WF_LINK_NONE && wf_link_wait(&p, 500) == 500);
    assert(next(&p, 1000, &e) == WF_LINK_REQUEST_LOW);
    /* Rejected CNF: 2 s backoff. */
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 1000);
    wf_link_rejected(&p, 1100);
    assert(p.state == WF_LINK_PHONE && !p.requested_low);
    assert(next(&p, 3099, &e) == WF_LINK_NONE && next(&p, 3100, &e) == WF_LINK_REQUEST_LOW);
    /* No answer at all: the 60 s SDK timeout counts as a failure, 4 s backoff. */
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 3100);
    assert(next(&p, 3100 + WF_LINK_TIMEOUT_MS - 1, &e) == WF_LINK_NONE);
    uint32_t t = 3100 + WF_LINK_TIMEOUT_MS;
    assert(next(&p, t, &e) == WF_LINK_NONE && p.state == WF_LINK_PHONE && p.failures == 2);
    assert(next(&p, t + 4000, &e) == WF_LINK_REQUEST_LOW);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_REFUSED, t + 4000);
    /* Third refusal ends attempts for this idle period. */
    assert(p.failures == 3 && wf_link_wait(&p, t + 4000) == 0);
    assert(next(&p, t + 1000000, &e) == WF_LINK_NONE);
    /* A new idle period tries again at once. */
    wf_link_idle(&p, false); wf_link_idle(&p, true);
    assert(next(&p, t + 1000001, &e) == WF_LINK_REQUEST_LOW);

    /* A late LOW answer after the timeout is still ours and is undone on wake. */
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 0);
    assert(next(&p, WF_LINK_TIMEOUT_MS, &e) == WF_LINK_NONE && p.state == WF_LINK_PHONE);
    wf_link_idle(&p, false);
    wf_link_params(&p, 100, 2);
    assert(p.state == WF_LINK_LOW && next(&p, WF_LINK_TIMEOUT_MS + 1, &e) == WF_LINK_REQUEST_BALANCED);
    /* A failed restore keeps ownership and retries with backoff. */
    wf_link_result(&p, WF_LINK_REQUEST_BALANCED, e, WF_LINK_SENT, 70000);
    wf_link_rejected(&p, 70000);
    assert(p.state == WF_LINK_LOW && next(&p, 71999, &e) == WF_LINK_NONE);
    assert(next(&p, 72000, &e) == WF_LINK_REQUEST_BALANCED);
    wf_link_result(&p, WF_LINK_REQUEST_BALANCED, e, WF_LINK_SAME, 72000);
    assert(p.state == WF_LINK_PHONE);
}

static void links_and_switch(void)
{
    wf_link_policy_t p; uint32_t e, old;
    wf_link_init(&p, false);                           /* Paired diagnostic default. */
    wf_link_connected(&p, 24, 0);
    wf_link_idle(&p, true);
    assert(next(&p, 0, &e) == WF_LINK_NONE);
    wf_link_enable(&p, true);
    assert(next(&p, 1, &old) == WF_LINK_REQUEST_LOW);
    /* A result for a previous link is ignored. */
    wf_link_disconnected(&p);
    wf_link_connected(&p, 24, 0);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, old, WF_LINK_SENT, 1);
    assert(p.state == WF_LINK_PHONE && next(&p, 2, &e) == WF_LINK_REQUEST_LOW && e != old);
    wf_link_result(&p, WF_LINK_REQUEST_LOW, e, WF_LINK_SENT, 2);
    wf_link_params(&p, 96, 2);
    /* Switching the policy off while idle undoes our LOW link. */
    wf_link_enable(&p, false);
    assert(next(&p, 3, &e) == WF_LINK_REQUEST_BALANCED);
    /* Time wrap. */
    wf_link_result(&p, WF_LINK_REQUEST_BALANCED, e, WF_LINK_BUSY, UINT32_MAX - 100);
    assert(next(&p, UINT32_MAX, &e) == WF_LINK_NONE && next(&p, 900, &e) == WF_LINK_REQUEST_BALANCED);
}

int main(void)
{
    owned_round_trip();
    phone_choice_is_kept();
    failures_back_off();
    links_and_switch();
    return 0;
}
