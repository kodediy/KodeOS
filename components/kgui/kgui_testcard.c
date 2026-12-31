/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_testcard.c
 * @brief The cards of the Self-test's steps (kgui_testcard.h).
 */
#include "kgui_testcard.h"

#include <stddef.h>
#include <stdio.h>

/**
 * @brief A card with a title and nothing else.
 *
 * @param c     Receives it.
 * @param title The title.
 */
static void card_begin(kgui_testcard_t *c, const char *title)
{
    c->art     = KGUI_TESTART_NONE;
    c->ink     = KGUI_TESTINK_CREAM;
    c->title   = title;
    c->left    = NULL;
    c->right   = NULL;
    c->line[0] = '\0';
}

/**
 * @brief Give a card its sentence.
 *
 * @param c    The card.
 * @param line What it says.
 */
static void card_line(kgui_testcard_t *c, const char *line)
{
    (void)snprintf(c->line, sizeof(c->line), "%s", line);
}

void kgui_testcard_count(uint8_t at, uint8_t total, char out[KGUI_TESTCARD_COUNT_MAX])
{
    uint8_t place = at;

    if ( total < place )
    {
        place = total;
    }
    out[0] = '\0';
    if ( 1U < total )
    {
        (void)snprintf(out, KGUI_TESTCARD_COUNT_MAX, "%u of %u", (unsigned)place, (unsigned)total);
    }
}

void kgui_testcard_turn(kgui_testcard_t *c)
{
    card_begin(c, "Your turn");
    card_line(c, "These checks need you.");
    c->left  = "Stop";
    c->right = "Next";
}

void kgui_testcard_plug(kgui_testcard_t *c, kgui_testplug_t step)
{
    if ( KGUI_TESTPLUG_BUSY == step )
    {
        card_begin(c, "Checking the charger");
        card_line(c, "Keep it plugged in.");
        c->ink = KGUI_TESTINK_CHARGE;
    }
    else if ( KGUI_TESTPLUG_OUT == step )
    {
        card_begin(c, "Unplug the charger");
    }
    else
    {
        card_begin(c, "Plug in the charger");
    }
    c->art = KGUI_TESTART_PILE;
}

void kgui_testcard_hold(kgui_testcard_t *c, bool fob)
{
    if ( fob )
    {
        card_begin(c, "Hold a door fob\nto the back");
    }
    else
    {
        card_begin(c, "Hold an NFC card\nto the back");
    }
}

void kgui_testcard_button(kgui_testcard_t *c, uint8_t button, uint8_t step, uint8_t total,
                          bool slip)
{
    static const char *const ASKS[KGUI_TESTBTN_COUNT] = {
        [KGUI_TESTBTN_UP]    = "Press up",
        [KGUI_TESTBTN_DOWN]  = "Press down",
        [KGUI_TESTBTN_LEFT]  = "Press left",
        [KGUI_TESTBTN_RIGHT] = "Press right",
        [KGUI_TESTBTN_BLUE]  = "Press the blue button",
        [KGUI_TESTBTN_RED]   = "Press the red button",
    };
    const char *title = "Press the button";

    if ( (uint8_t)KGUI_TESTBTN_COUNT > button )
    {
        title = ASKS[button];
    }
    card_begin(c, title);
    if ( (uint8_t)KGUI_TESTBTN_BLUE == button )
    {
        c->art = KGUI_TESTART_DISC;
        c->ink = KGUI_TESTINK_BLUE;
    }
    else if ( (uint8_t)KGUI_TESTBTN_RED == button )
    {
        c->art = KGUI_TESTART_DISC;
        c->ink = KGUI_TESTINK_RED;
    }
    else
    {
        /* The pad has no colour of its own to show. */
    }
    if ( slip )
    {
        card_line(c, "Not that one.");
    }
    else
    {
        kgui_testcard_count(step, total, c->line);
    }
}

void kgui_testcard_light(kgui_testcard_t *c, uint8_t colour)
{
    static const char *const ASKS[KGUI_TESTLIGHT_COUNT] = {
        [KGUI_TESTLIGHT_RED]   = "Is the light red?",
        [KGUI_TESTLIGHT_GREEN] = "Is the light green?",
        [KGUI_TESTLIGHT_BLUE]  = "Is the light blue?",
    };
    static const kgui_testink_t INKS[KGUI_TESTLIGHT_COUNT] = {
        [KGUI_TESTLIGHT_RED]   = KGUI_TESTINK_RED,
        [KGUI_TESTLIGHT_GREEN] = KGUI_TESTINK_GREEN,
        [KGUI_TESTLIGHT_BLUE]  = KGUI_TESTINK_BLUE,
    };

    card_begin(c, "Is the light on?");
    if ( (uint8_t)KGUI_TESTLIGHT_COUNT > colour )
    {
        c->title = ASKS[colour];
        c->art   = KGUI_TESTART_DISC;
        c->ink   = INKS[colour];
    }
    c->left  = "No";
    c->right = "Yes";
}

void kgui_testcard_colors(kgui_testcard_t *c)
{
    card_begin(c, "Watch five colors");
    card_line(c, "Look for dots or stains.\nBlue button if clean,\nred button if not.");
    c->right = "Next";
}

void kgui_testcard_target(kgui_testcard_t *c, uint8_t step, uint8_t total, bool slip)
{
    if ( slip )
    {
        card_begin(c, "Try again");
        card_line(c, "Tap inside the circle.");
    }
    else
    {
        card_begin(c, "Tap the circle");
        kgui_testcard_count(step, total, c->line);
    }
}

void kgui_testcard_stopping(kgui_testcard_t *c)
{
    card_line(c, KGUI_TESTCARD_STOPPING);
}
