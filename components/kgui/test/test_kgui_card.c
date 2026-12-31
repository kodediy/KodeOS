/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_card.c
 * @brief Host tests of the system cards' buttons: the letter a pair shares,
 *        and that every word fits its button in the font it is written in.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "unity.h"

#include "kgui_card.h"
#include "kgui_text_px.h"

/** @brief The words the right button of a pair says. */
static const char *const s_acts[] = { "Delete", "Forget", "Reset", "Update", "Join", "Send",
                                      "Retry", "Turn off", "Run again", "Remove", "Start" };
/** @brief ...and the left one. */
static const char *const s_leaves[] = { "Keep", "Later", "Close", "Cancel" };

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief Whether a pair of words is written in the display face. */
static bool large(const char *left, const char *right)
{
    return kgui_card_pair_large(kgui_text_px(&kui_font_display_40, left),
                                kgui_text_px(&kui_font_display_40, right));
}

void test_the_pair_is_large_only_when_both_words_fit(void)
{
    TEST_ASSERT_TRUE(kgui_card_pair_large(KGUI_CARD_PAIR_WORD_W, KGUI_CARD_PAIR_WORD_W));
    TEST_ASSERT_FALSE(kgui_card_pair_large(KGUI_CARD_PAIR_WORD_W + 1, 10));
    TEST_ASSERT_FALSE(kgui_card_pair_large(10, KGUI_CARD_PAIR_WORD_W + 1));
}

void test_the_long_words_take_the_smaller_letter(void)
{
    TEST_ASSERT_TRUE(large("Keep", "Delete"));
    TEST_ASSERT_TRUE(large("Later", "Update"));
    TEST_ASSERT_FALSE(large("Close", "Turn off"));
    TEST_ASSERT_FALSE(large("Close", "Run again"));
}

void test_every_pair_fits_its_buttons(void)
{
    for ( size_t l = 0U; (sizeof(s_leaves) / sizeof(s_leaves[0])) > l; ++l )
    {
        for ( size_t r = 0U; (sizeof(s_acts) / sizeof(s_acts[0])) > r; ++r )
        {
            const lv_font_t *font = &kui_font_title;

            if ( large(s_leaves[l], s_acts[r]) )
            {
                font = &kui_font_display_40;
            }
            TEST_ASSERT_LESS_THAN_INT32_MESSAGE(KGUI_CARD_BTN_W, kgui_text_px(font, s_leaves[l]), s_leaves[l]);
            TEST_ASSERT_LESS_THAN_INT32_MESSAGE(KGUI_CARD_BTN_W, kgui_text_px(font, s_acts[r]), s_acts[r]);
        }
    }
}

void test_a_button_alone_grows_with_its_word(void)
{
    TEST_ASSERT_EQUAL_INT32(KGUI_CARD_BTN_W, kgui_card_button_w(0));
    TEST_ASSERT_EQUAL_INT32(KGUI_CARD_BTN_W, kgui_card_button_w(kgui_text_px(&kui_font_display_40, "OK")));
    TEST_ASSERT_EQUAL_INT32(kgui_text_px(&kui_font_display_40, "Restart") + KGUI_CARD_BTN_PAD,
                            kgui_card_button_w(kgui_text_px(&kui_font_display_40, "Restart")));
    TEST_ASSERT_EQUAL_INT32(200 + KGUI_CARD_BTN_PAD, kgui_card_button_w(200));
    TEST_ASSERT_EQUAL_INT32(KGUI_CARD_BTN_MAX_W, kgui_card_button_w(1000));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_pair_is_large_only_when_both_words_fit);
    RUN_TEST(test_the_long_words_take_the_smaller_letter);
    RUN_TEST(test_every_pair_fits_its_buttons);
    RUN_TEST(test_a_button_alone_grows_with_its_word);
    return UNITY_END();
}
