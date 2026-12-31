/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_clockset.c
 * @brief The page that sets the time and the date (kgui_clockset.h): its objects and its layout.
 */
#include "kgui_clockset.h"

#include <stdio.h>
#include <string.h>

#include "kbsp_board.h"
#include "kui.h"
#include "kgui_setrow.h"

#define CLOCKSET_PARTS     5U    /**< The parts of a reading, the first controls. */
#define CLOCKSET_PART_R    28    /**< The corner of the capsule under the part picked. */
#define CLOCKSET_TIME_Y    72    /**< The hour's and the minute's top. */
#define CLOCKSET_TIME_W    128   /**< Their width. */
#define CLOCKSET_TIME_H    92    /**< Their height. */
#define CLOCKSET_DATE_Y    172   /**< The date's top. */
#define CLOCKSET_DATE_H    60    /**< Its height. */
#define CLOCKSET_COLON_DY  (-1)  /**< How far off the middle of the hour the colon's line stands. */
#define CLOCKSET_STEP_Y    248   /**< The top of less and more. */
#define CLOCKSET_SAVE_Y    340   /**< Save's top. */
#define CLOCKSET_BTN_W     173   /**< The width of less, more and Save. */
#define CLOCKSET_BTN_H     72    /**< Their height. */
#define CLOCKSET_LESS_X    24    /**< The left of less. */
#define CLOCKSET_MORE_X    213   /**< The left of more. */
#define CLOCKSET_WORD_MAX  16U   /**< Room for a part: any number, and its end. */

/** @brief Where a control stands and what it is written in. */
typedef struct {
    int32_t          x;     /**< Its left. */
    int32_t          y;     /**< Its top. */
    int32_t          w;     /**< Its width. */
    int32_t          h;     /**< Its height. */
    const lv_font_t *font;  /**< Its face. */
    const char      *word;  /**< Its word; "" for a part, which kgui_clockset_show() writes. */
} ClocksetPlace;

/** @brief The controls, as kgui_clockset_ctl_t numbers them. */
static const ClocksetPlace PLACES[KGUI_CLOCKSET_COUNT] = {
    [KGUI_CLOCKSET_HOUR]   = { 62,  CLOCKSET_TIME_Y, CLOCKSET_TIME_W, CLOCKSET_TIME_H, &kui_font_code_80, "" },
    [KGUI_CLOCKSET_MINUTE] = { 220, CLOCKSET_TIME_Y, CLOCKSET_TIME_W, CLOCKSET_TIME_H, &kui_font_code_80, "" },
    [KGUI_CLOCKSET_DAY]    = { 52,  CLOCKSET_DATE_Y, 78,  CLOCKSET_DATE_H, &kui_font_display_40, "" },
    [KGUI_CLOCKSET_MONTH]  = { 140, CLOCKSET_DATE_Y, 100, CLOCKSET_DATE_H, &kui_font_display_40, "" },
    [KGUI_CLOCKSET_YEAR]   = { 250, CLOCKSET_DATE_Y, 118, CLOCKSET_DATE_H, &kui_font_display_40, "" },
    [KGUI_CLOCKSET_LESS]   = { CLOCKSET_LESS_X, CLOCKSET_STEP_Y, CLOCKSET_BTN_W, CLOCKSET_BTN_H, &kui_font_display_40, "-" },
    [KGUI_CLOCKSET_MORE]   = { CLOCKSET_MORE_X, CLOCKSET_STEP_Y, CLOCKSET_BTN_W, CLOCKSET_BTN_H, &kui_font_display_40, "+" },
    [KGUI_CLOCKSET_SAVE]   = { ((int32_t)KBSP_LCD_H_RES - CLOCKSET_BTN_W) / 2, CLOCKSET_SAVE_Y,
                               CLOCKSET_BTN_W, CLOCKSET_BTN_H, &kui_font_display_40, "Save" },
};

/** @brief The controls by their place, so that a place in an array names one. */
static const kgui_clockset_ctl_t CTLS[KGUI_CLOCKSET_COUNT] = {
    KGUI_CLOCKSET_HOUR, KGUI_CLOCKSET_MINUTE, KGUI_CLOCKSET_DAY, KGUI_CLOCKSET_MONTH,
    KGUI_CLOCKSET_YEAR, KGUI_CLOCKSET_LESS, KGUI_CLOCKSET_MORE, KGUI_CLOCKSET_SAVE,
};

