/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_sysscreen.c
 * @brief The system screen's frame (kgui_sysscreen.h); adapts kshell's kshell_sysui.c.
 */
#include "kgui_sysscreen.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "kbsp_board.h"
#include "kgui_lvgl.h"
#include "kui.h"
#include "kui_glyphs.h"
#include "kui_pack.h"

_Static_assert(KGUI_SYS_BAND_W == (int32_t)KUI_PACK_CARD_W, "the band is the pack's card canvas, across");
_Static_assert(KGUI_SYS_BAND_H == (int32_t)KUI_PACK_CARD_H, "the band is the pack's card canvas, down");
_Static_assert((KGUI_SYS_BAND_Y >= 0) && ((KGUI_SYS_BAND_Y + KGUI_SYS_BAND_H) <= KGUI_SYS_GLASS_H),
               "the band stands inside the glass");
_Static_assert((KGUI_SYS_BAND_PILL_Y + KGUI_SYS_PILL_H + KGUI_SYS_PILL_RING) <= KGUI_SYS_BAND_Y,
               "the pill, its focus ring included, stands above the band");
_Static_assert(KGUI_SYS_BAND_ROOM_TOP < KGUI_SYS_BAND_PILL_Y, "a card with a band has room for its words");

#define SYS_LINE_COUNT       3U    /**< Lines of detail a card has room for. */
#define SYS_PILL_X           (((int32_t)KBSP_LCD_H_RES - KGUI_SYS_PILL_ROW_W) / 2) /**< Where the pill's row stands across. */
#define SYS_GLYPH_FULL       256U  /**< LVGL's scale of an image as it is: 1/256ths. */
#define SYS_FIGURE_DIGITS    4U    /**< Room for the figure's digits and its terminator. */
#define SYS_NAME_DOTS_MAX    1U    /**< A name takes one line: the rest is dotted. */

/**
 * @brief A label of the frame: centred in the text column, hidden and empty.
 *
 * @param parent Where it stands.
 * @param font   Its face.
 * @param ink    Its colour.
 * @param y      Its top.
 * @return The label; NULL when LVGL had no room.
 */
static lv_obj_t *sys_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t ink, int32_t y)
{
    lv_obj_t * const l = lv_label_create(parent);

    if ( NULL != l )
    {
        lv_obj_set_pos(l, KGUI_SYS_TEXT_X, y);
        lv_obj_set_width(l, KGUI_SYS_TEXT_W);
        lv_obj_set_style_text_font(l, font, LV_PART_MAIN);
        lv_obj_set_style_text_color(l, ink, LV_PART_MAIN);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_clickable(l, false);
        lv_label_set_text_static(l, "");
        lv_obj_set_hidden(l, true);
    }
    return l;
}

/**
 * @brief The top of a label whose first line stands on a baseline.
 *
 * @param font The label's face.
 * @param base The baseline.
 * @return The label's top.
 */
static int32_t sys_top(const lv_font_t *font, int32_t base)
{
    return base - ((int32_t)lv_font_get_line_height(font) - font->base_line);
}

/**
 * @brief Write a label, or take it off the glass.
 *
 * @param l    The label.
 * @param text What it says; NULL or "" hides it.
 */
static void sys_say(lv_obj_t *l, const char *text)
{
    if ( NULL != l )
    {
        if ( (NULL == text) || ('\0' == text[0]) )
        {
            lv_label_set_text_static(l, "");
            lv_obj_set_hidden(l, true);
        }
        else
        {
            if ( 0 != strcmp(lv_label_get_text(l), text) )
            {
                lv_label_set_text(l, text);
            }
            lv_obj_set_hidden(l, false);
        }
    }
}

/**
 * @brief Put the name and the detail back in the text column: kgui_sys_ask()
 *        gives them their own.
 *
 * @param s The frame.
 */
static void sys_column_back(kgui_sys_t *s)
{
    lv_obj_set_x(s->name, KGUI_SYS_TEXT_X);
    lv_obj_set_width(s->name, KGUI_SYS_TEXT_W);
    lv_obj_set_x(s->detail, KGUI_SYS_TEXT_X);
    lv_obj_set_width(s->detail, KGUI_SYS_TEXT_W);
    lv_obj_set_height(s->detail, (int32_t)SYS_LINE_COUNT * (int32_t)lv_font_get_line_height(&kui_font_body));
    lv_obj_set_style_text_line_space(s->detail, 0, LV_PART_MAIN);
}

