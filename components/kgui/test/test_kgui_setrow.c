/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_setrow.c
 * @brief What the rows of Settings say, and that it fits beside their arrow or
 *        their switch.
 */
#include <string.h>

#include "unity.h"

#include "kgui_setrow.h"
#include "kgui_text_px.h"

#define ROOM_ARROW   236  /**< From a row's words to its arrow. */
#define ROOM_SWITCH  198  /**< From a row's words to its switch. */
#define ROOM_HINT    256  /**< The widest hint (kgui_hint.h). */

void setUp(void) {}
void tearDown(void) {}

void test_the_wifi_row_names_its_network_only_while_it_works(void)
{
    kgui_setrow_radio_t r = { true, false, false, true };

    TEST_ASSERT_NULL(kgui_setrow_wifi(&r));
    r.seeking = true;
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_setrow_wifi(&r));
    r.seeking = false;
    r.linked  = false;
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_setrow_wifi(&r));
    r.gave_up = true;
    TEST_ASSERT_EQUAL_STRING("Not responding", kgui_setrow_wifi(&r));
    r.on = false;
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_wifi(&r));
}

void test_the_bluetooth_row(void)
{
    kgui_setrow_radio_t r = { true, false, false, false };

    TEST_ASSERT_EQUAL_STRING("On", kgui_setrow_ble(&r));
    r.seeking = true;
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_setrow_ble(&r));
    r.gave_up = true;
    TEST_ASSERT_EQUAL_STRING("Not responding", kgui_setrow_ble(&r));
    r.on = false;
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_ble(&r));
}

void test_the_charge_is_written_with_no_space(void)
{
    char out[24];

    kgui_setrow_battery(true, 78U, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("78%", out);
    kgui_setrow_battery(true, 78U, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("78%, charging", out);
    kgui_setrow_battery(false, 0U, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("No reading", out);
}

void test_silence_is_said_on_the_vibration_row(void)
{
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_vibration(KGUI_HAPTIC_OFF, false));
    TEST_ASSERT_EQUAL_STRING("Light", kgui_setrow_vibration(KGUI_HAPTIC_LIGHT, false));
    TEST_ASSERT_EQUAL_STRING("Normal", kgui_setrow_vibration(KGUI_HAPTIC_NORMAL, false));
    TEST_ASSERT_EQUAL_STRING("Off while muted", kgui_setrow_vibration(KGUI_HAPTIC_LIGHT, true));
    TEST_ASSERT_EQUAL_STRING("Off while muted", kgui_setrow_vibration(KGUI_HAPTIC_NORMAL, true));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_vibration(KGUI_HAPTIC_OFF, true));
}

void test_a_supply_says_what_it_is_doing(void)
{
    kgui_setrow_rail_t r = { false, false, false, false };

    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_rail(&r));
    r.cable = true;
    TEST_ASSERT_EQUAL_STRING("Only on battery", kgui_setrow_rail(&r));
    r.on = true;
    TEST_ASSERT_EQUAL_STRING("On", kgui_setrow_rail(&r));
    r.asked = true;
    TEST_ASSERT_EQUAL_STRING("Turning off", kgui_setrow_rail(&r));
    r.want = true;
    TEST_ASSERT_EQUAL_STRING("Turning on", kgui_setrow_rail(&r));
}

void test_the_switch_stands_where_the_press_left_it(void)
{
    kgui_setrow_rail_t r = { false, true, true, false };

    TEST_ASSERT_TRUE(kgui_setrow_rail_switch(&r));
    r.asked = false;
    TEST_ASSERT_FALSE(kgui_setrow_rail_switch(&r));
    r.on = true;
    TEST_ASSERT_TRUE(kgui_setrow_rail_switch(&r));
    r.asked = true;
    r.want  = false;
    TEST_ASSERT_FALSE(kgui_setrow_rail_switch(&r));
}

void test_the_pins_row_names_the_supplies_that_are_on(void)
{
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_pins(false, false));
    TEST_ASSERT_EQUAL_STRING("3.3 V", kgui_setrow_pins(true, false));
    TEST_ASSERT_EQUAL_STRING("5 V", kgui_setrow_pins(false, true));
    TEST_ASSERT_EQUAL_STRING("3.3 V and 5 V", kgui_setrow_pins(true, true));
}

