/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_launch.c
 * @brief The launch of an installed app (kgui_launch.h).
 */
#include "kgui_launch.h"

#include <stddef.h>

#include "kbsp_board.h"
#include "kui.h"
#include "kgui_curtain.h"
#include "kgui_ring.h"

#define LAUNCH_OPA_FULL     255   /**< A layer that is wholly there. */
#define LAUNCH_ONE_K        1000  /**< The flight's progress, in thousandths. */
#define LAUNCH_MID_X        ((int32_t)KBSP_LCD_H_RES / 2)  /**< The glass's middle, across. */
#define LAUNCH_NAME_X       30    /**< The left of the name's line. */
#define LAUNCH_NAME_W       350   /**< Its width: the name is centred in it. */

#define LAUNCH_FILL_AT      KGUI_LAUNCH_FLIGHT_MS                        /**< The edge begins to fill. */
#define LAUNCH_CLOSE_AT     (LAUNCH_FILL_AT + KGUI_LAUNCH_FILL_MS)       /**< It begins to close. */
#define LAUNCH_POP_AT       (LAUNCH_CLOSE_AT + KGUI_EDGE_CLOSE_MS)       /**< It is whole: it and the icon pop. */
#define LAUNCH_FADE_AT      (LAUNCH_CLOSE_AT + KGUI_EDGE_DONE_MS + KGUI_LAUNCH_HOLD_MS) /**< The glass begins to go black. */
#define LAUNCH_DONE_AT      (LAUNCH_FADE_AT + (KGUI_LAUNCH_FADE_STEPS * KGUI_LAUNCH_FADE_STEP_MS)) /**< The run may be asked for. */

/** @brief The scene's objects and where it is. */
typedef struct {
    lv_obj_t           *root;      /**< Covers the glass and takes every touch. */
    lv_obj_t           *dim;       /**< Black under the icon. */
    lv_obj_t           *name;      /**< The app's name, under the icon. */
    lv_obj_t           *fade;      /**< Black over everything. */
    kgui_icon_t         icon;      /**< The flying icon. */
    kgui_ring_t         ring;      /**< The edge. */
    kgui_grow_icon_t    from;      /**< Where the icon began. */
    kgui_launch_stage_t stage;     /**< The stage whose entry was last done. */
    uint32_t            t0_ms;     /**< When it began. */
    uint32_t            placed_ms; /**< When the icon was last placed. */
    uint8_t             dim_opa;   /**< The dim as last drawn. */
    uint8_t             fade_opa;  /**< The fade as last drawn. */
} launch_t;

static launch_t s_ln;   /**< The scene. */

/* ---- The model ---------------------------------------------------------------- */

kgui_launch_stage_t kgui_launch_stage_at(uint32_t t_ms)
{
    kgui_launch_stage_t stage = KGUI_LAUNCH_DONE;

    if ( LAUNCH_FILL_AT > t_ms )
    {
        stage = KGUI_LAUNCH_FLIGHT;
    }
    else if ( LAUNCH_CLOSE_AT > t_ms )
    {
        stage = KGUI_LAUNCH_FILL;
    }
    else if ( LAUNCH_FADE_AT > t_ms )
    {
        stage = KGUI_LAUNCH_CLOSE;
    }
    else if ( LAUNCH_DONE_AT > t_ms )
    {
        stage = KGUI_LAUNCH_FADE;
    }
    else
    {
        /* Black. */
    }
    return stage;
}

uint32_t kgui_launch_stage_start(kgui_launch_stage_t stage)
{
    uint32_t at = 0U;

    if ( KGUI_LAUNCH_FILL == stage )
    {
        at = LAUNCH_FILL_AT;
    }
    else if ( KGUI_LAUNCH_CLOSE == stage )
    {
        at = LAUNCH_CLOSE_AT;
    }
    else if ( KGUI_LAUNCH_FADE == stage )
    {
        at = LAUNCH_FADE_AT;
    }
    else if ( KGUI_LAUNCH_DONE == stage )
    {
        at = LAUNCH_DONE_AT;
    }
    else
    {
        /* The flight begins with the scene. */
    }
    return at;
}

int32_t kgui_launch_flight_u(uint32_t t_ms)
{
    int32_t u = LAUNCH_ONE_K;

    if ( KGUI_LAUNCH_FLIGHT_MS > t_ms )
    {
        uint32_t const share = (t_ms * (uint32_t)LAUNCH_ONE_K) / KGUI_LAUNCH_FLIGHT_MS;
        int32_t const  x     = (int32_t)share;
        int32_t const  left  = LAUNCH_ONE_K - x;

        u = LAUNCH_ONE_K - ((left * left * left) / (LAUNCH_ONE_K * LAUNCH_ONE_K));
    }
    return u;
}

