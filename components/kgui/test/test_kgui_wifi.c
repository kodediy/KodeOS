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

    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_radio_words(&v));
    v.reconnecting = false;
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_radio_words(&v));
}

void test_a_dead_radio_chip_is_never_on(void)
{
    kgui_radio_view_t v = { true, true, false, false, true };

    TEST_ASSERT_EQUAL_STRING("Not working", kgui_radio_words(&v));
    v.gave_up   = false;
    v.relinking = true;
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_radio_words(&v));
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
    TEST_ASSERT_EQUAL_STRING("Couldn't connect",
                             kgui_wifi_fail_words((uint8_t)KDRV_WIFI_FAIL_OTHER, -40));
    TEST_ASSERT_EQUAL_STRING("Couldn't connect",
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
    TEST_ASSERT_EQUAL_STRING("Weak signal",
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
    /* A sign-in page that answers in Kode's place shows its own certificate. */
    TEST_ASSERT_TRUE(kgui_wifi_goes_nowhere("cert_refused"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("c5_busy"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("bad_answer"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere("no_memory"));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere(""));
    TEST_ASSERT_FALSE(kgui_wifi_goes_nowhere(NULL));
}

void test_pair_new_device_asks_to_turn_off_the_other_while_it_holds_the_link(void)
{
    TEST_ASSERT_NULL(kgui_ble_pair_words(false, false, false));
    TEST_ASSERT_NULL(kgui_ble_pair_words(false, false, true));
    /* The board is on the air: the switch says it is visible. */
    TEST_ASSERT_NULL(kgui_ble_pair_words(true, false, false));
    /* Asked with a device connected: nothing is on the air yet. */
    TEST_ASSERT_EQUAL_STRING("Turn off the other", kgui_ble_pair_words(false, true, true));
    /* The time runs and a device took the link: the same is true. */
    TEST_ASSERT_EQUAL_STRING("Turn off the other", kgui_ble_pair_words(true, false, true));
}

void test_bluetooth_says_visible_only_while_it_works(void)
{
    kgui_radio_view_t v = { true, false, false, false, false };

    TEST_ASSERT_EQUAL_STRING("On", kgui_ble_words(&v, false));
    TEST_ASSERT_EQUAL_STRING("Visible", kgui_ble_words(&v, true));
    v.relinking = true;
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_ble_words(&v, true));
    v.gave_up = true;
    TEST_ASSERT_EQUAL_STRING("Not working", kgui_ble_words(&v, true));
    v.on = false;
    TEST_ASSERT_EQUAL_STRING("Off", kgui_ble_words(&v, true));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_ble_words(NULL, true));
}

void test_the_wifi_switch_says_what_the_search_is_at(void)
{
    kgui_radio_view_t v = { true, false, false, false, false };

    TEST_ASSERT_EQUAL_STRING("Searching", kgui_wifi_switch_words(&v, false, 0U));
    TEST_ASSERT_EQUAL_STRING("Searching", kgui_wifi_switch_words(&v, false, 6U));
    TEST_ASSERT_EQUAL_STRING("No networks", kgui_wifi_switch_words(&v, true, 0U));
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_wifi_switch_words(&v, true, 6U));
    /* The network's own row says it is connecting. */
    v.reconnecting = true;
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_wifi_switch_words(&v, false, 0U));
}

void test_the_wifi_switch_says_the_radio_before_the_search(void)
{
    kgui_radio_view_t v = { true, true, false, false, false };

    /* The network's own row names it. */
    TEST_ASSERT_NULL(kgui_wifi_switch_words(&v, false, 0U));
    v.relinking = true;
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_wifi_switch_words(&v, false, 0U));
    v.gave_up = true;
    TEST_ASSERT_EQUAL_STRING("Not working", kgui_wifi_switch_words(&v, false, 0U));
    v.on = false;
    TEST_ASSERT_EQUAL_STRING("Off", kgui_wifi_switch_words(&v, false, 0U));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_wifi_switch_words(NULL, false, 0U));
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

void test_the_channels_switch_is_off_only_when_it_was_turned_off(void)
{
    TEST_ASSERT_FALSE(kgui_wifi_chan_on((uint8_t)CHAN_OFF));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_WAITING));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_REFUSED));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_NO_IDENTITY));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_JOINING));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_UP));
    TEST_ASSERT_TRUE(kgui_wifi_chan_on((uint8_t)CHAN_NO_NET));
    /* A state this build does not know is a channel at work. */
    TEST_ASSERT_TRUE(kgui_wifi_chan_on(UINT8_MAX));
}

