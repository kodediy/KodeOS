/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_about.c
 * @brief What two rows of the About page say (kgui_about.h).
 */
#include "kgui_about.h"

#include <stdio.h>
#include <string.h>

#define ABOUT_KB_PER_MB  1024U     /**< Kibibytes in a mebibyte. */
#define ABOUT_MB_PER_GB  1024U     /**< Mebibytes in a gibibyte, the unit a desktop shows a card in. */
#define ABOUT_TENTHS     10U       /**< Tenths in one. */

/**
 * @brief A size in tenths of a gigabyte.
 *
 * @param mb The size, in mebibytes.
 * @return The tenths, rounded down.
 */
static uint32_t about_tenths(uint32_t mb)
{
    return (uint32_t)(((uint64_t)mb * (uint64_t)ABOUT_TENTHS) / (uint64_t)ABOUT_MB_PER_GB);
}

void kgui_about_card_text(const kgui_about_card_t *card, char *out, size_t cap)
{
    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    if ( (NULL == card) || (!card->known) )
    {
        (void)snprintf(out, cap, "%s", KGUI_ABOUT_CARD_ASKING);
    }
    else if ( !card->mounted )
    {
        const char *why = KGUI_ABOUT_CARD_NONE;

        if ( card->in )
        {
            why = KGUI_ABOUT_CARD_BAD;
        }
        (void)snprintf(out, cap, "%s", why);
    }
    else if ( card->room_known )
    {
        uint32_t const mb     = card->free_kb / ABOUT_KB_PER_MB;
        uint32_t const tenths = about_tenths(mb);

        if ( 0U == mb )
        {
            (void)snprintf(out, cap, "%s", KGUI_ABOUT_CARD_FULL);
        }
        else if ( 0U == tenths )
        {
            (void)snprintf(out, cap, "%u MB free", (unsigned)mb);
        }
        else
        {
            (void)snprintf(out, cap, "%u.%u GB free", (unsigned)(tenths / ABOUT_TENTHS),
                           (unsigned)(tenths % ABOUT_TENTHS));
        }
    }
    else if ( 0U != card->card_mb )
    {
        uint32_t const tenths = about_tenths(card->card_mb);

        (void)snprintf(out, cap, "%u.%u GB", (unsigned)(tenths / ABOUT_TENTHS),
                       (unsigned)(tenths % ABOUT_TENTHS));
    }
    else
    {
        (void)snprintf(out, cap, "%s", KGUI_ABOUT_CARD_READY);
    }
}

void kgui_about_name_lines(const char *name, char *out, size_t cap)
{
    const char *text = "";

    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    if ( NULL != name )
    {
        text = name;
    }
    if ( (size_t)KGUI_ABOUT_NAME_LINE < strlen(text) )
    {
        (void)snprintf(out, cap, "%.*s\n%s", (int)KGUI_ABOUT_NAME_LINE, text,
                       &text[KGUI_ABOUT_NAME_LINE]);
    }
    else
    {
        (void)snprintf(out, cap, "%s", text);
    }
}
