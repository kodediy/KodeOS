/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_about.h
 * @brief What two rows of the About page say: the microSD card and the name.
 *
 * Pure: no LVGL and no QP. AO_Gui keeps what AO_Storage said of the card and
 * the words are decided here.
 */
#ifndef KGUI_ABOUT_H
#define KGUI_ABOUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_ABOUT_CARD_MAX     24U               /**< The card row's bytes, terminator included: "4194303.9 GB free" fits. */
#define KGUI_ABOUT_CARD_ASKING  "Checking..."     /**< AO_Storage has not answered yet. */
#define KGUI_ABOUT_CARD_NONE    "No card"         /**< The slot is empty. */
#define KGUI_ABOUT_CARD_BAD     "Can't be read"   /**< A card is in and did not mount. */
#define KGUI_ABOUT_CARD_FULL    "Full"            /**< Less than a megabyte is left. */
#define KGUI_ABOUT_CARD_READY   "Ready"           /**< Mounted, with neither its room nor its size known. */
#define KGUI_ABOUT_NAME_LINE    8U                /**< Characters of the name on the first of its two lines. */
#define KGUI_ABOUT_NAME_MAX     34U               /**< The name's bytes on two lines, the break and the terminator included. */
#define KGUI_ABOUT_NAME_WHAT    "Your Kode Dot's name." /**< What the name's card says under it. */

/** @brief What is known of the microSD card. */
typedef struct {
    bool     known;      /**< AO_Storage has answered. */
    bool     mounted;    /**< The card is mounted. */
    bool     in;         /**< Not mounted, and yet a card is in the slot. */
    bool     room_known; /**< @c free_kb is the volume's; false when it could not be read. */
    uint32_t free_kb;    /**< The room left, in kibibytes. */
    uint32_t card_mb;    /**< The card's own size, in mebibytes; 0 when it did not say. */
} kgui_about_card_t;

/**
 * @brief Write what the microSD card's row says.
 *
 * The room left, in tenths of a gigabyte, or in megabytes under a tenth; the
 * card's size when its room could not be read.
 *
 * @param card What is known of the card; NULL reads as nothing known.
 * @param out  Receives the words, always terminated; left as it was when NULL or when @p cap is 0.
 * @param cap  Bytes @p out holds; KGUI_ABOUT_CARD_MAX fits every state.
 */
void kgui_about_card_text(const kgui_about_card_t *card, char *out, size_t cap);

/**
 * @brief Write the board's name on two lines, for a card's title.
 *
 * @param name The name, in one run: "KODE4R7TZ2H5NWX"; NULL reads as "".
 * @param out  Receives it with a break after KGUI_ABOUT_NAME_LINE characters,
 *             when it is longer than that; always terminated, and left as it
 *             was when NULL or when @p cap is 0.
 * @param cap  Bytes @p out holds.
 */
void kgui_about_name_lines(const char *name, char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_ABOUT_H */
