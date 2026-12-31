/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_glow.c
 * @brief Host tests of the charge's light (kgui_glow.h).
 */
#include <math.h>
#include <stdint.h>

#include "unity.h"

#include "kbsp_board.h"
#include "kgui_glow.h"

#define T0        100000U  /**< A clock well after the boot. */
#define READING   2000U    /**< Between two readings of the charger. */
#define NEAR      0.01F    /**< Two lengths this close are one. */

static kgui_glow_watch_t s_w;

/** @brief Unity's hook before each case: a board on its battery, read once. */
void setUp(void)
{
    s_w = (kgui_glow_watch_t){ 0 };
    (void)kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, T0);
}

/** @brief Unity's hook after each case: nothing to put away. */
void tearDown(void)
{
}

/* ---- When it is due --------------------------------------------------------- */

void test_a_charge_that_starts_at_once_is_shown_once(void)
{
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (2U * READING)));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_FULL, T0 + (900U * READING)));
}

void test_a_charge_that_takes_its_time_is_shown_when_it_starts(void)
{
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_IDLE, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_IDLE, T0 + (2U * READING)));
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (3U * READING)));
}

void test_a_pack_held_for_temperature_is_shown_when_it_begins_to_fill(void)
{
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_WARM, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_COLD, T0 + (2U * READING)));
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (90U * READING)));
}

void test_a_charge_held_and_taken_up_again_is_not_shown_twice(void)
{
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_WARM, T0 + (20U * READING)));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (40U * READING)));
}

void test_a_cable_that_does_not_charge_shows_nothing(void)
{
    for ( uint32_t i = 1U; 50U > i; i++ )
    {
        TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_IDLE, T0 + (i * READING)));
    }
}

void test_a_full_battery_is_shown(void)
{
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_FULL, T0 + READING));
}

/* The base: the contacts part and meet as the board settles on them. */
void test_a_contact_that_bounces_is_one(void)
{
    uint32_t t = T0;

    t += READING;
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, t));
    for ( uint32_t i = 0U; 5U > i; i++ )
    {
        t += READING;
        TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, t));
        t += READING;
        TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, t));
    }
}

void test_a_bounce_before_the_charge_starts_does_not_lose_the_light(void)
{
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_IDLE, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, T0 + (2U * READING)));
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (3U * READING)));
}

void test_a_board_taken_off_and_put_back_is_shown_again(void)
{
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, T0 + (2U * READING)));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, T0 + (3U * READING)));
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, T0 + (4U * READING)));
}

/* Leaving an app restarts the board: the cable it has been on is no news. */
void test_power_that_was_in_at_the_first_reading_is_no_news(void)
{
    s_w = (kgui_glow_watch_t){ 0 };
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, 1500U));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, 1500U + READING));
}

void test_power_right_after_the_first_reading_is_shown(void)
{
    s_w = (kgui_glow_watch_t){ 0 };
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, 1500U));
    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, 1500U + READING));
}

void test_the_clock_going_round_changes_nothing(void)
{
    uint32_t const late = UINT32_MAX - 500U;

    TEST_ASSERT_TRUE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, late - READING));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_NO_CABLE, late));
    TEST_ASSERT_FALSE(kgui_glow_due(&s_w, KGUI_CHARGE_ON, late + READING));
}

/* ---- The path ----------------------------------------------------------------- */

void test_the_glass_is_the_boards(void)
{
    TEST_ASSERT_EQUAL_INT(KBSP_LCD_H_RES, KGUI_GLOW_GLASS_W);
    TEST_ASSERT_EQUAL_INT(KBSP_LCD_V_RES, KGUI_GLOW_GLASS_H);
    TEST_ASSERT_EQUAL_INT(KBSP_LCD_CORNER_R_PX, KGUI_GLOW_CORNER_R);
}

void test_the_path_goes_from_the_bottom_middle_to_the_top_middle(void)
{
    kgui_glow_point_t p;

    kgui_glow_at(0.0F, &p);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, 205.0F, p.x);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, 498.0F, p.y);
    kgui_glow_at(kgui_glow_length(), &p);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, 205.0F, p.x);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, 4.0F, p.y);
}

