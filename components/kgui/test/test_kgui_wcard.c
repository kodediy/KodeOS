/* SPDX-License-Identifier: GPL-3.0-or-later */
/** @file test_kgui_wcard.c
 *  @brief What the card of a write says at each moment, and what a failure says and offers. */
#include <string.h>

#include "unity.h"

#include "kgui_syscard.h"
#include "kgui_wcard.h"

void setUp(void) {}
void tearDown(void) {}

/* One view decided and compared whole. */
static void check(const kgui_wcard_view_t *view, bool figure, bool cancel, const char *line)
{
    kgui_wcard_t card;

    kgui_wcard(view, &card);
    TEST_ASSERT_EQUAL_STRING(line, card.line);
    TEST_ASSERT_EQUAL_INT(figure, card.figure);
    TEST_ASSERT_EQUAL_INT(cancel, card.cancel);
}

void test_wcard_an_app_that_opens_from_the_tap_to_the_launch(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .opens = true, .waiting = true };

    check(&v, false, false, "Installing");
    v.waiting = false;
    check(&v, true, true, "Opens when done");
    v.pct = 42U;
    check(&v, true, true, "Opens when done");
    v.pct  = 100U;
    v.done = true;
    check(&v, true, false, "Opening");
}

void test_wcard_an_app_that_stays(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .pct = 42U };

    check(&v, true, true, "Installing");
    v.done = true;
    check(&v, true, false, "Installed");
}

/* The share stands at 0 % while other apps are copied, or before the
 * download begins: the edge turns and the words say which. */
void test_wcard_a_still_zero_is_no_figure(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .room = true };

    check(&v, false, false, "Making room");
    v.net = true;
    check(&v, false, false, "Making room");
    v.room = false;
    check(&v, false, false, "Connecting");
}

void test_wcard_a_download_that_stops_says_so_on_its_figure(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .pct = 37U, .net = true, .stalled = true };

    check(&v, true, true, "Connecting");
    v.net = false;
    check(&v, true, true, "Installing");
}

void test_wcard_the_app_that_made_room_is_named(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .pct = 12U, .opens = true, .moved = "Chess" };

    check(&v, true, true, "Chess moved to microSD");
    v.moved = "";
    check(&v, true, true, "Opens when done");
}

/* A longest name and its words fit the line. */
void test_wcard_the_longest_name_that_made_room_fits(void)
{
    char name[KGUI_WCARD_NAME_MAX];
    kgui_wcard_view_t v = { .what = KGUI_WCARD_APP, .pct = 12U, .moved = name };
    kgui_wcard_t card;

    (void)memset(name, 'W', sizeof(name));
    name[sizeof(name) - 1U] = '\0';
    kgui_wcard(&v, &card);
    TEST_ASSERT_EQUAL_UINT32(strlen(name) + strlen(KGUI_WCARD_MOVED), strlen(card.line));
}

void test_wcard_a_computer_stops_its_own_stream(void)
{
    kgui_wcard_view_t const v = { .what = KGUI_WCARD_APP, .pct = 42U, .stream = true };

    check(&v, true, false, "Installing");
}

void test_wcard_an_installed_app_that_runs_has_no_share(void)
{
    kgui_wcard_view_t const v = { .what = KGUI_WCARD_APP, .pct = 100U, .opens = true, .run = true };

    check(&v, false, false, "");
}

void test_wcard_kodeos(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_OS, .waiting = true, .net = true };

    check(&v, false, false, "Getting ready");
    v.waiting = false;
    check(&v, false, false, "Getting ready");
    v.stalled = true;
    check(&v, false, false, "Waiting for Wi-Fi");
    v.pct = 47U;
    check(&v, true, false, "Waiting for Wi-Fi");
    v.stalled = false;
    check(&v, true, false, "Restarts when done");
    v.done = true;
    check(&v, true, false, "Restarting");
}

void test_wcard_the_radio(void)
{
    kgui_wcard_view_t v = { .what = KGUI_WCARD_RADIO };

    check(&v, true, false, "Keep it on until it restarts");
    v.done = true;
    check(&v, true, false, "Restarting");
}

void test_wcard_nothing_known_shows_nothing(void)
{
    check(NULL, false, false, "");
}

/* The same share, reported again and again, is a download that stopped; the
 * clock may wrap under it. */
void test_wcard_stalled_counts_from_the_last_move(void)
{
    kgui_wcard_pace_t pace;
    uint32_t const    t0 = UINT32_MAX - 1000U;

    kgui_wcard_begin(&pace, t0);
    TEST_ASSERT_FALSE(kgui_wcard_stalled(&pace, 0U, t0 + 1000U));
    TEST_ASSERT_FALSE(kgui_wcard_stalled(&pace, 0U, t0 + KGUI_WCARD_STALL_MS - 1U));
    TEST_ASSERT_TRUE(kgui_wcard_stalled(&pace, 0U, t0 + KGUI_WCARD_STALL_MS));
    TEST_ASSERT_FALSE(kgui_wcard_stalled(&pace, 1U, t0 + KGUI_WCARD_STALL_MS));
    TEST_ASSERT_FALSE(kgui_wcard_stalled(&pace, 1U, t0 + KGUI_WCARD_STALL_MS + 1000U));
}

