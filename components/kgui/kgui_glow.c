/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_glow.c
 * @brief The charge's light: its contact, its path and its moments (kgui_glow.h).
 */
#include "kgui_glow.h"

#include <math.h>
#include <stddef.h>

#define GLOW_PI         3.14159265F /**< Pi. */
#define GLOW_HALF_DEG   180.0F      /**< Half a turn, in degrees. */
#define GLOW_DOWN_DEG   90.0F       /**< Straight down the glass, in degrees: a quarter turn, too. */
#define GLOW_TURN_DEG   360.0F      /**< A whole turn. */
#define GLOW_LINE_IN    ((float)KGUI_GLOW_W / 2.0F) /**< The middle of the line, in from the glass. */
#define GLOW_R          ((float)KGUI_GLOW_CORNER_R - GLOW_LINE_IN) /**< The corners' radius to the middle of the line. */
#define GLOW_STRAIGHT   ((float)((KGUI_GLOW_GLASS_W / 2) - KGUI_GLOW_CORNER_R)) /**< Half of the bottom or the top straight. */
#define GLOW_TALL       ((float)(KGUI_GLOW_GLASS_H - (2 * KGUI_GLOW_CORNER_R))) /**< A side's straight. */
#define GLOW_BEND       ((GLOW_R * GLOW_PI) / 2.0F) /**< A corner. */
#define GLOW_CX         ((float)(KGUI_GLOW_GLASS_W - KGUI_GLOW_CORNER_R)) /**< Across to the right corners' centres. */
#define GLOW_LOW_CY     ((float)(KGUI_GLOW_GLASS_H - KGUI_GLOW_CORNER_R)) /**< Down to the bottom corner's centre. */
#define GLOW_TOP_CY     ((float)KGUI_GLOW_CORNER_R) /**< Down to the top corner's centre. */

/* ---- When it is due --------------------------------------------------------- */

bool kgui_glow_due(kgui_glow_watch_t *w, kgui_charge_t now, uint32_t now_ms)
{
    bool const power = (KGUI_CHARGE_NO_CABLE != now);
    bool       due   = false;

    if ( !w->seen )
    {
        w->seen   = true;
        w->owed   = false;
        w->out_ms = now_ms - KGUI_GLOW_REARM_MS;
    }
    else if ( power && (!w->power) )
    {
        if ( KGUI_GLOW_REARM_MS <= (now_ms - w->out_ms) )
        {
            w->owed = true;
        }
    }
    else if ( (!power) && w->power )
    {
        w->out_ms = now_ms;
    }
    else
    {
        /* The power is as it was. */
    }
    w->power = power;
    if ( w->owed && ((KGUI_CHARGE_ON == now) || (KGUI_CHARGE_FULL == now)) )
    {
        w->owed = false;
        due     = true;
    }
    return due;
}

/* ---- The path ----------------------------------------------------------------- */

float kgui_glow_from(kgui_glow_piece_t piece)
{
    static const float LONG[KGUI_GLOW_PIECES] = { GLOW_STRAIGHT, GLOW_BEND, GLOW_TALL, GLOW_BEND, GLOW_STRAIGHT };
    float s = 0.0F;

    for ( uint32_t i = 0U; (uint32_t)piece > i; i++ )
    {
        s += LONG[i];
    }
    return s;
}

float kgui_glow_length(void)
{
    return kgui_glow_from(KGUI_GLOW_PIECES);
}

float kgui_glow_reach(uint8_t pct)
{
    float const span = (float)KGUI_GLOW_GLASS_H - (float)KGUI_GLOW_W;
    float const up   = (span * (float)pct) / (float)KGUI_GLOW_FULL_PCT;
    float       s;

    if ( KGUI_GLOW_FULL_PCT <= pct )
    {
        s = kgui_glow_length();
    }
    else if ( GLOW_R > up )
    {
        s = kgui_glow_from(KGUI_GLOW_CORNER_LOW) + (GLOW_R * acosf((GLOW_R - up) / GLOW_R));
    }
    else if ( (GLOW_R + GLOW_TALL) > up )
    {
        s = kgui_glow_from(KGUI_GLOW_SIDE) + (up - GLOW_R);
    }
    else
    {
        s = kgui_glow_from(KGUI_GLOW_CORNER_TOP) + (GLOW_R * asinf((up - GLOW_R - GLOW_TALL) / GLOW_R));
    }
    return s;
}

