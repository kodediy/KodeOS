/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_wifi.c
 * @brief Host tests of the radios' rows' words (kgui_wifi.h).
 */
#include <stddef.h>
#include <stdint.h>

#include "unity.h"

#include "kaos.h"
#include "kdrv_wifi.h"
#include "kgui_wifi.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_wifi_off_is_off_whatever_else(void)
{
    kgui_radio_view_t v = { false, true, true, true, true };

    TEST_ASSERT_EQUAL_STRING("Off", kgui_radio_words(&v));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_radio_words(NULL));
}

void test_wifi_on_a_network_says_the_network(void)
{
    kgui_radio_view_t v = { true, true, false, false, false };

    TEST_ASSERT_NULL(kgui_radio_words(&v));
}

void test_wifi_off_its_network_says_it_is_getting_back(void)
{
    kgui_radio_view_t v = { true, false, true, false, false };

    TEST_ASSERT_EQUAL_STRING("Reconnecting...", kgui_radio_words(&v));
    v.reconnecting = false;
    TEST_ASSERT_EQUAL_STRING("On", kgui_radio_words(&v));
}

void test_a_dead_radio_chip_is_never_on(void)
{
    kgui_radio_view_t v = { true, true, false, false, true };

    TEST_ASSERT_EQUAL_STRING("Not responding", kgui_radio_words(&v));
    v.gave_up   = false;
    v.relinking = true;
    TEST_ASSERT_EQUAL_STRING("Reconnecting...", kgui_radio_words(&v));
}

void test_a_failed_join_says_why(void)
{
    /* A refusal that is no timeout is the password, said outright, however
     * the network was heard. */
    TEST_ASSERT_EQUAL_STRING("Wrong password",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_PASSWORD, -40));
    TEST_ASSERT_EQUAL_STRING("Wrong password",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_PASSWORD, -90));
    TEST_ASSERT_EQUAL_STRING("Network not found",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_NOT_FOUND, -40));
    TEST_ASSERT_EQUAL_STRING("Could not join",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_OTHER, -40));
    TEST_ASSERT_EQUAL_STRING("Could not join",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_NONE, -40));
}

void test_a_handshake_that_timed_out_is_told_by_the_signal(void)
{
    /* The stack gives one reason for a wrong password and for a signal that
     * went during the handshake: how the network was heard decides. */
    TEST_ASSERT_EQUAL_STRING("Wrong password",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE, -40));
    TEST_ASSERT_EQUAL_STRING("Wrong password",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE,
                                                  (int8_t)KGUI_WIFI_WEAK_DBM));
    TEST_ASSERT_EQUAL_STRING("Signal lost",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE,
                                                  (int8_t)(KGUI_WIFI_WEAK_DBM - 1)));
    /* A hidden network was never heard: the password is the likelier of the two. */
    TEST_ASSERT_EQUAL_STRING("Wrong password",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE,
                                                  (int8_t)KGUI_WIFI_RSSI_NONE));
}

void test_an_address_on_the_network_asked_for_is_the_join(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_MADE,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_GOT_IP, "home", false));
    /* The address is the answer, whatever else is still said to be out. */
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_MADE,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_GOT_IP, "home", true));
}

void test_an_address_on_another_network_says_nothing_about_the_join(void)
{
    /* The network the board was on before the join went out. */
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_GOT_IP, "office", false));
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_GOT_IP, "", false));
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_GOT_IP, NULL, false));
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read(NULL, (uint8_t)KDRV_WIFI_GOT_IP, "home", false));
}

void test_a_state_published_while_the_join_is_out_is_not_its_answer(void)
{
    /* A refresh of the strength, the end of a round: the radio says the join
     * has yet to end. */
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_DISCONNECTED, "", true));
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_IDLE, "", true));
    /* And one still on its way to an address. */
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_OUT,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_CONNECTING, "home", false));
}

void test_a_network_that_turned_the_board_away_ends_the_join(void)
{
    /* The radio names no network once one has turned it away. */
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_TURNED,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_DISCONNECTED, "", false));
}

void test_a_join_that_ended_on_no_network_came_to_nothing(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_JOIN_NOTHING,
                          kgui_wifi_join_read("home", (uint8_t)KDRV_WIFI_IDLE, "", false));
}

void test_a_failure_is_the_passwords_when_its_words_say_so(void)
{
    TEST_ASSERT_TRUE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_PASSWORD, -40));
    TEST_ASSERT_TRUE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_PASSWORD, -90));
    /* A handshake that timed out on a network heard well, or never heard. */
    TEST_ASSERT_TRUE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE, -40));
    TEST_ASSERT_TRUE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE,
                                                (int8_t)KGUI_WIFI_RSSI_NONE));
    /* On one heard weakly it is the signal's doing. */
    TEST_ASSERT_FALSE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_HANDSHAKE,
                                                 (int8_t)(KGUI_WIFI_WEAK_DBM - 1)));
    TEST_ASSERT_FALSE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_NOT_FOUND, -40));
    TEST_ASSERT_FALSE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_OTHER, -40));
    TEST_ASSERT_FALSE(kgui_wifi_fail_is_password((uint8_t)KDRV_WIFI_FAIL_NONE, -40));
}

