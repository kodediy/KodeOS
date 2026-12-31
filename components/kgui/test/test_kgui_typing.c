/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_typing.c
 * @brief The keypad's typing: the capital that lasts one letter, the holds, and a text put back.
 */
#include <string.h>

#include "kgui_typing.h"
#include "unity.h"

static kgui_typing_t s_t;   /**< The text every case types. */

void setUp(void) { kgui_typing_init(&s_t, (uint8_t)KUI_MULTITAP_TEXT_MAX, NULL); }
void tearDown(void) {}

#define TEXT()  kui_multitap_text(&s_t.mt)   /**< The text. */
#define MODE()  kui_multitap_mode(&s_t.mt)   /**< The mode. */
#define PRESS(key_, at_) kgui_typing_press(&s_t, KUI_MULTITAP_KEY_##key_, (at_))  /**< A press. */
#define HOLD(key_, at_)  kgui_typing_hold(&s_t, KUI_MULTITAP_KEY_##key_, (at_))   /**< A hold. */

/* Bcd: the capitals end with the letter, when the next key comes at once. */
void test_a_capital_lasts_one_letter(void)
{
    (void)PRESS(MODE, 100U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_UPPER, MODE());
    (void)PRESS(2, 200U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_CYCLED, PRESS(2, 300U));
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_UPPER, MODE());
    (void)PRESS(3, 400U);
    TEST_ASSERT_EQUAL_STRING("Bd", TEXT());
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_LOWER, MODE());
}

void test_the_tick_ends_the_capitals_once(void)
{
    (void)PRESS(MODE, 100U);
    TEST_ASSERT_FALSE(kgui_typing_tick(&s_t, 5000U));
    (void)PRESS(9, 6000U);
    TEST_ASSERT_FALSE(kgui_typing_tick(&s_t, 6000U + KUI_MULTITAP_MS - 1U));
    TEST_ASSERT_TRUE(kgui_typing_tick(&s_t, 6000U + KUI_MULTITAP_MS));
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_LOWER, MODE());
    TEST_ASSERT_FALSE(kgui_typing_tick(&s_t, 9000U));
    /* The same key after its time is another letter, in lower case. */
    (void)PRESS(9, 9100U);
    TEST_ASSERT_EQUAL_STRING("Ww", TEXT());
}

/* A space or a symbol is no letter: the capital is still to come. */
void test_the_capital_waits_for_a_letter(void)
{
    (void)PRESS(MODE, 100U);
    (void)PRESS(1, 200U);
    (void)kgui_typing_tick(&s_t, 2000U);
    (void)PRESS(2, 2100U);
    TEST_ASSERT_EQUAL_STRING(".A", TEXT());
}

void test_a_held_mode_key_locks_the_capitals(void)
{
    TEST_ASSERT_EQUAL(KUI_MULTITAP_STEPPED, HOLD(MODE, 100U));
    (void)PRESS(2, 1000U);
    (void)PRESS(3, 2000U);
    (void)kgui_typing_tick(&s_t, 4000U);
    (void)PRESS(4, 5000U);
    TEST_ASSERT_EQUAL_STRING("ADG", TEXT());
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_UPPER, MODE());
    /* The mode key ends it. */
    (void)PRESS(MODE, 6000U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_LOWER, MODE());
}

/* From the symbols too, with something typed there. */
void test_the_lock_is_reached_from_any_mode(void)
{
    (void)PRESS(MODE, 100U);
    (void)PRESS(MODE, 200U);
    (void)PRESS(MODE, 300U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_SYMBOLS, MODE());
    (void)PRESS(2, 400U);
    (void)HOLD(MODE, 500U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_UPPER, MODE());
}

void test_a_held_key_types_its_digit(void)
{
    static const kui_multitap_key_t KEYS[] = {
        KUI_MULTITAP_KEY_0, KUI_MULTITAP_KEY_1, KUI_MULTITAP_KEY_2, KUI_MULTITAP_KEY_3,
        KUI_MULTITAP_KEY_4, KUI_MULTITAP_KEY_5, KUI_MULTITAP_KEY_6, KUI_MULTITAP_KEY_7,
        KUI_MULTITAP_KEY_8, KUI_MULTITAP_KEY_9
    };

    for ( unsigned int m = 0U; KUI_MULTITAP_MODES > m; m++ )
    {
        kgui_typing_init(&s_t, (uint8_t)KUI_MULTITAP_TEXT_MAX, NULL);
        for ( unsigned int i = 0U; m > i; i++ )
        {
            (void)PRESS(MODE, 10U);
        }
        for ( size_t k = 0U; KUI_MULTITAP_CHAR_KEYS > k; k++ )
        {
            TEST_ASSERT_EQUAL(KUI_MULTITAP_TYPED, kgui_typing_hold(&s_t, KEYS[k], 100U));
            TEST_ASSERT_FALSE(kui_multitap_pending(&s_t.mt));
        }
        TEST_ASSERT_EQUAL_STRING("0123456789", TEXT());
        TEST_ASSERT_EQUAL(m, MODE());
    }
}

