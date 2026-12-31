/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_setrow.c
 * @brief What the rows of Settings and of its pages say (kgui_setrow.h).
 */
#include "kgui_setrow.h"

#include <stdio.h>

#define SETROW_CLOCK_MAX 16U  /**< The longest time of day and its end. */
#define SETROW_MONTHS  12  /**< Months in a year. */
#define SETROW_NOON    12  /**< The hour a clock of twelve hours starts again at. */

const char *kgui_setrow_wifi(kgui_setrow_radio_t const *r)
{
    const char *words = "Not connected";

    if ( !r->on )
    {
        words = "Off";
    }
    else if ( r->gave_up )
    {
        words = "Not responding";
    }
    else if ( r->seeking )
    {
        words = "Connecting";
    }
    else if ( r->linked )
    {
        words = NULL;
    }
    else
    {
        /* On, and on no network. */
    }
    return words;
}

const char *kgui_setrow_ble(kgui_setrow_radio_t const *r)
{
    const char *words = "On";

    if ( !r->on )
    {
        words = "Off";
    }
    else if ( r->gave_up )
    {
        words = "Not responding";
    }
    else if ( r->seeking )
    {
        words = "Connecting";
    }
    else
    {
        /* On and working. */
    }
    return words;
}

void kgui_setrow_battery(bool known, uint8_t soc, bool charging, char *out, size_t cap)
{
    if ( !known )
    {
        (void)snprintf(out, cap, "No reading");
    }
    else if ( charging )
    {
        (void)snprintf(out, cap, "%u%%, charging", (unsigned)soc);
    }
    else
    {
        (void)snprintf(out, cap, "%u%%", (unsigned)soc);
    }
}

const char *kgui_setrow_vibration(kgui_haptic_level_t level, bool muted)
{
    const char *words = "Off";

    if ( (KGUI_HAPTIC_LIGHT == level) || (KGUI_HAPTIC_NORMAL == level) )
    {
        if ( muted )
        {
            words = "Off while muted";
        }
        else if ( KGUI_HAPTIC_LIGHT == level )
        {
            words = "Light";
        }
        else
        {
            words = "Normal";
        }
    }
    return words;
}

const char *kgui_setrow_rail(kgui_setrow_rail_t const *r)
{
    const char *words = "Off";

    if ( r->asked )
    {
        words = "Turning off";
        if ( r->want )
        {
            words = "Turning on";
        }
    }
    else if ( r->on )
    {
        words = "On";
    }
    else if ( r->cable )
    {
        words = "Only on battery";
    }
    else
    {
        /* Off, and nothing keeps it off. */
    }
    return words;
}

bool kgui_setrow_rail_switch(kgui_setrow_rail_t const *r)
{
    bool on = r->on;

    if ( r->asked )
    {
        on = r->want;
    }
    return on;
}

const char *kgui_setrow_pins(bool v33, bool v5)
{
    const char *words = "Off";

    if ( v33 && v5 )
    {
        words = "3.3 V and 5 V";
    }
    else if ( v33 )
    {
        words = "3.3 V";
    }
    else if ( v5 )
    {
        words = "5 V";
    }
    else
    {
        /* Neither. */
    }
    return words;
}

const char *kgui_setrow_rail_failed(bool v5, bool want)
{
    const char *words = "3.3 V didn't turn off";

    if ( v5 && want )
    {
        words = "Couldn't turn on 5 V";
    }
    else if ( v5 )
    {
        words = "Couldn't turn off 5 V";
    }
    else if ( want )
    {
        words = "3.3 V didn't turn on";
    }
    else
    {
        /* The 3.3 V stayed on. */
    }
    return words;
}

void kgui_setrow_clock(int32_t hour, int32_t min, bool h12, char *out, size_t cap)
{
    if ( h12 )
    {
        const char *half  = "AM";
        int32_t     shown = hour % SETROW_NOON;

        if ( 0 == shown )
        {
            shown = SETROW_NOON;
        }
        if ( SETROW_NOON <= hour )
        {
            half = "PM";
        }
        (void)snprintf(out, cap, "%d:%02d %s", (int)shown, (int)min, half);
    }
    else
    {
        (void)snprintf(out, cap, "%02d:%02d", (int)hour, (int)min);
    }
}

const char *kgui_setrow_month(int32_t mon)
{
    static const char *const MONTHS[SETROW_MONTHS] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    };
    const char *name = "";

    if ( (0 <= mon) && (SETROW_MONTHS > mon) )
    {
        name = MONTHS[mon];
    }
    return name;
}

void kgui_setrow_when(struct tm const *t, bool h12, char *out, size_t cap)
{
    char at[SETROW_CLOCK_MAX];

    kgui_setrow_clock((int32_t)t->tm_hour, (int32_t)t->tm_min, h12, at, sizeof(at));
    (void)snprintf(out, cap, "%s, %d %s", at, t->tm_mday, kgui_setrow_month((int32_t)t->tm_mon));
}

const char *kgui_setrow_auto(bool on, bool known)
{
    const char *words = "Off";

    if ( on && known )
    {
        words = "From Wi-Fi";
    }
    else if ( on )
    {
        words = "Needs Wi-Fi";
    }
    else
    {
        /* Nobody sets it but a person. */
    }
    return words;
}

bool kgui_setrow_by_hand(bool on, bool known)
{
    return (!on) || (!known);
}