void test_only_a_wait_with_no_answer_goes_nowhere(void)
{
    TEST_ASSERT_TRUE(kgui_wifi_goes_nowhere("timeout"));
    TEST_ASSERT_TRUE(kgui_wifi_goes_nowhere("no_reply"));
    TEST_ASSERT_TRUE(kgui_wifi_goes_nowhere("broker_unreachable"));
    TEST_ASSERT_TRUE(kgui_wifi_goes_nowhere("broker_timeout"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("c5_busy"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("bad_answer"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("no_memory"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere(""));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere(NULL));
}

void test_pair_new_device_says_visible_only_with_the_link_free(void)
{
    TEST_ASSERT_NULL(kgui_ble_pair_words(false, false, false));
    TEST_ASSERT_NULL(kgui_ble_pair_words(false, false, true));
    TEST_ASSERT_EQUAL_STRING("Visible to new devices",
                             kgui_ble_pair_words(true, false, false));
    /* Asked with a device connected: nothing is on the air yet. */
    TEST_ASSERT_EQUAL_STRING("When the other leaves",
                             kgui_ble_pair_words(false, true, true));
    /* The time runs and a device took the link: the same is true. */
    TEST_ASSERT_EQUAL_STRING("When the other leaves",
                             kgui_ble_pair_words(true, false, true));
}

void test_a_sweep_ended_for_a_newer_request_is_not_asked_again_at_once(void)
{
    /* A whole sweep, and one somebody else's newer Wi-Fi request ended: the
     * page waits its period. Asked again at once, it would end theirs in turn. */
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_CYCLE, kgui_wifi_scan_next(true, false, false));
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_CYCLE, kgui_wifi_scan_next(false, true, false));
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_CYCLE, kgui_wifi_scan_next(true, true, false));
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_CYCLE, kgui_wifi_scan_next(true, false, true));
}

void test_a_refused_or_failed_sweep_is_asked_again_soon(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_SOON, kgui_wifi_scan_next(false, false, false));
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_SOON, kgui_wifi_scan_next(false, false, true));
}

void test_a_sweep_the_pages_own_join_ended_is_asked_again_soon(void)
{
    /* The list is wanted back once the join is made, and a sweep waits for a
     * join: asking soon ends nobody's request. */
    TEST_ASSERT_EQUAL_INT(KGUI_SCAN_NEXT_SOON, kgui_wifi_scan_next(false, true, true));
}

void test_a_press_on_a_channel_that_is_not_trying_asks_it_to_join(void)
{
    /* Off, waiting out a failed try, refused, or with no identity: nothing is
     * under way, so the press is `chan=on`, which joins or tries again now. */
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_ON, kgui_wifi_chan_press((uint8_t)CHAN_OFF));
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_ON, kgui_wifi_chan_press((uint8_t)CHAN_WAITING));
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_ON, kgui_wifi_chan_press((uint8_t)CHAN_REFUSED));
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_ON, kgui_wifi_chan_press((uint8_t)CHAN_NO_IDENTITY));
}

void test_a_press_on_a_channel_joining_or_up_asks_it_to_leave(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_OFF, kgui_wifi_chan_press((uint8_t)CHAN_JOINING));
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_OFF, kgui_wifi_chan_press((uint8_t)CHAN_UP));
    /* A state this build does not know is a channel at work: the press leaves. */
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_OFF, kgui_wifi_chan_press(UINT8_MAX));
}

void test_a_press_with_no_network_asks_nothing(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_CHAN_PRESS_NO_NET, kgui_wifi_chan_press((uint8_t)CHAN_NO_NET));
}

/* Weak under the number the failed join's words already use, and no lower. */
void test_a_network_is_weak_under_its_number(void)
{
    TEST_ASSERT_TRUE(kgui_wifi_weak(false, -76));
    TEST_ASSERT_FALSE(kgui_wifi_weak(false, -75));
    TEST_ASSERT_TRUE(kgui_wifi_weak(false, (int8_t)(KGUI_WIFI_WEAK_DBM - 1)));
    TEST_ASSERT_FALSE(kgui_wifi_weak(false, (int8_t)KGUI_WIFI_WEAK_DBM));
    TEST_ASSERT_FALSE(kgui_wifi_weak(false, (int8_t)KGUI_WIFI_RSSI_NONE));
}

