/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_sysscreen.h
 * @brief The system screen's frame: protagonist, figure, three lines and a pill on a system sheet.
 */
#ifndef KGUI_SYSSCREEN_H
#define KGUI_SYSSCREEN_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "kgui_card.h"
#include "kgui_icon.h"
#include "kui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The 128 face of the write's figure: the one declaration of it, which kgui_ao.c's deep digit shares. */
LV_FONT_DECLARE(kgui_font_figure_128);

/* ---- Where things stand, on the 410 x 502 glass ---- */

#define KGUI_SYS_GLASS_H      502   /**< The glass's height. */
#define KGUI_SYS_CENTRE_X     205   /**< The glass's middle, across. */
#define KGUI_SYS_PROT_Y       104   /**< The protagonist's middle, down. */
#define KGUI_SYS_DISC         104    /**< An app's disc. */
#define KGUI_SYS_GLYPH        96    /**< A glyph, scaled to this side. */
#define KGUI_SYS_BLANK_SCALE  208   /**< The apps glyph on the blank disc: 44 px out of its 64, in 1/256ths. */
#define KGUI_SYS_FIGURE_BASE  288   /**< The baseline of a write's figure and its "%". */
#define KGUI_SYS_FIGURE_Y     157   /**< The top of a write's figure. */
#define KGUI_SYS_UNIT_GAP     6     /**< Between the figure and its "%". */
#define KGUI_SYS_SMALL_BASE   144   /**< The baseline of the small figure of a write that can be cancelled, and of its "%". */
#define KGUI_SYS_SMALL_NAME   238   /**< ...of the name under it. */
#define KGUI_SYS_SMALL_SECOND 287   /**< ...and of the second line. */
#define KGUI_SYS_SMALL_GAP    10    /**< Between the small figure and its "%". */
#define KGUI_SYS_NAME_Y       334   /**< The top of the name under a write's figure. */
#define KGUI_SYS_SECOND_Y     384   /**< The top of the second line under it. */
#define KGUI_SYS_TEXT_X       30    /**< The left of every line of words. */
#define KGUI_SYS_TEXT_W       350   /**< Their width: they are centred in it. */
#define KGUI_SYS_NOTE_Y       431   /**< The top of a write's small print, under its second line: high enough that its widest line stays out of the corners' edge band. */
#define KGUI_SYS_TEXT_Y       160   /**< The top of a card's name when it is not centred in the room. */
#define KGUI_SYS_ROOM_TOP     (KGUI_SYS_PROT_Y + (KGUI_SYS_GLYPH / 2)) /**< Where the room for a card's words begins: under the protagonist's largest form. */
#define KGUI_SYS_ROOM_END     KGUI_SYS_PILL_Y /**< ...and where it ends: the answer pill's top. */
#define KGUI_SYS_ROOM_NONE    0     /**< As the room's end: the words are not centred, they begin at the top given. */
#define KGUI_SYS_TEXT_STEP_NAME   46 /**< From a card's name to its second line. */
#define KGUI_SYS_TEXT_STEP_SECOND 40 /**< ...and from the second line to the detail. */
#define KGUI_SYS_CODE_Y       160   /**< The top of a pairing's code. */
#define KGUI_SYS_PILE_W       142   /**< The red battery's body: its width. */
#define KGUI_SYS_PILE_H       80    /**< ...and its height. */
#define KGUI_SYS_PILE_BORDER  7     /**< ...and its line. */
#define KGUI_SYS_PILE_R       22    /**< ...and its corners. */
#define KGUI_SYS_PILE_NUB_W   9     /**< The terminal's width: it stands outside the body. */
#define KGUI_SYS_PILE_NUB_H   28    /**< ...and its height. */
#define KGUI_SYS_PILE_NUB_GAP 3     /**< ...and the gap between the body and it. */
#define KGUI_SYS_PILE_NUB_R   4     /**< ...and its corners. */
#define KGUI_SYS_PILE_ALL_W   (KGUI_SYS_PILE_W + KGUI_SYS_PILE_NUB_GAP + KGUI_SYS_PILE_NUB_W) /**< The battery with its terminal. */
#define KGUI_SYS_PILE_LEFT    75    /**< How far left of the glass's middle the body begins. */
#define KGUI_SYS_PILE_LEVEL_AT 6    /**< Where its fill stands in it: inside the line. */
#define KGUI_SYS_PILE_LEVEL_W 10    /**< What is left in the cell: the sliver of its fill. */
#define KGUI_SYS_PILE_LEVEL_H 54    /**< ...and its height. */
#define KGUI_SYS_PILE_LEVEL_R 5     /**< ...and its corners. */
#define KGUI_SYS_PILL_Y       340   /**< The top of the answer pill. */
#define KGUI_SYS_PILL_H       72    /**< ...and its height. */
#define KGUI_SYS_PILL_RING    (KUI_RING_W + KUI_RING_GAP) /**< ...and the room its focus ring takes outside it. */
#define KGUI_SYS_PILL_ROW_W   KGUI_CARD_BTN_MAX_W /**< The row the pill stands in: the widest it may be. */
#define KGUI_SYS_KIT_ROW_Y    395   /**< Where the kit stands its answer row (kui_sheet_create()). */
#define KGUI_SYS_PAIR_W       KGUI_CARD_BTN_W /**< Each pill of a pair: its width. */
#define KGUI_SYS_PAIR_GAP     16    /**< ...and the gap between the two. */
#define KGUI_SYS_PAIR_ROW_W   410   /**< The room a pair stands in, rings included: the glass's width. */
#define KGUI_SYS_PAIR_FONT    (&kui_font_display_40) /**< The face of a button's word; a pair with a wide one takes the title face (kgui_card_pair_large()). */
#define KGUI_SYS_ASK_Y        96    /**< The top of a question's title, in the glass's top third. */
#define KGUI_SYS_ASK_X        20    /**< The left of a question's title. */
#define KGUI_SYS_ASK_W        370   /**< ...and its width. */
#define KGUI_SYS_ASK_LEAD     6     /**< Between two lines of its body, over the face's own height. */
#define KGUI_SYS_ASK_GAP      14    /**< From the title's foot to the body. */
#define KGUI_SYS_ASK_TITLE_N  2     /**< Lines a question's title may take: the rest is dotted. */
#define KGUI_SYS_ASK_BODY_N   3     /**< Lines a question's body may take. */
#define KGUI_SYS_WAIT_NAME_Y  236   /**< The top of the name of a wait with no figure. */
#define KGUI_SYS_WAIT_STATE_Y 290   /**< ...and of the line under it. */
#define KGUI_SYS_WAIT_X       40    /**< The left of that line. */
#define KGUI_SYS_WAIT_W       330   /**< ...and its width. */
#define KGUI_SYS_WAIT_LEAD    2     /**< Between two of its lines, over the face's own height. */
#define KGUI_SYS_LIFT_LINE    13    /**< How far down a write's screen stands when a line goes under its name. */
#define KGUI_SYS_FIGURE_NONE  255U  /**< The share the figure shows when it shows none. */
#define KGUI_SYS_BAND_W       410   /**< The band's width: the pack's card band (KUI_PACK_CARD_W). */
#define KGUI_SYS_BAND_H       160   /**< ...and its height (KUI_PACK_CARD_H). */
#define KGUI_SYS_BAND_Y       (KGUI_SYS_GLASS_H - KGUI_SYS_BAND_H) /**< The top of the band on a card: it stands on the glass's lower edge, where the pack draws Kody coming in. */
#define KGUI_SYS_BAND_GAP     14    /**< On a card with a band, from the pill's foot to the band's top. */
#define KGUI_SYS_BAND_PILL_Y  (KGUI_SYS_BAND_Y - KGUI_SYS_PILL_H - KGUI_SYS_BAND_GAP) /**< ...the top of its answer pill, or pair: above the band. */
#define KGUI_SYS_BAND_ROOM_TOP KGUI_SYS_ASK_Y /**< ...and where the room for its words begins, as a question's title does; the room ends at the pill's top. */
#define KGUI_SYS_BAND_RISE    10    /**< How far above the middle of that room a title and its sentence stand (kgui_sys_card()). */

