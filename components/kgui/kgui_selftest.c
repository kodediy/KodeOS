/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_selftest.c
 * @brief What the Self-test says about the last run (kgui_selftest.h).
 */
#include "kgui_selftest.h"

#include <stdio.h>

/** The states in the order the page lists them. */
static const kgui_selftest_state_t LISTED[] = {
    KGUI_SELFTEST_BAD, KGUI_SELFTEST_OPEN,
};

#define SELFTEST_LISTED_N ((uint8_t)(sizeof(LISTED) / sizeof(LISTED[0]))) /**< The states that come before the rest. */

uint8_t kgui_selftest_named(uint8_t id, const kgui_selftest_pair_t *pairs, uint8_t n_pairs)
{
    uint8_t named = id;

    for ( uint8_t p = 0U; n_pairs > p; ++p )
    {
        if ( pairs[p].part == id )
        {
            named = pairs[p].main;
        }
    }
    return named;
}

/**
 * @brief Bring the checks of one state to the front, each in its order.
 *
 * @param rows  The checks.
 * @param n     How many.
 * @param at    Where the front is.
 * @param state Which ones come.
 * @return Where the front is after them.
 */
static uint8_t selftest_bring(kgui_selftest_check_t *rows, uint8_t n, uint8_t at,
                              kgui_selftest_state_t state)
{
    uint8_t front = at;

    for ( uint8_t i = at; n > i; ++i )
    {
        if ( rows[i].state == state )
        {
            kgui_selftest_check_t const one = rows[i];

            for ( uint8_t k = i; front < k; --k )
            {
                rows[k] = rows[k - 1U];
            }
            rows[front] = one;
            ++front;
        }
    }
    return front;
}

uint8_t kgui_selftest_fold(kgui_selftest_check_t *rows, uint8_t n,
                           const kgui_selftest_pair_t *pairs, uint8_t n_pairs)
{
    uint8_t kept  = 0U;
    uint8_t front = 0U;

    for ( uint8_t i = 0U; n > i; ++i )
    {
        kgui_selftest_check_t one   = rows[i];
        uint8_t               place = kept;

        one.again = one.id;
        one.id    = kgui_selftest_named(one.id, pairs, n_pairs);
        for ( uint8_t k = 0U; kept > k; ++k )
        {
            if ( rows[k].id == one.id )
            {
                place = k;
            }
        }
        if ( place == kept )
        {
            rows[kept] = one;
            ++kept;
        }
        else if ( (one.state > rows[place].state)
                 || ((one.state == rows[place].state) && (one.again == one.id)) )
        {
            /* The worse of the two is what the check says; alike, the row
             * that names it is the one to try again. */
            rows[place] = one;
        }
        else
        {
            /* The one that is there says it already. */
        }
    }
    for ( uint8_t s = 0U; SELFTEST_LISTED_N > s; ++s )
    {
        front = selftest_bring(rows, kept, front, LISTED[s]);
    }
    return kept;
}

uint8_t kgui_selftest_total(uint8_t rows, uint8_t n_pairs)
{
    uint8_t total = rows;

    if ( (2U * (uint32_t)n_pairs) <= (uint32_t)rows )
    {
        total = (uint8_t)(rows - n_pairs);
    }
    return total;
}

bool kgui_selftest_goes_on(uint8_t id, uint8_t rows, const kgui_selftest_pair_t *pairs,
                           uint8_t n_pairs)
{
    bool on = false;

    if ( kgui_selftest_total(rows, n_pairs) < rows )
    {
        for ( uint8_t p = 0U; n_pairs > p; ++p )
        {
            on = on || (pairs[p].main == id);
        }
    }
    return on;
}

const char *kgui_selftest_word(kgui_selftest_state_t state)
{
    const char *word = KGUI_SELFTEST_WORD_OPEN;

    if ( KGUI_SELFTEST_GOOD == state )
    {
        word = KGUI_SELFTEST_WORD_GOOD;
    }
    else if ( KGUI_SELFTEST_BAD == state )
    {
        word = KGUI_SELFTEST_WORD_BAD;
    }
    else
    {
        /* Not judged, whatever the reason. */
    }
    return word;
}

kgui_selftest_tally_t kgui_selftest_count(const kgui_selftest_check_t *checks, uint8_t n)
{
    kgui_selftest_tally_t t = { .rows = n, .failed = 0U, .open = 0U };

    for ( uint8_t i = 0U; n > i; ++i )
    {
        if ( KGUI_SELFTEST_BAD == checks[i].state )
        {
            t.failed += 1U;
        }
        else if ( KGUI_SELFTEST_OPEN == checks[i].state )
        {
            t.open += 1U;
        }
        else
        {
            /* It passed, or it was spared. */
        }
    }
    return t;
}

void kgui_selftest_verdict(const kgui_selftest_tally_t *t, char *out, size_t cap)
{
    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    /* A failure is told first; the checks nobody judged only when none failed. */
    if ( 0U == t->rows )
    {
        (void)snprintf(out, cap, "%s", KGUI_SELFTEST_NEVER);
    }
    else if ( 1U == t->failed )
    {
        (void)snprintf(out, cap, "1 problem");
    }
    else if ( 1U < t->failed )
    {
        (void)snprintf(out, cap, "%u problems", (unsigned)t->failed);
    }
    else if ( 0U < t->open )
    {
        (void)snprintf(out, cap, "%u not checked", (unsigned)t->open);
    }
    else
    {
        (void)snprintf(out, cap, "%s", KGUI_SELFTEST_ALL_GOOD);
    }
}

void kgui_selftest_list(const kgui_selftest_tally_t *t, char *out, size_t cap)
{
    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    if ( 0U < t->failed )
    {
        kgui_selftest_verdict(t, out, cap);
    }
    else
    {
        (void)snprintf(out, cap, "%u", (unsigned)t->rows);
    }
}
