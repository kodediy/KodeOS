/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_compass.c
 * @brief Host tests of what kodeOS learns of the compass, and when it asks (kgui_compass.h).
 *
 * The Dot turned here carries the magnets one was measured with, in an
 * Earth's field of 450 mG that dips 60 degrees.
 */
#include "unity.h"

#include <math.h>
#include <string.h>

#include "kgui_compass.h"

#define AXES       KDRV_QMC5883P_AXES
#define EARTH_MG   450.0F
#define DIP        1.0472F
#define DEGREE     0.0174533F
#define NEAR_MG    10

static const int32_t MAGNETS[AXES] = { 565, -614, 159 };

static kgui_compass_t s_c;
static uint32_t       s_now;

/** @brief Unity's hook before each case: nothing learnt. */
void setUp(void)
{
    (void)memset(&s_c, 0, sizeof(s_c));
    s_now = 1000U;
}

/** @brief Unity's hook after each case: nothing to put away. */
void tearDown(void)
{
}

/** @brief What the two chips read with the Dot held so, @p iron added to the field. */
static void held(float yaw, float pitch, float roll, const int32_t iron[AXES],
                 int32_t accel[AXES], int32_t field[AXES])
{
    const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    const float cr = cosf(roll), sr = sinf(roll);
    /* The world's up, and its north, on the compass's axes. */
    const float up[AXES] = { -sp, cp * sr, cp * cr };
    const float no[AXES] = { cy * cp, (cy * sp * sr) - (sy * cr), (cy * sp * cr) + (sy * sr) };

    for ( uint32_t i = 0U; AXES > i; i++ )
    {
        field[i] = iron[i] + (int32_t)lrintf(EARTH_MG * ((cosf(DIP) * no[i]) - (sinf(DIP) * up[i])));
    }
    accel[0] = (int32_t)lrintf(-1000.0F * up[1]);
    accel[1] = (int32_t)lrintf(1000.0F * up[0]);
    accel[2] = (int32_t)lrintf(1000.0F * up[2]);
}

/** @brief Turn the Dot for @p n readings; true when one of them may be worth storing. */
static bool turned(uint32_t n, const int32_t iron[AXES])
{
    bool worth = false;

    for ( uint32_t k = 0U; (n > k) && (!worth); k++ )
    {
        const float a = (float)k * 40.0F * DEGREE;
        int32_t     accel[AXES];
        int32_t     field[AXES];

        s_now += KGUI_COMPASS_READ_MS;
        held(a, 0.9F * sinf(a * 0.7F), 1.1F * cosf(a * 0.45F), iron, accel, field);
        kgui_compass_felt(&s_c, accel, s_now);
        worth = kgui_compass_field(&s_c, field, s_now);
    }
    return worth;
}

/** @brief A stored calibration, @p off mG off the magnets on every axis. */
static kdrv_qmc5883p_cal_t stored(int32_t off)
{
    kdrv_qmc5883p_cal_t cal;

    for ( uint32_t i = 0U; AXES > i; i++ )
    {
        cal.offset_mg[i]   = MAGNETS[i] + off;
        cal.scale_milli[i] = 1010;
    }
    return cal;
}

void test_a_dot_on_the_table_is_looked_at_now_and_then(void)
{
    const int32_t flat[AXES] = { 0, 0, 1000 };

    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_MOVE, kgui_compass_ask(&s_c, s_now));
    kgui_compass_felt(&s_c, flat, s_now);
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_NONE,
                          kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_LOOK_MS - 1U));
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_MOVE, kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_LOOK_MS));
}

void test_one_that_moves_is_read_until_it_is_put_down(void)
{
    const int32_t flat[AXES] = { 0, 0, 1000 };
    const int32_t lean[AXES] = { 200, 0, 980 };

    kgui_compass_felt(&s_c, flat, s_now);
    kgui_compass_felt(&s_c, lean, s_now);
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_BOTH, kgui_compass_ask(&s_c, s_now));
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_NONE, kgui_compass_ask(&s_c, s_now + 1U));
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_BOTH, kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_READ_MS));
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_MOVE,
                          kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_READ_MS + KGUI_COMPASS_LOOK_MS));
}

void test_a_new_dot_learns_its_magnets(void)
{
    kdrv_qmc5883p_cal_t cal = { 0 };

    TEST_ASSERT_TRUE(turned(60U, MAGNETS));
    TEST_ASSERT_TRUE(kgui_compass_settle(&s_c, s_now, false, &cal));
    for ( uint32_t i = 0U; AXES > i; i++ )
    {
        TEST_ASSERT_INT32_WITHIN(NEAR_MG, MAGNETS[i], cal.offset_mg[i]);
        TEST_ASSERT_EQUAL_INT32(1000, cal.scale_milli[i]);
    }
}