void test_every_try_of_the_channel_is_one_word(void)
{
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_wifi_chan_words((uint8_t)CHAN_JOINING, false));
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_wifi_chan_words((uint8_t)CHAN_WAITING, false));
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_wifi_chan_words((uint8_t)CHAN_NO_NET, false));
    TEST_ASSERT_EQUAL_STRING("Connecting", kgui_wifi_chan_words(UINT8_MAX, false));
}

void test_the_channel_on_a_network_that_goes_nowhere_is_not_connected(void)
{
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_wifi_chan_words((uint8_t)CHAN_WAITING, true));
    TEST_ASSERT_EQUAL_STRING("Not connected", kgui_wifi_chan_words((uint8_t)CHAN_JOINING, true));
}

void test_the_channel_says_its_ends(void)
{
    TEST_ASSERT_EQUAL_STRING("Connected", kgui_wifi_chan_words((uint8_t)CHAN_UP, false));
    TEST_ASSERT_EQUAL_STRING("Off", kgui_wifi_chan_words((uint8_t)CHAN_OFF, false));
    TEST_ASSERT_EQUAL_STRING("Get support", kgui_wifi_chan_words((uint8_t)CHAN_REFUSED, false));
    TEST_ASSERT_EQUAL_STRING("Get support", kgui_wifi_chan_words((uint8_t)CHAN_NO_IDENTITY, false));
}

/** @brief A face whose characters are all ten pixels wide. */
static int32_t px_ten(const char *text, const void *ctx)
{
    int32_t w = 0;

    (void)ctx;
    for ( size_t i = 0U; '\0' != text[i]; ++i )
    {
        if ( 0x80U != ((uint8_t)text[i] & 0xC0U) )
        {
            w += 10;
        }
    }
    return w;
}

