/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_pagerow.h
 * @brief What a settings row says it does: the arrow that opens, the switch,
 *        the tick of a choice, and the action's capsule.
 *
 * A row of a page is a disc with its glyph, a name and a value. These are the
 * parts at its right edge and the capsule that takes the whole row, drawn on a
 * row that is already built. The colour of the disc is one rule for every
 * row: Kody Blue when what the row is about is on and working, Medium Grey
 * when it is not.
 */
#ifndef KGUI_PAGEROW_H
#define KGUI_PAGEROW_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_PAGEROW_MARK_CX    362  /**< The arrow's and the tick's middle, across the glass, in pixels. */
#define KGUI_PAGEROW_MARK_PX    30   /**< Their side. */
#define KGUI_PAGEROW_MARK_LOW_Y 50   /**< The arrow's top beside the second line, under a name that takes the whole row. */
#define KGUI_PAGEROW_TEXT_END   340  /**< Where the words of a row with an arrow or a tick end, in pixels. */
#define KGUI_PAGEROW_SWITCH_X   312  /**< The switch's left edge. */
#define KGUI_PAGEROW_SWITCH_W   72   /**< The switch's width. */
#define KGUI_PAGEROW_SWITCH_H   42   /**< The switch's height. */
#define KGUI_PAGEROW_KNOB_PX    32   /**< Its knob's diameter. */
#define KGUI_PAGEROW_KNOB_PAD   5    /**< From the knob to the switch's edge, on every side. */
#define KGUI_PAGEROW_SWITCH_END 302  /**< Where the words of a row with a switch end, in pixels. */
#define KGUI_PAGEROW_READ_END   380  /**< Where the words of a row with nothing at its right end, in pixels. */
#define KGUI_PAGEROW_ACTION_Y   7    /**< The top of an action's words when a second line goes under them. */

/** @brief What a row of a page does when it is pressed. */
typedef enum {
    KGUI_PAGEROW_READ = 0,  /**< Nothing: it is read, and the cursor steps over it. */
    KGUI_PAGEROW_OPEN,      /**< Opens a page: an arrow. */
    KGUI_PAGEROW_SWITCH,    /**< Changes where it stands: a switch. */
    KGUI_PAGEROW_PICK       /**< Is chosen among others: a tick when it is the one. */
} kgui_pagerow_kind_t;

/**
 * @brief Where the words of a row end, for what it does.
 *
 * @param kind What the row does.
 * @return The pixel across the glass the name and the value stop at.
 */
int32_t kgui_pagerow_text_end(kgui_pagerow_kind_t kind);

/**
 * @brief Draw on a row what it does, or bring the drawing up to date.
 *
 * The first call makes the arrow, the switch or the tick and cuts the words
 * before it; a later one with the same kind only turns it on or off, and
 * writes nothing when nothing changed.
 *
 * @param row  The row, KGUI_PAGE_RAIL_ROW_H tall and dressed as a page's.
 * @param kind What it does; the same one for the row's whole life.
 * @param on   What it is about is on and working, or it is the one chosen:
 *             the disc is blue, the switch is on and the tick shows.
 */
void kgui_pagerow_set(lv_obj_t *row, kgui_pagerow_kind_t kind, bool on);

/**
 * @brief Give a name that does not fit beside the arrow the whole row: the
 *        arrow goes down beside the second line.
 *
 * After kgui_pagerow_set(), on a row that opens a page.
 *
 * @param row The row; NULL does nothing.
 */
void kgui_pagerow_long_name(lv_obj_t *row);

/**
 * @brief Dress a row as an action: a capsule across the page with its words
 *        in the middle.
 *
 * @param row    The row, already as wide as the capsule and with no disc.
 * @param ground The capsule's colour: a row's grey, yellow or red.
 * @param ink    The words' colour on it.
 * @param two    true when the row has a second line.
 */
void kgui_pagerow_action(lv_obj_t *row, lv_color_t ground, lv_color_t ink, bool two);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_PAGEROW_H */
