/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_clockset.h
 * @brief The page that sets the time and the date: five parts, one less and one more, and Save.
 *
 * It draws and it tells what was touched. Which reading it shows, what a step
 * does and what Save means are its owner's.
 */
#ifndef KGUI_CLOCKSET_H
#define KGUI_CLOCKSET_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "lvgl.h"
#include "kgui_clock.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a finger can touch on the page. The parts come first, numbered as kgui_clock_field_t. */
typedef enum {
    KGUI_CLOCKSET_HOUR = 0,  /**< The hour. */
    KGUI_CLOCKSET_MINUTE,    /**< The minute. */
    KGUI_CLOCKSET_DAY,       /**< The day. */
    KGUI_CLOCKSET_MONTH,     /**< The month. */
    KGUI_CLOCKSET_YEAR,      /**< The year. */
    KGUI_CLOCKSET_LESS,      /**< One less of the part picked. */
    KGUI_CLOCKSET_MORE,      /**< One more. */
    KGUI_CLOCKSET_SAVE,      /**< Save. */
    KGUI_CLOCKSET_COUNT      /**< How many there are. */
} kgui_clockset_ctl_t;

/**
 * @brief What a finger on a control asks of the owner.
 *
 * Called from LVGL's callbacks of the control. The page's objects must not be
 * deleted from inside it.
 *
 * @param ctl  The control.
 * @param held false for a click; true for each repeat of less or more while
 *             the finger stays on it. The lift that ends a hold is no click.
 */
typedef void (*kgui_clockset_tap_fn)(kgui_clockset_ctl_t ctl, bool held);

/**
 * @brief Build the page on a card, once; a second call keeps what stands.
 *
 * @param card The card.
 * @param tap  What a finger on a control calls.
 * @return true when the page stands; false when LVGL had no room.
 */
bool kgui_clockset_open(lv_obj_t *card, kgui_clockset_tap_fn tap);

/** @brief Take the page's objects off the card; nothing when there are none. */
void kgui_clockset_close(void);

/**
 * @brief Whether the page stands on a card.
 *
 * @return true while its objects exist.
 */
bool kgui_clockset_is_open(void);

/**
 * @brief Show a reading and which part of it is picked.
 *
 * @param t      The local time; its hour, minute, day, month and year are read.
 * @param picked The part under the light capsule.
 */
void kgui_clockset_show(struct tm const *t, kgui_clock_field_t picked);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_CLOCKSET_H */