kgui_grow_icon_t kgui_launch_icon_at(const kgui_grow_icon_t *from, uint32_t t_ms)
{
    int32_t const    u = kgui_launch_flight_u(t_ms);
    kgui_grow_icon_t at;

    at.cx   = from->cx + (((LAUNCH_MID_X - from->cx) * u) / LAUNCH_ONE_K);
    at.cy   = from->cy + (((KGUI_LAUNCH_ICON_Y - from->cy) * u) / LAUNCH_ONE_K);
    at.size = from->size + (((KGUI_LAUNCH_ICON_PX - from->size) * u) / LAUNCH_ONE_K);
    return at;
}

uint8_t kgui_launch_dim_opa(uint32_t t_ms)
{
    int32_t const u = kgui_launch_flight_u(t_ms);
    int32_t const n = ((u * (int32_t)KGUI_LAUNCH_DIM_STEPS) + (LAUNCH_ONE_K - 1)) / LAUNCH_ONE_K;

    int32_t const opa = (n * LAUNCH_OPA_FULL) / (int32_t)KGUI_LAUNCH_DIM_STEPS;

    return (uint8_t)opa;
}

uint8_t kgui_launch_fade_opa(uint32_t t_ms)
{
    uint32_t n = 0U;

    if ( LAUNCH_FADE_AT <= t_ms )
    {
        n = ((t_ms - LAUNCH_FADE_AT) / KGUI_LAUNCH_FADE_STEP_MS) + 1U;
        if ( KGUI_LAUNCH_FADE_STEPS < n )
        {
            n = KGUI_LAUNCH_FADE_STEPS;
        }
    }
    uint32_t const opa = (n * (uint32_t)LAUNCH_OPA_FULL) / KGUI_LAUNCH_FADE_STEPS;

    return (uint8_t)opa;
}

uint8_t kgui_launch_fill_pct(uint32_t t_ms)
{
    uint32_t pct = 0U;

    if ( LAUNCH_CLOSE_AT <= t_ms )
    {
        pct = KGUI_LAUNCH_FILL_PCT;
    }
    else if ( LAUNCH_FILL_AT < t_ms )
    {
        pct = (KGUI_LAUNCH_FILL_PCT * (t_ms - LAUNCH_FILL_AT)) / KGUI_LAUNCH_FILL_MS;
    }
    else
    {
        /* Not filling yet. */
    }
    return (uint8_t)pct;
}

/* ---- The scene ---------------------------------------------------------------- */

/**
 * @brief A full-glass black layer, clear.
 *
 * @param parent Its parent.
 * @return The layer, or NULL.
 */
static lv_obj_t *launch_black(lv_obj_t *parent)
{
    lv_obj_t *const obj = kgui_plain(parent, 0, 0, (int32_t)KBSP_LCD_H_RES, (int32_t)KBSP_LCD_V_RES);

    if ( NULL != obj )
    {
        lv_obj_set_style_bg_color(obj, KUI_COLOR_BG, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, LV_PART_MAIN);
    }
    return obj;
}

/**
 * @brief Put the icon where the flight says.
 *
 * @param at The icon.
 */
static void launch_icon_place(const kgui_grow_icon_t *at)
{
    kgui_icon_size(&s_ln.icon, at->size);
    lv_obj_set_pos(s_ln.icon.disc, at->cx - (at->size / 2), at->cy - (at->size / 2));
    lv_obj_set_style_transform_pivot_x(s_ln.icon.disc, at->size / 2, LV_PART_MAIN);
    lv_obj_set_style_transform_pivot_y(s_ln.icon.disc, at->size / 2, LV_PART_MAIN);
}

/**
 * @brief Do what a stage begins with.
 *
 * @param stage The stage entered.
 * @param now_ms The clock.
 */