void test_the_path_has_no_gap_and_no_kink(void)
{
    kgui_glow_point_t was;

    kgui_glow_at(0.0F, &was);
    for ( float s = 1.0F; kgui_glow_length() > s; s += 1.0F )
    {
        kgui_glow_point_t p;
        float             turned;

        kgui_glow_at(s, &p);
        TEST_ASSERT_FLOAT_WITHIN(0.01F, 1.0F, hypotf(p.x - was.x, p.y - was.y));
        turned = fabsf(p.deg - was.deg);
        TEST_ASSERT_TRUE((1.0F > turned) || (359.0F < turned));
        was = p;
    }
}

void test_the_end_stands_at_the_height_of_the_charge(void)
{
    for ( uint8_t pct = 1U; 100U > pct; pct++ )
    {
        kgui_glow_point_t p;

        kgui_glow_at(kgui_glow_reach(pct), &p);
        TEST_ASSERT_FLOAT_WITHIN(0.1F, 498.0F - (4.94F * (float)pct), p.y);
    }
}

void test_more_charge_is_always_more_line(void)
{
    for ( uint8_t pct = 1U; 100U >= pct; pct++ )
    {
        TEST_ASSERT_TRUE(kgui_glow_reach(pct) > kgui_glow_reach((uint8_t)(pct - 1U)));
    }
}

void test_only_a_full_battery_closes_the_ring(void)
{
    TEST_ASSERT_FLOAT_WITHIN(NEAR, kgui_glow_length(), kgui_glow_reach(100U));
    TEST_ASSERT_FLOAT_WITHIN(NEAR, kgui_glow_length(), kgui_glow_reach(255U));
    TEST_ASSERT_TRUE(kgui_glow_from(KGUI_GLOW_HEAD) > kgui_glow_reach(99U));
}

void test_a_corner_ends_at_a_whole_degree(void)
{
    for ( float s = 0.0F; kgui_glow_length() >= s; s += 0.7F )
    {
        float const       at = kgui_glow_snap(s);
        kgui_glow_point_t p;

        kgui_glow_at(at, &p);
        TEST_ASSERT_FLOAT_WITHIN(1.0F, s, at);
        TEST_ASSERT_FLOAT_WITHIN(NEAR, roundf(p.deg), p.deg);
    }
}

/* What is repainted holds all of the line that changed. */
void test_a_stretch_holds_its_line(void)
{
    for ( uint32_t i = 0U; (uint32_t)KGUI_GLOW_PIECES > i; i++ )
    {
        float const     from = kgui_glow_from((kgui_glow_piece_t)i);
        float const     to   = kgui_glow_from((kgui_glow_piece_t)(i + 1U));
        kgui_glow_box_t box;

        kgui_glow_stretch(from, to, &box);
        for ( float s = from; to >= s; s += 1.0F )
        {
            kgui_glow_point_t p;

            kgui_glow_at(s, &p);
            TEST_ASSERT_TRUE(((float)box.x1 <= (p.x - 4.0F)) && ((float)box.x2 >= (p.x + 3.0F)));
            TEST_ASSERT_TRUE(((float)box.y1 <= (p.y - 4.0F)) && ((float)box.y2 >= (p.y + 3.0F)));
        }
    }
}

void test_a_mirror_of_a_mirror_is_the_box(void)
{
    kgui_glow_box_t box = { 300, 10, 409, 20 };

    kgui_glow_mirror(&box);
    TEST_ASSERT_EQUAL_INT32(0, box.x1);
    TEST_ASSERT_EQUAL_INT32(109, box.x2);
    kgui_glow_mirror(&box);
    TEST_ASSERT_EQUAL_INT32(300, box.x1);
    TEST_ASSERT_EQUAL_INT32(409, box.x2);
}

/* ---- The moments ----------------------------------------------------------------- */

void test_it_climbs_waits_and_goes_out(void)
{
    float const      reach = kgui_glow_reach(100U);
    kgui_glow_look_t look;

    kgui_glow_look(reach, 0U, false, 0U, &look);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, 0.0F, look.len);
    TEST_ASSERT_EQUAL_UINT8(0U, look.tag);
    TEST_ASSERT_FALSE(look.over);
    kgui_glow_look(reach, KGUI_GLOW_CLIMB_MAX_MS, false, 0U, &look);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, reach, look.len);
    kgui_glow_look(reach, KGUI_GLOW_OUT_AT_MS, false, 0U, &look);
    TEST_ASSERT_EQUAL_UINT8(255U, look.line);
    TEST_ASSERT_EQUAL_UINT8(255U, look.tag);
    kgui_glow_look(reach, KGUI_GLOW_OUT_AT_MS + KGUI_GLOW_OUT_MS, false, 0U, &look);
    TEST_ASSERT_TRUE(look.over);
    TEST_ASSERT_EQUAL_UINT8(0U, look.line);
}