void test_a_name_that_fits_is_whole(void)
{
    char out[KGUI_WIFI_CUT_BYTES];

    kgui_wifi_name_cut(out, sizeof(out), "Kode Studio", 110, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("Kode Studio", out);
    kgui_wifi_name_cut(out, sizeof(out), "", 0, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_a_long_name_keeps_both_its_ends(void)
{
    char out[KGUI_WIFI_CUT_BYTES];

    kgui_wifi_name_cut(out, sizeof(out), "DIGIFIBRA-PLUS-eRy9", 140, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("DIGIFI...-eRy9", out);
    kgui_wifi_name_cut(out, sizeof(out), "DIGIFIBRA-PLUS-Q2dx", 140, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("DIGIFI...-Q2dx", out);
    kgui_wifi_name_cut(out, sizeof(out), "MOVISTAR_8F2A", 120, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("MOVIS...8F2A", out);
    TEST_ASSERT_TRUE(120 >= px_ten(out, NULL));
    /* The longest name there is, whole and with its dots. */
    kgui_wifi_name_cut(out, sizeof(out), "0123456789abcdef0123456789abcdef", 340, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("0123456789abcdef0123456789abcdef", out);
}

void test_a_cut_never_splits_a_character(void)
{
    char out[KGUI_WIFI_CUT_BYTES];

    kgui_wifi_name_cut(out, sizeof(out), "\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1", 50,
                       &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("\xC3\xB1...\xC3\xB1", out);
}

void test_a_name_with_no_room_ends(void)
{
    char out[KGUI_WIFI_CUT_BYTES];

    kgui_wifi_name_cut(out, sizeof(out), "Kode Studio", 0, &px_ten, NULL);
    TEST_ASSERT_EQUAL_STRING("K...", out);
}

void test_a_first_sweep_is_kept_strongest_first(void)
{
    int8_t const list[4] = { -40, -60, -80, 0 };

    TEST_ASSERT_EQUAL_UINT8(0U, kgui_wifi_scan_place(list, 3U, 4U, -30, false));
    TEST_ASSERT_EQUAL_UINT8(2U, kgui_wifi_scan_place(list, 3U, 4U, -70, false));
    TEST_ASSERT_EQUAL_UINT8(3U, kgui_wifi_scan_place(list, 3U, 4U, -90, false));
    TEST_ASSERT_EQUAL_UINT8(0U, kgui_wifi_scan_place(list, 0U, 4U, -90, false));
    /* Full: the weakest has no place. */
    TEST_ASSERT_EQUAL_UINT8(3U, kgui_wifi_scan_place(list, 3U, 3U, -90, false));
}

void test_a_settled_list_does_not_move(void)
{
    int8_t const list[4] = { -40, -60, -80, 0 };

    TEST_ASSERT_EQUAL_UINT8(3U, kgui_wifi_scan_place(list, 3U, 4U, -30, true));
    TEST_ASSERT_EQUAL_UINT8(2U, kgui_wifi_scan_place(list, 3U, 3U, -30, true));
    TEST_ASSERT_EQUAL_UINT8(3U, kgui_wifi_scan_place(list, 3U, 3U, -90, true));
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
    TEST_ASSERT_EQUAL_STRING("Saved", kgui_wifi_net_words(KGUI_NET_SAVED_NEAR, false));
    TEST_ASSERT_EQUAL_STRING("Open", kgui_wifi_net_words(KGUI_NET_OPEN, false));
    /* The lock on its disc says it. */
    TEST_ASSERT_NULL(kgui_wifi_net_words(KGUI_NET_SECURED, false));
    TEST_ASSERT_EQUAL_STRING("Not supported", kgui_wifi_net_words(KGUI_NET_ENTERPRISE, false));
}

void test_a_weak_networks_row_says_so(void)
{
    TEST_ASSERT_EQUAL_STRING("Weak signal", kgui_wifi_net_words(KGUI_NET_LINKED, true));
    TEST_ASSERT_EQUAL_STRING("Weak signal", kgui_wifi_net_words(KGUI_NET_SAVED_NEAR, true));
    TEST_ASSERT_EQUAL_STRING("Weak signal", kgui_wifi_net_words(KGUI_NET_OPEN, true));
    TEST_ASSERT_EQUAL_STRING("Weak signal", kgui_wifi_net_words(KGUI_NET_SECURED, true));
    /* However it is heard, the board cannot join it. */
    TEST_ASSERT_EQUAL_STRING("Not supported", kgui_wifi_net_words(KGUI_NET_ENTERPRISE, true));
}

void test_a_network_is_told_by_the_security_it_announces(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_NET_OPEN, kgui_wifi_net_of_auth(0U));
    /* WPA2, WPA3, and a number this build does not know: a password. */
    TEST_ASSERT_EQUAL_INT(KGUI_NET_SECURED, kgui_wifi_net_of_auth(3U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_SECURED, kgui_wifi_net_of_auth(6U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_SECURED, kgui_wifi_net_of_auth(UINT8_MAX));
    /* The ones that ask for a user. */
    TEST_ASSERT_EQUAL_INT(KGUI_NET_ENTERPRISE, kgui_wifi_net_of_auth(5U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_ENTERPRISE, kgui_wifi_net_of_auth(10U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_ENTERPRISE, kgui_wifi_net_of_auth(14U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_ENTERPRISE, kgui_wifi_net_of_auth(15U));
    TEST_ASSERT_EQUAL_INT(KGUI_NET_ENTERPRISE, kgui_wifi_net_of_auth(16U));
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
    RUN_TEST(test_pair_new_device_asks_to_turn_off_the_other_while_it_holds_the_link);
    RUN_TEST(test_bluetooth_says_visible_only_while_it_works);
    RUN_TEST(test_the_wifi_switch_says_what_the_search_is_at);
    RUN_TEST(test_the_wifi_switch_says_the_radio_before_the_search);
    RUN_TEST(test_a_sweep_ended_for_a_newer_request_is_not_asked_again_at_once);
    RUN_TEST(test_a_refused_or_failed_sweep_is_asked_again_soon);
    RUN_TEST(test_a_sweep_the_pages_own_join_ended_is_asked_again_soon);
    RUN_TEST(test_the_channels_switch_is_off_only_when_it_was_turned_off);
    RUN_TEST(test_every_try_of_the_channel_is_one_word);
    RUN_TEST(test_the_channel_on_a_network_that_goes_nowhere_is_not_connected);
    RUN_TEST(test_the_channel_says_its_ends);
    RUN_TEST(test_a_name_that_fits_is_whole);
    RUN_TEST(test_a_long_name_keeps_both_its_ends);
    RUN_TEST(test_a_cut_never_splits_a_character);
    RUN_TEST(test_a_name_with_no_room_ends);
    RUN_TEST(test_a_first_sweep_is_kept_strongest_first);
    RUN_TEST(test_a_settled_list_does_not_move);
    RUN_TEST(test_a_network_is_weak_under_its_number);
    RUN_TEST(test_a_weak_network_stays_weak_until_it_climbs_its_margin);
    RUN_TEST(test_a_networks_row_says_what_it_is);
    RUN_TEST(test_a_weak_networks_row_says_so);
    RUN_TEST(test_a_network_is_told_by_the_security_it_announces);
    RUN_TEST(test_a_saved_network_out_of_range_is_saved_alone);
    return UNITY_END();
}
