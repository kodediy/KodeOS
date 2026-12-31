/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_hint.h
 * @brief The hint: a few words in a capsule at the top of the glass, in the
 *        place of the page's title.
 */
#ifndef KGUI_HINT_H
#define KGUI_HINT_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_HINT_MS       2000U        /**< How long a hint stays over the top band's rows, in milliseconds. */
#define KGUI_HINT_ALERT_MS 4000U        /**< How long a hint that says something failed stays, in milliseconds. */
#define KGUI_HINT_NONE     UINT32_MAX   /**< What kgui_hint_left_ms() answers while no timed hint is up. */

#define KGUI_HINT_WORDS_W  256   /**< The widest words a hint shows, in pixels: one line; wider ones end in dots. */
#define KGUI_HINT_Y        10    /**< The capsule's top. */
#define KGUI_HINT_TALL     46    /**< The capsule's height. */
#define KGUI_HINT_PAD_X    22    /**< From the words to the capsule's ends. */
#define KGUI_HINT_BAND_H   64    /**< The rows a title and its arrow stand in: a hint takes them whole. */

/**
 * @brief Whether the glass has a title at its top now.
 *
 * @return true when a hint takes the title's place, with nothing of it seen
 *         behind; false over a glass with none, where the capsule stands
 *         alone.
 */
typedef bool (*kgui_hint_title_fn)(void);

/**
 * @brief Build the hint and its clock on a layer, once.
 *
 * The hint is made last on @p parent, so it is drawn above whatever was built
 * there before it - the card of a sheet included. It starts hidden. A second
 * call does nothing.
 *
 * @param parent The layer: lv_layer_top().
 * @param titled Asked while a hint is up; NULL for a glass that never has a
 *               title.
 * @return true when the hint stands; false when LVGL had no room for it
 *         (nothing is left half built, and every other call here then does
 *         nothing).
 */
bool kgui_hint_create(lv_obj_t *parent, kgui_hint_title_fn titled);

/**
 * @brief Give a label the look of words over a picture: the small face in
 *        cream, centred, on a dark capsule, wrapped at a pill's width.
 *
 * The curtain's edge label wears it. The label's size and place are the
 * caller's.
 *
 * @param label The label.
 */
void kgui_hint_dress(lv_obj_t *label);

/**
 * @brief Say in a few words why an input did nothing.
 *
 * Logged at INFO with the same words, and shown on the grey of a row for
 * KGUI_HINT_MS; a second hint takes the first one's place and the time starts
 * again. One line: words wider than KGUI_HINT_WORDS_W end in dots. It takes
 * no touch, so the arrow under it still goes back.
 *
 * @param words The line, a literal or a string that stays for the call.
 */
void kgui_hint(const char *words);

/**
 * @brief Say in a few words why an input did nothing, for a time of its own.
 *
 * As kgui_hint(), with the words staying @p ms instead of KGUI_HINT_MS.
 *
 * @param words The line, a literal or a string that stays for the call.
 * @param ms    How long they stay, in milliseconds.
 */
void kgui_hint_for(const char *words, uint32_t ms);

/**
 * @brief Say in a few words that something failed.
 *
 * As kgui_hint(), on the kit's red and staying
 * KGUI_HINT_ALERT_MS: a failure is read by somebody who was looking at the
 * keys, not at the top of the glass.
 *
 * @param words The line, a literal or a string that stays for the call.
 */
void kgui_hint_alert(const char *words);

/**
 * @brief How long the hint that ends by itself has left.
 *
 * What the renderer sleeps no longer than, where nothing else wakes it: at
 * Rest the tick waits a second, and the hint would be taken away up to that
 * late.
 *
 * @return Milliseconds, 0 when it is due; KGUI_HINT_NONE while no timed hint
 *         is up (a held hint has no end of its own).
 */
uint32_t kgui_hint_left_ms(void);

/**
 * @brief Take the title's place or leave it, when the glass under the hint
 *        has changed.
 *
 * Called on the renderer's tick; nothing while no hint is up.
 */
void kgui_hint_follow(void);

/**
 * @brief Take the hint away, whichever it is: the timed one as well as a
 *        held one.
 *
 * Nothing happens when no hint is up. What a screen that is about to change
 * calls, so a line that belonged to the old picture does not stand over the
 * new one.
 */
void kgui_hint_dismiss(void);

/**
 * @brief Say what letting go would do, until it would not.
 *
 * The words stay, on the grey of a row and with no clock, until
 * kgui_hint_clear() or another hint takes them away; the same words asked
 * again change nothing, and are logged once at INFO, as kgui_hint() logs.
 *
 * @param words The line, a literal: the same pointer is the same line.
 */
void kgui_hint_hold(const char *words);

/**
 * @brief Take a held hint away; nothing when none is held.
 */
void kgui_hint_clear(void);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_HINT_H */
