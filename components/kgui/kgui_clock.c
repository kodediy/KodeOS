/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_clock.c
 * @brief The Time page's arithmetic (kgui_clock.h).
 */
#include "kgui_clock.h"

#include <stddef.h>
#include <string.h>

#include "kode_log.h"

/** February, as struct tm counts the months. */
#define CLOCK_FEB          1
/** February's days in a leap year. */
#define CLOCK_FEB_LEAP     29U
/** A year divisible by this is a leap year... */
#define CLOCK_LEAP_EVERY   4
/** ...unless it is divisible by this... */
#define CLOCK_LEAP_CENTURY 100
/** ...unless it is divisible by this as well. */
#define CLOCK_LEAP_400     400

/** Seconds in a minute, an hour and a day. */
#define CLOCK_MINUTE_S     60
#define CLOCK_HOUR_S       3600    /**< An hour. */
#define CLOCK_DAY_S        86400   /**< A day. */
/** The year days are counted from. */
#define CLOCK_EPOCH_YEAR   1970
/** 1970-01-01's day of the week, Sunday being 0. */
#define CLOCK_EPOCH_WDAY   4
#define CLOCK_YEAR_DAYS    365     /**< Days in a common year. */
#define CLOCK_WEEK_DAYS    7       /**< Days in a week. */
/** When the clocks change, for a rule that does not say: two in the morning. */
#define CLOCK_RULE_TIME_S  (2 * CLOCK_HOUR_S)
#define CLOCK_NUMBER_MAX   999     /**< No number in a TZ string is larger. */

/** @brief The day a zone's clocks change on: "Mm.w.d/time". */
typedef struct {
    int32_t month;   /**< 1 to 12. */
    int32_t week;    /**< Which of the month's, 5 for the last. */
    int32_t wday;    /**< The day of the week, Sunday being 0. */
    int32_t time_s;  /**< The local second of that day. */
} clock_rule_t;

/** @brief One zone: the words its row shows and the POSIX TZ string. */
typedef struct {
    const char *label;  /**< The row's words and the log's. */
    const char *tz;     /**< The POSIX TZ string the clock runs in there. */
} clock_zone_t;

/*
 * West to east. Summer time where the place keeps it and left out where it
 * does not: Mexico City keeps none, so it is not Chicago, and neither do
 * Bogota and Lima, so they are not New York.
 */