static void launch_enter(kgui_launch_stage_t stage, uint32_t now_ms)
{
    if ( KGUI_LAUNCH_FILL == stage )
    {
        kgui_grow_icon_t const mid = { LAUNCH_MID_X, KGUI_LAUNCH_ICON_Y, KGUI_LAUNCH_ICON_PX };

        launch_icon_place(&mid);
        lv_obj_set_style_bg_opa(s_ln.dim, (lv_opa_t)LAUNCH_OPA_FULL, LV_PART_MAIN);
        lv_obj_set_hidden(s_ln.name, false);
        kgui_ring_show(&s_ln.ring, true);
    }
    else if ( KGUI_LAUNCH_CLOSE == stage )
    {
        kgui_ring_progress(&s_ln.ring, (uint8_t)KGUI_LAUNCH_FILL_PCT);
        kgui_ring_done(&s_ln.ring, now_ms);
    }
    else if ( KGUI_LAUNCH_FADE == stage )
    {
        lv_obj_set_style_transform_scale(s_ln.icon.disc, (int32_t)KGUI_POP_ONE, LV_PART_MAIN);
        kgui_ring_tick(&s_ln.ring, now_ms);
    }
    else if ( KGUI_LAUNCH_DONE == stage )
    {
        s_ln.fade_opa = (uint8_t)LAUNCH_OPA_FULL;
        lv_obj_set_style_bg_opa(s_ln.fade, (lv_opa_t)LAUNCH_OPA_FULL, LV_PART_MAIN);
    }
    else
    {
        /* The flight needs nothing at its start. */
    }
}

/**
 * @brief Place what moves inside a stage.
 *
 * @param stage The stage.
 * @param t_ms  Milliseconds since the scene began.
 * @param now_ms The clock.
 */
static void launch_place(kgui_launch_stage_t stage, uint32_t t_ms, uint32_t now_ms)
{
    bool const due = (0U == kgui_place_left(s_ln.placed_ms, now_ms));

    if ( KGUI_LAUNCH_FLIGHT == stage )
    {
        if ( due )
        {
            kgui_grow_icon_t const at = kgui_launch_icon_at(&s_ln.from, t_ms);
            uint8_t const          dim = kgui_launch_dim_opa(t_ms);

            launch_icon_place(&at);
            if ( dim != s_ln.dim_opa )
            {
                s_ln.dim_opa = dim;
                lv_obj_set_style_bg_opa(s_ln.dim, (lv_opa_t)dim, LV_PART_MAIN);
            }
            s_ln.placed_ms = now_ms;
        }
    }
    else if ( KGUI_LAUNCH_FILL == stage )
    {
        /* Drawn in the edge's own steps. */
        kgui_ring_progress(&s_ln.ring, kgui_launch_fill_pct(t_ms));
        s_ln.placed_ms = now_ms;
    }
    else if ( KGUI_LAUNCH_CLOSE == stage )
    {
        if ( due )
        {
            kgui_ring_tick(&s_ln.ring, now_ms);
            if ( LAUNCH_POP_AT <= t_ms )
            {
                lv_obj_set_style_transform_scale(s_ln.icon.disc,
                                                 (int32_t)kgui_pop_scale(t_ms - LAUNCH_POP_AT), LV_PART_MAIN);
            }
            s_ln.placed_ms = now_ms;
        }
    }
    else if ( KGUI_LAUNCH_FADE == stage )
    {
        uint8_t const fade = kgui_launch_fade_opa(t_ms);

        if ( fade != s_ln.fade_opa )
        {
            s_ln.fade_opa = fade;
            lv_obj_set_style_bg_opa(s_ln.fade, (lv_opa_t)fade, LV_PART_MAIN);
        }
    }
    else
    {
        /* Black: nothing moves. */
    }
}

/**
 * @brief Make the app's name, hidden, under where the icon stops.
 *
 * @param name The name; one too long for its line ends in dots.
 * @return The label, or NULL.
 */
static lv_obj_t *launch_name_make(const char *name)
{
    lv_obj_t * const label = lv_label_create(s_ln.root);

    if ( NULL != label )
    {
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_pos(label, LAUNCH_NAME_X, KGUI_LAUNCH_NAME_Y);
        lv_obj_set_size(label, LAUNCH_NAME_W, (int32_t)lv_font_get_line_height(&kui_font_display_40));
        lv_obj_set_style_text_font(label, &kui_font_display_40, LV_PART_MAIN);
        lv_obj_set_style_text_color(label, KUI_COLOR_TEXT_ON_BG, LV_PART_MAIN);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_label_set_text(label, name);
        lv_obj_set_hidden(label, true);
    }
    return label;
}

/**
 * @brief Start the scene's clock.
 *
 * @param stage  The stage it begins in.
 * @param now_ms The clock.
 */
static void launch_start(kgui_launch_stage_t stage, uint32_t now_ms)
{
    s_ln.stage     = stage;
    s_ln.t0_ms     = now_ms - kgui_launch_stage_start(stage);
    s_ln.placed_ms = now_ms;
    s_ln.dim_opa   = 0U;
    s_ln.fade_opa  = 0U;
}

/**
 * @brief The scene's ground: it covers the glass and takes every touch.
 *
 * @param layer What it stands on.
 * @return true when LVGL had room for it.
 */
