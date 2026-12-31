/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_titles.c
 * @brief Host tests of the folders' titles: each one fits wherever it is
 *        written, measured in the font it is written in.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unity.h"

#include "kbsp_board.h"
#include "kode_defs.h"
#include "kgui_backbar.h"
#include "kgui_dtext.h"
#include "kgui_group.h"
#include "kgui_hint.h"
#include "kgui_motion.h"
#include "kgui_text_px.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief The narrowest name of the rows a list rests with, in pixels. */
static int32_t narrowest_name(void)
{
    int32_t least = KGUI_RAIL_NAME_W;

    /* At rest a row stands on the focus line and the rest a pitch apart, above
     * and below it, for as long as a row's middle is on the glass. */
    for ( int32_t k = -4; 4 >= k; ++k )
    {
        int32_t const cy = KGUI_RAIL_FOCUS_Y + (k * KGUI_ROW_PITCH);

        if ( (0 < cy) && ((int32_t)KBSP_LCD_V_RES > cy) )
        {
            kgui_rail_t   edge;
            int32_t       width;

            kgui_rail_edge(cy, &edge);
            width = KGUI_RAIL_NAME_W - (2 * edge.dx);
            if ( width < least )
            {
                least = width;
            }
        }
    }
    return least;
}

void test_the_edge_rows_are_narrower(void)
{
    TEST_ASSERT_LESS_THAN_INT32(KGUI_RAIL_NAME_W, narrowest_name());
    TEST_ASSERT_GREATER_THAN_INT32(0, narrowest_name());
}

/* The words that do not fit a row at the edge are what the short titles are
 * for: the measure sees them. */
void test_the_measure_sees_a_long_word(void)
{
    TEST_ASSERT_GREATER_THAN_INT32(narrowest_name(),
                                   kgui_text_px(&kui_font_title, "Communication"));
    TEST_ASSERT_GREATER_THAN_INT32(narrowest_name(),
                                   kgui_text_px(&kui_font_title, "Productivity"));
}

void test_every_title_fits_the_narrowest_row(void)
{
    int32_t const room = narrowest_name();

    for ( uint8_t i = 0U; (uint8_t)KGUI_GROUP_ART_N > i; ++i )
    {
        char    title[KGUI_GROUP_NAME_MAX];
        char    said[64];
        int32_t px;

        kgui_group_title(kgui_group_art_key(i), title);
        px = kgui_text_px(&kui_font_title, title);
        (void)snprintf(said, sizeof(said), "%s is %d px in %d", title, (int)px, (int)room);
        TEST_ASSERT_GREATER_THAN_INT32_MESSAGE(0, px, said);
        TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(room, px, said);
    }
}

void test_every_title_fits_the_page_bar(void)
{
    for ( uint8_t i = 0U; (uint8_t)KGUI_GROUP_ART_N > i; ++i )
    {
        char title[KGUI_GROUP_NAME_MAX];

        kgui_group_title(kgui_group_art_key(i), title);
        TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(KGUI_BACKBAR_WORDS_W,
                                                kgui_text_px(&kui_font_name, title), title);
    }
}

void test_the_details_line_says_the_same_title(void)
{
    for ( uint8_t i = 0U; (uint8_t)KGUI_GROUP_ART_N > i; ++i )
    {
        char title[KGUI_GROUP_NAME_MAX];
        char line[KGUI_DTEXT_META_MAX];

        kgui_group_title(kgui_group_art_key(i), title);
        kgui_dtext_meta(title, NULL, NULL, line, sizeof(line));
        TEST_ASSERT_EQUAL_STRING(title, line);
    }
}

/* What a hint says fits its one line, whatever became of a Remove. */
void test_the_ends_of_a_remove_fit_a_hint(void)
{
    for ( uint32_t status = 0U; UINT8_MAX >= status; ++status )
    {
        const char * const words = kgui_dtext_remove_end((uint8_t)status);

        if ( NULL != words )
        {
            TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(KGUI_HINT_WORDS_W,
                                                    kgui_text_px(&kui_font_body, words), words);
        }
    }
}

/* The radios' and the keypad's hints fit the same line. */
void test_the_radio_hints_fit(void)
{
    static const char * const HINTS[] = {
        "Couldn't turn it on", "Couldn't forget it", "Busy. Try again", "Tap Pair new device",
        "Type 8 or more", "Type the name", "Wrong password", "Couldn't connect",
        "Network not found", "Weak signal", "Password is full", "Name is full"
    };

    for ( size_t i = 0U; (sizeof(HINTS) / sizeof(HINTS[0])) > i; ++i )
    {
        TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(KGUI_HINT_WORDS_W,
                                                kgui_text_px(&kui_font_body, HINTS[i]), HINTS[i]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_edge_rows_are_narrower);
    RUN_TEST(test_the_measure_sees_a_long_word);
    RUN_TEST(test_every_title_fits_the_narrowest_row);
    RUN_TEST(test_every_title_fits_the_page_bar);
    RUN_TEST(test_the_details_line_says_the_same_title);
    RUN_TEST(test_the_ends_of_a_remove_fit_a_hint);
    RUN_TEST(test_the_radio_hints_fit);
    return UNITY_END();
}
