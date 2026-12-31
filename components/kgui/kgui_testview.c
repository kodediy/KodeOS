/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_testview.c
 * @brief The Self-test's glass while it runs (kgui_testview.h).
 */
#include "kgui_testview.h"

#include "kbsp_board.h"
#include "kgui_backbar.h"
#include "kgui_icon.h"
#include "kgui_screens.h"
#include "kgui_sysscreen.h"
#include "kui.h"

#define VIEW_TITLE     "Self-test"  /**< What every face says at the top. */
#define VIEW_NAME_Y    392          /**< The top of the check's name, under Kody's wheel. */
#define VIEW_COUNT_Y   434          /**< ...and of where the run is. */
#define VIEW_DISC      72           /**< The disc of a button or of the light. */
#define VIEW_ART_Y     108          /**< The middle of the disc, down: clear of the title. */
#define VIEW_PILE_X    130          /**< The battery's left. */
#define VIEW_PILE_Y    72           /**< ...its top. */
#define VIEW_PILE_W    142          /**< ...its width, without the terminal. */
#define VIEW_PILE_H    80           /**< ...and its height. */
#define VIEW_NUB_X     275          /**< The terminal's left. */
#define VIEW_NUB_Y     99           /**< ...its top. */
#define VIEW_NUB_W     8            /**< ...its width. */
#define VIEW_NUB_H     26           /**< ...and its height. */
#define VIEW_LEVEL_AT  5            /**< Where the fill stands inside the battery's line. */
#define VIEW_LEVEL_W   48           /**< The fill, some two fifths of the battery. */
#define VIEW_LEVEL_H   56           /**< ...its height. */
#define VIEW_LEVEL_R   11           /**< ...and its corners. */
#define VIEW_RING      80           /**< The circle to touch. */
#define VIEW_RING_LINE 6            /**< ...its line. */
#define VIEW_DOT       28           /**< ...and the dot in its middle. */
#define VIEW_WORDS_Y   312          /**< The top of its words; lower when the circle stands there. */
#define VIEW_WORDS_GAP 15           /**< From the circle to its words when it does. */
#define VIEW_LINE_STEP 63           /**< From the top of its words to the line under them. */
#define VIEW_PART_NUB   0           /**< The frame's own terminal, among the battery's children. */
#define VIEW_PART_LEVEL 1           /**< ...and its fill. */

/** @brief The view's objects. */
typedef struct {
    kgui_testview_tap_t on_tap; /**< Told of every tap. */
    lv_obj_t  *wheel_bar;       /**< On the loading screen: the title. */
    lv_obj_t  *name;            /**< ...the check in flight. */
    lv_obj_t  *count;           /**< ...and where the run is. */
    lv_obj_t  *screen;          /**< The screen of the cards. */
    lv_obj_t  *sheet;           /**< The card on it. */
    lv_obj_t  *actions;         /**< The row of its buttons. */
    lv_obj_t  *right;           /**< The right button, or the only one. */
    lv_obj_t  *left;            /**< The left one. */
    lv_obj_t  *nub;             /**< The battery's terminal. */
    lv_obj_t  *ring;            /**< The circle to touch. */
    lv_obj_t  *words;           /**< Its words. */
    lv_obj_t  *under;           /**< ...and the line under them. */
    kgui_sys_t sys;             /**< The card's frame. */
    bool       made;            /**< Every object stands. */
} view_t;

/** The one view there is. */
static view_t s_view;

/** @brief A tap on the title: back. */
static void on_bar_clicked(lv_event_t *e)
{
    (void)e;
    s_view.on_tap(KGUI_TESTTAP_BACK);
}

/** @brief A tap on the left button. */
static void on_left_clicked(lv_event_t *e)
{
    (void)e;
    s_view.on_tap(KGUI_TESTTAP_LEFT);
}

/** @brief A tap on the right button, or on the only one. */
static void on_right_clicked(lv_event_t *e)
{
    (void)e;
    s_view.on_tap(KGUI_TESTTAP_RIGHT);
}

/**
 * @brief Make a line of words, centred across the glass.
 *
 * @param parent Where it goes.
 * @param font   Its face.
 * @param ink    Its colour.
 * @param y      Its top.
 * @return The label, or NULL.
 */
