/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_charge.c
 * @brief Host tests of what a board on a cable says it is doing (kgui_charge.h).
 */
#include <stdint.h>

#include "unity.h"

#include "kdrv_bq25896.h"
#include "kgui_charge.h"

#define NTC_NONE 0U
#define NTC_WARM 2U
#define NTC_COOL 3U
#define NTC_COLD 5U
#define NTC_HOT  6U

static char s_words[32];

/** @brief Unity's hook before each case. */
void setUp(void)
{
    s_words[0] = '\0';
}

/** @brief Unity's hook after each case: nothing to put away. */
void tearDown(void)
{
}

void test_no_cable_is_no_cable_whatever_else_it_reads(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_NO_CABLE,
                          kgui_charge_state(false, KDRV_BQ_CHRG_FAST, NTC_HOT, 40U));
}

/* The finding: on a hot pack the glass said "Charging, 40 %" for an hour. */
void test_a_charge_held_for_temperature_is_not_charging(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_WARM, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_WARM, 40U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_WARM, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_HOT, 40U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_COLD, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_COOL, 40U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_COLD, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_COLD, 40U));
}

/* What the chip says it does outranks a reading of the TS pin on its way out. */
void test_a_charge_running_is_charging_and_a_done_one_is_full(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_ON, kgui_charge_state(true, KDRV_BQ_CHRG_FAST, NTC_NONE, 40U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_ON, kgui_charge_state(true, KDRV_BQ_CHRG_PRE, NTC_NONE, 2U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_FULL, kgui_charge_state(true, KDRV_BQ_CHRG_DONE, NTC_NONE, 99U));
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_FULL, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_NONE, 100U));
}

void test_a_cable_with_nothing_happening_does_not_claim_a_charge(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHARGE_IDLE, kgui_charge_state(true, KDRV_BQ_CHRG_NONE, NTC_NONE, 40U));
    kgui_charge_words(KGUI_CHARGE_IDLE, 40U, s_words, sizeof(s_words));
    TEST_ASSERT_EQUAL_STRING("Not charging", s_words);
}

void test_only_the_temperature_states_are_held(void)
{
    TEST_ASSERT_TRUE(kgui_charge_held(KGUI_CHARGE_WARM));
    TEST_ASSERT_TRUE(kgui_charge_held(KGUI_CHARGE_COLD));
    TEST_ASSERT_FALSE(kgui_charge_held(KGUI_CHARGE_ON));
    TEST_ASSERT_FALSE(kgui_charge_held(KGUI_CHARGE_IDLE));
    TEST_ASSERT_FALSE(kgui_charge_held(KGUI_CHARGE_NO_CABLE));
}

void test_a_plug_that_finds_a_charge_says_so_at_once(void)
{
    bool owed = false;

    TEST_ASSERT_TRUE(kgui_charge_notice(KGUI_CHARGE_NO_CABLE, KGUI_CHARGE_ON, true, &owed, 42U,
                                        s_words, sizeof(s_words)));
    TEST_ASSERT_EQUAL_STRING("Charging, 42%", s_words);
    TEST_ASSERT_FALSE(owed);
}

void test_a_plug_on_a_hot_pack_says_why(void)
{
    bool owed = false;

    TEST_ASSERT_TRUE(kgui_charge_notice(KGUI_CHARGE_NO_CABLE, KGUI_CHARGE_WARM, true, &owed, 42U,
                                        s_words, sizeof(s_words)));
    TEST_ASSERT_EQUAL_STRING("Too warm to charge", s_words);
}

/* The chip takes a poll to start: the first look is not a verdict. */
void test_a_plug_that_sees_nothing_waits_one_reading(void)
{
    bool owed = false;

    TEST_ASSERT_FALSE(kgui_charge_notice(KGUI_CHARGE_NO_CABLE, KGUI_CHARGE_IDLE, true, &owed, 42U,
                                         s_words, sizeof(s_words)));
    TEST_ASSERT_TRUE(owed);
    TEST_ASSERT_TRUE(kgui_charge_notice(KGUI_CHARGE_IDLE, KGUI_CHARGE_ON, false, &owed, 42U,
                                        s_words, sizeof(s_words)));
    TEST_ASSERT_EQUAL_STRING("Charging, 42%", s_words);
    TEST_ASSERT_FALSE(owed);
}

