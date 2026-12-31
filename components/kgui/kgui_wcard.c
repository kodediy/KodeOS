/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_wcard.c
 * @brief The words of a write's card and of its failure (kgui_wcard.h).
 */
#include "kgui_wcard.h"

#include <stdio.h>

#include "kgui_syscard.h"   /* the causes every failure card says */

/**
 * @brief Decide an app's card.
 *
 * @param view What is known.
 * @param out  Receives the decision.
 * @return The line under the name; NULL for none, or when it is written
 *         already in @p out.
 */
static const char *wcard_app(const kgui_wcard_view_t *view, kgui_wcard_t *out)
{
    const char *line = KGUI_WCARD_INSTALLING;

    if ( view->done )
    {
        out->figure = true;
        line        = KGUI_WCARD_INSTALLED;
        if ( view->opens )
        {
            line = KGUI_WCARD_OPENING;
        }
    }
    else if ( view->run )
    {
        /* The name says it all: "Opening Snake". */
        line = NULL;
    }
    else if ( view->waiting )
    {
        /* Nothing to measure yet. */
    }
    else if ( (0U == view->pct) && view->room )
    {
        line = KGUI_WCARD_ROOM;
    }
    else if ( (0U == view->pct) && view->net )
    {
        line = KGUI_WCARD_CONNECTING;
    }
    else
    {
        out->figure = true;
        out->cancel = !view->stream;
        if ( view->net && view->stalled )
        {
            line = KGUI_WCARD_CONNECTING;
        }
        else if ( (NULL != view->moved) && ('\0' != view->moved[0]) )
        {
            (void)snprintf(out->line, sizeof(out->line), "%s" KGUI_WCARD_MOVED, view->moved);
            line = NULL;
        }
        else if ( view->opens )
        {
            line = KGUI_WCARD_OPENS;
        }
        else
        {
            /* It is installed, and stays. */
        }
    }
    return line;
}

/**
 * @brief Decide kodeOS's card.
 *
 * @param view What is known.
 * @param out  Receives the decision.
 * @return The line under the name.
 */
static const char *wcard_os(const kgui_wcard_view_t *view, kgui_wcard_t *out)
{
    const char *line = KGUI_WCARD_RESTARTS;

    out->figure = true;
    if ( view->done )
    {
        line = KGUI_WCARD_RESTARTING;
    }
    else if ( view->waiting || (0U == view->pct) )
    {
        out->figure = false;
        line        = KGUI_WCARD_READY;
        if ( view->net && view->stalled )
        {
            line = KGUI_WCARD_WIFI;
        }
    }
    else if ( view->net && view->stalled )
    {
        line = KGUI_WCARD_WIFI;
    }
    else
    {
        /* It is being written. */
    }
    return line;
}

void kgui_wcard(const kgui_wcard_view_t *view, kgui_wcard_t *out)
{
    const char *line = NULL;

    out->figure  = false;
    out->cancel  = false;
    out->line[0] = '\0';
    if ( NULL == view )
    {
        /* Nothing is known of it. */
    }
    else if ( KGUI_WCARD_OS == view->what )
    {
        line = wcard_os(view, out);
    }
    else if ( KGUI_WCARD_RADIO == view->what )
    {
        out->figure = true;
        line        = KGUI_WCARD_KEEP_ON;
        if ( view->done )
        {
            line = KGUI_WCARD_RESTARTING;
        }
    }
    else
    {
        line = wcard_app(view, out);
    }
    if ( NULL != line )
    {
        (void)snprintf(out->line, sizeof(out->line), "%s", line);
    }
}

void kgui_wcard_begin(kgui_wcard_pace_t *pace, uint32_t now_ms)
{
    pace->pct   = 0U;
    pace->t0_ms = now_ms;
}

bool kgui_wcard_stalled(kgui_wcard_pace_t *pace, uint8_t pct, uint32_t now_ms)
{
    if ( pct != pace->pct )
    {
        pace->pct   = pct;
        pace->t0_ms = now_ms;
    }
    return KGUI_WCARD_STALL_MS <= (uint32_t)(now_ms - pace->t0_ms);
}

kgui_wfail_t kgui_wfail_cause(const kgui_wfail_view_t *view)
{
    kgui_wfail_t cause = KGUI_WFAIL_UNKNOWN;

    if ( NULL == view )
    {
        /* Nothing is known of it. */
    }
    else if ( view->busy )
    {
        cause = KGUI_WFAIL_BUSY;
    }
    else if ( view->big )
    {
        cause = KGUI_WFAIL_SPACE;
    }
    else if ( view->net && view->offline )
    {
        cause = KGUI_WFAIL_NETWORK;
    }
    else if ( view->foreign )
    {
        cause = KGUI_WFAIL_DEVICE;
    }
    else if ( view->unread )
    {
        cause = KGUI_WFAIL_DAMAGED;
    }
    else
    {
        /* Nobody said why. */
    }
    return cause;
}

const char *kgui_wfail_line(kgui_wcard_what_t what, kgui_wfail_t cause)
{
    const char *line = NULL;

    if ( KGUI_WCARD_RADIO != what )
    {
        switch ( cause )
        {
            case KGUI_WFAIL_BUSY: {
                line = KGUI_WHY_BUSY;
                break;
            }
            case KGUI_WFAIL_SPACE: {
                line = KGUI_WHY_SPACE;
                break;
            }
            case KGUI_WFAIL_NETWORK: {
                line = KGUI_WHY_NETWORK;
                break;
            }
            case KGUI_WFAIL_DAMAGED: {
                line = KGUI_WHY_DAMAGED;
                break;
            }
            case KGUI_WFAIL_DEVICE: {
                line = KGUI_WHY_DEVICE;
                break;
            }
            default: {
                if ( KGUI_WCARD_OS == what )
                {
                    line = KGUI_WFAIL_UNCHANGED;
                }
                break;
            }
        }
    }
    return line;
}

bool kgui_wfail_repeats(kgui_wcard_what_t what, kgui_wfail_t cause)
{
    return (KGUI_WFAIL_BUSY == cause) || (KGUI_WFAIL_NETWORK == cause)
           || ((KGUI_WCARD_APP != what) && (KGUI_WFAIL_UNKNOWN == cause));
}

void kgui_wfail_title(kgui_wcard_what_t what, bool opens, kgui_wfail_t cause, const char *name,
                      char *out, size_t cap)
{
    if ( KGUI_WCARD_OS == what )
    {
        (void)snprintf(out, cap, "%s", KGUI_WFAIL_OS);
    }
    else if ( KGUI_WCARD_RADIO == what )
    {
        (void)snprintf(out, cap, "%s", KGUI_WFAIL_RADIO);
    }
    else
    {
        const char *verb = KGUI_WFAIL_INSTALL;
        const char *who  = KGUI_WFAIL_ANON;
        char        gap  = '\n';

        if ( opens && (KGUI_WFAIL_SPACE != cause) && (KGUI_WFAIL_DEVICE != cause) )
        {
            verb = KGUI_WFAIL_OPEN;
        }
        if ( (NULL != name) && ('\0' != name[0]) )
        {
            who = name;
            gap = ' ';
        }
        (void)snprintf(out, cap, "%s%c%s", verb, gap, who);
    }
}
