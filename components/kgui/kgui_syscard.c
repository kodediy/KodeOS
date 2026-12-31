/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_syscard.c
 * @brief The words and the decisions of three system cards (kgui_syscard.h).
 */
#include "kgui_syscard.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "kaos.h"
#include "kode_defs.h"

#define OFF_WHO_CABLE "cable:"   /**< What a refusal begins with when the cable made it. */

bool kgui_stopped_is(int end)
{
    return ((int)KBOOT_APP_END_PANIC == end) || ((int)KBOOT_APP_END_WATCHDOG == end)
           || ((int)KBOOT_APP_END_BROWNOUT == end);
}

const char *kgui_stopped_reason(int end)
{
    const char *why = "";

    if ( (int)KBOOT_APP_END_PANIC == end )
    {
        why = KGUI_STOPPED_CRASHED;
    }
    else if ( (int)KBOOT_APP_END_WATCHDOG == end )
    {
        why = KGUI_STOPPED_HUNG;
    }
    else if ( (int)KBOOT_APP_END_BROWNOUT == end )
    {
        why = KGUI_STOPPED_BROWNOUT;
    }
    else
    {
        /* A clean end, or no app: no card, no reason. */
    }
    return why;
}

bool kgui_crit_due(kgui_crit_t *c, bool critical, bool cable, uint8_t soc_pct)
{
    bool due = false;

    if ( NULL != c )
    {
        if ( 0U < soc_pct )
        {
            c->armed = true;
        }
        if ( cable )
        {
            /* The card asks for the cable: with it in there is nothing to ask. */
            c->shown = false;
        }
        else if ( critical )
        {
            due = c->armed && !c->shown;
        }
        else if ( (KGUI_BAT_CRIT_PCT + KGUI_BAT_CRIT_REARM_PCT) <= soc_pct )
        {
            c->shown = false;
        }
        else
        {
            /* A reading just over the line: the entry stands. */
        }
    }
    return due;
}

void kgui_crit_taken(kgui_crit_t *c)
{
    if ( NULL != c )
    {
        c->shown = true;
    }
}

bool kgui_crit_waits(bool locked, bool system, bool yields, bool guided, bool parked)
{
    return locked || (system && (!yields)) || guided || parked;
}

kgui_reset_left_t kgui_reset_left(uint8_t step)
{
    kgui_reset_left_t left = KGUI_RESET_LEFT_SOME;

    switch ( step )
    {
        case (uint8_t)KBOOT_RESET_STEP_FIND:
        case (uint8_t)KBOOT_RESET_STEP_LINK:
        case (uint8_t)KBOOT_RESET_STEP_INSTALL:
            left = KGUI_RESET_LEFT_ALL;
            break;
        case (uint8_t)KBOOT_RESET_STEP_REQUEST:
            left = KGUI_RESET_LEFT_RESTART;
            break;
        default:
            /* From the wipe on, something is gone. */
            break;
    }
    return left;
}

bool kgui_sheet_sleeps(bool unasked, bool tells, bool page, bool busy)
{
    return unasked || tells || (page && (!busy));
}

kgui_off_no_t kgui_off_no(const char *why)
{
    kgui_off_no_t no = KGUI_OFF_NO_OTHER;

    if ( (NULL != why) && (strncmp(why, OFF_WHO_CABLE, strlen(OFF_WHO_CABLE)) == 0) )
    {
        no = KGUI_OFF_NO_CABLE;
    }
    return no;
}

const char *kgui_reset_why(uint8_t step, uint32_t status)
{
    const char *why = "";

    if ( (uint32_t)KODE_OK == status )
    {
        /* The reset happened: AO_Boot restarts the board, nothing to say. */
    }
    else
    {
        switch ( kgui_reset_left(step) )
        {
            case KGUI_RESET_LEFT_ALL:
                why = KGUI_RESET_NOTHING;
                break;
            case KGUI_RESET_LEFT_RESTART:
                why = KGUI_RESET_GONE;
                break;
            case KGUI_RESET_LEFT_SOME:
            default:
                why = KGUI_RESET_SOME;
                break;
        }
    }
    return why;
}
