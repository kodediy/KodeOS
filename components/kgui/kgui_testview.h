/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_testview.h
 * @brief The Self-test's glass while it runs: Kody in his wheel with the check
 *        in flight, the card of a step that needs hands, and the circle to touch.
 *
 * Every face carries the page's title and its arrow, which stops the run. The
 * guided tests of the console and of the factory keep the screens they have:
 * what this file adds to the loading screen is taken off when the run ends.
 * Called from AO_Gui's thread only, as all of LVGL.
 */
#ifndef KGUI_TESTVIEW_H
#define KGUI_TESTVIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "kgui_testcard.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What was tapped. */
typedef enum {
    KGUI_TESTTAP_BACK = 0,  /**< The title and its arrow. */
    KGUI_TESTTAP_LEFT,      /**< The left button of a pair. */
    KGUI_TESTTAP_RIGHT      /**< The right one, or the only one. */
} kgui_testtap_t;

/** @brief Told of a tap, from inside LVGL's input processing. */
typedef void (*kgui_testview_tap_t)(kgui_testtap_t which);

/**
 * @brief Make the view, the first time it is asked for; it is kept after that.
 *
 * @param on_tap Told of every tap.
 * @return true when it stands; false when LVGL had no room, and then none of
 *         the calls below draws anything.
 */
bool kgui_testview_make(kgui_testview_tap_t on_tap);

/**
 * @brief Show Kody in his wheel with the check in flight under him.
 *
 * @param name  The check.
 * @param count Where the run is; "" for a run of one.
 */
void kgui_testview_running(const char *name, const char *count);

/**
 * @brief Show the card of a step.
 *
 * @param card What it says.
 */
void kgui_testview_card(const kgui_testcard_t *card);

/**
 * @brief Show the circle to touch and its words.
 *
 * @param x    The circle's middle, across, on the glass.
 * @param y    ...and down.
 * @param card The words; its drawing and its buttons are not used.
 */
void kgui_testview_target(int32_t x, int32_t y, const kgui_testcard_t *card);

/** @brief The run is over: the loading screen goes back to its one line. */
void kgui_testview_leave(void);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_TESTVIEW_H */
