/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_selftest.c
 * @brief Host tests of what the Self-test page says about a run (kgui_selftest.h).
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"

#include "kgui_selftest.h"

#define ROWS_USER    18U    /**< Checks of a whole `user` run. */
#define ROWS_MOST    255U   /**< The most checks a tally can count. */
#define SMALL_CAP    4U     /**< A buffer too small for any verdict. */
#define GUARD_BYTE   0x5A   /**< What a buffer holds past its size before the call. */
#define N_PAIRS      ((uint8_t)(sizeof(PAIRS) / sizeof(PAIRS[0]))) /**< The pairs of PAIRS. */

/** @brief The rows of the tests, by any numbers. */
enum { LINES = 6, IMU = 8, NFC = 14, BUTTONS = 17, PSRAM = 30, MEM = 31 };

/** @brief The two rows of the buttons and the two of the memory are one check each. */
static const kgui_selftest_pair_t PAIRS[] = { { BUTTONS, LINES }, { MEM, PSRAM } };

/** @brief Unity's hook before each case: nothing to set. */
void setUp(void)
{
}

/** @brief Unity's hook after each case: nothing to put away. */
void tearDown(void)
{
}

/** @brief A tally of @p rows checks, @p failed of them failed and @p open not judged. */
static kgui_selftest_tally_t tally_of(uint8_t rows, uint8_t failed, uint8_t open)
{
    kgui_selftest_tally_t t;

    t.rows   = rows;
    t.failed = failed;
    t.open   = open;
    return t;
}