void test_a_plug_that_never_starts_says_only_what_is_true(void)
{
    bool owed = false;

    (void)kgui_charge_notice(KGUI_CHARGE_NO_CABLE, KGUI_CHARGE_IDLE, true, &owed, 42U,
                             s_words, sizeof(s_words));
    TEST_ASSERT_TRUE(kgui_charge_notice(KGUI_CHARGE_IDLE, KGUI_CHARGE_IDLE, false, &owed, 42U,
                                        s_words, sizeof(s_words)));
    TEST_ASSERT_EQUAL_STRING("Not charging", s_words);
    TEST_ASSERT_FALSE(owed);
}

void test_a_cable_gone_owes_nothing(void)
{
    bool owed = true;

    TEST_ASSERT_FALSE(kgui_charge_notice(KGUI_CHARGE_IDLE, KGUI_CHARGE_NO_CABLE, false, &owed, 42U,
                                         s_words, sizeof(s_words)));
    TEST_ASSERT_FALSE(owed);
}

void test_a_charge_held_on_the_way_is_said_once(void)
{
    bool owed = false;

    TEST_ASSERT_TRUE(kgui_charge_notice(KGUI_CHARGE_ON, KGUI_CHARGE_COLD, false, &owed, 60U,
                                        s_words, sizeof(s_words)));
    TEST_ASSERT_EQUAL_STRING("Too cold to charge", s_words);
    TEST_ASSERT_FALSE(kgui_charge_notice(KGUI_CHARGE_COLD, KGUI_CHARGE_COLD, false, &owed, 60U,
                                         s_words, sizeof(s_words)));
}

void test_a_charge_that_runs_on_says_nothing(void)
{
    bool owed = false;

    TEST_ASSERT_FALSE(kgui_charge_notice(KGUI_CHARGE_ON, KGUI_CHARGE_ON, false, &owed, 60U,
                                         s_words, sizeof(s_words)));
    TEST_ASSERT_FALSE(kgui_charge_notice(KGUI_CHARGE_ON, KGUI_CHARGE_FULL, false, &owed, 100U,
                                         s_words, sizeof(s_words)));
}

/* A top-up that is paused at 98 % is a full cell, not a cable that fails. */
void test_an_idle_cable_near_the_top_is_a_full_cell(void)
{
    kgui_charge_words(KGUI_CHARGE_IDLE, 94U, s_words, sizeof(s_words));
    TEST_ASSERT_EQUAL_STRING("Not charging", s_words);
    kgui_charge_words(KGUI_CHARGE_IDLE, 95U, s_words, sizeof(s_words));
    TEST_ASSERT_EQUAL_STRING("Fully charged", s_words);
}

/** @brief Hold the Battery page's words to two strings. */
static void page_says(kgui_charge_page_t p, const char *title, const char *line)
{
    TEST_ASSERT_EQUAL_STRING(title, p.title);
    if ( NULL == line )
    {
        TEST_ASSERT_NULL(p.line);
    }
    else
    {
        TEST_ASSERT_EQUAL_STRING(line, p.line);
    }
}

void test_the_page_on_battery_says_what_to_do_when_it_is_low(void)
{
    page_says(kgui_charge_page(KGUI_CHARGE_NO_CABLE, 78U, false, true, true), "On battery", NULL);
    page_says(kgui_charge_page(KGUI_CHARGE_NO_CABLE, 14U, true, true, true), "Battery low", "Plug in the cable");
    TEST_ASSERT_FALSE(kgui_charge_page(KGUI_CHARGE_NO_CABLE, 14U, true, true, true).cable);
}

