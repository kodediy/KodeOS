/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_choice.c
 * @brief Host tests of where a page of choices stands (kgui_choice.h).
 */
#include <stdbool.h>
#include <stdint.h>

#include "unity.h"

#include "kgui_choice.h"

/** The glass's height, in pixels. */
#define GLASS_H  502

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief The scroll at which a list of @p n items ends. */
static int32_t end_of(uint8_t n)
{
    return kgui_choice_rest(n, INT32_MAX / 2);
}

void test_the_page_opens_with_the_chosen_one_second(void)
{
    TEST_ASSERT_EQUAL_INT32(9 * KGUI_CHOICE_PITCH_PX, kgui_choice_scroll_of(22U, 10U));
    /* The ends hold it back. */
    TEST_ASSERT_EQUAL_INT32(0, kgui_choice_scroll_of(22U, 0U));
    TEST_ASSERT_EQUAL_INT32(0, kgui_choice_scroll_of(22U, 1U));
    TEST_ASSERT_EQUAL_INT32(18 * KGUI_CHOICE_PITCH_PX, kgui_choice_scroll_of(22U, 21U));
    TEST_ASSERT_EQUAL_INT32(0, kgui_choice_scroll_of(3U, 2U));
}

void test_the_chosen_one_is_whole_when_the_page_opens(void)
{
    for ( uint8_t n = 1U; 254U >= n; ++n )
    {
        for ( uint8_t item = 0U; n > item; ++item )
        {
            TEST_ASSERT_TRUE(kgui_choice_whole(kgui_choice_scroll_of(n, item), item));
        }
    }
}

void test_a_rest_is_a_whole_row(void)
{
    for ( int32_t scroll = -300; 3000 > scroll; ++scroll )
    {
        int32_t const rest = kgui_choice_rest(22U, scroll);

        TEST_ASSERT_EQUAL_INT32(0, rest % KGUI_CHOICE_PITCH_PX);
        TEST_ASSERT_GREATER_OR_EQUAL_INT32(0, rest);
        TEST_ASSERT_LESS_OR_EQUAL_INT32(18 * KGUI_CHOICE_PITCH_PX, rest);
    }
    TEST_ASSERT_EQUAL_INT32(0, kgui_choice_rest(4U, 90));
}

/* Whatever the scroll, past the ends too, every item that touches the glass
 * has a row, and no two rows show the same one. */
void test_every_item_on_the_glass_has_its_row(void)
{
    static uint8_t const SIZES[] = { 1U, 3U, 6U, 7U, 8U, 22U, 60U, 254U };

    for ( uint8_t s = 0U; (sizeof(SIZES) / sizeof(SIZES[0])) > s; ++s )
    {
        uint8_t const n = SIZES[s];

        for ( int32_t scroll = -200; (end_of(n) + 200) > scroll; scroll += 3 )
        {
            uint8_t seen = 0U;

            for ( uint8_t row = 0U; kgui_choice_rows(n) > row; ++row )
            {
                uint8_t const item = kgui_choice_item_at(n, scroll, row);

                TEST_ASSERT_LESS_THAN_UINT8(n, item);
                TEST_ASSERT_EQUAL_UINT8(row, item % kgui_choice_rows(n));
            }
            for ( uint8_t item = 0U; n > item; ++item )
            {
                int32_t const y = kgui_choice_y(scroll, item);

                if ( (-KGUI_CHOICE_ROW_PX < y) && (GLASS_H > y) )
                {
                    uint8_t const row = (uint8_t)(item % kgui_choice_rows(n));

                    TEST_ASSERT_EQUAL_UINT8(item, kgui_choice_item_at(n, scroll, row));
                    ++seen;
                }
            }
            TEST_ASSERT_LESS_OR_EQUAL_UINT8(KGUI_CHOICE_POOL, seen);
        }
    }
}

void test_a_row_past_the_pool_shows_nothing(void)
{
    TEST_ASSERT_EQUAL_UINT8(KGUI_CHOICE_NONE, kgui_choice_item_at(3U, 0, 3U));
    TEST_ASSERT_EQUAL_UINT8(KGUI_CHOICE_NONE, kgui_choice_item_at(60U, 0, KGUI_CHOICE_POOL));
    TEST_ASSERT_EQUAL_UINT8(KGUI_CHOICE_NONE, kgui_choice_item_at(0U, 0, 0U));
}

void test_the_height_of_the_rows(void)
{
    TEST_ASSERT_EQUAL_INT32(0, kgui_choice_height(0U));
    TEST_ASSERT_EQUAL_INT32(KGUI_CHOICE_ROW_PX, kgui_choice_height(1U));
    TEST_ASSERT_EQUAL_INT32((21 * KGUI_CHOICE_PITCH_PX) + KGUI_CHOICE_ROW_PX,
                            kgui_choice_height(22U));
}

void test_the_cursor_stays_on_the_glass(void)
{
    /* Still there to be read: it stays. */
    TEST_ASSERT_EQUAL_UINT8(10U, kgui_choice_cursor(22U, 9 * KGUI_CHOICE_PITCH_PX, 10U));
    TEST_ASSERT_EQUAL_UINT8(10U, kgui_choice_cursor(22U, 7 * KGUI_CHOICE_PITCH_PX, 10U));
    /* The list went on without it: the second row. */
    TEST_ASSERT_EQUAL_UINT8(12U, kgui_choice_cursor(22U, 11 * KGUI_CHOICE_PITCH_PX, 10U));
    TEST_ASSERT_EQUAL_UINT8(1U, kgui_choice_cursor(22U, 0, 10U));
    for ( int32_t rest = 0; end_of(22U) >= rest; rest += KGUI_CHOICE_PITCH_PX )
    {
        for ( uint8_t item = 0U; 22U > item; ++item )
        {
            TEST_ASSERT_TRUE(kgui_choice_whole(rest, kgui_choice_cursor(22U, rest, item)));
        }
    }
}

void test_the_pad_goes_round(void)
{
    TEST_ASSERT_EQUAL_UINT8(21U, kgui_choice_step(22U, 0U, -1));
    TEST_ASSERT_EQUAL_UINT8(0U, kgui_choice_step(22U, 21U, 1));
    TEST_ASSERT_EQUAL_UINT8(11U, kgui_choice_step(22U, 10U, 1));
    TEST_ASSERT_EQUAL_UINT8(9U, kgui_choice_step(22U, 10U, -1));
    TEST_ASSERT_EQUAL_UINT8(0U, kgui_choice_step(1U, 0U, 1));
    TEST_ASSERT_EQUAL_UINT8(0U, kgui_choice_step(0U, 0U, -1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_page_opens_with_the_chosen_one_second);
    RUN_TEST(test_the_chosen_one_is_whole_when_the_page_opens);
    RUN_TEST(test_a_rest_is_a_whole_row);
    RUN_TEST(test_every_item_on_the_glass_has_its_row);
    RUN_TEST(test_a_row_past_the_pool_shows_nothing);
    RUN_TEST(test_the_height_of_the_rows);
    RUN_TEST(test_the_cursor_stays_on_the_glass);
    RUN_TEST(test_the_pad_goes_round);
    return UNITY_END();
}