/**
 * @brief Write the lines under a title, in their own column and leading.
 *
 * @param s    The frame.
 * @param x    The column's left.
 * @param w    ...and its width.
 * @param y    The top of the first line.
 * @param lead Between two lines, over the face's own height.
 * @param text What they say; NULL for none.
 */
static void sys_lines(kgui_sys_t *s, int32_t x, int32_t w, int32_t y, int32_t lead, const char *text)
{
    int32_t const line = (int32_t)lv_font_get_line_height(&kui_font_body);

    lv_obj_set_pos(s->detail, x, y);
    lv_obj_set_size(s->detail, w, ((int32_t)SYS_LINE_COUNT * (line + lead)) - lead);
    lv_obj_set_style_text_line_space(s->detail, lead, LV_PART_MAIN);
    sys_say(s->detail, text);
}

/**
 * @brief Whether a protagonist stands at the top of the card: an app, a glyph
 *        or the battery.
 *
 * @param s The frame.
 * @return true when one is shown.
 */
static bool sys_has_prot(const kgui_sys_t *s)
{
    return !lv_obj_is_hidden(s->icon.disc) || !lv_obj_is_hidden(s->blank)
           || !lv_obj_is_hidden(s->glyph) || !lv_obj_is_hidden(s->pile);
}

/**
 * @brief Take the protagonist off the glass.
 *
 * @param s The frame.
 */
static void sys_prot_off(kgui_sys_t *s)
{
    lv_obj_set_hidden(s->icon.disc, true);
    lv_obj_set_hidden(s->blank, true);
    lv_obj_set_hidden(s->glyph, true);
    lv_obj_set_hidden(s->pile, true);
    lv_obj_set_hidden(s->code, true);
    lv_obj_set_hidden(s->band, true);
}

/**
 * @brief Make the red battery: a body with the sliver left, and its terminal
 *        beside it, outside the body's line.
 *
 * @param card Where it stands.
 * @return The box of the two; NULL when LVGL had no room.
 */
static lv_obj_t *sys_pile_make(lv_obj_t *card)
{
    lv_obj_t * const pile = kgui_plain(card, KGUI_SYS_CENTRE_X - KGUI_SYS_PILE_LEFT,
                                       KGUI_SYS_PROT_Y - (KGUI_SYS_PILE_H / 2),
                                       KGUI_SYS_PILE_ALL_W, KGUI_SYS_PILE_H);

    if ( NULL != pile )
    {
        lv_obj_t * const body = kgui_plain(pile, 0, 0, KGUI_SYS_PILE_W, KGUI_SYS_PILE_H);
        lv_obj_t * const nub  = kgui_plain(pile, KGUI_SYS_PILE_W + KGUI_SYS_PILE_NUB_GAP,
                                           (KGUI_SYS_PILE_H - KGUI_SYS_PILE_NUB_H) / 2,
                                           KGUI_SYS_PILE_NUB_W, KGUI_SYS_PILE_NUB_H);

        if ( NULL != body )
        {
            lv_obj_t * const level = kgui_plain(body, KGUI_SYS_PILE_LEVEL_AT, KGUI_SYS_PILE_LEVEL_AT,
                                                KGUI_SYS_PILE_LEVEL_W, KGUI_SYS_PILE_LEVEL_H);

            lv_obj_set_style_radius(body, KGUI_SYS_PILE_R, LV_PART_MAIN);
            lv_obj_set_style_border_width(body, KGUI_SYS_PILE_BORDER, LV_PART_MAIN);
            lv_obj_set_style_border_color(body, KUI_COLOR_DANGER, LV_PART_MAIN);
            lv_obj_set_style_border_opa(body, LV_OPA_COVER, LV_PART_MAIN);
            if ( NULL != level )
            {
                lv_obj_set_style_radius(level, KGUI_SYS_PILE_LEVEL_R, LV_PART_MAIN);
                lv_obj_set_style_bg_color(level, KUI_COLOR_DANGER, LV_PART_MAIN);
                lv_obj_set_style_bg_opa(level, LV_OPA_COVER, LV_PART_MAIN);
            }
        }
        if ( NULL != nub )
        {
            lv_obj_set_style_radius(nub, KGUI_SYS_PILE_NUB_R, LV_PART_MAIN);
            lv_obj_set_style_bg_color(nub, KUI_COLOR_DANGER, LV_PART_MAIN);
            lv_obj_set_style_bg_opa(nub, LV_OPA_COVER, LV_PART_MAIN);
        }
        lv_obj_set_hidden(pile, true);
    }
    return pile;
}

