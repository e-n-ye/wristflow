#ifndef WRISTFLOW_LINK_POLICY_H
#define WRISTFLOW_LINK_POLICY_H
#include <stdbool.h>
#include <stdint.h>
/* Idle connection-interval policy. While the display is not interactive, ask
 * the phone once per idle period for the SDK LOW_POWER level; on wake, undo
 * only a LOW link that the phone confirmed for our own request. A link the
 * phone chose itself (for example a fast DFU link) is never overridden.
 * Units: interval 1.25 ms, time in ms. Callers serialize every call. */
enum {
    WF_LINK_LOW_MIN = 80, WF_LINK_LOW_MAX = 100, WF_LINK_LOW_LATENCY = 2,
    WF_LINK_BALANCED_MIN = 24,
    WF_LINK_MAX_FAILURES = 3,      /* LOW attempts refused per idle period. */
    WF_LINK_TIMEOUT_MS = 61000,    /* SDK abandons a request after 60 s. */
    WF_LINK_BUSY_MS = 1000, WF_LINK_BACKOFF_MAX_MS = 60000
};
typedef enum { WF_LINK_PHONE, WF_LINK_REQUESTING, WF_LINK_LOW, WF_LINK_RESTORING } wf_link_state_t;
typedef enum { WF_LINK_NONE, WF_LINK_REQUEST_LOW, WF_LINK_REQUEST_BALANCED } wf_link_action_t;
typedef enum { WF_LINK_SENT, WF_LINK_SAME, WF_LINK_BUSY, WF_LINK_REFUSED } wf_link_submit_t;
typedef struct {
    wf_link_state_t state;
    bool enabled, connected, idle, low_done, requested_low, hold;
    uint8_t failures, restore_failures;
    uint16_t interval, latency;
    uint32_t epoch, sent, retry_at;
} wf_link_policy_t;
void wf_link_init(wf_link_policy_t *, bool enabled);
void wf_link_enable(wf_link_policy_t *, bool enabled);
void wf_link_connected(wf_link_policy_t *, uint16_t interval, uint16_t latency);
void wf_link_disconnected(wf_link_policy_t *);
void wf_link_idle(wf_link_policy_t *, bool idle);
/* Applied parameters (UPDATE_CONN_PARAM_IND). */
void wf_link_params(wf_link_policy_t *, uint16_t interval, uint16_t latency);
/* A failed UPDATE_CONN_PARAM_CNF for the current request. */
void wf_link_rejected(wf_link_policy_t *, uint32_t now);
/* Next SDK request; *epoch identifies the link it belongs to. */
wf_link_action_t wf_link_next(wf_link_policy_t *, uint32_t now, uint32_t *epoch);
void wf_link_result(wf_link_policy_t *, wf_link_action_t, uint32_t epoch, wf_link_submit_t, uint32_t now);
/* Milliseconds until wf_link_next must run again without an event; 0 = none. */
uint32_t wf_link_wait(const wf_link_policy_t *, uint32_t now);
#endif