void test_wfail_cause_in_order(void)
{
    kgui_wfail_view_t v = { .busy = true, .big = true, .net = true, .offline = true,
                            .unread = true, .foreign = true };

    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_BUSY, kgui_wfail_cause(&v));
    v.busy = false;
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_SPACE, kgui_wfail_cause(&v));
    v.big = false;
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_NETWORK, kgui_wfail_cause(&v));
    v.net = false;
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_DEVICE, kgui_wfail_cause(&v));
    v.foreign = false;
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_DAMAGED, kgui_wfail_cause(&v));
    v.unread = false;
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_UNKNOWN, kgui_wfail_cause(&v));
    TEST_ASSERT_EQUAL_INT(KGUI_WFAIL_UNKNOWN, kgui_wfail_cause(NULL));
}

void test_wfail_says_the_fixed_causes(void)
{
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_BUSY, kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_BUSY));
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_SPACE, kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_SPACE));
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_NETWORK, kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_NETWORK));
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_DAMAGED, kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_DAMAGED));
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_DEVICE, kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_DEVICE));
    TEST_ASSERT_NULL(kgui_wfail_line(KGUI_WCARD_APP, KGUI_WFAIL_UNKNOWN));
    TEST_ASSERT_EQUAL_STRING(KGUI_WHY_NETWORK, kgui_wfail_line(KGUI_WCARD_OS, KGUI_WFAIL_NETWORK));
    TEST_ASSERT_EQUAL_STRING("Nothing was changed.", kgui_wfail_line(KGUI_WCARD_OS, KGUI_WFAIL_UNKNOWN));
    TEST_ASSERT_NULL(kgui_wfail_line(KGUI_WCARD_RADIO, KGUI_WFAIL_BUSY));
}

void test_wfail_offers_retry_only_when_it_can_work(void)
{
    TEST_ASSERT_TRUE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_BUSY));
    TEST_ASSERT_TRUE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_NETWORK));
    TEST_ASSERT_FALSE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_SPACE));
    TEST_ASSERT_FALSE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_DAMAGED));
    TEST_ASSERT_FALSE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_DEVICE));
    TEST_ASSERT_FALSE(kgui_wfail_repeats(KGUI_WCARD_APP, KGUI_WFAIL_UNKNOWN));
    TEST_ASSERT_TRUE(kgui_wfail_repeats(KGUI_WCARD_OS, KGUI_WFAIL_UNKNOWN));
    TEST_ASSERT_TRUE(kgui_wfail_repeats(KGUI_WCARD_RADIO, KGUI_WFAIL_UNKNOWN));
    TEST_ASSERT_FALSE(kgui_wfail_repeats(KGUI_WCARD_OS, KGUI_WFAIL_DEVICE));
}

void test_wfail_title(void)
{
    char out[KGUI_WFAIL_TITLE_MAX];

    kgui_wfail_title(KGUI_WCARD_APP, true, KGUI_WFAIL_BUSY, "Snake", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't open Snake", out);
    kgui_wfail_title(KGUI_WCARD_APP, false, KGUI_WFAIL_NETWORK, "Snake", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't install Snake", out);
    kgui_wfail_title(KGUI_WCARD_APP, true, KGUI_WFAIL_SPACE, "Rebound", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't install Rebound", out);
    kgui_wfail_title(KGUI_WCARD_APP, true, KGUI_WFAIL_DEVICE, "", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't install\nthe app", out);
    kgui_wfail_title(KGUI_WCARD_APP, false, KGUI_WFAIL_UNKNOWN, NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't install\nthe app", out);
    kgui_wfail_title(KGUI_WCARD_OS, false, KGUI_WFAIL_UNKNOWN, "x", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't update\nkodeOS", out);
    kgui_wfail_title(KGUI_WCARD_RADIO, false, KGUI_WFAIL_UNKNOWN, "x", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Couldn't update\nWi-Fi & Bluetooth", out);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_wcard_an_app_that_opens_from_the_tap_to_the_launch);
    RUN_TEST(test_wcard_an_app_that_stays);
    RUN_TEST(test_wcard_a_still_zero_is_no_figure);
    RUN_TEST(test_wcard_a_download_that_stops_says_so_on_its_figure);
    RUN_TEST(test_wcard_the_app_that_made_room_is_named);
    RUN_TEST(test_wcard_the_longest_name_that_made_room_fits);
    RUN_TEST(test_wcard_a_computer_stops_its_own_stream);
    RUN_TEST(test_wcard_an_installed_app_that_runs_has_no_share);
    RUN_TEST(test_wcard_kodeos);
    RUN_TEST(test_wcard_the_radio);
    RUN_TEST(test_wcard_nothing_known_shows_nothing);
    RUN_TEST(test_wcard_stalled_counts_from_the_last_move);
    RUN_TEST(test_wfail_cause_in_order);
    RUN_TEST(test_wfail_says_the_fixed_causes);
    RUN_TEST(test_wfail_offers_retry_only_when_it_can_work);
    RUN_TEST(test_wfail_title);
    return UNITY_END();
}
