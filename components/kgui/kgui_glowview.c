/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_glowview.c
 * @brief The charge's light on the glass (kgui_glowview.h).
 */
#include "kgui_glowview.h"

#include <math.h>
#include <stddef.h>

#include "kbsp_board.h"
#include "kode_log.h"
#include "kgui_glow.h"
#include "kgui_icon.h"
#include "kgui_lvgl.h"
#include "kui.h"

/** @brief Log tag: kgui's own. */
#define TAG "kgui"

#define VIEW_TAG_H        40     /**< The height of the capsule under the bolt and the figure. */
#define VIEW_TAG_FOOT     32     /**< From its bottom to the glass's: clear of the line, and of the edge a write draws. */
#define VIEW_TAG_PAD      12     /**< From its ends to the bolt and to the figure. */
#define VIEW_TAG_GAP      4      /**< Between the bolt and the figure. */
#define VIEW_BOLT_PX      26     /**< The bolt's side. */
#define VIEW_GLYPH_PX     40     /**< The side of the kit's glyph it is drawn from. */
#define VIEW_SIDES        2U     /**< The right and the left. */
#define VIEW_DOWN_DEG     90     /**< Straight down the glass, in LVGL's degrees. */
#define VIEW_LEFT_DEG     180    /**< To the left. */
#define VIEW_TURN_DEG     360    /**< A whole turn. */

_Static_assert((KGUI_GLOW_GLASS_W == (int32_t)KBSP_LCD_H_RES) && (KGUI_GLOW_GLASS_H == (int32_t)KBSP_LCD_V_RES)
               && (KGUI_GLOW_CORNER_R == (int32_t)KBSP_LCD_CORNER_R_PX),
               "the light runs along the board's glass");

/** @brief The light. */
typedef struct {
    bool      on;      /**< It runs. */
    bool      cut;     /**< The power has left. */
    bool      no_line; /**< Something else had the edge: this light goes on without its line. */
    bool      no_tag;  /**< Something else had the foot: it goes on without the bolt and the figure. */
    uint32_t  t0_ms;   /**< When it began. */
    uint32_t  cut_ms;  /**< How long after that the power left. */
    float     len;     /**< How much of each side is on the glass, in pixels. */
    uint8_t   opa;     /**< How solid the line on the glass is. */
    uint8_t   tag_opa; /**< How solid the bolt and the figure are. */
    uint8_t   pct;     /**< The figure. */
    lv_obj_t *tag;     /**< The capsule under the bolt and the figure; NULL until they come in. */
    lv_obj_t *bolt;    /**< The bolt. */
    lv_obj_t *figure;  /**< The figure. */
} glowview_t;

static glowview_t s_view; /**< The light. */

/* ---- The line ------------------------------------------------------------------- */

/**
 * @brief Draw one straight of the line.
 *
 * @param layer What LVGL draws on.
 * @param box   Where, on the right side.
 * @param left  It is the left side's.
 */
static void view_straight(lv_layer_t *layer, const kgui_glow_box_t *box, bool left)
{
    kgui_glow_box_t    at = *box;
    lv_area_t          area;
    lv_draw_fill_dsc_t dsc;

    if ( left )
    {
        kgui_glow_mirror(&at);
    }
    lv_area_set(&area, at.x1, at.y1, at.x2, at.y2);
    lv_draw_fill_dsc_init(&dsc);
    dsc.color = KUI_COLOR_CHARGE;
    dsc.opa   = s_view.opa;
    lv_draw_fill(layer, &dsc, &area);
}

/**
 * @brief Draw an arc of the line's colour.
 *
 * @param layer  What LVGL draws on.
 * @param x      Its centre, across, on the right side.
 * @param y      Its centre, down.
 * @param radius Its outer radius.
 * @param width  Its line.
 * @param from   Where it begins on the right side, in degrees.
 * @param to     Where it ends, clockwise.
 * @param left   It is the left side's: the same arc in a mirror.
 */
static void view_arc(lv_layer_t *layer, int32_t x, int32_t y, uint16_t radius, int32_t width,
                     float from, float to, bool left)
{
    lv_draw_arc_dsc_t dsc;

    lv_draw_arc_dsc_init(&dsc);
    dsc.color       = KUI_COLOR_CHARGE;
    dsc.opa         = s_view.opa;
    dsc.radius      = radius;
    dsc.width       = width;
    dsc.center.x    = x;
    dsc.center.y    = y;
    dsc.start_angle = (lv_value_precise_t)lroundf(from);
    dsc.end_angle   = (lv_value_precise_t)lroundf(to);
    if ( left )
    {
        dsc.center.x = KGUI_GLOW_GLASS_W - x;
    }
    if ( left && ((float)VIEW_TURN_DEG > (to - from)) )
    {
        float const half  = (float)VIEW_LEFT_DEG + (float)VIEW_TURN_DEG;
        long const  begin = lroundf(half - to) % VIEW_TURN_DEG;
        long const  end   = lroundf(half - from) % VIEW_TURN_DEG;

        dsc.start_angle = (lv_value_precise_t)begin;
        dsc.end_angle   = (lv_value_precise_t)end;
    }
    lv_draw_arc(layer, &dsc);
}

