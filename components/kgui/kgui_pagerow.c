/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_pagerow.c
 * @brief What a settings row says it does.
 */
#include "kgui_pagerow.h"

#include "kgui_screens.h"
#include "kui.h"

#define PAGEROW_MARK  "mark"  /**< The name of the arrow, the switch or the tick on its row. */
#define PAGEROW_KNOB  "knob"  /**< The name of the switch's knob. */

int32_t kgui_pagerow_text_end(kgui_pagerow_kind_t kind)
{
    int32_t end = KGUI_PAGEROW_READ_END;

    if ( (KGUI_PAGEROW_OPEN == kind) || (KGUI_PAGEROW_PICK == kind) )
    {
        end = KGUI_PAGEROW_TEXT_END;
    }
    else if ( KGUI_PAGEROW_SWITCH == kind )
    {
        end = KGUI_PAGEROW_SWITCH_END;
    }
    else
    {
        /* Nothing at the right: the words have the row. */
    }
    return end;
}

/**
 * @brief Make a glyph at the right of a row.
 *
 * @param row   The row.
 * @param glyph What it shows.
 * @param col   Its colour.
 * @return The image, or NULL when LVGL had no room.
 */
static lv_obj_t *pagerow_glyph(lv_obj_t *row, const lv_image_dsc_t *glyph, lv_color_t col)
{
    lv_obj_t * const img = lv_image_create(row);

    if ( NULL != img )
    {
        lv_image_set_src(img, glyph);
        lv_obj_set_style_image_recolor(img, col, LV_PART_MAIN);
        lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, LV_PART_MAIN);
        /* Across the glass: a row with no disc begins further in. */
        lv_obj_set_pos(img, KGUI_PAGEROW_MARK_CX - (KGUI_PAGEROW_MARK_PX / 2)
                            - lv_obj_get_style_margin_left(row, LV_PART_MAIN),
                       (KGUI_PAGE_RAIL_ROW_H - KGUI_PAGEROW_MARK_PX) / 2);
    }
    return img;
}

/**
 * @brief Make a switch at the right of a row.
 *
 * @param row The row.
 * @return The switch, or NULL when LVGL had no room.
 */