bool kgui_sys_create(kgui_sys_t *s, lv_obj_t *card)
{
    s->made  = false;
    s->small = false;
    s->shown = (uint8_t)KGUI_SYS_FIGURE_NONE;
    if ( (NULL != card) && kgui_icon_make(&s->icon, card, KGUI_SYS_DISC) )
    {
        lv_obj_set_pos(s->icon.disc, KGUI_SYS_CENTRE_X - (KGUI_SYS_DISC / 2),
                       KGUI_SYS_PROT_Y - (KGUI_SYS_DISC / 2));
        lv_obj_set_hidden(s->icon.disc, true);
        s->blank = kgui_plain(card, KGUI_SYS_CENTRE_X - (KGUI_SYS_DISC / 2),
                              KGUI_SYS_PROT_Y - (KGUI_SYS_DISC / 2), KGUI_SYS_DISC, KGUI_SYS_DISC);
        s->glyph = lv_image_create(card);
        s->pile  = sys_pile_make(card);
        s->code   = sys_label(card, &kui_font_code_80, KUI_COLOR_TEXT_ON_BG, KGUI_SYS_CODE_Y);
        s->figure = sys_label(card, &kgui_font_figure_128, KUI_COLOR_TEXT_ON_BG, KGUI_SYS_FIGURE_Y);
        s->unit   = sys_label(card, &kui_font_display_40, KUI_COLOR_TEXT_MUTED, 0);
        s->name   = sys_label(card, &kui_font_title, KUI_COLOR_TEXT_ON_BG, KGUI_SYS_NAME_Y);
        s->second = sys_label(card, &kui_font_body, KUI_COLOR_TEXT_MUTED, KGUI_SYS_SECOND_Y);
        s->detail = sys_label(card, &kui_font_body, KUI_COLOR_TEXT_MUTED, KGUI_SYS_TEXT_Y);
        s->note   = sys_label(card, &kui_font_body, KUI_COLOR_TEXT_MUTED, KGUI_SYS_NOTE_Y);
        s->band   = kgui_plain(card, 0, KGUI_SYS_BAND_Y, KGUI_SYS_BAND_W, KGUI_SYS_BAND_H);
        if ( (NULL != s->blank) && (NULL != s->glyph) && (NULL != s->pile)
             && (NULL != s->code) && (NULL != s->figure) && (NULL != s->unit) && (NULL != s->name)
             && (NULL != s->second) && (NULL != s->detail) && (NULL != s->note)
             && (NULL != s->band) )
        {
            s->blank_img = lv_image_create(s->blank);
            if ( NULL != s->blank_img )
            {
                lv_obj_set_style_radius(s->blank, LV_RADIUS_CIRCLE, LV_PART_MAIN);
                lv_obj_set_style_bg_color(s->blank, KUI_COLOR_TEXT_MUTED, LV_PART_MAIN);
                lv_obj_set_style_bg_opa(s->blank, LV_OPA_COVER, LV_PART_MAIN);
                lv_image_set_src(s->blank_img, &kui_glyph_apps_64);
                lv_image_set_scale(s->blank_img, KGUI_SYS_BLANK_SCALE);
                lv_obj_set_style_image_recolor(s->blank_img, KUI_COLOR_TEXT, LV_PART_MAIN);
                lv_obj_set_style_image_recolor_opa(s->blank_img, LV_OPA_COVER, LV_PART_MAIN);
                lv_obj_set_align(s->blank_img, LV_ALIGN_CENTER);
                lv_label_set_text_static(s->unit, "%");
                lv_obj_set_width(s->unit, kgui_size_content());
                lv_obj_set_y(s->figure, sys_top(&kgui_font_figure_128, KGUI_SYS_FIGURE_BASE));
                lv_obj_set_y(s->unit, sys_top(&kui_font_display_40, KGUI_SYS_FIGURE_BASE));
                lv_label_set_long_mode(s->name, LV_LABEL_LONG_MODE_DOTS);
                lv_obj_set_height(s->name, (int32_t)SYS_NAME_DOTS_MAX * (int32_t)lv_font_get_line_height(&kui_font_title));
                lv_label_set_long_mode(s->second, LV_LABEL_LONG_MODE_DOTS);
                lv_obj_set_height(s->second, (int32_t)lv_font_get_line_height(&kui_font_body));
                lv_label_set_long_mode(s->detail, LV_LABEL_LONG_MODE_DOTS);
                lv_obj_set_height(s->detail, (int32_t)SYS_LINE_COUNT * (int32_t)lv_font_get_line_height(&kui_font_body));
                lv_obj_set_hidden(s->band, true);
                lv_obj_set_hidden(s->blank, true);
                lv_obj_set_hidden(s->glyph, true);
                s->made = true;
            }
        }
    }
    return s->made;
}