/** @brief The verdict of a tally, in a buffer of the size the header names. */
static void expect_verdict(uint8_t rows, uint8_t failed, uint8_t open, const char *want)
{
    kgui_selftest_tally_t const t = tally_of(rows, failed, open);
    char                        out[KGUI_SELFTEST_VERDICT_MAX];

    kgui_selftest_verdict(&t, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING(want, out);
}

/** @brief A row as the report brings it. */
static kgui_selftest_check_t row_of(uint8_t id, kgui_selftest_state_t state)
{
    kgui_selftest_check_t r;

    r.id    = id;
    r.again = 0U;
    r.state = state;
    return r;
}

/** @brief That a check is the one named, runs that row again and ended so. */
static void expect_check(kgui_selftest_check_t const *c, uint8_t id, uint8_t again,
                         kgui_selftest_state_t state)
{
    TEST_ASSERT_EQUAL_UINT8(id, c->id);
    TEST_ASSERT_EQUAL_UINT8(again, c->again);
    TEST_ASSERT_EQUAL_INT((int)state, (int)c->state);
}

/* ---- The checks ---- */

void test_two_rows_of_a_pair_are_one_check(void)
{
    kgui_selftest_check_t r[] = {
        row_of(LINES, KGUI_SELFTEST_GOOD), row_of(IMU, KGUI_SELFTEST_GOOD),
        row_of(BUTTONS, KGUI_SELFTEST_GOOD), row_of(PSRAM, KGUI_SELFTEST_GOOD),
        row_of(MEM, KGUI_SELFTEST_GOOD),
    };

    TEST_ASSERT_EQUAL_UINT8(3U, kgui_selftest_fold(r, 5U, PAIRS, N_PAIRS));
    expect_check(&r[0], BUTTONS, BUTTONS, KGUI_SELFTEST_GOOD);
    expect_check(&r[1], IMU, IMU, KGUI_SELFTEST_GOOD);
    expect_check(&r[2], MEM, MEM, KGUI_SELFTEST_GOOD);
}

/* A failure of either row is the check's, and trying again runs that row. */
void test_a_failed_part_is_not_hidden_by_the_other_row(void)
{
    kgui_selftest_check_t part[] = { row_of(LINES, KGUI_SELFTEST_BAD), row_of(BUTTONS, KGUI_SELFTEST_GOOD) };
    kgui_selftest_check_t main[] = { row_of(LINES, KGUI_SELFTEST_GOOD), row_of(BUTTONS, KGUI_SELFTEST_BAD) };
    kgui_selftest_check_t none[] = { row_of(PSRAM, KGUI_SELFTEST_OPEN), row_of(MEM, KGUI_SELFTEST_GOOD) };

    TEST_ASSERT_EQUAL_UINT8(1U, kgui_selftest_fold(part, 2U, PAIRS, N_PAIRS));
    expect_check(&part[0], BUTTONS, LINES, KGUI_SELFTEST_BAD);
    TEST_ASSERT_EQUAL_UINT8(1U, kgui_selftest_fold(main, 2U, PAIRS, N_PAIRS));
    expect_check(&main[0], BUTTONS, BUTTONS, KGUI_SELFTEST_BAD);
    TEST_ASSERT_EQUAL_UINT8(1U, kgui_selftest_fold(none, 2U, PAIRS, N_PAIRS));
    expect_check(&none[0], MEM, PSRAM, KGUI_SELFTEST_OPEN);
}

void test_a_part_alone_goes_under_the_other_rows_name(void)
{
    kgui_selftest_check_t r[] = { row_of(LINES, KGUI_SELFTEST_GOOD) };

    TEST_ASSERT_EQUAL_UINT8(1U, kgui_selftest_fold(r, 1U, PAIRS, N_PAIRS));
    expect_check(&r[0], BUTTONS, LINES, KGUI_SELFTEST_GOOD);
}

void test_the_failures_come_first_then_what_was_not_checked(void)
{
    kgui_selftest_check_t r[] = {
        row_of(1U, KGUI_SELFTEST_GOOD), row_of(2U, KGUI_SELFTEST_OPEN), row_of(3U, KGUI_SELFTEST_BAD),
        row_of(4U, KGUI_SELFTEST_SPARED), row_of(5U, KGUI_SELFTEST_BAD), row_of(7U, KGUI_SELFTEST_OPEN),
    };
    static const uint8_t WANT[] = { 3U, 5U, 2U, 7U, 1U, 4U };

    TEST_ASSERT_EQUAL_UINT8(6U, kgui_selftest_fold(r, 6U, PAIRS, N_PAIRS));
    for ( uint8_t i = 0U; 6U > i; ++i )
    {
        TEST_ASSERT_EQUAL_UINT8(WANT[i], r[i].id);
    }
}

void test_no_rows_are_no_checks(void)
{
    kgui_selftest_check_t r[1] = { row_of(IMU, KGUI_SELFTEST_GOOD) };

    TEST_ASSERT_EQUAL_UINT8(0U, kgui_selftest_fold(r, 0U, PAIRS, N_PAIRS));
}

void test_a_run_counts_its_checks(void)
{
    TEST_ASSERT_EQUAL_UINT8(18U, kgui_selftest_total(20U, N_PAIRS));
    TEST_ASSERT_EQUAL_UINT8(1U, kgui_selftest_total(1U, N_PAIRS));
}

/* The second row of a pair keeps the count where it is; run alone it is a check. */
void test_the_second_row_of_a_pair_is_not_counted(void)
{
    TEST_ASSERT_FALSE(kgui_selftest_goes_on(LINES, 20U, PAIRS, N_PAIRS));
    TEST_ASSERT_TRUE(kgui_selftest_goes_on(BUTTONS, 20U, PAIRS, N_PAIRS));
    TEST_ASSERT_FALSE(kgui_selftest_goes_on(BUTTONS, 1U, PAIRS, N_PAIRS));
    TEST_ASSERT_FALSE(kgui_selftest_goes_on(IMU, 20U, PAIRS, N_PAIRS));
}

void test_a_check_says_one_of_three_things(void)
{
    TEST_ASSERT_EQUAL_STRING("Good", kgui_selftest_word(KGUI_SELFTEST_GOOD));
    TEST_ASSERT_EQUAL_STRING("Not working", kgui_selftest_word(KGUI_SELFTEST_BAD));
    TEST_ASSERT_EQUAL_STRING("Not checked", kgui_selftest_word(KGUI_SELFTEST_OPEN));
    TEST_ASSERT_EQUAL_STRING("Not checked", kgui_selftest_word(KGUI_SELFTEST_SPARED));
}

/* No NFC card at hand is not a doubt about the board. */
void test_a_spared_check_leaves_the_run_all_good(void)
{
    kgui_selftest_check_t const r[] = {
        row_of(IMU, KGUI_SELFTEST_GOOD), row_of(NFC, KGUI_SELFTEST_SPARED),
    };
    kgui_selftest_tally_t const t = kgui_selftest_count(r, 2U);
    char                        out[KGUI_SELFTEST_VERDICT_MAX];

    TEST_ASSERT_EQUAL_UINT8(2U, t.rows);
    kgui_selftest_verdict(&t, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("All good", out);
}

void test_the_failures_and_the_open_ones_are_counted(void)
{
    kgui_selftest_check_t const r[] = {
        row_of(1U, KGUI_SELFTEST_BAD), row_of(2U, KGUI_SELFTEST_OPEN), row_of(3U, KGUI_SELFTEST_GOOD),
    };
    kgui_selftest_tally_t const t = kgui_selftest_count(r, 3U);

    TEST_ASSERT_EQUAL_UINT8(1U, t.failed);
    TEST_ASSERT_EQUAL_UINT8(1U, t.open);
}

/* ---- The verdict ---- */

void test_no_run_kept_is_never_run(void)
{
    expect_verdict(0U, 0U, 0U, "Never run");
}

void test_every_row_passed_is_all_good(void)
{
    expect_verdict(ROWS_USER, 0U, 0U, "All good");
}

/* An unattended run: nobody answered the guided checks, nothing failed. */
void test_rows_nobody_judged_are_not_checked(void)
{
    expect_verdict(ROWS_USER, 0U, 4U, "4 not checked");
    expect_verdict(ROWS_USER, 0U, 1U, "1 not checked");
}

void test_one_failure_is_one_problem(void)
{
    expect_verdict(ROWS_USER, 1U, 0U, "1 problem");
}

/* A failure is what to tell first: the checks nobody judged are not counted then. */
void test_failures_are_said_before_rows_not_checked(void)
{
    expect_verdict(ROWS_USER, 2U, 4U, "2 problems");
}

void test_the_longest_verdict_fits_its_buffer(void)
{
    expect_verdict(ROWS_MOST, 0U, ROWS_MOST, "255 not checked");
    expect_verdict(ROWS_MOST, ROWS_MOST, 0U, "255 problems");
}

void test_a_small_buffer_is_cut_and_terminated(void)
{
    kgui_selftest_tally_t const t = tally_of(ROWS_USER, 0U, 12U);
    char                        out[SMALL_CAP + 1U];

    (void)memset(out, GUARD_BYTE, sizeof(out));
    kgui_selftest_verdict(&t, out, SMALL_CAP);
    TEST_ASSERT_EQUAL_STRING("12 ", out);
    TEST_ASSERT_EQUAL_INT8(GUARD_BYTE, (int8_t)out[SMALL_CAP]);
}

void test_no_buffer_is_left_alone(void)
{
    kgui_selftest_tally_t const t = tally_of(ROWS_USER, 0U, 0U);
    char                        out[1];

    out[0] = (char)GUARD_BYTE;
    kgui_selftest_verdict(&t, NULL, sizeof(out));
    kgui_selftest_verdict(&t, out, 0U);
    TEST_ASSERT_EQUAL_INT8(GUARD_BYTE, (int8_t)out[0]);
}

/* ---- The row of every check ---- */

void test_the_list_says_how_many_there_are_or_how_many_failed(void)
{
    kgui_selftest_tally_t const good = tally_of(ROWS_USER, 0U, 0U);
    kgui_selftest_tally_t const open = tally_of(ROWS_USER, 0U, 3U);
    kgui_selftest_tally_t const bad  = tally_of(ROWS_USER, 1U, 3U);
    char                        out[KGUI_SELFTEST_VERDICT_MAX];

    kgui_selftest_list(&good, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("18", out);
    kgui_selftest_list(&open, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("18", out);
    kgui_selftest_list(&bad, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1 problem", out);
    out[0] = (char)GUARD_BYTE;
    kgui_selftest_list(&good, NULL, sizeof(out));
    kgui_selftest_list(&good, out, 0U);
    TEST_ASSERT_EQUAL_INT8(GUARD_BYTE, (int8_t)out[0]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_two_rows_of_a_pair_are_one_check);
    RUN_TEST(test_a_failed_part_is_not_hidden_by_the_other_row);
    RUN_TEST(test_a_part_alone_goes_under_the_other_rows_name);
    RUN_TEST(test_the_failures_come_first_then_what_was_not_checked);
    RUN_TEST(test_no_rows_are_no_checks);
    RUN_TEST(test_a_run_counts_its_checks);
    RUN_TEST(test_the_second_row_of_a_pair_is_not_counted);
    RUN_TEST(test_a_check_says_one_of_three_things);
    RUN_TEST(test_a_spared_check_leaves_the_run_all_good);
    RUN_TEST(test_the_failures_and_the_open_ones_are_counted);
    RUN_TEST(test_no_run_kept_is_never_run);
    RUN_TEST(test_every_row_passed_is_all_good);
    RUN_TEST(test_rows_nobody_judged_are_not_checked);
    RUN_TEST(test_one_failure_is_one_problem);
    RUN_TEST(test_failures_are_said_before_rows_not_checked);
    RUN_TEST(test_the_longest_verdict_fits_its_buffer);
    RUN_TEST(test_a_small_buffer_is_cut_and_terminated);
    RUN_TEST(test_no_buffer_is_left_alone);
    RUN_TEST(test_the_list_says_how_many_there_are_or_how_many_failed);
    return UNITY_END();
}