static const clock_zone_t s_zones[] = {
    { "Honolulu",         "HST10"                        },
    { "Los Angeles",      "PST8PDT,M3.2.0,M11.1.0"       },
    { "Denver",           "MST7MDT,M3.2.0,M11.1.0"       },
    { "Chicago",          "CST6CDT,M3.2.0,M11.1.0"       },
    { "Mexico City",      "CST6"                         },
    { "New York",         "EST5EDT,M3.2.0,M11.1.0"       },
    { "Bogota, Lima",     "<-05>5"                       },
    { "Sao Paulo",        "<-03>3"                       },
    { "UTC",              KGUI_CLOCK_ZONE_UTC            },
    { "London, Lisbon",   "GMT0BST,M3.5.0/1,M10.5.0"     },
    { "Madrid, Paris",    "CET-1CEST,M3.5.0,M10.5.0/3"   },
    { "Athens",           "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    { "Johannesburg",     "SAST-2"                       },
    { "Istanbul",         "<+03>-3"                      },
    { "Moscow",           "MSK-3"                        },
    { "Dubai",            "<+04>-4"                      },
    { "Mumbai",           "IST-5:30"                     },
    { "Bangkok",          "<+07>-7"                      },
    { "Beijing, Perth",   "<+08>-8"                      },
    { "Tokyo, Seoul",     "JST-9"                        },
    { "Sydney",           "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { "Auckland",         "NZST-12NZDT,M9.5.0,M4.1.0/3"  },
};

/** How many zones s_zones holds. */
#define CLOCK_ZONE_COUNT  ((uint8_t)(sizeof(s_zones) / sizeof(s_zones[0])))
_Static_assert(KGUI_CLOCK_ZONES == CLOCK_ZONE_COUNT, "KGUI_CLOCK_ZONES counts s_zones");

/** @brief A value one step round 0 to @p n - 1. */
static int32_t clock_round(int32_t v, int32_t n, int8_t dir)
{
    int32_t step = 1;

    if ( 0 > dir )
    {
        step = n - 1;
    }
    return (v + step) % n;
}

/** @brief Bring the day down to the last its month has. */
static void clock_trim_day(struct tm *t)
{
    int32_t const last = (int32_t)kgui_clock_month_days((int32_t)t->tm_year + KGUI_CLOCK_TM_YEAR0,
                                                         (int32_t)t->tm_mon);

    if ( last < (int32_t)t->tm_mday )
    {
        t->tm_mday = (int)last;
    }
}

uint8_t kgui_clock_month_days(int32_t year, int32_t mon)
{
    static const uint8_t DAYS[KGUI_CLOCK_MONTHS] = {
        31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U,
    };
    uint8_t days = 0U;

    if ( (0 <= mon) && (KGUI_CLOCK_MONTHS > mon) )
    {
        days = DAYS[mon];
        if ( (CLOCK_FEB == mon)
            && ((0 == (year % CLOCK_LEAP_400))
                || ((0 == (year % CLOCK_LEAP_EVERY)) && (0 != (year % CLOCK_LEAP_CENTURY)))) )
        {
            days = CLOCK_FEB_LEAP;
        }
    }
    return days;
}

bool kgui_clock_step(struct tm *t, kgui_clock_field_t field, int8_t dir)
{
    bool moved = false;

    if ( NULL == t )
    {
        return false;
    }
    switch ( field )
    {
        case KGUI_CLOCK_HOUR: {
            t->tm_hour = (int)clock_round((int32_t)t->tm_hour, KGUI_CLOCK_HOURS, dir);
            moved      = true;
            break;
        }
        case KGUI_CLOCK_MINUTE: {
            t->tm_min = (int)clock_round((int32_t)t->tm_min, KGUI_CLOCK_MINUTES, dir);
            moved     = true;
            break;
        }
        case KGUI_CLOCK_DAY: {
            int32_t const last = (int32_t)kgui_clock_month_days((int32_t)t->tm_year + KGUI_CLOCK_TM_YEAR0,
                                                                (int32_t)t->tm_mon);

            if ( 0 < last )
            {
                /* Days count from 1: round the day less one. */
                t->tm_mday = (int)(clock_round((int32_t)t->tm_mday - 1, last, dir) + 1);
                moved      = true;
            }
            break;
        }
        case KGUI_CLOCK_MONTH: {
            t->tm_mon = (int)clock_round((int32_t)t->tm_mon, KGUI_CLOCK_MONTHS, dir);
            clock_trim_day(t);
            moved = true;
            break;
        }
        case KGUI_CLOCK_YEAR: {
            int32_t year = (int32_t)t->tm_year + KGUI_CLOCK_TM_YEAR0;

            if ( 0 > dir )
            {
                year -= 1;
            }
            else
            {
                year += 1;
            }
            if ( (KGUI_CLOCK_YEAR_MIN <= year) && (KGUI_CLOCK_YEAR_MAX >= year) )
            {
                t->tm_year = (int)(year - KGUI_CLOCK_TM_YEAR0);
                clock_trim_day(t);
                moved = true;
            }
            break;
        }
        default: {
            /* No row steps anything else. */
            break;
        }
    }
    return moved;
}

kgui_clock_field_t kgui_clock_field_beside(kgui_clock_field_t field, int8_t dir)
{
    static const kgui_clock_field_t ROUND[] = {
        KGUI_CLOCK_HOUR, KGUI_CLOCK_MINUTE, KGUI_CLOCK_DAY, KGUI_CLOCK_MONTH, KGUI_CLOCK_YEAR,
    };
    size_t const parts = sizeof(ROUND) / sizeof(ROUND[0]);
    size_t       to    = (size_t)field + 1U;

    if ( 0 > dir )
    {
        to = ((size_t)field + parts) - 1U;
    }
    return ROUND[to % parts];
}

bool kgui_clock_utc_of(struct tm const *local, int64_t *utc_s)
{
    struct tm t;
    int64_t   when;
    bool      ok = false;

    if ( (NULL == local) || (NULL == utc_s) )
    {
        return false;
    }
    t          = *local;
    t.tm_isdst = -1;
    /* mktime()'s -1 for a time it cannot convert is below the floor too.
     * The floor is khal_time_wall_known()'s: a second the clock counts as
     * known is after it, never on it. */
    when       = (int64_t)mktime(&t);
    if ( ((int64_t)KODE_CLOCK_KNOWN_AFTER_S < when) && (KGUI_CLOCK_UTC_END_S > when) )
    {
        *utc_s = when;
        ok     = true;
    }
    return ok;
}

bool kgui_clock_step_to(struct tm const *from, kgui_clock_field_t field, int8_t dir,
                        int64_t *utc_s)
{
    struct tm t;
    int64_t   was  = 0;
    int64_t   when = 0;
    bool      ok   = false;
    bool      known;

    if ( (NULL == from) || (NULL == utc_s) )
    {
        return false;
    }
    known = kgui_clock_utc_of(from, &was);
    t     = *from;
    if ( kgui_clock_step(&t, field, dir) )
    {
        ok = kgui_clock_utc_of(&t, &when);
    }
    if ( ok && known && (was == when) && (KGUI_CLOCK_HOUR == field) )
    {
        /* The hour stepped into the spring gap and the C library put it back
         * where it was: one more step crosses the gap. */
        ok = false;
        if ( kgui_clock_step(&t, field, dir) )
        {
            ok = kgui_clock_utc_of(&t, &when) && (was != when);
        }
    }
    if ( ok )
    {
        *utc_s = when;
    }
    return ok;
}

uint8_t kgui_clock_zone_find(const char *tz)
{
    const char *want  = tz;
    uint8_t     found = CLOCK_ZONE_COUNT;

    if ( NULL == want )
    {
        return CLOCK_ZONE_COUNT;
    }
    if ( '\0' == want[0] )
    {
        want = KGUI_CLOCK_ZONE_UTC;
    }
    for ( uint8_t i = 0U; (CLOCK_ZONE_COUNT > i) && (CLOCK_ZONE_COUNT == found); ++i )
    {
        if ( strcmp(s_zones[i].tz, want) == 0 )
        {
            found = i;
        }
    }
    return found;
}

const char *kgui_clock_zone_label(const char *tz)
{
    uint8_t const at    = kgui_clock_zone_find(tz);
    const char   *label = "Custom";

    if ( CLOCK_ZONE_COUNT > at )
    {
        label = s_zones[at].label;
    }
    return label;
}

const char *kgui_clock_zone_tz(uint8_t at)
{
    const char *tz = KGUI_CLOCK_ZONE_UTC;

    if ( CLOCK_ZONE_COUNT > at )
    {
        tz = s_zones[at].tz;
    }
    return tz;
}

/**
 * @brief Pass over a zone's name: letters, or anything between < and >.
 *
 * @param at Where to read; moves past the name.
 * @return true when there was one.
 */
static bool clock_tz_name(const char **at)
{
    const char *p     = *at;
    bool        named = false;

    if ( '<' == *p )
    {
        while ( ('\0' != *p) && ('>' != *p) )
        {
            ++p;
        }
        if ( '>' == *p )
        {
            ++p;
            named = true;
        }
    }
    else
    {
        while ( (('A' <= *p) && ('Z' >= *p)) || (('a' <= *p) && ('z' >= *p)) )
        {
            ++p;
            named = true;
        }
    }
    *at = p;
    return named;
}

/**
 * @brief Read a whole number.
 *
 * @param at Where to read; moves past it.
 * @param n  Receives it.
 * @return true when there was one, CLOCK_NUMBER_MAX at the most.
 */
static bool clock_tz_number(const char **at, int32_t *n)
{
    const char *p    = *at;
    int32_t     v    = 0;
    bool        read = false;

    while ( ('0' <= *p) && ('9' >= *p) && (CLOCK_NUMBER_MAX >= v) )
    {
        v = (v * 10) + ((int32_t)*p - (int32_t)'0');
        ++p;
        read = true;
    }
    *at = p;
    *n  = v;
    return read && (CLOCK_NUMBER_MAX >= v);
}

/**
 * @brief Read a time: "[+-]h[:m[:s]]".
 *
 * @param at  Where to read; moves past it.
 * @param sec Receives it, in seconds.
 * @return true when there was one.
 */
static bool clock_tz_time(const char **at, int32_t *sec)
{
    const char *p    = *at;
    int32_t     sign = 1;
    int32_t     unit = CLOCK_HOUR_S;
    int32_t     n    = 0;
    int32_t     sum  = 0;
    bool        ok   = false;

    if ( ('-' == *p) || ('+' == *p) )
    {
        if ( '-' == *p )
        {
            sign = -1;
        }
        ++p;
    }
    ok = clock_tz_number(&p, &n);
    sum = n * unit;
    while ( ok && (':' == *p) && (1 < unit) )
    {
        ++p;
        unit = unit / CLOCK_MINUTE_S;
        ok   = clock_tz_number(&p, &n);
        sum += n * unit;
    }
    *at  = p;
    *sec = sign * sum;
    return ok;
}

/**
 * @brief Read a day the clocks change on: ",Mm.w.d[/time]".
 *
 * @param at   Where to read; moves past it.
 * @param rule Receives it.
 * @return true when there was one that names a day.
 */
static bool clock_tz_rule(const char **at, clock_rule_t *rule)
{
    const char *p  = *at;
    bool        ok = false;

    rule->time_s = CLOCK_RULE_TIME_S;
    if ( (',' == p[0]) && ('M' == p[1]) )
    {
        p = &p[2];
        ok = clock_tz_number(&p, &rule->month) && ('.' == *p);
        if ( ok )
        {
            ++p;
            ok = clock_tz_number(&p, &rule->week) && ('.' == *p);
        }
        if ( ok )
        {
            ++p;
            ok = clock_tz_number(&p, &rule->wday);
        }
        if ( ok && ('/' == *p) )
        {
            ++p;
            ok = clock_tz_time(&p, &rule->time_s);
        }
    }
    *at = p;
    return ok && (1 <= rule->month) && (KGUI_CLOCK_MONTHS >= rule->month)
           && (1 <= rule->week) && (5 >= rule->week) && (CLOCK_WEEK_DAYS > rule->wday);
}

/**
 * @brief The days from 1970 to a year's first.
 *
 * @param year The year, 1970 or later.
 * @return How many.
 */
static int32_t clock_year_day(int32_t year)
{
    int32_t const was  = year - 1;
    int32_t const base = CLOCK_EPOCH_YEAR - 1;

    return ((year - CLOCK_EPOCH_YEAR) * CLOCK_YEAR_DAYS)
           + ((was / CLOCK_LEAP_EVERY) - (base / CLOCK_LEAP_EVERY))
           - ((was / CLOCK_LEAP_CENTURY) - (base / CLOCK_LEAP_CENTURY))
           + ((was / CLOCK_LEAP_400) - (base / CLOCK_LEAP_400));
}

/**
 * @brief The second a rule's change comes, in one year.
 *
 * @param rule  The rule.
 * @param year  The year.
 * @param off_s What the clocks there are behind UTC until then.
 * @return The second, UTC.
 */
static int64_t clock_rule_utc(clock_rule_t const *rule, int32_t year, int32_t off_s)
{
    static int32_t const BEFORE[KGUI_CLOCK_MONTHS + 1] = {
        0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365
    };
    int32_t const leap  = clock_year_day(year + 1) - clock_year_day(year) - CLOCK_YEAR_DAYS;
    int32_t       first = clock_year_day(year) + BEFORE[rule->month - 1];
    int32_t       last  = clock_year_day(year) + BEFORE[rule->month] - 1;
    int32_t       day;

    if ( (CLOCK_FEB + 1) < rule->month )
    {
        first += leap;
    }
    if ( CLOCK_FEB < rule->month )
    {
        last += leap;
    }
    day = first + (((rule->wday - ((first + CLOCK_EPOCH_WDAY) % CLOCK_WEEK_DAYS)) + CLOCK_WEEK_DAYS)
                   % CLOCK_WEEK_DAYS);
    day += (rule->week - 1) * CLOCK_WEEK_DAYS;
    if ( last < day )
    {
        /* The fifth of a month with four is its last. */
        day -= CLOCK_WEEK_DAYS;
    }
    return ((int64_t)day * CLOCK_DAY_S) + rule->time_s + off_s;
}

/**
 * @brief Whether a zone is on its summer time.
 *
 * @param from  The day it starts.
 * @param to    The day it ends; before @p from in the south.
 * @param std_s What the clocks are behind UTC out of it.
 * @param dst_s And in it.
 * @param utc_s The second, UTC.
 * @return true from the one change to the other.
 */
static bool clock_summer(clock_rule_t const *from, clock_rule_t const *to, int32_t std_s,
                         int32_t dst_s, int64_t utc_s)
{
    int32_t const today = (int32_t)((utc_s - std_s) / CLOCK_DAY_S);
    int32_t       year  = CLOCK_EPOCH_YEAR + (today / (CLOCK_YEAR_DAYS + 1));
    int64_t       start;
    int64_t       end;
    bool          on;

    while ( clock_year_day(year + 1) <= today )
    {
        ++year;
    }
    start = clock_rule_utc(from, year, std_s);
    end   = clock_rule_utc(to, year, dst_s);
    if ( start < end )
    {
        on = (start <= utc_s) && (end > utc_s);
    }
    else
    {
        on = (start <= utc_s) || (end > utc_s);
    }
    return on;
}

bool kgui_clock_zone_minute(const char *tz, int64_t utc_s, int32_t *minute)
{
    const char *p     = tz;
    int32_t     std_s = 0;
    int32_t     off_s = 0;
    bool        ok    = false;

    if ( (NULL == tz) || (NULL == minute) || ((int64_t)CLOCK_DAY_S > utc_s) )
    {
        return false;
    }
    if ( '\0' == *p )
    {
        p = KGUI_CLOCK_ZONE_UTC;
    }
    ok    = clock_tz_name(&p) && clock_tz_time(&p, &std_s);
    off_s = std_s;
    if ( ok && ('\0' != *p) )
    {
        clock_rule_t from  = { 0, 0, 0, 0 };
        clock_rule_t to    = { 0, 0, 0, 0 };
        int32_t      dst_s = std_s - CLOCK_HOUR_S;

        ok = clock_tz_name(&p);
        if ( ok && (',' != *p) )
        {
            ok = clock_tz_time(&p, &dst_s);
        }
        ok = ok && clock_tz_rule(&p, &from) && clock_tz_rule(&p, &to) && ('\0' == *p);
        if ( ok && clock_summer(&from, &to, std_s, dst_s, utc_s) )
        {
            off_s = dst_s;
        }
    }
    if ( ok )
    {
        *minute = (int32_t)(((utc_s - off_s) % CLOCK_DAY_S) / CLOCK_MINUTE_S);
    }
    return ok;
}

uint8_t kgui_clock_zone_step(const char *tz, int8_t dir)
{
    uint8_t at = kgui_clock_zone_find(tz);

    if ( CLOCK_ZONE_COUNT <= at )
    {
        at = kgui_clock_zone_find(KGUI_CLOCK_ZONE_UTC);
    }
    return (uint8_t)clock_round((int32_t)at, (int32_t)CLOCK_ZONE_COUNT, dir);
}

kgui_clock_ask_t kgui_clock_ask(bool known, bool zone_heard, bool zone_stored, bool at_rest)
{
    kgui_clock_ask_t ask = KGUI_CLOCK_ASK_NONE;

    if ( at_rest )
    {
        /* At Rest nothing asks. */
    }
    else if ( !known )
    {
        ask = KGUI_CLOCK_ASK_TIME;
    }
    else if ( zone_heard && (!zone_stored) )
    {
        ask = KGUI_CLOCK_ASK_ZONE;
    }
    else
    {
        /* The clock and its zone are known. */
    }
    return ask;
}