_Static_assert(((unsigned)KGUI_CLOCKSET_HOUR == (unsigned)KGUI_CLOCK_HOUR)
               && ((unsigned)KGUI_CLOCKSET_MINUTE == (unsigned)KGUI_CLOCK_MINUTE)
               && ((unsigned)KGUI_CLOCKSET_DAY == (unsigned)KGUI_CLOCK_DAY)
               && ((unsigned)KGUI_CLOCKSET_MONTH == (unsigned)KGUI_CLOCK_MONTH)
               && ((unsigned)KGUI_CLOCKSET_YEAR == (unsigned)KGUI_CLOCK_YEAR)
               && ((unsigned)KGUI_CLOCKSET_LESS == CLOCKSET_PARTS),
               "the parts are numbered as the clock numbers them");

/** @brief The page's objects; all NULL while it is not up. */
static struct {
    lv_obj_t            *root;                       /**< The page. */
    lv_obj_t            *ctl[KGUI_CLOCKSET_COUNT];   /**< Its controls. */
    lv_obj_t            *word[KGUI_CLOCKSET_COUNT];  /**< The label of each. */
    kgui_clockset_tap_fn tap;                        /**< What a finger calls. */
    bool                 held;                       /**< The finger down has repeated: its lift is no click. */
} s_set;

/**
 * @brief What LVGL tells a control: a press, a repeat or a click.
 *
 * @param e The event; its target is one of the controls.
 */
static void clockset_event(lv_event_t *e)
{
    lv_obj_t const *const target = lv_event_get_target_obj(e);
    lv_event_code_t const code   = lv_event_get_code(e);
    size_t                i      = 0U;

    while ( ((size_t)KGUI_CLOCKSET_COUNT > i) && (s_set.ctl[i] != target) )
    {
        ++i;
    }
    if ( ((size_t)KGUI_CLOCKSET_COUNT <= i) || (NULL == s_set.tap) )
    {
        return;
    }
    if ( LV_EVENT_PRESSED == code )
    {
        s_set.held = false;
    }
    else if ( LV_EVENT_CLICKED == code )
    {
        if ( !s_set.held )
        {
            s_set.tap(CTLS[i], false);
        }
    }
    else if ( ((LV_EVENT_LONG_PRESSED == code) || (LV_EVENT_LONG_PRESSED_REPEAT == code))
              && ((KGUI_CLOCKSET_LESS == CTLS[i]) || (KGUI_CLOCKSET_MORE == CTLS[i])) )
    {
        s_set.held = true;
        s_set.tap(CTLS[i], true);
    }
    else
    {
        /* Nothing else means anything here. */
    }
}

/**
 * @brief A label in the middle of an object.
 *
 * @param parent The object.
 * @param font   Its face.
 * @param color  Its colour.
 * @param word   Its word, a literal.
 * @return The label, or NULL when LVGL had no room.
 */
static lv_obj_t *clockset_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color,
                                const char *word)
{
    lv_obj_t *const lbl = lv_label_create(parent);

    if ( NULL != lbl )
    {
        lv_obj_set_style_text_font(lbl, font, 0);
        lv_obj_set_style_text_color(lbl, color, 0);
        lv_label_set_text_static(lbl, word);
        lv_obj_center(lbl);
    }
    return lbl;
}

/**
 * @brief One control: its capsule and its word.
 *
 * @param i Its place in PLACES.
 * @return true when it stands.
 */
static bool clockset_control(size_t i)
{
    ClocksetPlace const *const p   = &PLACES[i];
    lv_obj_t *const            obj = lv_obj_create(s_set.root);
    lv_color_t                 ink = KUI_COLOR_TEXT_ON_BG;

    if ( NULL != obj )
    {
        lv_obj_remove_style_all(obj);
        lv_obj_set_pos(obj, p->x, p->y);
        lv_obj_set_size(obj, p->w, p->h);
        lv_obj_set_scrollable(obj, false);
        lv_obj_set_scroll_on_focus(obj, false);
        lv_obj_set_clickable(obj, true);
        if ( (size_t)CLOCKSET_PARTS > i )
        {
            lv_obj_set_style_radius(obj, CLOCKSET_PART_R, 0);
            lv_obj_set_style_bg_color(obj, KUI_COLOR_TEXT_ON_BG, 0);
        }
        else if ( KGUI_CLOCKSET_SAVE == CTLS[i] )
        {
            lv_obj_add_style(obj, &kui_style_pill, 0);
            lv_obj_add_style(obj, &kui_style_action_pressed, LV_STATE_PRESSED);
            lv_obj_set_style_bg_color(obj, KUI_COLOR_ACTION, 0);
            ink = KUI_COLOR_ON_ACCENT;
        }
        else
        {
            lv_obj_add_style(obj, &kui_style_pill, 0);
            lv_obj_set_style_bg_color(obj, KUI_COLOR_SURFACE, 0);
            lv_obj_set_style_bg_color(obj, KUI_COLOR_REST, LV_STATE_PRESSED);
        }
        (void)lv_obj_add_event_cb(obj, &clockset_event, LV_EVENT_ALL, NULL);
        s_set.ctl[i]  = obj;
        s_set.word[i] = clockset_label(obj, p->font, ink, p->word);
    }
    return (NULL != obj) && (NULL != s_set.word[i]);
}