/* A letter of the same key that is pending stays, and the digit goes after. */
void test_a_hold_keeps_the_pending_letter(void)
{
    (void)PRESS(2, 100U);
    (void)HOLD(2, 200U);
    (void)PRESS(2, 300U);
    TEST_ASSERT_EQUAL_STRING("a2a", TEXT());
}

void test_a_held_delete_empties_the_text(void)
{
    TEST_ASSERT_EQUAL(KUI_MULTITAP_EMPTY, HOLD(DELETE, 100U));
    (void)PRESS(2, 200U);
    (void)PRESS(3, 300U);
    TEST_ASSERT_EQUAL(KUI_MULTITAP_DELETED, HOLD(DELETE, 400U));
    TEST_ASSERT_EQUAL_STRING("", TEXT());
}

void test_a_full_text_takes_no_digit(void)
{
    kgui_typing_init(&s_t, 2U, "ab");
    TEST_ASSERT_EQUAL(KUI_MULTITAP_FULL, HOLD(5, 100U));
    TEST_ASSERT_EQUAL_STRING("ab", TEXT());
}

/* Every character a key types comes back as it was, ready for the next. */
void test_a_text_is_put_back(void)
{
    static const char ALL[] = " Ab9.@!#?-_Z$%&*+=/\\()[]{}<>";

    kgui_typing_init(&s_t, (uint8_t)KUI_MULTITAP_SSID_MAX, ALL);
    TEST_ASSERT_EQUAL_STRING(ALL, TEXT());
    TEST_ASSERT_EQUAL(KUI_MULTITAP_MODE_LOWER, MODE());
    TEST_ASSERT_FALSE(kui_multitap_pending(&s_t.mt));
    (void)PRESS(6, 100U);
    TEST_ASSERT_EQUAL('m', TEXT()[sizeof(ALL) - 1U]);
    kgui_typing_init(&s_t, (uint8_t)KUI_MULTITAP_SSID_MAX, ",:;'\"~^`|aa\xC3\xB1z");
    TEST_ASSERT_EQUAL_STRING(",:;'\"~^`|aaz", TEXT());
}

void test_a_text_put_back_is_cut_at_the_cap(void)
{
    kgui_typing_init(&s_t, 3U, "abcdef");
    TEST_ASSERT_EQUAL_STRING("abc", TEXT());
}

void test_clear_forgets_everything(void)
{
    (void)HOLD(MODE, 100U);
    (void)PRESS(2, 200U);
    kgui_typing_clear(&s_t);
    TEST_ASSERT_EQUAL_STRING("", TEXT());
    (void)PRESS(MODE, 300U);
    (void)PRESS(2, 400U);
    (void)PRESS(3, 500U);
    TEST_ASSERT_EQUAL_STRING("Ad", TEXT());
}

void test_what_can_be_sent(void)
{
    TEST_ASSERT_FALSE(kgui_typing_enough(0U, 8U, false));
    TEST_ASSERT_FALSE(kgui_typing_enough(7U, 8U, false));
    TEST_ASSERT_TRUE(kgui_typing_enough(8U, 8U, false));
    TEST_ASSERT_TRUE(kgui_typing_enough(0U, 8U, true));
    TEST_ASSERT_FALSE(kgui_typing_enough(1U, 8U, true));
    TEST_ASSERT_FALSE(kgui_typing_enough(0U, 1U, false));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_capital_lasts_one_letter);
    RUN_TEST(test_the_tick_ends_the_capitals_once);
    RUN_TEST(test_the_capital_waits_for_a_letter);
    RUN_TEST(test_a_held_mode_key_locks_the_capitals);
    RUN_TEST(test_the_lock_is_reached_from_any_mode);
    RUN_TEST(test_a_held_key_types_its_digit);
    RUN_TEST(test_a_hold_keeps_the_pending_letter);
    RUN_TEST(test_a_held_delete_empties_the_text);
    RUN_TEST(test_a_full_text_takes_no_digit);
    RUN_TEST(test_a_text_is_put_back);
    RUN_TEST(test_a_text_put_back_is_cut_at_the_cap);
    RUN_TEST(test_clear_forgets_everything);
    RUN_TEST(test_what_can_be_sent);
    return UNITY_END();
}