void kgui_sys_clear(kgui_sys_t *s)
{
    if ( s->made )
    {
        sys_prot_off(s);
        sys_column_back(s);
        sys_say(s->figure, NULL);
        sys_say(s->name, NULL);
        sys_say(s->second, NULL);
        sys_say(s->detail, NULL);
        sys_say(s->note, NULL);
        sys_say(s->code, NULL);
        lv_obj_set_hidden(s->unit, true);
        kgui_sys_small(s, false);
        s->shown = (uint8_t)KGUI_SYS_FIGURE_NONE;
        kgui_sys_lift(s, 0);
    }
}

void kgui_sys_app(kgui_sys_t *s, const kgui_icon_spec_t *look)
{
    if ( s->made )
    {
        sys_prot_off(s);
        if ( NULL != look )
        {
            kgui_icon_dress(&s->icon, look, KGUI_SYS_DISC);
            lv_obj_set_hidden(s->icon.disc, false);
        }
        else
        {
            lv_obj_set_hidden(s->blank, false);
        }
    }
}

lv_obj_t *kgui_sys_band(kgui_sys_t *s)
{
    lv_obj_t *band = NULL;

    if ( s->made )
    {
        sys_prot_off(s);
        lv_obj_set_hidden(s->band, false);
        band = s->band;
    }
    return band;
}