/**
 * @brief The piece a point of the path is in.
 *
 * @param s Pixels along the path.
 * @return The piece; the last one from its beginning on.
 */
static kgui_glow_piece_t glow_piece_of(float s)
{
    kgui_glow_piece_t piece = KGUI_GLOW_FOOT;

    for ( uint32_t i = (uint32_t)KGUI_GLOW_CORNER_LOW; (uint32_t)KGUI_GLOW_PIECES > i; i++ )
    {
        if ( kgui_glow_from((kgui_glow_piece_t)i) <= s )
        {
            piece = (kgui_glow_piece_t)i;
        }
    }
    return piece;
}

/**
 * @brief A point of a piece's own path, whichever piece the point is nearest.
 *
 * @param piece The piece.
 * @param s     Pixels along the whole path.
 * @param out   Receives it.
 */
static void glow_point(kgui_glow_piece_t piece, float s, kgui_glow_point_t *out)
{
    float const along = s - kgui_glow_from(piece);
    float const turn  = along / GLOW_R;

    switch ( piece )
    {
        case KGUI_GLOW_FOOT: {
            out->x   = ((float)KGUI_GLOW_GLASS_W / 2.0F) + along;
            out->y   = (float)KGUI_GLOW_GLASS_H - GLOW_LINE_IN;
            out->deg = 0.0F;
            break;
        }
        case KGUI_GLOW_CORNER_LOW: {
            out->x   = GLOW_CX + (GLOW_R * sinf(turn));
            out->y   = GLOW_LOW_CY + (GLOW_R * cosf(turn));
            out->deg = GLOW_TURN_DEG - ((turn * GLOW_HALF_DEG) / GLOW_PI);
            break;
        }
        case KGUI_GLOW_SIDE: {
            out->x   = (float)KGUI_GLOW_GLASS_W - GLOW_LINE_IN;
            out->y   = GLOW_LOW_CY - along;
            out->deg = GLOW_TURN_DEG - GLOW_DOWN_DEG;
            break;
        }
        case KGUI_GLOW_CORNER_TOP: {
            out->x   = GLOW_CX + (GLOW_R * cosf(turn));
            out->y   = GLOW_TOP_CY - (GLOW_R * sinf(turn));
            out->deg = (GLOW_TURN_DEG - GLOW_DOWN_DEG) - ((turn * GLOW_HALF_DEG) / GLOW_PI);
            break;
        }
        case KGUI_GLOW_HEAD:
        case KGUI_GLOW_PIECES:
        default: {
            out->x   = GLOW_CX - along;
            out->y   = GLOW_LINE_IN;
            out->deg = GLOW_HALF_DEG;
            break;
        }
    }
}

void kgui_glow_at(float s, kgui_glow_point_t *out)
{
    glow_point(glow_piece_of(s), s, out);
}

float kgui_glow_snap(float s)
{
    kgui_glow_piece_t const piece = glow_piece_of(s);
    float const             from  = kgui_glow_from(piece);
    float                   step  = 1.0F;

    if ( (KGUI_GLOW_CORNER_LOW == piece) || (KGUI_GLOW_CORNER_TOP == piece) )
    {
        step = GLOW_BEND / GLOW_DOWN_DEG;
    }
    return fminf(from + (roundf((s - from) / step) * step), kgui_glow_length());
}

void kgui_glow_stretch(float from, float to, kgui_glow_box_t *out)
{
    kgui_glow_piece_t const piece = glow_piece_of((from + to) / 2.0F);
    kgui_glow_point_t a;
    kgui_glow_point_t b;

    glow_point(piece, from, &a);
    glow_point(piece, to, &b);
    /* Half the line to every side of both ends holds the stretch: a corner's
     * bends outwards by less than that in a third of a quarter. */
    out->x1 = (int32_t)floorf(fminf(a.x, b.x) - GLOW_LINE_IN) - 1;
    out->y1 = (int32_t)floorf(fminf(a.y, b.y) - GLOW_LINE_IN) - 1;
    out->x2 = (int32_t)ceilf(fmaxf(a.x, b.x) + GLOW_LINE_IN);
    out->y2 = (int32_t)ceilf(fmaxf(a.y, b.y) + GLOW_LINE_IN);
}