/** @brief The frame's objects. */
typedef struct {
    kgui_icon_t icon;     /**< An app's disc. */
    lv_obj_t   *blank;    /**< The disc of an app with no look. */
    lv_obj_t   *blank_img;/**< The apps glyph on it. */
    lv_obj_t   *glyph;    /**< A glyph, 96 px. */
    lv_obj_t   *pile;     /**< The red battery. */
    lv_obj_t   *code;     /**< A pairing's code. */
    lv_obj_t   *figure;   /**< A write's share. */
    lv_obj_t   *unit;     /**< Its "%". */
    lv_obj_t   *name;     /**< The first line. */
    lv_obj_t   *second;   /**< The second. */
    lv_obj_t   *detail;   /**< The lines under them, three at most, the last one dotted when there is more. */
    lv_obj_t   *note;     /**< A write's small print, under its second line. */
    lv_obj_t   *band;     /**< The band Kody's player stands in. */
    bool        small;    /**< The figure is the small one (kgui_sys_small()). */
    uint8_t     shown;    /**< The share the figure says, or KGUI_SYS_FIGURE_NONE. */
    bool        made;     /**< Every object stands. */
} kgui_sys_t;

/**
 * @brief Make the frame's objects on a card, hidden.
 *
 * @param s    Receives them.
 * @param card The card of a system sheet.
 * @return true when all of them stand.
 */