/* A strength that moves a decibel about the number does not change the word. */
void test_a_weak_network_stays_weak_until_it_climbs_its_margin(void)
{
    int8_t const clear = (int8_t)(KGUI_WIFI_WEAK_DBM + KGUI_WIFI_WEAK_MARGIN_DB);

    TEST_ASSERT_TRUE(kgui_wifi_weak(true, -71));
    TEST_ASSERT_FALSE(kgui_wifi_weak(true, -70));
    TEST_ASSERT_TRUE(kgui_wifi_weak(true, (int8_t)KGUI_WIFI_WEAK_DBM));
    TEST_ASSERT_TRUE(kgui_wifi_weak(true, (int8_t)(clear - 1)));
    TEST_ASSERT_FALSE(kgui_wifi_weak(true, clear));
    TEST_ASSERT_FALSE(kgui_wifi_weak(true, (int8_t)KGUI_WIFI_RSSI_NONE));
}

void test_a_networks_row_says_what_it_is(void)
{
    TEST_ASSERT_EQUAL_STRING("Connected", kgui_wifi_net_words(KGUI_NET_LINKED, false));
    TEST_ASSERT_EQUAL_STRING("Saved, in range", kgui_wifi_net_words(KGUI_NET_SAVED_NEAR, false));
    TEST_ASSERT_EQUAL_STRING("Open", kgui_wifi_net_words(KGUI_NET_OPEN, false));
    TEST_ASSERT_EQUAL_STRING("Password", kgui_wifi_net_words(KGUI_NET_SECURED, false));
}

void test_a_weak_networks_row_says_so(void)
{
    TEST_ASSERT_EQUAL_STRING("Connected, low signal", kgui_wifi_net_words(KGUI_NET_LINKED, true));
    TEST_ASSERT_EQUAL_STRING("Saved, low signal", kgui_wifi_net_words(KGUI_NET_SAVED_NEAR, true));
    TEST_ASSERT_EQUAL_STRING("Open, low signal", kgui_wifi_net_words(KGUI_NET_OPEN, true));
    TEST_ASSERT_EQUAL_STRING("Password, low signal", kgui_wifi_net_words(KGUI_NET_SECURED, true));
}

/* A network nobody hears has no strength to speak of. */
void test_a_saved_network_out_of_range_is_saved_alone(void)
{
    TEST_ASSERT_EQUAL_STRING("Saved", kgui_wifi_net_words(KGUI_NET_SAVED, false));
    TEST_ASSERT_EQUAL_STRING("Saved", kgui_wifi_net_words(KGUI_NET_SAVED, true));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_wifi_off_is_off_whatever_else);
    RUN_TEST(test_wifi_on_a_network_says_the_network);
    RUN_TEST(test_wifi_off_its_network_says_it_is_getting_back);
    RUN_TEST(test_a_dead_radio_chip_is_never_on);
    RUN_TEST(test_a_failed_join_says_why);
    RUN_TEST(test_a_handshake_that_timed_out_is_told_by_the_signal);
    RUN_TEST(test_an_address_on_the_network_asked_for_is_the_join);
    RUN_TEST(test_an_address_on_another_network_says_nothing_about_the_join);
    RUN_TEST(test_a_state_published_while_the_join_is_out_is_not_its_answer);
    RUN_TEST(test_a_network_that_turned_the_board_away_ends_the_join);
    RUN_TEST(test_a_join_that_ended_on_no_network_came_to_nothing);
    RUN_TEST(test_a_failure_is_the_passwords_when_its_words_say_so);
    RUN_TEST(test_only_a_wait_with_no_answer_goes_nowhere);
    RUN_TEST(test_pair_new_device_says_visible_only_with_the_link_free);
    RUN_TEST(test_a_sweep_ended_for_a_newer_request_is_not_asked_again_at_once);
    RUN_TEST(test_a_refused_or_failed_sweep_is_asked_again_soon);
    RUN_TEST(test_a_sweep_the_pages_own_join_ended_is_asked_again_soon);
    RUN_TEST(test_a_press_on_a_channel_that_is_not_trying_asks_it_to_join);
    RUN_TEST(test_a_press_on_a_channel_joining_or_up_asks_it_to_leave);
    RUN_TEST(test_a_press_with_no_network_asks_nothing);
    RUN_TEST(test_a_network_is_weak_under_its_number);
    RUN_TEST(test_a_weak_network_stays_weak_until_it_climbs_its_margin);
    RUN_TEST(test_a_networks_row_says_what_it_is);
    RUN_TEST(test_a_weak_networks_row_says_so);
    RUN_TEST(test_a_saved_network_out_of_range_is_saved_alone);
    return UNITY_END();
}