static lv_obj_t *view_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t ink, int32_t y)
{
    lv_obj_t * const label = lv_label_create(parent);

    if ( NULL != label )
    {
        lv_obj_set_pos(label, 0, y);
        lv_obj_set_width(label, (int32_t)KBSP_LCD_H_RES);
        lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
        lv_obj_set_style_text_color(label, ink, LV_PART_MAIN);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_label_set_text(label, "");
    }
    return label;
}

/**
 * @brief Take what the wheel wears during a run on or off the glass.
 *
 * @param on true to show it, and the screen's own line goes; false for the
 *           screen as every other test finds it.
 */
static void view_wheel(bool on)
{
    lv_obj_t * const line = lv_obj_find_by_name(kgui_screen_loading, "loading_label");

    lv_obj_set_hidden(s_view.wheel_bar, !on);
    lv_obj_set_hidden(s_view.name, !on);
    lv_obj_set_hidden(s_view.count, !on);
    if ( NULL != line )
    {
        lv_obj_set_hidden(line, on);
    }
}

/**
 * @brief Dress the frame's battery as the view's: larger, its terminal
 *        outside it, and two fifths full.
 *
 * @param v    The view, its frame made.
 * @param card Where the frame stands.
 * @return true when the terminal stands.
 */
static bool view_pile_make(view_t *v, lv_obj_t *card)
{
    lv_obj_t * const own   = lv_obj_get_child(v->sys.pile, VIEW_PART_NUB);
    lv_obj_t * const level = lv_obj_get_child(v->sys.pile, VIEW_PART_LEVEL);

    v->nub = kgui_plain(card, VIEW_NUB_X, VIEW_NUB_Y, VIEW_NUB_W, VIEW_NUB_H);
    if ( NULL != v->nub )
    {
        lv_obj_set_style_radius(v->nub, VIEW_NUB_W / 2, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(v->nub, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_hidden(v->nub, true);
    }
    lv_obj_set_pos(v->sys.pile, VIEW_PILE_X, VIEW_PILE_Y);
    lv_obj_set_size(v->sys.pile, VIEW_PILE_W, VIEW_PILE_H);
    if ( NULL != own )
    {
        lv_obj_set_hidden(own, true);
    }
    if ( NULL != level )
    {
        lv_obj_set_pos(level, VIEW_LEVEL_AT, VIEW_LEVEL_AT);
        lv_obj_set_size(level, VIEW_LEVEL_W, VIEW_LEVEL_H);
        lv_obj_set_style_radius(level, VIEW_LEVEL_R, LV_PART_MAIN);
    }
    return NULL != v->nub;
}

/**
 * @brief Make the title over the cards: nothing passes under it, so it has no
 *        ground and no fade.
 *
 * @param screen The screen of the cards.
 * @return true when it stands.
 */
static bool view_bar_make(lv_obj_t *screen)
{
    lv_obj_t * const bar = kgui_backbar_make(screen, &on_bar_clicked);

    if ( NULL != bar )
    {
        lv_obj_set_style_bg_opa(bar, LV_OPA_TRANSP, LV_PART_MAIN);
        kgui_backbar_set(bar, VIEW_TITLE);
    }
    return NULL != bar;
}

/**
 * @brief Make the circle and its words.
 *
 * @param v The view.
 * @return true when they stand.
 */
static bool view_ring_make(view_t *v)
{
    lv_obj_t *dot = NULL;

    v->ring = kgui_plain(v->screen, 0, 0, VIEW_RING, VIEW_RING);
    if ( NULL != v->ring )
    {
        int32_t const in = ((VIEW_RING - VIEW_DOT) / 2) - VIEW_RING_LINE;

        lv_obj_set_style_radius(v->ring, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_border_width(v->ring, VIEW_RING_LINE, LV_PART_MAIN);
        lv_obj_set_style_border_color(v->ring, KUI_COLOR_ACTION, LV_PART_MAIN);
        lv_obj_set_style_border_opa(v->ring, LV_OPA_COVER, LV_PART_MAIN);
        dot = kgui_plain(v->ring, in, in, VIEW_DOT, VIEW_DOT);
    }
    if ( NULL != dot )
    {
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_bg_color(dot, KUI_COLOR_ACTION, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, LV_PART_MAIN);
    }
    v->words = view_label(v->screen, &kui_font_display_40, KUI_COLOR_TEXT_ON_BG, VIEW_WORDS_Y);
    v->under = view_label(v->screen, &kui_font_body, KUI_COLOR_TEXT_MUTED, VIEW_WORDS_Y + VIEW_LINE_STEP);
    return (NULL != dot) && (NULL != v->words) && (NULL != v->under);
}

/**
 * @brief Make the screen of the cards: the kit's sheet with the system
 *        card's frame on it, the two buttons, and the title over them.
 *
 * @param v The view.
 * @return true when it stands.
 */
static bool view_cards_make(view_t *v)
{
    bool made = false;

    v->screen = lv_obj_create(NULL);
    if ( NULL != v->screen )
    {
        lv_obj_add_style(v->screen, &kui_style_screen, 0);
        lv_obj_set_scrollable(v->screen, false);
        v->sheet = kui_sheet_create(v->screen);
    }
    if ( NULL != v->sheet )
    {
        static const char *const KIT[] = { "handle", "hdr_disc" };
        lv_obj_t * const card = lv_obj_find_by_name(v->sheet, "card");

        lv_obj_set_scrollable(v->sheet, false);
        for ( uint8_t i = 0U; (uint8_t)(sizeof(KIT) / sizeof(KIT[0])) > i; ++i )
        {
            lv_obj_t * const part = lv_obj_find_by_name(v->sheet, KIT[i]);

            if ( NULL != part )
            {
                lv_obj_set_hidden(part, true);
            }
        }
        if ( NULL != card )
        {
            lv_obj_set_scrollable(card, false);
        }
        v->actions = lv_obj_find_by_name(v->sheet, "actions");
        v->right   = lv_obj_find_by_name(v->sheet, "btn");
        v->left    = kgui_sys_keep_make(v->sheet);
        made = (NULL != v->actions) && (NULL != v->right) && (NULL != v->left)
               && kgui_sys_create(&v->sys, card) && view_pile_make(v, card)
               && view_ring_make(v) && view_bar_make(v->screen);
    }
    if ( made )
    {
        lv_obj_set_scroll_on_focus(v->right, false);
        lv_obj_set_scroll_on_focus(v->left, false);
        (void)lv_obj_add_event_cb(v->right, &on_right_clicked, LV_EVENT_CLICKED, NULL);
        (void)lv_obj_add_event_cb(v->left, &on_left_clicked, LV_EVENT_CLICKED, NULL);
    }
    return made;
}

bool kgui_testview_make(kgui_testview_tap_t on_tap)
{
    view_t * const v = &s_view;

    v->on_tap = on_tap;
    if ( !v->made && (NULL == v->screen) && (NULL != kgui_screen_loading) && (NULL != on_tap) )
    {
        v->wheel_bar = kgui_backbar_make(kgui_screen_loading, &on_bar_clicked);
        v->name      = view_label(kgui_screen_loading, &kui_font_title, KUI_COLOR_TEXT_ON_BG, VIEW_NAME_Y);
        v->count     = view_label(kgui_screen_loading, &kui_font_body, KUI_COLOR_TEXT_MUTED, VIEW_COUNT_Y);
        if ( (NULL != v->wheel_bar) && (NULL != v->name) && (NULL != v->count) )
        {
            kgui_backbar_set(v->wheel_bar, VIEW_TITLE);
            view_wheel(false);
            v->made = view_cards_make(v);
        }
    }
    return v->made;
}

void kgui_testview_running(const char *name, const char *count)
{
    if ( s_view.made )
    {
        view_wheel(true);
        lv_label_set_text(s_view.name, name);
        lv_label_set_text(s_view.count, count);
        if ( lv_screen_active() != kgui_screen_loading )
        {
            lv_screen_load(kgui_screen_loading);
        }
    }
}

/**
 * @brief The colour a card's drawing is in.
 *
 * @param ink Which.
 * @return The kit's colour.
 */
static lv_color_t view_ink(kgui_testink_t ink)
{
    lv_color_t colour = KUI_COLOR_TEXT_ON_BG;

    if ( KGUI_TESTINK_RED == ink )
    {
        colour = KUI_COLOR_DANGER;
    }
    else if ( KGUI_TESTINK_GREEN == ink )
    {
        colour = KUI_COLOR_OK;
    }
    else if ( KGUI_TESTINK_BLUE == ink )
    {
        colour = KUI_COLOR_ACCENT;
    }
    else if ( KGUI_TESTINK_CHARGE == ink )
    {
        colour = KUI_COLOR_CHARGE;
    }
    else
    {
        /* The ink of the words. */
    }
    return colour;
}

/**
 * @brief Put a card's drawing at its top.
 *
 * The frame's own blank disc and battery, dressed for the step: this frame is
 * the view's, and no other card sees it.
 *
 * @param v    The view.
 * @param card The card.
 */
static void view_art(view_t *v, const kgui_testcard_t *card)
{
    lv_color_t const ink = view_ink(card->ink);

    lv_obj_set_hidden(v->nub, KGUI_TESTART_PILE != card->art);
    if ( KGUI_TESTART_DISC == card->art )
    {
        kgui_sys_app(&v->sys, NULL);
        lv_obj_set_hidden(v->sys.blank_img, true);
        lv_obj_set_pos(v->sys.blank, KGUI_SYS_CENTRE_X - (VIEW_DISC / 2), VIEW_ART_Y - (VIEW_DISC / 2));
        lv_obj_set_size(v->sys.blank, VIEW_DISC, VIEW_DISC);
        lv_obj_set_style_bg_color(v->sys.blank, ink, LV_PART_MAIN);
    }
    else if ( KGUI_TESTART_PILE == card->art )
    {
        lv_obj_t * const level = lv_obj_get_child(v->sys.pile, VIEW_PART_LEVEL);

        kgui_sys_pile(&v->sys);
        lv_obj_set_style_border_color(v->sys.pile, ink, LV_PART_MAIN);
        lv_obj_set_style_bg_color(v->nub, ink, LV_PART_MAIN);
        if ( NULL != level )
        {
            lv_obj_set_style_bg_color(level, ink, LV_PART_MAIN);
        }
    }
    else
    {
        /* The words alone. */
    }
}

/**
 * @brief Give a button its colours.
 *
 * @param btn    The button.
 * @param text   The name of its label.
 * @param ground What it is filled with.
 */
static void view_button(lv_obj_t *btn, const char *text, lv_color_t ground)
{
    lv_obj_t * const word = lv_obj_find_by_name(btn, text);

    lv_obj_set_style_bg_color(btn, ground, LV_PART_MAIN);
    lv_obj_set_hidden(btn, false);
    if ( NULL != word )
    {
        lv_obj_set_style_text_color(word, KUI_COLOR_TEXT, LV_PART_MAIN);
    }
}

/**
 * @brief Show the screen of the cards with a card on it, or with the circle.
 *
 * @param v    The view.
 * @param ring true for the circle.
 */
static void view_cards_show(view_t *v, bool ring)
{
    lv_obj_set_hidden(v->sheet, ring);
    lv_obj_set_hidden(v->ring, !ring);
    lv_obj_set_hidden(v->words, !ring);
    lv_obj_set_hidden(v->under, !ring);
    if ( lv_screen_active() != v->screen )
    {
        lv_screen_load(v->screen);
    }
}

void kgui_testview_card(const kgui_testcard_t *card)
{
    view_t * const v = &s_view;

    if ( v->made )
    {
        kgui_sys_clear(&v->sys);
        view_art(v, card);
        kgui_sys_card(&v->sys, card->title, card->line);
        lv_obj_set_hidden(v->actions, NULL == card->right);
        if ( (NULL != card->left) && (NULL != card->right) )
        {
            kgui_sys_pair(v->sheet, card->left, card->right);
            view_button(v->left, "btn_l_text", KUI_COLOR_TEXT_ON_BG);
            view_button(v->right, "btn_text", KUI_COLOR_ACTION);
        }
        else if ( NULL != card->right )
        {
            kgui_sys_pill(v->sheet, true, card->right);
            view_button(v->right, "btn_text", KUI_COLOR_ACTION);
        }
        else
        {
            /* The board answers this step by itself. */
        }
        view_cards_show(v, false);
    }
}

void kgui_testview_target(int32_t x, int32_t y, const kgui_testcard_t *card)
{
    view_t * const v = &s_view;

    if ( v->made )
    {
        int32_t top = y + (VIEW_RING / 2) + VIEW_WORDS_GAP;

        if ( VIEW_WORDS_Y > top )
        {
            top = VIEW_WORDS_Y;
        }
        lv_obj_set_pos(v->ring, x - (VIEW_RING / 2), y - (VIEW_RING / 2));
        lv_obj_set_y(v->words, top);
        lv_obj_set_y(v->under, top + VIEW_LINE_STEP);
        lv_label_set_text(v->words, card->title);
        lv_label_set_text(v->under, card->line);
        view_cards_show(v, true);
    }
}

void kgui_testview_leave(void)
{
    if ( s_view.made )
    {
        view_wheel(false);
    }
}
