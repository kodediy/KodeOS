/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_choice.h
 * @brief Where a page of choices stands: which rows are on the glass, where
 *        each one rests and which item each row object shows.
 *
 * A page of choices lists its items one row each, KGUI_CHOICE_PITCH_PX from
 * one to the next, and shows KGUI_CHOICE_WHOLE of them whole at rest. The page
 * has only KGUI_CHOICE_POOL row objects, whatever the list's length: a row
 * that leaves the glass on one side shows the item that comes in on the other.
 * The arithmetic is here and has no LVGL in it.
 */
#ifndef KGUI_CHOICE_H
#define KGUI_CHOICE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_CHOICE_ROW_PX    92    /**< A row's height, in pixels: a settings row's. */
#define KGUI_CHOICE_PITCH_PX  104   /**< From one row's top to the next one's. */
#define KGUI_CHOICE_TOP_PX    68    /**< The first row's top on the glass, with the list at its start. */
#define KGUI_CHOICE_WHOLE     4     /**< Rows that stand whole on the glass at rest. */
#define KGUI_CHOICE_POOL      7U    /**< The row objects a page has: the most that touch the glass at once. */
#define KGUI_CHOICE_NONE      0xFFU /**< No item: nothing is chosen, or the row shows none. */

/**
 * @brief How tall the rows of a list are together.
 *
 * @param n How many items it has.
 * @return The height in pixels, 0 for an empty list.
 */
int32_t kgui_choice_height(uint8_t n);

/**
 * @brief How many row objects a list needs.
 *
 * @param n How many items it has.
 * @return @p n, and KGUI_CHOICE_POOL at the most.
 */
uint8_t kgui_choice_rows(uint8_t n);

/**
 * @brief The scroll at which an item stands on the page's second row.
 *
 * What a page opens at, with the chosen one in the middle and one row above
 * it. The ends hold it back, so the first item stands on the first row and the
 * last ones where the list ends.
 *
 * @param n    How many items the list has.
 * @param item The item.
 * @return The scroll, in pixels, always a rest (kgui_choice_rest()).
 */
int32_t kgui_choice_scroll_of(uint8_t n, uint8_t item);

/**
 * @brief The nearest scroll at which every row on the glass is whole.
 *
 * @param n      How many items the list has.
 * @param scroll Where the list stands, in pixels.
 * @return A whole number of rows, from 0 to the list's end.
 */
int32_t kgui_choice_rest(uint8_t n, int32_t scroll);

/**
 * @brief The item a row object shows.
 *
 * A row keeps its item for as long as that item is on the glass, so a scroll
 * writes one row each time another item comes in.
 *
 * @param n      How many items the list has.
 * @param scroll Where the list stands, in pixels.
 * @param row    The row object, below kgui_choice_rows().
 * @return The item, or KGUI_CHOICE_NONE for a row the list does not need.
 */
uint8_t kgui_choice_item_at(uint8_t n, int32_t scroll, uint8_t row);

/**
 * @brief Where an item's row stands on the glass.
 *
 * @param scroll Where the list stands, in pixels.
 * @param item   The item.
 * @return Its row's top, in pixels from the glass's.
 */
int32_t kgui_choice_y(int32_t scroll, uint8_t item);

/**
 * @brief Whether an item's row stands whole between the title and the foot.
 *
 * @param scroll Where the list stands, in pixels.
 * @param item   The item.
 * @return true when all of it can be read.
 */
bool kgui_choice_whole(int32_t scroll, uint8_t item);

/**
 * @brief Where the cursor goes when a finger has left the list somewhere.
 *
 * It stays on its item while that one can be read. When the finger took the
 * list away from it, it goes to the page's second row, so the pad goes on from
 * what is on the glass.
 *
 * @param n    How many items the list has.
 * @param rest Where the list rests, in pixels.
 * @param item The item the cursor is on.
 * @return The item it is on now.
 */
uint8_t kgui_choice_cursor(uint8_t n, int32_t rest, uint8_t item);

/**
 * @brief The item next to one, round at both ends.
 *
 * @param n    How many items the list has.
 * @param item The item.
 * @param dir  -1 for the one above, anything else for the one under it.
 * @return The other item; @p item in a list of one.
 */
uint8_t kgui_choice_step(uint8_t n, uint8_t item, int8_t dir);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_CHOICE_H */