/**
 * @brief Draw one side of the line: its pieces end to end, and its round end.
 *
 * The pieces meet and never overlap, so the line is one tone while it goes
 * out.
 *
 * @param layer What LVGL draws on.
 * @param left  It is the left side.
 */
static void view_side(lv_layer_t *layer, bool left)
{
    float const       len = s_view.len;
    int32_t const     in  = KGUI_GLOW_GLASS_W - KGUI_GLOW_CORNER_R;
    int32_t const     low = KGUI_GLOW_GLASS_H - KGUI_GLOW_CORNER_R;
    kgui_glow_point_t end;
    int32_t           x;
    int32_t           y;

    kgui_glow_at(len, &end);
    x = (int32_t)lroundf(end.x);
    y = (int32_t)lroundf(end.y);
    for ( uint32_t i = 0U; (uint32_t)KGUI_GLOW_PIECES > i; i++ )
    {
        kgui_glow_piece_t const piece = (kgui_glow_piece_t)i;
        uint32_t const          next  = i + 1U;
        float const             from  = kgui_glow_from(piece);
        bool const              whole = kgui_glow_from((kgui_glow_piece_t)next) <= len;
        float                   turn  = (float)VIEW_DOWN_DEG;
        kgui_glow_box_t         box;

        if ( from >= len )
        {
            break;
        }
        switch ( piece )
        {
            case KGUI_GLOW_FOOT: {
                box = (kgui_glow_box_t){ KGUI_GLOW_GLASS_W / 2, KGUI_GLOW_GLASS_H - KGUI_GLOW_W,
                                         in - 1, KGUI_GLOW_GLASS_H - 1 };
                if ( !whole )
                {
                    box.x2 = x - 1;
                }
                view_straight(layer, &box, left);
                break;
            }
            case KGUI_GLOW_CORNER_LOW: {
                if ( !whole )
                {
                    turn = (float)VIEW_TURN_DEG - end.deg;
                }
                view_arc(layer, in, low, (uint16_t)KGUI_GLOW_CORNER_R, KGUI_GLOW_W,
                         (float)VIEW_DOWN_DEG - turn, (float)VIEW_DOWN_DEG, left);
                break;
            }
            case KGUI_GLOW_SIDE: {
                box = (kgui_glow_box_t){ KGUI_GLOW_GLASS_W - KGUI_GLOW_W, KGUI_GLOW_CORNER_R,
                                         KGUI_GLOW_GLASS_W - 1, low - 1 };
                if ( !whole )
                {
                    box.y1 = y;
                }
                view_straight(layer, &box, left);
                break;
            }
            case KGUI_GLOW_CORNER_TOP: {
                if ( !whole )
                {
                    turn = ((float)VIEW_TURN_DEG - (float)VIEW_DOWN_DEG) - end.deg;
                }
                view_arc(layer, in, KGUI_GLOW_CORNER_R, (uint16_t)KGUI_GLOW_CORNER_R, KGUI_GLOW_W,
                         (float)VIEW_TURN_DEG - turn, (float)VIEW_TURN_DEG, left);
                break;
            }
            case KGUI_GLOW_HEAD:
            case KGUI_GLOW_PIECES:
            default: {
                box = (kgui_glow_box_t){ x, 0, in - 1, KGUI_GLOW_W - 1 };
                view_straight(layer, &box, left);
                break;
            }
        }
    }
    if ( kgui_glow_length() > (len + 1.0F) )
    {
        int32_t const half = KGUI_GLOW_W / 2;
        float const turned = end.deg + (float)VIEW_TURN_DEG;
        float       from   = 0.0F;
        float       to     = (float)VIEW_TURN_DEG;

        /* Solid, the end is a whole disc and hides the smoothed cut it stands
         * on. Going out it is half of one: two tones would add up. */
        if ( KGUI_GLOW_OPA_FULL != s_view.opa )
        {
            from = fmodf(turned - (float)VIEW_DOWN_DEG, (float)VIEW_TURN_DEG);
            to   = fmodf(turned + (float)VIEW_DOWN_DEG, (float)VIEW_TURN_DEG);
        }
        view_arc(layer, x, y, (uint16_t)half, half, from, to, left);
    }
}

