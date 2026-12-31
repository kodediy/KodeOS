/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_testcard.c
 * @brief Host tests of the Self-test's cards (kgui_testcard.h): what each step
 *        says, and that it fits its card in the fonts it is written in.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"

#include "kgui_card.h"
#include "kgui_testcard.h"
#include "kgui_text_px.h"

#define TITLE_W      370   /**< A title's column (KGUI_SYS_ASK_W). */
#define LINE_W       350   /**< A sentence's column (KGUI_SYS_TEXT_W). */
#define CARDS_MAX    24U   /**< Room for every card there is. */
#define TITLE_LINES  2     /**< Lines a title may take. */
#define LINE_LINES   3     /**< Lines a sentence may take. */

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief Every card a run can show, one after another. */
static uint8_t every_card(kgui_testcard_t *c)
{
    uint8_t n = 0U;

    kgui_testcard_turn(&c[n]);
    ++n;
    for ( uint8_t s = (uint8_t)KGUI_TESTPLUG_IN; (uint8_t)KGUI_TESTPLUG_OUT >= s; ++s )
    {
        kgui_testcard_plug(&c[n], (kgui_testplug_t)s);
        ++n;
    }
    kgui_testcard_hold(&c[n], false);
    ++n;
    kgui_testcard_hold(&c[n], true);
    ++n;
    for ( uint8_t b = 0U; (uint8_t)KGUI_TESTBTN_COUNT >= b; ++b )
    {
        kgui_testcard_button(&c[n], b, 5U, 6U, false);
        ++n;
    }
    for ( uint8_t l = 0U; (uint8_t)KGUI_TESTLIGHT_COUNT >= l; ++l )
    {
        kgui_testcard_light(&c[n], l);
        ++n;
    }
    kgui_testcard_colors(&c[n]);
    ++n;
    kgui_testcard_target(&c[n], 1U, 2U, false);
    ++n;
    kgui_testcard_target(&c[n], 1U, 2U, true);
    ++n;
    return n;
}

/** @brief The lines a text takes in a column, broken at its spaces and its breaks. */
static int32_t lines_of(const lv_font_t *font, const char *text, int32_t column)
{
    char    line[KGUI_TESTCARD_LINE_MAX] = "";
    size_t  used  = 0U;
    size_t  word  = 0U;
    int32_t lines = 1;

    for ( const char *p = text; '\0' != *p; ++p )
    {
        if ( '\n' == *p )
        {
            ++lines;
            used    = 0U;
            word    = 0U;
            line[0] = '\0';
        }
        else
        {
            line[used] = *p;
            ++used;
            line[used] = '\0';
            if ( ' ' == *p )
            {
                word = used;
            }
            else if ( column < kgui_text_px(font, line) )
            {
                /* The word in flight goes to the next line; one alone does not fit. */
                TEST_ASSERT_GREATER_THAN_size_t(0U, word);
                (void)memmove(line, &line[word], (used - word) + 1U);
                used -= word;
                word  = 0U;
                ++lines;
            }
            else
            {
                /* It still fits. */
            }
        }
    }
    return lines;
}

void test_every_card_fits_its_columns(void)
{
    kgui_testcard_t cards[CARDS_MAX];
    uint8_t const   n = every_card(cards);

    TEST_ASSERT_LESS_OR_EQUAL_UINT8(CARDS_MAX, n);
    for ( uint8_t i = 0U; n > i; ++i )
    {
        TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(TITLE_LINES,
                                                lines_of(&kui_font_display_40, cards[i].title, TITLE_W),
                                                cards[i].title);
        TEST_ASSERT_LESS_OR_EQUAL_INT32_MESSAGE(LINE_LINES,
                                                lines_of(&kui_font_body, cards[i].line, LINE_W),
                                                cards[i].line);
    }
}

void test_every_button_word_fits_the_large_letter(void)
{
    kgui_testcard_t cards[CARDS_MAX];
    uint8_t const   n = every_card(cards);

    for ( uint8_t i = 0U; n > i; ++i )
    {
        if ( NULL != cards[i].left )
        {
            TEST_ASSERT_NOT_NULL(cards[i].right);
            TEST_ASSERT_TRUE(kgui_card_pair_large(kgui_text_px(&kui_font_display_40, cards[i].left),
                                                  kgui_text_px(&kui_font_display_40, cards[i].right)));
        }
    }
}