bool kgui_sys_create(kgui_sys_t *s, lv_obj_t *card);

/**
 * @brief Move a write's screen down as a whole, to centre what it shows.
 *
 * kgui_sys_clear() puts it back.
 *
 * @param s  The frame.
 * @param dy Pixels down.
 */
void kgui_sys_lift(kgui_sys_t *s, int32_t dy);

/**
 * @brief Take everything off the glass and forget what was said.
 *
 * @param s The frame.
 */
void kgui_sys_clear(kgui_sys_t *s);

/**
 * @brief The protagonist is an app: its disc, as the launcher draws it.
 *
 * @param s    The frame.
 * @param look The app's icon; NULL for an app that is not known: the apps
 *             glyph on a grey disc.
 */
void kgui_sys_app(kgui_sys_t *s, const kgui_icon_spec_t *look);

/**
 * @brief The protagonist is a glyph, KGUI_SYS_GLYPH px.
 *
 * @param s   The frame.
 * @param img The glyph, a line glyph of the kit (A8) or a 40 px one.
 * @param ink What it is drawn in.
 */
void kgui_sys_glyph(kgui_sys_t *s, const lv_image_dsc_t *img, lv_color_t ink);

/**
 * @brief The protagonist is a band across the card's foot, standing on the
 *        glass's lower edge, for a player of the pack's card canvas: the box
 *        is shown, empty, and the other protagonists are taken off.
 *
 * The card's words go in the room from KGUI_SYS_BAND_ROOM_TOP to
 * KGUI_SYS_BAND_PILL_Y, and its answer at KGUI_SYS_BAND_PILL_Y
 * (kgui_sys_pill_at()).
 *
 * @param s The frame.
 * @return The KGUI_SYS_BAND_W x KGUI_SYS_BAND_H box, at KGUI_SYS_BAND_Y;
 *         NULL when the frame is not made.
 */
lv_obj_t *kgui_sys_band(kgui_sys_t *s);

/**
 * @brief The protagonist is the red battery, nearly empty.
 *
 * @param s The frame.
 */
void kgui_sys_pile(kgui_sys_t *s);

/**
 * @brief The code of a pairing, in the 80 face.
 *
 * @param s    The frame.
 * @param text The digits, as they are read out.
 */
void kgui_sys_code(kgui_sys_t *s, const char *text);

/**
 * @brief A write's share, big, with its "%".
 *
 * Drawn again only when it moved.
 *
 * @param s   The frame.
 * @param pct 0 to 100.
 */
void kgui_sys_figure(kgui_sys_t *s, uint8_t pct);

/**
 * @brief Choose the figure's size, and where the name and the second line
 *        stand with it.
 *
 * The small one stands at the glass's top, with no protagonist, and leaves the
 * room of the answer pill free; the number and its "%" are centred together.
 * Called before kgui_sys_figure() and kgui_sys_hero(), which write in the size
 * chosen. kgui_sys_clear() puts the large one back.
 *
 * @param s     The frame.
 * @param small true for the small figure.
 */
void kgui_sys_small(kgui_sys_t *s, bool small);

/**
 * @brief A write's name and second line under its figure.
 *
 * @param s      The frame.
 * @param name   The name; NULL for none, and the second line takes its place.
 * @param second The line under it; NULL for none.
 */
void kgui_sys_hero(kgui_sys_t *s, const char *name, const char *second);

/**
 * @brief A wait nobody can measure: a name and what is going on, with no
 *        figure, on a write's screen.
 *
 * The protagonist the caller set stands where a write's stands, so the figure
 * can take over (kgui_sys_figure(), kgui_sys_hero()) without it moving. The
 * turning edge is the caller's.
 *
 * @param s     The frame.
 * @param name  The name, one line of the display face.
 * @param state What is going on, up to three lines; NULL for none.
 */
void kgui_sys_wait(kgui_sys_t *s, const char *name, const char *state);

/**
 * @brief A write's small print, one line in the caption face under the second line.
 *
 * @param s    The frame.
 * @param text What it says; NULL for none.
 */
