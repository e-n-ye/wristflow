#include "alarm.h"
#include <string.h>

void wristflow_alarms_init(wristflow_alarms_t *alarms)
{
    if (!alarms) return;
    memset(alarms, 0, sizeof *alarms);
    alarms->next_id = 1;
}

bool wristflow_alarm_next(const wristflow_alarms_t *alarms, uint32_t day, unsigned minute_of_day,
    wristflow_alarm_t *next)
{
    if (!alarms || !next || minute_of_day >= 1440U) return false;
    unsigned best = UINT32_MAX;
    for (unsigned i = 0; i < alarms->count && i < WRISTFLOW_ALARM_CAPACITY; ++i) {
        const wristflow_alarm_t *alarm = &alarms->entries[i];
        if (!alarm->enabled || !wristflow_alarm_valid(alarm)) continue;
        unsigned at = alarm->hour * 60U + alarm->minute;
        for (unsigned offset = 0; offset < 8U; ++offset) {
            /* Day 0 (1970-01-01) was a Thursday; bit 0 is Monday. */
            if (alarm->weekdays && !(alarm->weekdays & (1U << ((day + offset + 3U) % 7U)))) continue;
            if (offset == 0 && at <= minute_of_day) continue;
            unsigned distance = offset * 1440U + at - minute_of_day;
            if (distance < best) { best = distance; *next = *alarm; }
            break;
        }
    }
    return best != UINT32_MAX;
}

bool wristflow_alarm_valid(const wristflow_alarm_t *alarm)
{
    return alarm && alarm->hour < 24 && alarm->minute < 60 &&
        (alarm->weekdays & ~WRISTFLOW_ALARM_DAILY) == 0;
}

static int index_of(const wristflow_alarms_t *alarms, uint32_t id)
{
    if (!alarms || !id || alarms->count > WRISTFLOW_ALARM_CAPACITY) return -1;
    for (unsigned i = 0; i < alarms->count; ++i)
        if (alarms->entries[i].id == id) return (int)i;
    return -1;
}

const wristflow_alarm_t *wristflow_alarm_find(const wristflow_alarms_t *alarms, uint32_t id)
{
    int index = index_of(alarms, id);
    return index < 0 ? NULL : &alarms->entries[index];
}

bool wristflow_alarm_add(wristflow_alarms_t *alarms, const wristflow_alarm_t *draft, uint32_t *id)
{
    if (!alarms || !wristflow_alarm_valid(draft) ||
        alarms->count >= WRISTFLOW_ALARM_CAPACITY || !alarms->next_id ||
        wristflow_alarm_find(alarms, alarms->next_id)) return false;
    wristflow_alarm_t created = *draft;
    created.id = alarms->next_id++;
    created.enabled = true;
    alarms->entries[alarms->count++] = created;
    if (id) *id = created.id;
    return true;
}

bool wristflow_alarm_edit(wristflow_alarms_t *alarms, uint32_t id, const wristflow_alarm_t *draft)
{
    int index = index_of(alarms, id);
    if (index < 0 || !wristflow_alarm_valid(draft)) return false;
    wristflow_alarm_t changed = *draft;
    changed.id = id;
    changed.enabled = alarms->entries[index].enabled;
    alarms->entries[index] = changed;
    return true;
}

bool wristflow_alarm_enable(wristflow_alarms_t *alarms, uint32_t id, bool enabled)
{
    int index = index_of(alarms, id);
    if (index < 0) return false;
    alarms->entries[index].enabled = enabled;
    return true;
}

bool wristflow_alarm_remove(wristflow_alarms_t *alarms, uint32_t id)
{
    int index = index_of(alarms, id);
    if (index < 0) return false;
    for (unsigned i = (unsigned)index; i + 1 < alarms->count; ++i)
        alarms->entries[i] = alarms->entries[i + 1];
    memset(&alarms->entries[--alarms->count], 0, sizeof alarms->entries[0]);
    return true;
}