void kgui_glow_mirror(kgui_glow_box_t *box)
{
    int32_t const left = (KGUI_GLOW_GLASS_W - 1) - box->x2;

    box->x2 = (KGUI_GLOW_GLASS_W - 1) - box->x1;
    box->x1 = left;
}

/* ---- The moments ----------------------------------------------------------------- */

/**
 * @brief How long the climb to a point takes: a longer way takes longer, and
 *        goes faster.
 *
 * @param reach Pixels along the path.
 * @return Milliseconds.
 */
static uint32_t glow_climb_ms(float reach)
{
    float const more = (float)(KGUI_GLOW_CLIMB_MAX_MS - KGUI_GLOW_CLIMB_MIN_MS);

    return KGUI_GLOW_CLIMB_MIN_MS + (uint32_t)((more * reach) / kgui_glow_length());
}

/**
 * @brief How much of a movement has gone by.
 *
 * @param since_ms How long ago it began.
 * @param for_ms   How long it takes.
 * @return 0 to 1.
 */
static float glow_share(uint32_t since_ms, uint32_t for_ms)
{
    float share = 1.0F;

    if ( for_ms > since_ms )
    {
        share = (float)since_ms / (float)for_ms;
    }
    return share;
}

/**
 * @brief How much of the light is left while it goes out.
 *
 * @param since_ms How long it has been going out.
 * @param for_ms   How long that takes.
 * @return 1 to 0, slow at both ends.
 */
static float glow_left(uint32_t since_ms, uint32_t for_ms)
{
    float const t = glow_share(since_ms, for_ms);

    return 1.0F - (t * t * (3.0F - (2.0F * t)));
}

/**
 * @brief What the light would show with the power still in.
 *
 * @param reach    How far it climbs.
 * @param since_ms How long ago it began.
 * @param out      Receives it.
 */
static void glow_whole(float reach, uint32_t since_ms, kgui_glow_look_t *out)
{
    float const togo = 1.0F - glow_share(since_ms, glow_climb_ms(reach));
    float       tag  = 0.0F;
    float       left = 1.0F;

    if ( KGUI_GLOW_TAG_AT_MS < since_ms )
    {
        tag = glow_share(since_ms - KGUI_GLOW_TAG_AT_MS, KGUI_GLOW_TAG_IN_MS);
    }
    if ( KGUI_GLOW_OUT_AT_MS < since_ms )
    {
        left = glow_left(since_ms - KGUI_GLOW_OUT_AT_MS, KGUI_GLOW_OUT_MS);
    }
    out->len  = reach * (1.0F - (togo * togo * togo));
    out->line = (uint8_t)((float)KGUI_GLOW_OPA_FULL * left);
    out->tag  = (uint8_t)((float)KGUI_GLOW_OPA_FULL * tag * left);
    out->over = (KGUI_GLOW_OUT_AT_MS + KGUI_GLOW_OUT_MS) <= since_ms;
}

void kgui_glow_look(float reach, uint32_t since_ms, bool cut, uint32_t cut_ms, kgui_glow_look_t *out)
{
    if ( cut && (cut_ms <= since_ms) )
    {
        uint32_t const gone = since_ms - cut_ms;
        float const    left = glow_left(gone, KGUI_GLOW_CUT_MS);

        glow_whole(reach, cut_ms, out);
        out->line = (uint8_t)((float)out->line * left);
        out->tag  = (uint8_t)((float)out->tag * left);
        out->over = out->over || (KGUI_GLOW_CUT_MS <= gone);
    }
    else
    {
        glow_whole(reach, since_ms, out);
    }
}

uint32_t kgui_glow_next(float reach, uint32_t since_ms, bool cut)
{
    uint32_t next = KGUI_GLOW_STEP_MS;

    if ( (!cut) && (glow_climb_ms(reach) <= since_ms) && (KGUI_GLOW_OUT_AT_MS > since_ms) )
    {
        next = KGUI_GLOW_OUT_AT_MS - since_ms;
    }
    return next;
}