void kgui_sys_note(kgui_sys_t *s, const char *text);

/**
 * @brief A card's words: a name, a second line and the detail.
 *
 * With a room (@p bottom past @p top) the block is centred in it, the same
 * air above and below; with KGUI_SYS_ROOM_NONE the first line stands at
 * @p top.
 *
 * @param s      The frame.
 * @param top    Where the room begins, or where the first line stands.
 * @param bottom Where the room ends, or KGUI_SYS_ROOM_NONE.
 * @param name   The name; NULL for none.
 * @param second The second line; NULL for none.
 * @param detail Up to three lines under them, one string with its breaks; NULL for none.
 */
void kgui_sys_text(kgui_sys_t *s, int32_t top, int32_t bottom, const char *name,
                   const char *second, const char *detail);

/**
 * @brief Where the app's disc stands, for a launch that flies out of it.
 *
 * @param cx   Receives its middle, across.
 * @param cy   Receives its middle, down.
 * @param size Receives its side.
 */
void kgui_sys_origin(int32_t *cx, int32_t *cy, int32_t *size);

/**
 * @brief A card that asks or tells: a title and a body in the display and body faces.
 *
 * What kgui_sys_card() writes with, for a card that names its own room. The
 * title is up to KGUI_SYS_ASK_TITLE_N lines of the display face; the
 * body is up to KGUI_SYS_ASK_BODY_N lines of the body face, muted. With a
 * room (@p bottom past @p top) the block is centred in it, the same air
 * above and below, and a block taller than the room starts at its top; with
 * KGUI_SYS_ROOM_NONE the title stands at @p top. The protagonist the caller
 * set is left as it is.
 *
 * @param s      The frame.
 * @param top    Where the room begins, or where the title stands.
 * @param bottom Where the room ends, or KGUI_SYS_ROOM_NONE.
 * @param title  The title; NULL for none.
 * @param body   The body; NULL for none.
 */
void kgui_sys_ask(kgui_sys_t *s, int32_t top, int32_t bottom, const char *title, const char *body);

/**
 * @brief A card's title and its sentence, in the room the card has for them.
 *
 * Under the protagonist when there is one, over Kody's band when he stands on
 * the card, and in the glass's top third when the words are alone.
 *
 * @param s     The frame, with the protagonist already set.
 * @param title The title, up to two lines.
 * @param line  The sentence under it; NULL for none.
 */
void kgui_sys_card(kgui_sys_t *s, const char *title, const char *line);

/**
 * @brief Make the left button of a pair, beside the sheet's answer button.
 *
 * Named "btn_l" and "btn_l_text", hidden, dressed with the kit's action
 * styles so the focus rings reach it. Once per sheet.
 *
 * @param card The card of the sheet.
 * @return The button; NULL when LVGL had no room.
 */
lv_obj_t *kgui_sys_keep_make(const lv_obj_t *card);

/**
 * @brief Dress the sheet's two buttons as a pair: two pills of
 *        KGUI_SYS_PAIR_W with KGUI_SYS_PAIR_GAP between, centred.
 *
 * The left one is "btn_l" and the right one is the sheet's answer button
 * ("btn"). The two words are written in the same face
 * (kgui_card_pair_large()). Grounds and ink are the caller's.
 *
 * @param card  The card of the sheet.
 * @param left  The left word.
 * @param right The right word.
 */
void kgui_sys_pair(const lv_obj_t *card, const char *left, const char *right);

/**
 * @brief Dress the sheet's answer button as the frame's pill, or as the kit's.
 *
 * The button is the kit's (kui_sheet_create()): the pill is its size, place
 * and word. The kit's own size comes back for every other sheet.
 *
 * @param card   The card of the sheet.
 * @param framed true for the frame's pill; false for the kit's button.
 * @param word   What the button says, for the pill's width; NULL keeps it.
 */
void kgui_sys_pill(const lv_obj_t *card, bool framed, const char *word);

/**
 * @brief Stand the frame's answer - the pill or the pair - with its top at
 *        @p top instead of KGUI_SYS_PILL_Y.
 *
 * Called after kgui_sys_pill() or kgui_sys_pair(): the row moves whole, so
 * the focus rings and the touch go with the pills. The next kgui_sys_pill()
 * or kgui_sys_pair(), and the sheet's clear, put it back.
 *
 * @param card The card of the sheet.
 * @param top  The pills' top.
 */
void kgui_sys_pill_at(const lv_obj_t *card, int32_t top);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_SYSSCREEN_H */
