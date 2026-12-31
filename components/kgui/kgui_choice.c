/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_choice.c
 * @brief Where a page of choices stands.
 */
#include "kgui_choice.h"

/** The scroll at which the first row has just left the glass by its top. */
#define CHOICE_ROW_GONE_PX  (KGUI_CHOICE_TOP_PX + KGUI_CHOICE_ROW_PX)

/**
 * @brief The scroll of a list's end.
 *
 * @param n How many items the list has.
 * @return The scroll with the last item on the last whole row; 0 for a list
 *         that fits.
 */
static int32_t choice_end(uint8_t n)
{
    int32_t end = 0;

    if ( KGUI_CHOICE_WHOLE < (int32_t)n )
    {
        end = ((int32_t)n - KGUI_CHOICE_WHOLE) * KGUI_CHOICE_PITCH_PX;
    }
    return end;
}

/**
 * @brief Hold a scroll between a list's two ends.
 *
 * @param n      How many items the list has.
 * @param scroll The scroll.
 * @return The scroll, from 0 to choice_end().
 */
static int32_t choice_hold(uint8_t n, int32_t scroll)
{
    int32_t const end  = choice_end(n);
    int32_t       held = scroll;

    if ( end < held )
    {
        held = end;
    }
    if ( 0 > held )
    {
        held = 0;
    }
    return held;
}

int32_t kgui_choice_height(uint8_t n)
{
    int32_t height = 0;

    if ( 0U < n )
    {
        height = ((int32_t)n * KGUI_CHOICE_PITCH_PX)
                 - (KGUI_CHOICE_PITCH_PX - KGUI_CHOICE_ROW_PX);
    }
    return height;
}

uint8_t kgui_choice_rows(uint8_t n)
{
    uint8_t rows = n;

    if ( KGUI_CHOICE_POOL < rows )
    {
        rows = KGUI_CHOICE_POOL;
    }
    return rows;
}

int32_t kgui_choice_scroll_of(uint8_t n, uint8_t item)
{
    return choice_hold(n, ((int32_t)item - 1) * KGUI_CHOICE_PITCH_PX);
}

int32_t kgui_choice_rest(uint8_t n, int32_t scroll)
{
    int32_t const held = choice_hold(n, scroll);

    return ((held + (KGUI_CHOICE_PITCH_PX / 2)) / KGUI_CHOICE_PITCH_PX) * KGUI_CHOICE_PITCH_PX;
}

uint8_t kgui_choice_item_at(uint8_t n, int32_t scroll, uint8_t row)
{
    int32_t const rows = (int32_t)kgui_choice_rows(n);
    uint8_t       item = KGUI_CHOICE_NONE;

    if ( rows > (int32_t)row )
    {
        int32_t first = 0;
        int32_t lead;

        /* The first item whose row still touches the glass. */
        if ( CHOICE_ROW_GONE_PX <= scroll )
        {
            first = ((scroll - CHOICE_ROW_GONE_PX) / KGUI_CHOICE_PITCH_PX) + 1;
        }
        if ( ((int32_t)n - rows) < first )
        {
            first = (int32_t)n - rows;
        }
        /* An item is always the same row's: the one at its place round the
         * pool. */
        lead = (((int32_t)row - (first % rows)) + rows) % rows;
        item = (uint8_t)(first + lead);
    }
    return item;
}

int32_t kgui_choice_y(int32_t scroll, uint8_t item)
{
    return (KGUI_CHOICE_TOP_PX + ((int32_t)item * KGUI_CHOICE_PITCH_PX)) - scroll;
}

bool kgui_choice_whole(int32_t scroll, uint8_t item)
{
    int32_t const y = kgui_choice_y(scroll, item);

    return (KGUI_CHOICE_TOP_PX <= y)
           && ((KGUI_CHOICE_TOP_PX + ((KGUI_CHOICE_WHOLE - 1) * KGUI_CHOICE_PITCH_PX)) >= y);
}

uint8_t kgui_choice_cursor(uint8_t n, int32_t rest, uint8_t item)
{
    uint8_t to = item;

    if ( !kgui_choice_whole(rest, item) )
    {
        int32_t const second = (rest / KGUI_CHOICE_PITCH_PX) + 1;

        if ( (int32_t)n > second )
        {
            to = (uint8_t)second;
        }
    }
    return to;
}

uint8_t kgui_choice_step(uint8_t n, uint8_t item, int8_t dir)
{
    uint8_t to = 0U;

    if ( 0 > dir )
    {
        if ( 0U < item )
        {
            to = (uint8_t)(item - 1U);
        }
        else if ( 0U < n )
        {
            to = (uint8_t)(n - 1U);
        }
        else
        {
            /* An empty list has nowhere to go. */
        }
    }
    else if ( (uint32_t)n > ((uint32_t)item + 1U) )
    {
        to = (uint8_t)(item + 1U);
    }
    else
    {
        /* Past the last one: the first. */
    }
    return to;
}