void test_the_page_on_a_cable_says_why_it_does_not_charge(void)
{
    page_says(kgui_charge_page(KGUI_CHARGE_ON, 14U, true, true, true), "Charging", NULL);
    page_says(kgui_charge_page(KGUI_CHARGE_FULL, 100U, false, true, true), "Fully charged", NULL);
    page_says(kgui_charge_page(KGUI_CHARGE_WARM, 40U, false, true, true), "Not charging", "Too warm, let it cool");
    page_says(kgui_charge_page(KGUI_CHARGE_COLD, 40U, false, true, true), "Not charging", "Too cold, warm it up");
    page_says(kgui_charge_page(KGUI_CHARGE_IDLE, 40U, false, true, true), "Not charging", "Try another cable");
    TEST_ASSERT_TRUE(kgui_charge_page(KGUI_CHARGE_WARM, 40U, false, true, true).cable);
}

void test_the_page_blames_no_cable_that_is_full_or_has_just_come_in(void)
{
    page_says(kgui_charge_page(KGUI_CHARGE_IDLE, 98U, false, true, true), "Fully charged", NULL);
    TEST_ASSERT_TRUE(kgui_charge_page(KGUI_CHARGE_IDLE, 98U, false, true, true).full);
    page_says(kgui_charge_page(KGUI_CHARGE_IDLE, 40U, false, true, false), "Not charging", NULL);
}

void test_a_gauge_with_no_cell_has_no_reading(void)
{
    TEST_ASSERT_FALSE(kgui_charge_read(KGUI_CHARGE_IDLE, 0U, 4200U, false));
    TEST_ASSERT_FALSE(kgui_charge_read(KGUI_CHARGE_NO_CABLE, 0U, 2304U, false));
    page_says(kgui_charge_page(KGUI_CHARGE_IDLE, 0U, true, false, true), "No reading", NULL);
}

void test_an_empty_cell_is_a_reading(void)
{
    TEST_ASSERT_TRUE(kgui_charge_read(KGUI_CHARGE_NO_CABLE, 0U, 3350U, false));
    TEST_ASSERT_TRUE(kgui_charge_read(KGUI_CHARGE_ON, 0U, 3000U, false));
    TEST_ASSERT_TRUE(kgui_charge_read(KGUI_CHARGE_IDLE, 0U, 3000U, true));
    TEST_ASSERT_TRUE(kgui_charge_read(KGUI_CHARGE_IDLE, 1U, 0U, false));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_no_cable_is_no_cable_whatever_else_it_reads);
    RUN_TEST(test_a_charge_held_for_temperature_is_not_charging);
    RUN_TEST(test_a_charge_running_is_charging_and_a_done_one_is_full);
    RUN_TEST(test_a_cable_with_nothing_happening_does_not_claim_a_charge);
    RUN_TEST(test_only_the_temperature_states_are_held);
    RUN_TEST(test_a_plug_that_finds_a_charge_says_so_at_once);
    RUN_TEST(test_a_plug_on_a_hot_pack_says_why);
    RUN_TEST(test_a_plug_that_sees_nothing_waits_one_reading);
    RUN_TEST(test_a_plug_that_never_starts_says_only_what_is_true);
    RUN_TEST(test_a_cable_gone_owes_nothing);
    RUN_TEST(test_a_charge_held_on_the_way_is_said_once);
    RUN_TEST(test_a_charge_that_runs_on_says_nothing);
    RUN_TEST(test_an_idle_cable_near_the_top_is_a_full_cell);
    RUN_TEST(test_the_page_on_battery_says_what_to_do_when_it_is_low);
    RUN_TEST(test_the_page_on_a_cable_says_why_it_does_not_charge);
    RUN_TEST(test_the_page_blames_no_cable_that_is_full_or_has_just_come_in);
    RUN_TEST(test_a_gauge_with_no_cell_has_no_reading);
    RUN_TEST(test_an_empty_cell_is_a_reading);
    return UNITY_END();
}