void test_a_run_says_where_it_is(void)
{
    char out[KGUI_TESTCARD_COUNT_MAX];

    kgui_testcard_count(5U, 18U, out);
    TEST_ASSERT_EQUAL_STRING("5 of 18", out);
    kgui_testcard_count(19U, 18U, out);
    TEST_ASSERT_EQUAL_STRING("18 of 18", out);
    kgui_testcard_count(UINT8_MAX, UINT8_MAX, out);
    TEST_ASSERT_EQUAL_STRING("255 of 255", out);
    kgui_testcard_count(1U, 1U, out);
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_the_turn_is_taken_or_left(void)
{
    kgui_testcard_t c;

    kgui_testcard_turn(&c);
    TEST_ASSERT_EQUAL_STRING("Your turn", c.title);
    TEST_ASSERT_EQUAL_STRING("Stop", c.left);
    TEST_ASSERT_EQUAL_STRING("Next", c.right);
}

void test_the_battery_is_green_while_it_charges(void)
{
    kgui_testcard_t c;

    kgui_testcard_plug(&c, KGUI_TESTPLUG_IN);
    TEST_ASSERT_EQUAL_STRING("Plug in the charger", c.title);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTINK_CREAM, c.ink);
    kgui_testcard_plug(&c, KGUI_TESTPLUG_BUSY);
    TEST_ASSERT_EQUAL_STRING("Keep it plugged in.", c.line);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTINK_CHARGE, c.ink);
    kgui_testcard_plug(&c, KGUI_TESTPLUG_OUT);
    TEST_ASSERT_EQUAL_STRING("Unplug the charger", c.title);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTART_PILE, c.art);
}

/* The two buttons with a colour show it; the pad is named by its way. */
void test_a_button_is_asked_for_by_its_colour(void)
{
    kgui_testcard_t c;

    kgui_testcard_button(&c, (uint8_t)KGUI_TESTBTN_BLUE, 5U, 6U, false);
    TEST_ASSERT_EQUAL_STRING("Press the blue button", c.title);
    TEST_ASSERT_EQUAL_STRING("5 of 6", c.line);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTINK_BLUE, c.ink);
    kgui_testcard_button(&c, (uint8_t)KGUI_TESTBTN_RED, 6U, 6U, false);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTINK_RED, c.ink);
    kgui_testcard_button(&c, (uint8_t)KGUI_TESTBTN_LEFT, 3U, 6U, false);
    TEST_ASSERT_EQUAL_STRING("Press left", c.title);
    TEST_ASSERT_EQUAL_INT(KGUI_TESTART_NONE, c.art);
}

/* The question stays: only the line under it says what happened. */
void test_a_slip_keeps_the_question(void)
{
    kgui_testcard_t c;

    kgui_testcard_button(&c, (uint8_t)KGUI_TESTBTN_BLUE, 5U, 6U, true);
    TEST_ASSERT_EQUAL_STRING("Press the blue button", c.title);
    TEST_ASSERT_EQUAL_STRING("Not that one.", c.line);
    kgui_testcard_target(&c, 1U, 2U, true);
    TEST_ASSERT_EQUAL_STRING("Try again", c.title);
    TEST_ASSERT_EQUAL_STRING("Tap inside the circle.", c.line);
}

/* The colours are answered with the board's buttons, and this card says so. */
void test_the_colours_say_how_they_are_answered(void)
{
    kgui_testcard_t c;

    kgui_testcard_colors(&c);
    TEST_ASSERT_NOT_NULL(strstr(c.line, "Blue button if clean"));
    TEST_ASSERT_NOT_NULL(strstr(c.line, "red button if not"));
    TEST_ASSERT_NULL(c.left);
}

void test_a_run_that_stops_says_it_and_keeps_its_buttons(void)
{
    kgui_testcard_t c;

    kgui_testcard_light(&c, (uint8_t)KGUI_TESTLIGHT_GREEN);
    kgui_testcard_stopping(&c);
    TEST_ASSERT_EQUAL_STRING("Is the light green?", c.title);
    TEST_ASSERT_EQUAL_STRING("Stopping after this check", c.line);
    TEST_ASSERT_EQUAL_STRING("Yes", c.right);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_card_fits_its_columns);
    RUN_TEST(test_every_button_word_fits_the_large_letter);
    RUN_TEST(test_a_run_says_where_it_is);
    RUN_TEST(test_the_turn_is_taken_or_left);
    RUN_TEST(test_the_battery_is_green_while_it_charges);
    RUN_TEST(test_a_button_is_asked_for_by_its_colour);
    RUN_TEST(test_a_slip_keeps_the_question);
    RUN_TEST(test_the_colours_say_how_they_are_answered);
    RUN_TEST(test_a_run_that_stops_says_it_and_keeps_its_buttons);
    return UNITY_END();
}
