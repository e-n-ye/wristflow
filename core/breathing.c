#include "breathing.h"

void wristflow_breathing_summary_complete(wristflow_breathing_summary_t *summary,
    uint32_t local_day, unsigned minutes)
{
    if (minutes < 1 || minutes > 5) return;
    summary->last_minutes = (uint8_t)minutes;
    if (!local_day) return;
    if (summary->local_day != local_day) {
        summary->local_day = local_day;
        summary->count = 0;
    }
    if (summary->count < UINT16_MAX) ++summary->count;
}

/* FlashDB provides record integrity; this format is independent of settings v13. */
void wristflow_breathing_summary_encode(const wristflow_breathing_summary_t *summary, uint8_t *record)
{
    record[0] = 1;
    record[1] = summary->last_minutes;
    record[2] = (uint8_t)summary->count;
    record[3] = (uint8_t)(summary->count >> 8);
    for (unsigned i = 0; i < 4; ++i) record[4 + i] = (uint8_t)(summary->local_day >> (i * 8));
}

bool wristflow_breathing_summary_decode(wristflow_breathing_summary_t *summary, const uint8_t *record)
{
    if (record[0] != 1 || record[1] < 1 || record[1] > 5) return false;
    wristflow_breathing_summary_t value = {.last_minutes = record[1],
        .count = record[2] | (uint16_t)record[3] << 8};
    for (unsigned i = 0; i < 4; ++i) value.local_day |= (uint32_t)record[4 + i] << (i * 8);
    if ((value.local_day != 0) != (value.count != 0)) return false;
    *summary = value;
    return true;
}

void wristflow_breathing_init(wristflow_breathing_t *s)
{ if (s) *s = (wristflow_breathing_t){.minutes = 1}; }

bool wristflow_breathing_set_minutes(wristflow_breathing_t *s, unsigned minutes)
{
    if (!s || s->phase != WRISTFLOW_BREATHING_IDLE || minutes < 1 || minutes > 5) return false;
    s->minutes = (uint8_t)minutes;
    return true;
}

void wristflow_breathing_start(wristflow_breathing_t *s, uint32_t now)
{
    if (!s) return;
    s->phase = WRISTFLOW_BREATHING_RUNNING;
    s->elapsed_ms = s->rhythm_ms = 0;
    s->last_tick = now;
}

void wristflow_breathing_update(wristflow_breathing_t *s, uint32_t now)
{
    if (!s || s->phase != WRISTFLOW_BREATHING_RUNNING) return;
    uint32_t delta = now - s->last_tick; /* Unsigned subtraction supports tick wrap. */
    s->last_tick = now;
    uint32_t remaining = s->minutes * 60000U - s->elapsed_ms;
    if (delta >= remaining) {
        s->elapsed_ms += remaining;
        s->phase = WRISTFLOW_BREATHING_COMPLETE;
    } else {
        s->elapsed_ms += delta;
        s->rhythm_ms = (s->rhythm_ms + delta) % 60000U;
    }
}

void wristflow_breathing_pause(wristflow_breathing_t *s, uint32_t now)
{
    wristflow_breathing_update(s, now);
    if (s && s->phase == WRISTFLOW_BREATHING_RUNNING) s->phase = WRISTFLOW_BREATHING_PAUSED;
}

void wristflow_breathing_resume(wristflow_breathing_t *s, uint32_t now)
{
    if (!s || s->phase != WRISTFLOW_BREATHING_PAUSED) return;
    s->last_tick = now;
    s->rhythm_ms = 0; /* Resume visibly at the beginning of an inhale. */
    s->phase = WRISTFLOW_BREATHING_RUNNING;
}

void wristflow_breathing_end(wristflow_breathing_t *s)
{
    if (!s) return;
    s->phase = WRISTFLOW_BREATHING_IDLE;
    s->elapsed_ms = s->rhythm_ms = 0;
}

static unsigned cycle(const wristflow_breathing_t *s)
{ return s ? s->rhythm_ms * 7U % 60000U : 0; }

bool wristflow_breathing_inhaling(const wristflow_breathing_t *s)
{ return cycle(s) < 30000U; }

unsigned wristflow_breathing_expansion(const wristflow_breathing_t *s)
{
    unsigned value = cycle(s);
    return (value < 30000U ? value : 60000U - value) / 30U;
}
