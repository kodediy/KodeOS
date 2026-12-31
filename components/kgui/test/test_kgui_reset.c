/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_reset.c
 * @brief Host tests of the line the factory reset's card shows when the reset
 *        did not happen (kgui_syscard.h).
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"

#include "kaos.h"
#include "kode_defs.h"
#include "kgui_syscard.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_reset_why_no_welcome_app(void)
{
    TEST_ASSERT_EQUAL_STRING("Nothing was erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_FIND, (uint32_t)KODE_DENIED));
}

void test_reset_why_busy(void)
{
    TEST_ASSERT_EQUAL_STRING("Nothing was erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_FIND, (uint32_t)KODE_NO_RESOURCES));
}

void test_reset_why_says_whether_something_is_gone(void)
{
    TEST_ASSERT_EQUAL_STRING("Nothing was erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_LINK, (uint32_t)KODE_ERROR));
    TEST_ASSERT_EQUAL_STRING("Nothing was erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_INSTALL, (uint32_t)KODE_IO_ERROR));
    TEST_ASSERT_EQUAL_STRING("Some things were erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_WIPE, (uint32_t)KODE_ERROR));
    TEST_ASSERT_EQUAL_STRING("Some things were erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_APPS, (uint32_t)KODE_TIMEOUT));
    TEST_ASSERT_EQUAL_STRING("Some things were erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_FILES, (uint32_t)KODE_ERROR));
    TEST_ASSERT_EQUAL_STRING("Some things were erased.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_NVS, (uint32_t)KODE_NO_RESOURCES));
    TEST_ASSERT_EQUAL_STRING("Restart to finish.",
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_REQUEST, (uint32_t)KODE_ERROR));
}

void test_reset_why_stopped_at_the_files(void)
{
    /* The apps are removed by then and the settings not yet erased. */
    TEST_ASSERT_EQUAL_STRING(KGUI_RESET_SOME,
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_FILES, (uint32_t)KODE_TIMEOUT));
}

void test_reset_why_find_failing_otherwise_says_nothing_went(void)
{
    TEST_ASSERT_EQUAL_STRING(KGUI_RESET_NOTHING,
                             kgui_reset_why((uint8_t)KBOOT_RESET_STEP_FIND, (uint32_t)KODE_TIMEOUT));
}

void test_reset_why_is_one_line_for_every_step(void)
{
    /* The line stands over the buttons: a second one would reach them. */
    for ( uint8_t step = 0U; (uint8_t)KBOOT_RESET_STEP_DONE > step; ++step )
    {
        TEST_ASSERT_NULL(strchr(kgui_reset_why(step, (uint32_t)KODE_ERROR), '\n'));
        TEST_ASSERT_NULL(strstr(kgui_reset_why(step, (uint32_t)KODE_ERROR),
                                boot_reset_step_name(step)));
    }
}

void test_reset_left_says_nothing_went_only_before_the_wipe(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_ALL, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_FIND));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_ALL, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_LINK));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_ALL, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_INSTALL));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_SOME, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_WIPE));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_SOME, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_APPS));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_SOME, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_FILES));
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_SOME, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_NVS));
}

void test_reset_left_only_the_closing_request_is_a_restart(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_RESET_LEFT_RESTART, kgui_reset_left((uint8_t)KBOOT_RESET_STEP_REQUEST));
}

void test_reset_why_a_reset_that_worked_says_nothing(void)
{
    TEST_ASSERT_EQUAL_STRING("", kgui_reset_why((uint8_t)KBOOT_RESET_STEP_DONE, (uint32_t)KODE_OK));
}

void test_reset_why_a_step_out_of_range(void)
{
    /* Nobody knows what it erased: it does not claim that nothing went. */
    TEST_ASSERT_EQUAL_STRING(KGUI_RESET_SOME, kgui_reset_why(UINT8_MAX, (uint32_t)KODE_ERROR));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_reset_why_no_welcome_app);
    RUN_TEST(test_reset_why_busy);
    RUN_TEST(test_reset_why_says_whether_something_is_gone);
    RUN_TEST(test_reset_why_stopped_at_the_files);
    RUN_TEST(test_reset_why_find_failing_otherwise_says_nothing_went);
    RUN_TEST(test_reset_why_is_one_line_for_every_step);
    RUN_TEST(test_reset_left_says_nothing_went_only_before_the_wipe);
    RUN_TEST(test_reset_left_only_the_closing_request_is_a_restart);
    RUN_TEST(test_reset_why_a_reset_that_worked_says_nothing);
    RUN_TEST(test_reset_why_a_step_out_of_range);
    return UNITY_END();
}
