#ifndef WRISTFLOW_FACE_DATE_H
#define WRISTFLOW_FACE_DATE_H

#include "product_state.h"

typedef struct {
    unsigned month;
    unsigned day;
    const char *weekday;
} wristflow_face_date_t;

static inline bool wristflow_face_date(const wristflow_watch_snapshot_t *snapshot,
                                       wristflow_face_date_t *date)
{
    if (snapshot->time_unavailable || snapshot->utc_seconds < WRISTFLOW_TIME_MIN ||
        snapshot->utc_seconds > WRISTFLOW_TIME_MAX) return false;

    unsigned days = (unsigned)(((uint64_t)snapshot->utc_seconds + 28800U) / 86400U);
    unsigned remaining = days;
    unsigned year = 1970;
    bool leap;
    for (;;) {
        leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        unsigned length = leap ? 366 : 365;
        if (remaining < length) break;
        remaining -= length;
        ++year;
    }

    static const unsigned lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    unsigned month = 1;
    while (month <= 12) {
        unsigned length = lengths[month - 1] + (month == 2 && leap);
        if (remaining < length) break;
        remaining -= length;
        ++month;
    }
    static const char *const weekdays[] = {"周四", "周五", "周六", "周日", "周一", "周二", "周三"};
    *date = (wristflow_face_date_t){month, remaining + 1, weekdays[days % 7]};
    return true;
}

#endif