void kgui_sys_glyph(kgui_sys_t *s, const lv_image_dsc_t *img, lv_color_t ink)
{
    if ( s->made && (NULL != img) )
    {
        uint32_t w = img->header.w;

        if ( 0U == w )
        {
            w = (uint32_t)KGUI_SYS_GLYPH;
        }
        sys_prot_off(s);
        lv_image_set_src(s->glyph, img);
        lv_image_set_scale(s->glyph, (uint32_t)(((uint32_t)KGUI_SYS_GLYPH * SYS_GLYPH_FULL) / w));
        lv_obj_set_style_image_recolor(s->glyph, ink, LV_PART_MAIN);
        lv_obj_set_style_image_recolor_opa(s->glyph, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_pos(s->glyph, KGUI_SYS_CENTRE_X - ((int32_t)w / 2),
                       KGUI_SYS_PROT_Y - ((int32_t)img->header.h / 2));
        lv_obj_set_hidden(s->glyph, false);
    }
}

void kgui_sys_lift(kgui_sys_t *s, int32_t dy)
{
    if ( s->made )
    {
        lv_obj_t * const parts[] = { s->icon.disc, s->blank, s->glyph, s->figure, s->unit,
                                   s->name, s->second };

        for ( size_t i = 0U; (sizeof(parts) / sizeof(parts[0])) > i; ++i )
        {
            lv_obj_set_style_translate_y(parts[i], dy, LV_PART_MAIN);
        }
    }
}

void kgui_sys_pile(kgui_sys_t *s)
{
    if ( s->made )
    {
        sys_prot_off(s);
        lv_obj_set_hidden(s->pile, false);
    }
}

void kgui_sys_code(kgui_sys_t *s, const char *text)
{
    if ( s->made )
    {
        sys_say(s->code, text);
    }
}

void kgui_sys_figure(kgui_sys_t *s, uint8_t pct)
{
    if ( s->made && (pct != s->shown) )
    {
        char digits[SYS_FIGURE_DIGITS];

        (void)snprintf(digits, sizeof(digits), "%u", (unsigned)pct);
        sys_say(s->figure, digits);
        if ( s->small )
        {
            /* The number and the "%" are centred as one. */
            lv_point_t said;
            lv_point_t unit;
            int32_t    left;

            kgui_text_size(&said, digits, &kui_font_code_80);
            kgui_text_size(&unit, "%", &kui_font_display_40);
            left = (KGUI_SYS_SMALL_GAP + unit.x) / 2;
            lv_obj_set_x(s->figure, KGUI_SYS_TEXT_X - left);
            lv_obj_set_x(s->unit, KGUI_SYS_CENTRE_X + (said.x / 2) + KGUI_SYS_SMALL_GAP - left);
        }
        else
        {
            /* The figure alone is centred, and the "%" stands beside it: with it
             * in the centring the number would sit off the middle. */
            lv_point_t said;

            kgui_text_size(&said, digits, &kgui_font_figure_128);
            lv_obj_set_x(s->unit, KGUI_SYS_CENTRE_X + (said.x / 2) + KGUI_SYS_UNIT_GAP);
        }
        lv_obj_set_hidden(s->unit, false);
        s->shown = pct;
    }
}

void kgui_sys_note(kgui_sys_t *s, const char *text)
{
    if ( s->made )
    {
        sys_say(s->note, text);
    }
}

void kgui_sys_small(kgui_sys_t *s, bool small)
{
    if ( s->made && (small != s->small) )
    {
        const lv_font_t *face = &kgui_font_figure_128;
        int32_t          base = KGUI_SYS_FIGURE_BASE;

        if ( small )
        {
            face = &kui_font_code_80;
            base = KGUI_SYS_SMALL_BASE;
        }
        lv_obj_set_style_text_font(s->figure, face, LV_PART_MAIN);
        lv_obj_set_pos(s->figure, KGUI_SYS_TEXT_X, sys_top(face, base));
        lv_obj_set_y(s->unit, sys_top(&kui_font_display_40, base));
        s->small = small;
        /* The same share is written again, in its new place. */
        s->shown = (uint8_t)KGUI_SYS_FIGURE_NONE;
    }
}

void kgui_sys_hero(kgui_sys_t *s, const char *name, const char *second)
{
    if ( s->made )
    {
        int32_t name_y   = KGUI_SYS_NAME_Y;
        int32_t second_y = KGUI_SYS_SECOND_Y;

        if ( s->small )
        {
            name_y   = sys_top(&kui_font_display_40, KGUI_SYS_SMALL_NAME);
            second_y = sys_top(&kui_font_body, KGUI_SYS_SMALL_SECOND);
        }
        lv_obj_set_y(s->name, name_y);
        /* Under a write's figure the name is larger; any other card's is put back
         * by kgui_sys_text(). */
        lv_obj_set_style_text_font(s->name, &kui_font_display_40, LV_PART_MAIN);
        lv_obj_set_height(s->name, (int32_t)lv_font_get_line_height(&kui_font_display_40));
        sys_say(s->name, name);
        lv_obj_set_style_text_color(s->second, KUI_COLOR_TEXT_MUTED, LV_PART_MAIN);
        if ( (NULL != name) && ('\0' != name[0]) )
        {
            lv_obj_set_y(s->second, second_y);
        }
        else
        {
            lv_obj_set_y(s->second, name_y);
        }
        sys_say(s->second, second);
        sys_say(s->detail, NULL);
    }
}

void kgui_sys_wait(kgui_sys_t *s, const char *name, const char *state)
{
    if ( s->made )
    {
        kgui_sys_small(s, false);
        /* What stands in the lift is written at its place less the lift. */
        kgui_sys_lift(s, KGUI_SYS_LIFT_LINE);
        kgui_sys_hero(s, name, NULL);
        lv_obj_set_y(s->name, KGUI_SYS_WAIT_NAME_Y - KGUI_SYS_LIFT_LINE);
        sys_say(s->figure, NULL);
        lv_obj_set_hidden(s->unit, true);
        s->shown = (uint8_t)KGUI_SYS_FIGURE_NONE;
        sys_lines(s, KGUI_SYS_WAIT_X, KGUI_SYS_WAIT_W, KGUI_SYS_WAIT_STATE_Y, KGUI_SYS_WAIT_LEAD, state);
    }
}

void kgui_sys_card(kgui_sys_t *s, const char *title, const char *line)
{
    if ( s->made )
    {
        int32_t top    = KGUI_SYS_ASK_Y;
        int32_t bottom = KGUI_SYS_ROOM_NONE;

        if ( !lv_obj_is_hidden(s->band) )
        {
            top    = KGUI_SYS_BAND_ROOM_TOP - KGUI_SYS_BAND_RISE;
            bottom = KGUI_SYS_BAND_PILL_Y - KGUI_SYS_BAND_RISE;
        }
        else if ( sys_has_prot(s) )
        {
            top    = KGUI_SYS_ROOM_TOP;
            bottom = KGUI_SYS_ROOM_END;
        }
        else
        {
            /* The words are the whole card. */
        }
        kgui_sys_ask(s, top, bottom, title, line);
    }
}

void kgui_sys_ask(kgui_sys_t *s, int32_t top, int32_t bottom, const char *title, const char *body)
{
    if ( s->made )
    {
        int32_t const line      = (int32_t)lv_font_get_line_height(&kui_font_display_40);
        int32_t const body_step = (int32_t)lv_font_get_line_height(&kui_font_body) + KGUI_SYS_ASK_LEAD;
        int32_t const body_most = (KGUI_SYS_ASK_BODY_N * body_step) - KGUI_SYS_ASK_LEAD;
        bool const    has_title = (NULL != title) && ('\0' != title[0]);
        bool const    has_body  = (NULL != body) && ('\0' != body[0]);
        int32_t       rows      = 0;
        int32_t       block     = 0;
        int32_t       at        = top;
        int32_t       body_x    = KGUI_SYS_TEXT_X;
        int32_t       body_w    = KGUI_SYS_TEXT_W;

        sys_say(s->second, NULL);
        sys_say(s->note, NULL);
        lv_obj_set_style_text_font(s->name, &kui_font_display_40, LV_PART_MAIN);
        lv_obj_set_x(s->name, KGUI_SYS_ASK_X);
        lv_obj_set_width(s->name, KGUI_SYS_ASK_W);
        if ( has_title )
        {
            lv_point_t said;

            lv_text_get_size(&said, title, &kui_font_display_40, 0, 0, KGUI_SYS_ASK_W, LV_TEXT_FLAG_NONE);
            rows = (said.y + (line / 2)) / line;
            if ( KGUI_SYS_ASK_TITLE_N < rows )
            {
                rows = KGUI_SYS_ASK_TITLE_N;
            }
            if ( 1 > rows )
            {
                rows = 1;
            }
            block = rows * line;
        }
        if ( has_body )
        {
            lv_point_t said;
            int32_t    body_h;

            lv_text_get_size(&said, body, &kui_font_body, 0, KGUI_SYS_ASK_LEAD, KGUI_SYS_TEXT_W, LV_TEXT_FLAG_NONE);
            if ( (2 * body_step) < said.y )
            {
                /* A long sentence takes the title's column. */
                body_x = KGUI_SYS_ASK_X;
                body_w = KGUI_SYS_ASK_W;
                lv_text_get_size(&said, body, &kui_font_body, 0, KGUI_SYS_ASK_LEAD, body_w, LV_TEXT_FLAG_NONE);
            }
            body_h = said.y;
            if ( body_most < body_h )
            {
                body_h = body_most;
            }
            if ( has_title )
            {
                block += KGUI_SYS_ASK_GAP;
            }
            block += body_h;
        }
        if ( (bottom > top) && (block < (bottom - top)) )
        {
            at = top + (((bottom - top) - block) / 2);
        }
        if ( has_title )
        {
            lv_obj_set_height(s->name, rows * line);
            lv_obj_set_y(s->name, at);
            at += (rows * line) + KGUI_SYS_ASK_GAP;
        }
        sys_say(s->name, title);
        sys_lines(s, body_x, body_w, at, KGUI_SYS_ASK_LEAD, body);
    }
}

/**
 * @brief How tall the card's words are, from the top of the first to the
 *        bottom of the last: each visible line's step to the next, and the
 *        last one's own height.
 *
 * @param name   The name, or NULL.
 * @param second The second line, or NULL.
 * @param detail The detail lines, or NULL.
 * @return The height in pixels; 0 when there is nothing to say.
 */
static int32_t sys_words_h(const char *name, const char *second, const char *detail)
{
    bool const has_name   = (NULL != name) && ('\0' != name[0]);
    bool const has_second = (NULL != second) && ('\0' != second[0]);
    bool const has_detail = (NULL != detail) && ('\0' != detail[0]);
    int32_t    h          = 0;

    if ( has_name )
    {
        h += KGUI_SYS_TEXT_STEP_NAME;
    }
    if ( has_second )
    {
        h += KGUI_SYS_TEXT_STEP_SECOND;
    }
    if ( has_detail )
    {
        lv_point_t said;
        int32_t const line = (int32_t)lv_font_get_line_height(&kui_font_body);

        lv_text_get_size(&said, detail, &kui_font_body, 0, 0, KGUI_SYS_TEXT_W, LV_TEXT_FLAG_NONE);
        if ( ((int32_t)SYS_LINE_COUNT * line) < said.y )
        {
            said.y = (int32_t)SYS_LINE_COUNT * line;
        }
        h += said.y;
    }
    else if ( has_second )
    {
        h += (int32_t)lv_font_get_line_height(&kui_font_body) - KGUI_SYS_TEXT_STEP_SECOND;
    }
    else if ( has_name )
    {
        h += (int32_t)lv_font_get_line_height(&kui_font_title) - KGUI_SYS_TEXT_STEP_NAME;
    }
    else
    {
        /* Nothing to say, nothing to measure. */
    }
    return h;
}

void kgui_sys_text(kgui_sys_t *s, int32_t top, int32_t bottom, const char *name,
                   const char *second, const char *detail)
{
    if ( s->made && (NULL != s->name) )
    {
        sys_column_back(s);
        lv_obj_set_style_text_font(s->name, &kui_font_title, LV_PART_MAIN);
        lv_obj_set_height(s->name, (int32_t)SYS_NAME_DOTS_MAX * (int32_t)lv_font_get_line_height(&kui_font_title));
    }
    if ( s->made )
    {
        int32_t at = top;

        if ( bottom > top )
        {
            /* Centred in the room: the same air under the protagonist as
             * above the answer, whatever the card says. A block taller than
             * the room starts at the top and runs on. */
            int32_t const room = bottom - top;
            int32_t const h    = sys_words_h(name, second, detail);

            if ( h < room )
            {
                at = top + ((room - h) / 2);
            }
        }
        lv_obj_set_y(s->name, at);
        sys_say(s->name, name);
        if ( (NULL != name) && ('\0' != name[0]) )
        {
            at += KGUI_SYS_TEXT_STEP_NAME;
        }
        lv_obj_set_y(s->second, at);
        if ( (NULL != name) && ('\0' != name[0]) )
        {
            lv_obj_set_style_text_color(s->second, KUI_COLOR_TEXT_MUTED, LV_PART_MAIN);
        }
        else
        {
            lv_obj_set_style_text_color(s->second, KUI_COLOR_TEXT_ON_BG, LV_PART_MAIN);
        }
        sys_say(s->second, second);
        if ( (NULL != second) && ('\0' != second[0]) )
        {
            at += KGUI_SYS_TEXT_STEP_SECOND;
        }
        lv_obj_set_y(s->detail, at);
        sys_say(s->detail, detail);
    }
}

void kgui_sys_origin(int32_t *cx, int32_t *cy, int32_t *size)
{
    *cx   = KGUI_SYS_CENTRE_X;
    *cy   = KGUI_SYS_PROT_Y;
    *size = KGUI_SYS_DISC;
}

lv_obj_t *kgui_sys_keep_make(const lv_obj_t *card)
{
    lv_obj_t * const row = lv_obj_find_by_name(card, "actions");
    lv_obj_t *btn = NULL;

    if ( NULL != row )
    {
        btn = lv_button_create(row);
    }
    if ( NULL != btn )
    {
        lv_obj_t * const txt = lv_label_create(btn);

        lv_obj_set_name(btn, "btn_l");
        lv_obj_set_width(btn, KUI_ACTION_W);
        lv_obj_set_height(btn, KUI_ACTION_H);
        lv_obj_add_style(btn, &kui_style_action, 0);
        lv_obj_add_style(btn, &kui_style_action_pressed, LV_STATE_PRESSED);
        lv_obj_add_style(btn, &kui_style_action_ring, LV_STATE_CHECKED);
        /* The first of the row: the left of the pair. */
        lv_obj_move_to_index(btn, 0);
        if ( NULL != txt )
        {
            lv_obj_set_name(txt, "btn_l_text");
            lv_obj_set_align(txt, LV_ALIGN_CENTER);
            lv_label_set_text(txt, "");
            lv_obj_add_style(txt, &kui_style_action_text, 0);
        }
        lv_obj_set_hidden(btn, true);
    }
    return btn;
}

void kgui_sys_pair(const lv_obj_t *card, const char *left, const char *right)
{
    lv_obj_t * const row   = lv_obj_find_by_name(card, "actions");
    lv_obj_t * const btn   = lv_obj_find_by_name(card, "btn");
    lv_obj_t * const text  = lv_obj_find_by_name(card, "btn_text");
    lv_obj_t * const keep  = lv_obj_find_by_name(card, "btn_l");
    lv_obj_t * const ktext = lv_obj_find_by_name(card, "btn_l_text");

    if ( (NULL != row) && (NULL != btn) && (NULL != keep) && (NULL != text) && (NULL != ktext) )
    {
        const lv_font_t *font = &kui_font_title;
        lv_point_t       lsize;
        lv_point_t       rsize;

        kgui_text_size(&lsize, left, KGUI_SYS_PAIR_FONT);
        kgui_text_size(&rsize, right, KGUI_SYS_PAIR_FONT);
        if ( kgui_card_pair_large(lsize.x, rsize.x) )
        {
            font = KGUI_SYS_PAIR_FONT;
        }
        lv_obj_set_style_text_font(text, font, LV_PART_MAIN);
        lv_obj_set_style_text_font(ktext, font, LV_PART_MAIN);
        lv_label_set_text(text, right);
        lv_label_set_text(ktext, left);
        /* The row is the pair's room, with the focus rings: it takes the whole
         * glass across, and the pair is centred in it. */
        lv_obj_set_pos(row, 0, KGUI_SYS_PILL_Y - KGUI_SYS_PILL_RING);
        lv_obj_set_size(row, KGUI_SYS_PAIR_ROW_W, KGUI_SYS_PILL_H + (2 * KGUI_SYS_PILL_RING));
        lv_obj_set_style_pad_top(row, KGUI_SYS_PILL_RING, LV_PART_MAIN);
        lv_obj_set_style_pad_column(row, KGUI_SYS_PAIR_GAP, LV_PART_MAIN);
        lv_obj_set_scrollable(row, false);
        lv_obj_set_size(btn, KGUI_SYS_PAIR_W, KGUI_SYS_PILL_H);
        lv_obj_set_size(keep, KGUI_SYS_PAIR_W, KGUI_SYS_PILL_H);
        lv_obj_set_hidden(keep, false);
    }
}

void kgui_sys_pill(const lv_obj_t *card, bool framed, const char *word)
{
    lv_obj_t * const row  = lv_obj_find_by_name(card, "actions");
    lv_obj_t * const btn  = lv_obj_find_by_name(card, "btn");
    lv_obj_t * const text = lv_obj_find_by_name(card, "btn_text");
    lv_obj_t * const keep = lv_obj_find_by_name(card, "btn_l");

    if ( NULL != keep )
    {
        /* A single answer has no left button. */
        lv_obj_remove_state(keep, LV_STATE_CHECKED);
        lv_obj_set_hidden(keep, true);
    }
    if ( (NULL != row) && (NULL != btn) )
    {
        lv_obj_set_style_pad_column(row, 0, LV_PART_MAIN);
        if ( framed )
        {
            int32_t w = KGUI_CARD_BTN_W;

            if ( (NULL != text) && (NULL != word) )
            {
                lv_point_t said;

                lv_obj_set_style_text_font(text, KGUI_SYS_PAIR_FONT, LV_PART_MAIN);
                lv_label_set_text(text, word);
                kgui_text_size(&said, word, KGUI_SYS_PAIR_FONT);
                w = kgui_card_button_w(said.x);
            }
            /* The row is the pill's room, with its focus ring: the ring stands
             * outside the pill, and the row clips what stands outside it. */
            lv_obj_set_pos(row, SYS_PILL_X, KGUI_SYS_PILL_Y - KGUI_SYS_PILL_RING);
            lv_obj_set_size(row, KGUI_SYS_PILL_ROW_W, KGUI_SYS_PILL_H + (2 * KGUI_SYS_PILL_RING));
            lv_obj_set_style_pad_top(row, KGUI_SYS_PILL_RING, LV_PART_MAIN);
            lv_obj_set_scrollable(row, false);
            lv_obj_set_size(btn, w, KGUI_SYS_PILL_H);
        }
        else
        {
            lv_obj_set_pos(row, KUI_SCREEN_SIDE, KGUI_SYS_KIT_ROW_Y);
            lv_obj_set_style_pad_top(row, 0, LV_PART_MAIN);
            lv_obj_set_size(row, KUI_PILL_W, KUI_ACTION_H);
            lv_obj_set_size(btn, KUI_ACTION_W, KUI_ACTION_H);
            if ( NULL != text )
            {
                lv_obj_set_style_text_font(text, &kui_font_name, LV_PART_MAIN);
            }
        }
    }
}

void kgui_sys_pill_at(const lv_obj_t *card, int32_t top)
{
    lv_obj_t * const row = lv_obj_find_by_name(card, "actions");

    if ( NULL != row )
    {
        /* The row stands a ring's room above the pills (kgui_sys_pill()). */
        lv_obj_set_y(row, top - KGUI_SYS_PILL_RING);
    }
}