/**
 * @brief The system layer is drawn: the line is, on it.
 *
 * @param e The layer's draw event.
 */
static void view_draw(lv_event_t *e)
{
    lv_layer_t * const layer = lv_event_get_layer(e);

    if ( (0U < s_view.opa) && (0.0F < s_view.len) )
    {
        for ( uint32_t i = 0U; VIEW_SIDES > i; i++ )
        {
            view_side(layer, 0U != i);
        }
    }
}

/**
 * @brief Ask for a stretch of the line to be drawn again, on both sides.
 *
 * Piece by piece, and a corner in KGUI_GLOW_SPLIT boxes: the glass inside
 * the ring is never asked for.
 *
 * @param from Where it begins along the path, in pixels.
 * @param to   Where it ends.
 */
static void view_repaint(float from, float to)
{
    for ( uint32_t i = 0U; (uint32_t)KGUI_GLOW_PIECES > i; i++ )
    {
        kgui_glow_piece_t const piece = (kgui_glow_piece_t)i;
        uint32_t const          next  = i + 1U;
        float const             start = kgui_glow_from(piece);
        float const             whole = kgui_glow_from((kgui_glow_piece_t)next) - start;
        uint32_t                parts = 1U;

        if ( (KGUI_GLOW_CORNER_LOW == piece) || (KGUI_GLOW_CORNER_TOP == piece) )
        {
            parts = KGUI_GLOW_SPLIT;
        }
        for ( uint32_t k = 0U; parts > k; k++ )
        {
            uint32_t const after = k + 1U;
            float const    a     = fmaxf(from, start + ((whole * (float)k) / (float)parts));
            float const    b     = fminf(to, start + ((whole * (float)after) / (float)parts));

            if ( a < b )
            {
                kgui_glow_box_t box;
                lv_area_t       area;

                kgui_glow_stretch(a, b, &box);
                lv_area_set(&area, box.x1, box.y1, box.x2, box.y2);
                (void)lv_obj_invalidate_area(lv_layer_sys(), &area);
                kgui_glow_mirror(&box);
                lv_area_set(&area, box.x1, box.y1, box.x2, box.y2);
                (void)lv_obj_invalidate_area(lv_layer_sys(), &area);
            }
        }
    }
}

/**
 * @brief Put the line at a length and a tone, and ask for what that changes.
 *
 * @param len How much of each side is lit, in pixels.
 * @param opa How solid it is.
 */
static void view_line(float len, uint8_t opa)
{
    float const   was_len = s_view.len;
    uint8_t const was_opa = s_view.opa;
    float const   far     = fmaxf(len, was_len) + (float)KGUI_GLOW_W;

    s_view.len = len;
    s_view.opa = opa;
    if ( opa != was_opa )
    {
        view_repaint(0.0F, far);
    }
    else if ( (0.0F < fabsf(len - was_len)) && (0U < opa) )
    {
        view_repaint(fminf(len, was_len) - (float)KGUI_GLOW_W, far);
    }
    else
    {
        /* The glass shows it already. */
    }
}

/* ---- The bolt and the figure ------------------------------------------------------- */

/** @brief Take the bolt and the figure off the glass. */
static void view_tag_off(void)
{
    if ( NULL != s_view.tag )
    {
        lv_obj_delete(s_view.tag);
    }
    s_view.tag     = NULL;
    s_view.bolt    = NULL;
    s_view.figure  = NULL;
    s_view.tag_opa = 0U;
}

/**
 * @brief Make the bolt and the figure, on their capsule, at the foot of the glass.
 *
 * With no room in LVGL's pool the light goes on without them.
 */
