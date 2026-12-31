/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_card.h
 * @brief How a system card's buttons are sized: the letter a pair shares and
 *        the width of a button that stands alone.
 *
 * Pure: widths of words in, numbers out. The buttons are drawn by
 * kgui_sysscreen.c.
 */
#ifndef KGUI_CARD_H
#define KGUI_CARD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_CARD_BTN_W       173  /**< Each button of a pair, and the least of one that stands alone, in pixels. */
#define KGUI_CARD_BTN_PAD     72   /**< What the word of a button alone is given across, both sides in all. */
#define KGUI_CARD_BTN_MAX_W   374  /**< The widest a button alone may be. */
#define KGUI_CARD_PAIR_WORD_W 145  /**< The widest word a button of a pair takes in the display face, as the face measures it. */

/**
 * @brief Whether the two words of a pair are written in the display face.
 *
 * Both are written in the same face: when one of them is too wide for the
 * display face, the two take the title face.
 *
 * @param left_px  The left word's width in the display face.
 * @param right_px The right word's width in the display face.
 * @return true for the display face; false for the title face.
 */
bool kgui_card_pair_large(int32_t left_px, int32_t right_px);

/**
 * @brief The width of a button that stands alone.
 *
 * @param word_px Its word's width.
 * @return The width, from KGUI_CARD_BTN_W to KGUI_CARD_BTN_MAX_W.
 */
int32_t kgui_card_button_w(int32_t word_px);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_CARD_H */