void test_once_learnt_the_chips_rest_for_an_hour(void)
{
    kdrv_qmc5883p_cal_t cal = { 0 };

    TEST_ASSERT_TRUE(turned(60U, MAGNETS));
    TEST_ASSERT_TRUE(kgui_compass_settle(&s_c, s_now, false, &cal));
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_NONE,
                          kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_REST_MS - 1U));
    TEST_ASSERT_NOT_EQUAL(KGUI_COMPASS_ASK_NONE,
                          kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_REST_MS));
}

void test_a_good_one_stored_by_hand_or_by_an_app_is_left_alone(void)
{
    kdrv_qmc5883p_cal_t       cal = stored(8);
    const kdrv_qmc5883p_cal_t was = cal;

    TEST_ASSERT_TRUE(turned(60U, MAGNETS));
    TEST_ASSERT_FALSE(kgui_compass_settle(&s_c, s_now, true, &cal));
    TEST_ASSERT_EQUAL_MEMORY(&was, &cal, sizeof(cal));
}

void test_a_wrong_one_is_moved_part_of_the_way_with_its_scales_kept(void)
{
    kdrv_qmc5883p_cal_t cal = stored(200);

    TEST_ASSERT_TRUE(turned(60U, MAGNETS));
    TEST_ASSERT_TRUE(kgui_compass_settle(&s_c, s_now, true, &cal));
    for ( uint32_t i = 0U; AXES > i; i++ )
    {
        TEST_ASSERT_INT32_WITHIN(NEAR_MG, MAGNETS[i] + 140, cal.offset_mg[i]);
        TEST_ASSERT_EQUAL_INT32(1010, cal.scale_milli[i]);
    }
}

void test_by_hand_replaces_whatever_was_stored(void)
{
    kdrv_qmc5883p_cal_t cal = stored(200);

    kgui_compass_hand(&s_c, s_now, true);
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_ASK_BOTH, kgui_compass_ask(&s_c, s_now));
    TEST_ASSERT_EQUAL_UINT8(0U, kgui_compass_hand_percent(&s_c));
    TEST_ASSERT_FALSE(turned(KGUI_COMPASS_HAND_POSES - 1U, MAGNETS));
    TEST_ASSERT_UINT8_WITHIN(49U, 50U, kgui_compass_hand_percent(&s_c));
    TEST_ASSERT_TRUE(turned(60U, MAGNETS));
    TEST_ASSERT_TRUE(kgui_compass_settle(&s_c, s_now, true, &cal));
    for ( uint32_t i = 0U; AXES > i; i++ )
    {
        TEST_ASSERT_INT32_WITHIN(NEAR_MG, MAGNETS[i], cal.offset_mg[i]);
    }
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_HAND_NONE, s_c.hand);
}

void test_by_hand_ends_when_the_dot_is_not_turned(void)
{
    kgui_compass_hand(&s_c, s_now, true);
    (void)kgui_compass_ask(&s_c, s_now + KGUI_COMPASS_HAND_MAX_MS);
    TEST_ASSERT_EQUAL_INT(KGUI_COMPASS_HAND_LATE, s_c.hand);
}

void test_readings_beside_a_magnet_teach_nothing(void)
{
    int32_t accel[AXES];
    int32_t field[AXES];

    for ( uint32_t k = 0U; 60U > k; k++ )
    {
        const float   a = (float)k * 40.0F * DEGREE;
        const int32_t beside[AXES] = { 565 + (((int32_t)k % 5) * 170), -614, 159 };

        held(a, 0.9F * sinf(a * 0.7F), 1.1F * cosf(a * 0.45F), beside, accel, field);
        kgui_compass_felt(&s_c, accel, s_now);
        TEST_ASSERT_FALSE(kgui_compass_field(&s_c, field, s_now));
    }
}

void test_two_places_are_not_mixed(void)
{
    TEST_ASSERT_FALSE(turned(5U, MAGNETS));
    TEST_ASSERT_GREATER_THAN_UINT8(1U, s_c.poses.n);
    s_now += KGUI_COMPASS_PLACE_MS;
    TEST_ASSERT_FALSE(turned(1U, MAGNETS));
    TEST_ASSERT_EQUAL_UINT8(1U, s_c.poses.n);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_dot_on_the_table_is_looked_at_now_and_then);
    RUN_TEST(test_one_that_moves_is_read_until_it_is_put_down);
    RUN_TEST(test_a_new_dot_learns_its_magnets);
    RUN_TEST(test_once_learnt_the_chips_rest_for_an_hour);
    RUN_TEST(test_a_good_one_stored_by_hand_or_by_an_app_is_left_alone);
    RUN_TEST(test_a_wrong_one_is_moved_part_of_the_way_with_its_scales_kept);
    RUN_TEST(test_by_hand_replaces_whatever_was_stored);
    RUN_TEST(test_by_hand_ends_when_the_dot_is_not_turned);
    RUN_TEST(test_readings_beside_a_magnet_teach_nothing);
    RUN_TEST(test_two_places_are_not_mixed);
    return UNITY_END();
}
