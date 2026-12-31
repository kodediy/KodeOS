/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_name.c
 * @brief An app's name made shorter: the letters of its disc and the cut with dots.
 */
#include <stdbool.h>
#include <string.h>

#include "unity.h"
#include "kgui_name.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief The letters of a name are the ones expected. */
static void letters_are(const char *want, const char *name)
{
    char out[KGUI_NAME_LETTERS_MAX];

    kgui_name_letters(name, out);
    TEST_ASSERT_EQUAL_STRING(want, out);
}

/* ---- The letters ---- */

void test_one_word_gives_its_first_two(void)
{
    letters_are("CH", "Chess");
    letters_are("KO", "KodeCraft");
    letters_are("20", "2048");
}

void test_two_words_give_their_initials(void)
{
    letters_are("KK", "Kode Kart");
    letters_are("AD", "A Dark Room");
    letters_are("SG", "snake_game");
    letters_are("TR", "T-Rex");
}

void test_a_sign_is_no_word(void)
{
    letters_are("RR", "Rock & Roll");
    letters_are("PL", "Play !");
}

void test_an_accent_is_kept_whole(void)
{
    letters_are("E\xC3\x91", "E\xC3\xB1" "e");
    letters_are("\xC3\x81R", "\xC3\xA1rbol");
    letters_are("\xC3\x89\xC3\x9A", "\xC3\xA9xito \xC3\xBAnico");
    letters_are("\xC3\x91\xC3\x91", "\xC3\x91 \xC3\xB1");
}

void test_the_division_sign_and_a_last_y_stay(void)
{
    letters_are("A\xC3\xB7", "a\xC3\xB7");
    letters_are("A\xC3\xBF", "a\xC3\xBF");
}

void test_short_and_empty_names(void)
{
    letters_are("X", "x");
    letters_are("X", " x");
    letters_are("", "");
    letters_are("", NULL);
    letters_are("!!", "!!!");
}

void test_the_widest_characters_fit(void)
{
    letters_are("\xF0\x9F\x90\x8D\xF0\x9F\x90\x8D", "\xF0\x9F\x90\x8D\xF0\x9F\x90\x8D");
}

/* ---- The cut ---- */

void test_nothing_dropped_is_the_name(void)
{
    char out[16];

    TEST_ASSERT_TRUE(kgui_name_cut("Snake", 0U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("Snake", out);
}

void test_what_is_dropped_leaves_dots(void)
{
    char out[24];

    TEST_ASSERT_TRUE(kgui_name_cut("KodeCraft Adventures", 7U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("KodeCraft Adv...", out);
}

void test_the_space_before_the_dots_goes(void)
{
    char out[24];

    TEST_ASSERT_TRUE(kgui_name_cut("KodeCraft Adventures", 10U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("KodeCraft...", out);
}

void test_the_cut_never_splits_a_character(void)
{
    char out[16];

    TEST_ASSERT_TRUE(kgui_name_cut("Ca\xC3\xB1\xC3\xB3n", 2U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("Ca\xC3\xB1...", out);
}

void test_a_cut_with_nothing_left_says_so(void)
{
    char out[8];

    TEST_ASSERT_FALSE(kgui_name_cut("Go", 2U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("", out);
    TEST_ASSERT_FALSE(kgui_name_cut("Go", 9U, out, sizeof(out)));
    TEST_ASSERT_FALSE(kgui_name_cut("A name too long", 1U, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("", out);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_one_word_gives_its_first_two);
    RUN_TEST(test_two_words_give_their_initials);
    RUN_TEST(test_a_sign_is_no_word);
    RUN_TEST(test_an_accent_is_kept_whole);
    RUN_TEST(test_the_division_sign_and_a_last_y_stay);
    RUN_TEST(test_short_and_empty_names);
    RUN_TEST(test_the_widest_characters_fit);
    RUN_TEST(test_nothing_dropped_is_the_name);
    RUN_TEST(test_what_is_dropped_leaves_dots);
    RUN_TEST(test_the_space_before_the_dots_goes);
    RUN_TEST(test_the_cut_never_splits_a_character);
    RUN_TEST(test_a_cut_with_nothing_left_says_so);
    return UNITY_END();
}
