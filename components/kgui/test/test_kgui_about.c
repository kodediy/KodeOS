/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_about.c
 * @brief Host tests of what two rows of the About page say (kgui_about.h).
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"

#include "kgui_about.h"

#define KB_PER_MB 1024U            /**< Kibibytes in a mebibyte. */
#define FREE_KB   22450000U        /**< 21.4 GB, in kibibytes. */

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief A mounted card with its room known. */
static kgui_about_card_t card_free(uint32_t free_kb)
{
    kgui_about_card_t c = { .known = true, .mounted = true, .in = true, .room_known = true,
                            .free_kb = free_kb, .card_mb = 29818U };

    return c;
}

/** @brief What the row says of a card. */
static void expect_card(const kgui_about_card_t *card, const char *want)
{
    char out[KGUI_ABOUT_CARD_MAX];

    kgui_about_card_text(card, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING(want, out);
}

void test_the_card_says_the_room_left(void)
{
    kgui_about_card_t c = card_free(FREE_KB);

    expect_card(&c, "21.4 GB free");
    c = card_free(UINT32_MAX);
    expect_card(&c, "4095.9 GB free");
}

void test_little_room_is_said_in_megabytes(void)
{
    kgui_about_card_t c = card_free(90U * KB_PER_MB);

    expect_card(&c, "90 MB free");
    c = card_free(103U * KB_PER_MB);
    expect_card(&c, "0.1 GB free");
}

void test_a_full_card_says_so(void)
{
    kgui_about_card_t c = card_free(0U);

    expect_card(&c, "Full");
    c = card_free(KB_PER_MB - 1U);
    expect_card(&c, "Full");
    c = card_free(KB_PER_MB);
    expect_card(&c, "1 MB free");
}

void test_an_empty_slot_is_not_a_card_that_cannot_be_read(void)
{
    kgui_about_card_t c = { .known = true };

    expect_card(&c, "No card");
    c.in = true;
    expect_card(&c, "Can't be read");
}

void test_a_card_whose_room_could_not_be_read_says_its_size(void)
{
    kgui_about_card_t c = card_free(0U);

    c.room_known = false;
    expect_card(&c, "29.1 GB");
    c.card_mb = 0U;
    expect_card(&c, "Ready");
}

void test_nothing_is_claimed_before_the_answer(void)
{
    kgui_about_card_t const c = { .known = false };

    expect_card(&c, "Checking...");
    expect_card(NULL, "Checking...");
}

void test_the_name_breaks_in_two_lines(void)
{
    char out[KGUI_ABOUT_NAME_MAX];

    kgui_about_name_lines("KODE4R7TZ2H5NWX", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("KODE4R7T\nZ2H5NWX", out);
    kgui_about_name_lines("KODE4R7T", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("KODE4R7T", out);
    kgui_about_name_lines(NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_no_buffer_is_left_alone(void)
{
    char out[1] = { 'x' };

    kgui_about_card_text(NULL, NULL, sizeof(out));
    kgui_about_card_text(NULL, out, 0U);
    kgui_about_name_lines("KODE", NULL, sizeof(out));
    kgui_about_name_lines("KODE", out, 0U);
    TEST_ASSERT_EQUAL_CHAR('x', out[0]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_card_says_the_room_left);
    RUN_TEST(test_little_room_is_said_in_megabytes);
    RUN_TEST(test_a_full_card_says_so);
    RUN_TEST(test_an_empty_slot_is_not_a_card_that_cannot_be_read);
    RUN_TEST(test_a_card_whose_room_could_not_be_read_says_its_size);
    RUN_TEST(test_nothing_is_claimed_before_the_answer);
    RUN_TEST(test_the_name_breaks_in_two_lines);
    RUN_TEST(test_no_buffer_is_left_alone);
    return UNITY_END();
}