/**
 * @brief Make the page on a card.
 *
 * @param card The card.
 * @return true when all of it stands; false leaves what was made for the
 *         caller to delete.
 */
static bool clockset_build(lv_obj_t *card)
{
    bool ok;

    s_set.root = lv_obj_create(card);
    ok         = (NULL != s_set.root);
    if ( ok )
    {
        lv_obj_t *colon;

        lv_obj_remove_style_all(s_set.root);
        lv_obj_set_ignore_layout(s_set.root, true);
        lv_obj_set_pos(s_set.root, 0, 0);
        lv_obj_set_size(s_set.root, (int32_t)KBSP_LCD_H_RES, (int32_t)KBSP_LCD_V_RES);
        lv_obj_set_clickable(s_set.root, false);
        lv_obj_set_scrollable(s_set.root, false);
        colon = clockset_label(s_set.root, &kui_font_display_40, KUI_COLOR_TEXT_MUTED, ":");
        ok    = (NULL != colon);
        if ( ok )
        {
            int32_t const line = lv_font_get_line_height(&kui_font_display_40);

            lv_obj_align(colon, LV_ALIGN_TOP_MID, 0,
                         CLOCKSET_TIME_Y + ((CLOCKSET_TIME_H - line) / 2) + CLOCKSET_COLON_DY);
        }
    }
    for ( size_t i = 0U; ((size_t)KGUI_CLOCKSET_COUNT > i) && ok; ++i )
    {
        ok = clockset_control(i);
    }
    return ok;
}

bool kgui_clockset_open(lv_obj_t *card, kgui_clockset_tap_fn tap)
{
    bool ok = (NULL != s_set.root);

    if ( (!ok) && (NULL != card) )
    {
        ok = clockset_build(card);
        if ( !ok )
        {
            kgui_clockset_close();
        }
    }
    s_set.tap = tap;
    return ok;
}

void kgui_clockset_close(void)
{
    if ( NULL != s_set.root )
    {
        lv_obj_delete(s_set.root);
    }
    (void)memset(&s_set, 0, sizeof(s_set));
}

bool kgui_clockset_is_open(void)
{
    return NULL != s_set.root;
}

void kgui_clockset_show(struct tm const *t, kgui_clock_field_t picked)
{
    char words[CLOCKSET_PARTS][CLOCKSET_WORD_MAX];

    if ( (NULL == s_set.root) || (NULL == t) )
    {
        return;
    }
    (void)snprintf(words[KGUI_CLOCKSET_HOUR], CLOCKSET_WORD_MAX, "%02d", t->tm_hour);
    (void)snprintf(words[KGUI_CLOCKSET_MINUTE], CLOCKSET_WORD_MAX, "%02d", t->tm_min);
    (void)snprintf(words[KGUI_CLOCKSET_DAY], CLOCKSET_WORD_MAX, "%d", t->tm_mday);
    (void)snprintf(words[KGUI_CLOCKSET_MONTH], CLOCKSET_WORD_MAX, "%s",
                   kgui_setrow_month((int32_t)t->tm_mon));
    (void)snprintf(words[KGUI_CLOCKSET_YEAR], CLOCKSET_WORD_MAX, "%d",
                   t->tm_year + KGUI_CLOCK_TM_YEAR0);
    for ( size_t i = 0U; (size_t)CLOCKSET_PARTS > i; ++i )
    {
        lv_opa_t   opa = LV_OPA_TRANSP;
        lv_color_t ink = KUI_COLOR_TEXT_ON_BG;

        if ( (size_t)picked == i )
        {
            opa = LV_OPA_COVER;
            ink = KUI_COLOR_TEXT;
        }
        lv_obj_set_style_bg_opa(s_set.ctl[i], opa, 0);
        lv_obj_set_style_text_color(s_set.word[i], ink, 0);
        lv_label_set_text(s_set.word[i], words[i]);
    }
}