static bool launch_ground(lv_obj_t *layer)
{
    kgui_launch_end();
    s_ln.root = kgui_plain(layer, 0, 0, (int32_t)KBSP_LCD_H_RES, (int32_t)KBSP_LCD_V_RES);
    if ( NULL != s_ln.root )
    {
        lv_obj_set_clickable(s_ln.root, true);
    }
    return NULL != s_ln.root;
}

bool kgui_launch_begin(lv_obj_t *layer, const kgui_icon_spec_t *look, const char *name,
                       const kgui_grow_icon_t *from, uint32_t now_ms)
{
    bool ok = launch_ground(layer);

    if ( ok )
    {
        s_ln.dim = launch_black(s_ln.root);
        ok       = (NULL != s_ln.dim)
                   && kgui_ring_create_edge(&s_ln.ring, s_ln.root, KUI_COLOR_ACTION)
                   && kgui_icon_make(&s_ln.icon, s_ln.root, from->size);
    }
    if ( ok )
    {
        s_ln.name = launch_name_make(name);
        s_ln.fade = launch_black(s_ln.root);
        ok        = (NULL != s_ln.name) && (NULL != s_ln.fade);
    }
    if ( ok )
    {
        kgui_ring_show(&s_ln.ring, false);
        kgui_icon_dress(&s_ln.icon, look, from->size);
        s_ln.from = *from;
        launch_start(KGUI_LAUNCH_FLIGHT, now_ms);
        launch_icon_place(from);
    }
    else
    {
        kgui_launch_end();
    }
    return ok;
}

uint32_t kgui_launch_tick(uint32_t now_ms)
{
    uint32_t ev = 0U;

    if ( (NULL != s_ln.root) && (KGUI_LAUNCH_DONE != s_ln.stage) )
    {
        uint32_t const            t     = now_ms - s_ln.t0_ms;
        kgui_launch_stage_t const stage = kgui_launch_stage_at(t);

        while ( s_ln.stage < stage )
        {
            uint32_t const next = (uint32_t)s_ln.stage + 1U;

            s_ln.stage = (kgui_launch_stage_t)next;
            launch_enter(s_ln.stage, now_ms);
        }
        launch_place(s_ln.stage, t, now_ms);
        if ( KGUI_LAUNCH_DONE == s_ln.stage )
        {
            ev = KGUI_LAUNCH_EV_RUN;
        }
    }
    return ev;
}

uint32_t kgui_launch_wait(uint32_t now_ms, uint32_t next)
{
    uint32_t wait = next;

    if ( (NULL != s_ln.root) && (KGUI_LAUNCH_DONE != s_ln.stage) )
    {
        uint32_t const            t     = now_ms - s_ln.t0_ms;
        kgui_launch_stage_t const after = kgui_launch_stage_at(t);
        uint32_t                  left  = kgui_place_left(s_ln.placed_ms, now_ms);

        if ( KGUI_LAUNCH_FADE == after )
        {
            left = KGUI_LAUNCH_FADE_STEP_MS - ((t - LAUNCH_FADE_AT) % KGUI_LAUNCH_FADE_STEP_MS);
        }
        else
        {
            /* The rest is placed on the frame rate. */
        }
        if ( left < wait )
        {
            wait = left;
        }
        if ( KGUI_LAUNCH_DONE != after )
        {
            uint32_t const following = (uint32_t)after + 1U;
            uint32_t const edge      = kgui_launch_stage_start((kgui_launch_stage_t)following) - t;

            if ( edge < wait )
            {
                wait = edge;
            }
        }
    }
    return wait;
}

void kgui_launch_end(void)
{
    if ( NULL != s_ln.root )
    {
        lv_obj_delete(s_ln.root);
    }
    s_ln.root      = NULL;
    s_ln.dim       = NULL;
    s_ln.name      = NULL;
    s_ln.fade      = NULL;
    s_ln.icon.disc = NULL;
    s_ln.icon.img  = NULL;
    s_ln.icon.mono = NULL;
    s_ln.ring.glass = NULL;
    s_ln.stage     = KGUI_LAUNCH_IDLE;
}

bool kgui_launch_active(void)
{
    return NULL != s_ln.root;
}

bool kgui_launch_stoppable(void)
{
    return (NULL != s_ln.root) && (KGUI_LAUNCH_DONE != s_ln.stage);
}

const char *kgui_launch_word(void)
{
    static const char *const WORDS[] = { "idle", "flight", "fill", "close", "fade", "done" };
    const char *word = WORDS[KGUI_LAUNCH_IDLE];

    if ( (uint32_t)s_ln.stage < (uint32_t)(sizeof(WORDS) / sizeof(WORDS[0])) )
    {
        word = WORDS[s_ln.stage];
    }
    return word;
}