static lv_obj_t *pagerow_switch(lv_obj_t *row)
{
    lv_obj_t * const track = lv_obj_create(row);

    if ( NULL != track )
    {
        lv_obj_t * const knob = lv_obj_create(track);

        lv_obj_remove_style_all(track);
        lv_obj_set_pos(track, KGUI_PAGEROW_SWITCH_X,
                       (KGUI_PAGE_RAIL_ROW_H - KGUI_PAGEROW_SWITCH_H) / 2);
        lv_obj_set_size(track, KGUI_PAGEROW_SWITCH_W, KGUI_PAGEROW_SWITCH_H);
        lv_obj_set_style_radius(track, KGUI_PAGEROW_SWITCH_H / 2, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(track, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_scrollable(track, false);
        lv_obj_set_clickable(track, false);
        if ( NULL != knob )
        {
            lv_obj_remove_style_all(knob);
            lv_obj_set_name_static(knob, PAGEROW_KNOB);
            lv_obj_set_size(knob, KGUI_PAGEROW_KNOB_PX, KGUI_PAGEROW_KNOB_PX);
            lv_obj_set_style_radius(knob, KGUI_PAGEROW_KNOB_PX / 2, LV_PART_MAIN);
            lv_obj_set_style_bg_color(knob, KUI_COLOR_TEXT_ON_BG, LV_PART_MAIN);
            lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, LV_PART_MAIN);
            lv_obj_set_y(knob, KGUI_PAGEROW_KNOB_PAD);
            lv_obj_set_scrollable(knob, false);
            lv_obj_set_clickable(knob, false);
        }
    }
    return track;
}

/**
 * @brief Cut the words of a row where what stands at its right begins.
 *
 * @param row  The row.
 * @param part "name" or "sub".
 * @param end  Where the words end, across the glass.
 */
static void pagerow_words_end(lv_obj_t const *row, const char *part, int32_t end)
{
    lv_obj_t * const words = lv_obj_find_by_name(row, part);

    if ( NULL != words )
    {
        lv_obj_set_width(words, end - lv_obj_get_style_x(words, LV_PART_MAIN)
                                - lv_obj_get_style_margin_left(row, LV_PART_MAIN));
    }
}

/**
 * @brief Give an object a ground, when it is not the one it has.
 *
 * @param obj The object; NULL does nothing.
 * @param col The colour.
 */
static void pagerow_ground(lv_obj_t *obj, lv_color_t col)
{
    if ( (NULL != obj) && !lv_color_eq(lv_obj_get_style_bg_color(obj, LV_PART_MAIN), col) )
    {
        lv_obj_set_style_bg_color(obj, col, LV_PART_MAIN);
    }
}

/**
 * @brief Turn a row's switch on or off.
 *
 * @param track The switch.
 * @param on    Which way it stands.
 */
static void pagerow_switch_turn(lv_obj_t *track, bool on)
{
    lv_obj_t * const knob = lv_obj_find_by_name(track, PAGEROW_KNOB);
    lv_color_t       col  = KUI_COLOR_REST;
    int32_t          x    = KGUI_PAGEROW_KNOB_PAD;

    if ( on )
    {
        col = KUI_COLOR_ACCENT;
        x   = KGUI_PAGEROW_SWITCH_W - KGUI_PAGEROW_KNOB_PX - KGUI_PAGEROW_KNOB_PAD;
    }
    pagerow_ground(track, col);
    if ( (NULL != knob) && (lv_obj_get_style_x(knob, LV_PART_MAIN) != x) )
    {
        lv_obj_set_x(knob, x);
    }
}

void kgui_pagerow_set(lv_obj_t *row, kgui_pagerow_kind_t kind, bool on)
{
    lv_obj_t   *mark = NULL;
    lv_color_t  disc = KUI_COLOR_TEXT_MUTED;

    if ( NULL == row )
    {
        return;
    }
    mark = lv_obj_find_by_name(row, PAGEROW_MARK);
    if ( (NULL == mark) && (KGUI_PAGEROW_READ != kind) )
    {
        if ( KGUI_PAGEROW_OPEN == kind )
        {
            mark = pagerow_glyph(row, &kui_glyph_chev_r_30, KUI_COLOR_REST);
        }
        else if ( KGUI_PAGEROW_PICK == kind )
        {
            mark = pagerow_glyph(row, &kui_glyph_check_30, KUI_COLOR_ACCENT);
        }
        else
        {
            mark = pagerow_switch(row);
        }
        if ( NULL != mark )
        {
            lv_obj_set_name_static(mark, PAGEROW_MARK);
        }
        pagerow_words_end(row, "name", kgui_pagerow_text_end(kind));
        pagerow_words_end(row, "sub", kgui_pagerow_text_end(kind));
    }
    if ( on )
    {
        disc = KUI_COLOR_ACCENT;
    }
    pagerow_ground(lv_obj_find_by_name(row, "slot"), disc);
    if ( NULL != mark )
    {
        if ( KGUI_PAGEROW_SWITCH == kind )
        {
            pagerow_switch_turn(mark, on);
        }
        else if ( (KGUI_PAGEROW_PICK == kind) && (lv_obj_is_hidden(mark) == on) )
        {
            lv_obj_set_hidden(mark, !on);
        }
        else
        {
            /* The arrow is there whatever the row says. */
        }
    }
}

void kgui_pagerow_long_name(lv_obj_t *row)
{
    lv_obj_t *mark = NULL;

    if ( NULL == row )
    {
        return;
    }
    mark = lv_obj_find_by_name(row, PAGEROW_MARK);
    pagerow_words_end(row, "name", KGUI_PAGEROW_READ_END);
    if ( NULL != mark )
    {
        lv_obj_set_y(mark, KGUI_PAGEROW_MARK_LOW_Y);
    }
}

void kgui_pagerow_action(lv_obj_t *row, lv_color_t ground, lv_color_t ink, bool two)
{
    lv_obj_t * name = NULL;
    lv_obj_t * sub  = NULL;

    if ( NULL == row )
    {
        return;
    }
    name = lv_obj_find_by_name(row, "name");
    sub  = lv_obj_find_by_name(row, "sub");
    lv_obj_set_style_bg_color(row, ground, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(row, ground,
                              (lv_style_selector_t)LV_PART_MAIN
                              | (lv_style_selector_t)LV_STATE_CHECKED);
    if ( NULL != name )
    {
        lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_text_color(name, ink, LV_PART_MAIN);
        if ( two )
        {
            lv_obj_set_y(name, KGUI_PAGEROW_ACTION_Y);
        }
    }
    if ( NULL != sub )
    {
        lv_color_t second = ink;

        /* On the row's own grey the second line is as quiet as a value. */
        if ( lv_color_eq(ground, KUI_COLOR_SURFACE) )
        {
            second = KUI_COLOR_TEXT_MUTED;
        }
        lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_text_color(sub, second, LV_PART_MAIN);
    }
}