void test_it_never_goes_back_and_never_blinks(void)
{
    kgui_glow_look_t was;

    kgui_glow_look(kgui_glow_reach(50U), 0U, false, 0U, &was);
    for ( uint32_t t = 1U; (KGUI_GLOW_OUT_AT_MS + KGUI_GLOW_OUT_MS) >= t; t++ )
    {
        kgui_glow_look_t look;

        kgui_glow_look(kgui_glow_reach(50U), t, false, 0U, &look);
        TEST_ASSERT_TRUE(look.len >= was.len);
        TEST_ASSERT_TRUE(look.line <= was.line);
        TEST_ASSERT_TRUE((KGUI_GLOW_OUT_AT_MS < t) || (look.tag >= was.tag));
        was = look;
    }
}

void test_power_that_leaves_stops_it_where_it_is(void)
{
    float const      reach = kgui_glow_reach(100U);
    kgui_glow_look_t at;
    kgui_glow_look_t look;

    kgui_glow_look(reach, 300U, false, 0U, &at);
    kgui_glow_look(reach, 380U, true, 300U, &look);
    TEST_ASSERT_FLOAT_WITHIN(NEAR, at.len, look.len);
    TEST_ASSERT_TRUE((0U < look.line) && (at.line > look.line));
    kgui_glow_look(reach, 300U + KGUI_GLOW_CUT_MS, true, 300U, &look);
    TEST_ASSERT_TRUE(look.over);
}

void test_it_is_drawn_only_while_it_moves(void)
{
    float const reach = kgui_glow_reach(100U);

    TEST_ASSERT_EQUAL_UINT32(KGUI_GLOW_STEP_MS, kgui_glow_next(reach, 0U, false));
    TEST_ASSERT_EQUAL_UINT32(650U, kgui_glow_next(reach, 1000U, false));
    TEST_ASSERT_EQUAL_UINT32(KGUI_GLOW_STEP_MS, kgui_glow_next(reach, 1000U, true));
    TEST_ASSERT_EQUAL_UINT32(KGUI_GLOW_STEP_MS, kgui_glow_next(reach, KGUI_GLOW_OUT_AT_MS, false));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_charge_that_starts_at_once_is_shown_once);
    RUN_TEST(test_a_charge_that_takes_its_time_is_shown_when_it_starts);
    RUN_TEST(test_a_pack_held_for_temperature_is_shown_when_it_begins_to_fill);
    RUN_TEST(test_a_charge_held_and_taken_up_again_is_not_shown_twice);
    RUN_TEST(test_a_cable_that_does_not_charge_shows_nothing);
    RUN_TEST(test_a_full_battery_is_shown);
    RUN_TEST(test_a_contact_that_bounces_is_one);
    RUN_TEST(test_a_bounce_before_the_charge_starts_does_not_lose_the_light);
    RUN_TEST(test_a_board_taken_off_and_put_back_is_shown_again);
    RUN_TEST(test_power_that_was_in_at_the_first_reading_is_no_news);
    RUN_TEST(test_power_right_after_the_first_reading_is_shown);
    RUN_TEST(test_the_clock_going_round_changes_nothing);
    RUN_TEST(test_the_glass_is_the_boards);
    RUN_TEST(test_the_path_goes_from_the_bottom_middle_to_the_top_middle);
    RUN_TEST(test_the_path_has_no_gap_and_no_kink);
    RUN_TEST(test_the_end_stands_at_the_height_of_the_charge);
    RUN_TEST(test_more_charge_is_always_more_line);
    RUN_TEST(test_only_a_full_battery_closes_the_ring);
    RUN_TEST(test_a_corner_ends_at_a_whole_degree);
    RUN_TEST(test_a_stretch_holds_its_line);
    RUN_TEST(test_a_mirror_of_a_mirror_is_the_box);
    RUN_TEST(test_it_climbs_waits_and_goes_out);
    RUN_TEST(test_it_never_goes_back_and_never_blinks);
    RUN_TEST(test_power_that_leaves_stops_it_where_it_is);
    RUN_TEST(test_it_is_drawn_only_while_it_moves);
    return UNITY_END();
}