void test_a_switch_that_failed_names_its_supply(void)
{
    TEST_ASSERT_EQUAL_STRING("Couldn't turn on 5 V", kgui_setrow_rail_failed(true, true));
    TEST_ASSERT_EQUAL_STRING("Couldn't turn off 5 V", kgui_setrow_rail_failed(true, false));
    TEST_ASSERT_EQUAL_STRING("3.3 V didn't turn on", kgui_setrow_rail_failed(false, true));
    TEST_ASSERT_EQUAL_STRING("3.3 V didn't turn off", kgui_setrow_rail_failed(false, false));
}

void test_a_time_in_both_forms(void)
{
    char out[16];

    kgui_setrow_clock(0, 5, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("00:05", out);
    kgui_setrow_clock(0, 5, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("12:05 AM", out);
    kgui_setrow_clock(12, 0, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("12:00 PM", out);
    kgui_setrow_clock(21, 5, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("9:05 PM", out);
    kgui_setrow_clock(21, 5, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("21:05", out);
}

void test_the_months(void)
{
    TEST_ASSERT_EQUAL_STRING("Jan", kgui_setrow_month(0));
    TEST_ASSERT_EQUAL_STRING("Dec", kgui_setrow_month(11));
    TEST_ASSERT_EQUAL_STRING("", kgui_setrow_month(12));
    TEST_ASSERT_EQUAL_STRING("", kgui_setrow_month(-1));
}

void test_a_time_and_its_day(void)
{
    struct tm t = { .tm_hour = 10, .tm_min = 9, .tm_mday = 31, .tm_mon = 11, .tm_year = 126 };
    char      out[24];

    kgui_setrow_when(&t, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("10:09, 31 Dec", out);
    t.tm_hour = 21;
    t.tm_mday = 1;
    kgui_setrow_when(&t, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("9:09 PM, 1 Dec", out);
}

void test_who_sets_the_clock(void)
{
    TEST_ASSERT_EQUAL_STRING("From Wi-Fi", kgui_setrow_auto(true, true));
    TEST_ASSERT_EQUAL_STRING("Needs Wi-Fi", kgui_setrow_auto(true, false));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_auto(false, true));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_setrow_auto(false, false));
    TEST_ASSERT_FALSE(kgui_setrow_by_hand(true, true));
    TEST_ASSERT_TRUE(kgui_setrow_by_hand(true, false));
    TEST_ASSERT_TRUE(kgui_setrow_by_hand(false, true));
    TEST_ASSERT_TRUE(kgui_setrow_by_hand(false, false));
}

void test_the_words_fit_their_rows(void)
{
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_ARROW, kgui_text_px(&kui_font_body, "Not responding"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_ARROW, kgui_text_px(&kui_font_body, "Off while muted"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_ARROW, kgui_text_px(&kui_font_body, "100%, charging"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_ARROW, kgui_text_px(&kui_font_body, "12:59 PM, 30 Nov"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_SWITCH, kgui_text_px(&kui_font_body, "Only on battery"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_SWITCH, kgui_text_px(&kui_font_body, "On USB power"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_SWITCH, kgui_text_px(&kui_font_title, "12-hour time"));
    TEST_ASSERT_LESS_OR_EQUAL_INT32(ROOM_HINT,
                                    kgui_text_px(&kui_font_body, kgui_setrow_rail_failed(false, false)));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_wifi_row_names_its_network_only_while_it_works);
    RUN_TEST(test_the_bluetooth_row);
    RUN_TEST(test_the_charge_is_written_with_no_space);
    RUN_TEST(test_silence_is_said_on_the_vibration_row);
    RUN_TEST(test_a_supply_says_what_it_is_doing);
    RUN_TEST(test_the_switch_stands_where_the_press_left_it);
    RUN_TEST(test_the_pins_row_names_the_supplies_that_are_on);
    RUN_TEST(test_a_switch_that_failed_names_its_supply);
    RUN_TEST(test_a_time_in_both_forms);
    RUN_TEST(test_the_months);
    RUN_TEST(test_a_time_and_its_day);
    RUN_TEST(test_who_sets_the_clock);
    RUN_TEST(test_the_words_fit_their_rows);
    return UNITY_END();
}