static void view_tag_make(void)
{
    lv_obj_t * const tag = kgui_plain(lv_layer_sys(), 0, 0, VIEW_TAG_H, VIEW_TAG_H);

    if ( NULL != tag )
    {
        lv_obj_t * const bolt   = lv_image_create(tag);
        lv_obj_t * const figure = lv_label_create(tag);

        s_view.tag = tag;
        if ( (NULL != bolt) && (NULL != figure) )
        {
            char       text[8];
            lv_point_t size;
            int32_t    wide;

            (void)lv_snprintf(text, sizeof(text), "%u%%", (unsigned)s_view.pct);
            kgui_text_size(&size, text, &kui_font_name);
            wide = (2 * VIEW_TAG_PAD) + VIEW_BOLT_PX + VIEW_TAG_GAP + size.x;
            lv_obj_set_size(tag, wide, VIEW_TAG_H);
            lv_obj_set_pos(tag, (KGUI_GLOW_GLASS_W - wide) / 2, KGUI_GLOW_GLASS_H - VIEW_TAG_FOOT - VIEW_TAG_H);
            lv_obj_set_style_radius(tag, VIEW_TAG_H / 2, LV_PART_MAIN);
            lv_obj_set_style_bg_color(tag, KUI_COLOR_SURFACE, LV_PART_MAIN);
            lv_image_set_src(bolt, &kui_glyph_bolt);
            lv_image_set_inner_align(bolt, LV_IMAGE_ALIGN_CENTER);
            lv_image_set_scale(bolt, (VIEW_BOLT_PX * LV_SCALE_NONE) / VIEW_GLYPH_PX);
            lv_obj_set_size(bolt, VIEW_BOLT_PX, VIEW_BOLT_PX);
            lv_obj_set_pos(bolt, VIEW_TAG_PAD, (VIEW_TAG_H - VIEW_BOLT_PX) / 2);
            lv_obj_set_style_image_recolor(bolt, KUI_COLOR_CHARGE, LV_PART_MAIN);
            lv_obj_set_style_image_recolor_opa(bolt, LV_OPA_COVER, LV_PART_MAIN);
            lv_label_set_text(figure, text);
            lv_obj_set_style_text_font(figure, &kui_font_name, LV_PART_MAIN);
            lv_obj_set_style_text_color(figure, KUI_COLOR_TEXT_ON_BG, LV_PART_MAIN);
            lv_obj_set_pos(figure, VIEW_TAG_PAD + VIEW_BOLT_PX + VIEW_TAG_GAP, (VIEW_TAG_H - size.y) / 2);
            s_view.bolt   = bolt;
            s_view.figure = figure;
        }
        else
        {
            KLOG_W(TAG, "charge: no room in LVGL's pool for the figure");
            view_tag_off();
        }
    }
}

/**
 * @brief Put the bolt and the figure at a tone; they are made when it is the
 *        first one that shows, and deleted when none does.
 *
 * @param opa How solid they are.
 */
static void view_tag(uint8_t opa)
{
    if ( 0U == opa )
    {
        view_tag_off();
    }
    else
    {
        if ( NULL == s_view.tag )
        {
            view_tag_make();
        }
        if ( (NULL != s_view.tag) && (opa != s_view.tag_opa) )
        {
            s_view.tag_opa = opa;
            lv_obj_set_style_bg_opa(s_view.tag, opa, LV_PART_MAIN);
            lv_obj_set_style_image_opa(s_view.bolt, opa, LV_PART_MAIN);
            lv_obj_set_style_text_opa(s_view.figure, opa, LV_PART_MAIN);
        }
    }
}

/* ---- The light --------------------------------------------------------------------------- */

void kgui_glowview_stop(void)
{
    if ( s_view.on )
    {
        view_line(0.0F, 0U);
        view_tag_off();
        (void)lv_obj_remove_event_cb(lv_layer_sys(), view_draw);
        s_view.on = false;
    }
}

void kgui_glowview_start(uint8_t pct, uint32_t now_ms)
{
    kgui_glowview_stop();
    s_view.on      = true;
    s_view.cut     = false;
    s_view.no_line = false;
    s_view.no_tag  = false;
    s_view.t0_ms   = now_ms;
    s_view.cut_ms  = 0U;
    s_view.pct     = pct;
    (void)lv_obj_add_event_cb(lv_layer_sys(), view_draw, LV_EVENT_DRAW_MAIN, NULL);
}

void kgui_glowview_cut(uint32_t now_ms)
{
    if ( s_view.on && (!s_view.cut) )
    {
        s_view.cut    = true;
        s_view.cut_ms = now_ms - s_view.t0_ms;
    }
}

bool kgui_glowview_runs(void)
{
    return s_view.on;
}

void kgui_glowview_tick(uint32_t now_ms, bool line, bool tag)
{
    if ( s_view.on )
    {
        kgui_glow_look_t look;

        kgui_glow_look(now_ms - s_view.t0_ms, s_view.cut, s_view.cut_ms, &look);
        if ( look.over )
        {
            kgui_glowview_stop();
        }
        else
        {
            s_view.no_line = s_view.no_line || (!line);
            s_view.no_tag  = s_view.no_tag || (!tag);
            if ( s_view.no_line )
            {
                look.line = 0U;
            }
            if ( s_view.no_tag )
            {
                look.tag = 0U;
            }
            view_line(kgui_glow_snap(look.len), look.line);
            view_tag(look.tag);
        }
    }
}

uint32_t kgui_glowview_wait(uint32_t now_ms, uint32_t next)
{
    uint32_t wait = next;

    if ( s_view.on )
    {
        uint32_t const due = kgui_glow_next(now_ms - s_view.t0_ms, s_view.cut);

        if ( due < wait )
        {
            wait = due;
        }
    }
    return wait;
}
