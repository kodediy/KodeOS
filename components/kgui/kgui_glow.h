/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_glow.h
 * @brief The charge's light: when it is due, the path it climbs along the
 *        glass and what it shows at each moment. No LVGL.
 *
 * A line is born at the bottom middle of the glass, climbs both sides at once
 * to the height of the battery's charge, waits there and goes out. A full
 * battery closes it at the top middle.
 */
#ifndef KGUI_GLOW_H
#define KGUI_GLOW_H

#include <stdbool.h>
#include <stdint.h>

#include "kgui_charge.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- When it is due --------------------------------------------------------- */

#define KGUI_GLOW_REARM_MS     3000U /**< Power that is back sooner than this is the same contact, bouncing: longer than one reading of the charger and shorter than two. */

/** @brief What is known of the contact; all zero before the first reading. */
typedef struct {
    bool     seen;    /**< There has been a reading. */
    bool     power;   /**< The last one had power in. */
    bool     owed;    /**< This contact has not shown its light yet. */
    uint32_t out_ms;  /**< When the power was last seen to leave. */
} kgui_glow_watch_t;

/**
 * @brief Whether this reading is the one that shows the light.
 *
 * Once for each contact, at its first reading that says the battery is filling
 * or full, however late that comes: the charger takes a moment to begin, and a
 * pack too warm or too cold begins when it can. Power that was in at the first
 * reading is no news. Power that leaves and is back within KGUI_GLOW_REARM_MS
 * is the same contact.
 *
 * @param w      What is known, kept by the caller.
 * @param now    This reading's state.
 * @param now_ms The clock.
 * @return true when the light is to be shown.
 */
bool kgui_glow_due(kgui_glow_watch_t *w, kgui_charge_t now, uint32_t now_ms);

/* ---- The path ----------------------------------------------------------------- */

#define KGUI_GLOW_GLASS_W      410   /**< The glass's width; the drawing checks it against the board. */
#define KGUI_GLOW_GLASS_H      502   /**< Its height. */
#define KGUI_GLOW_CORNER_R     114   /**< The radius of its corners. */
#define KGUI_GLOW_W            8     /**< The line's width, in pixels: its outer side is flush with the glass. */
#define KGUI_GLOW_FULL_PCT     100U  /**< A full battery. */
#define KGUI_GLOW_SPLIT        3U    /**< Boxes a corner's piece is repainted in: one box would be mostly glass that did not change. */

/** @brief The pieces of one side's path, from the bottom middle up. */
typedef enum {
    KGUI_GLOW_FOOT = 0,   /**< Half of the bottom straight. */
    KGUI_GLOW_CORNER_LOW, /**< The bottom corner. */
    KGUI_GLOW_SIDE,       /**< The side. */
    KGUI_GLOW_CORNER_TOP, /**< The top corner. */
    KGUI_GLOW_HEAD,       /**< Half of the top straight. */
    KGUI_GLOW_PIECES      /**< How many. */
} kgui_glow_piece_t;

/** @brief A box on the glass, both ends inside it. */
typedef struct {
    int32_t x1;  /**< Its left. */
    int32_t y1;  /**< Its top. */
    int32_t x2;  /**< Its right. */
    int32_t y2;  /**< Its bottom. */
} kgui_glow_box_t;

/** @brief A point of the right side's path. */
typedef struct {
    float x;    /**< Across. */
    float y;    /**< Down. */
    float deg;  /**< Which way the line goes there: 0 to the right, 270 up, 180 to the left. */
} kgui_glow_point_t;

/**
 * @brief The length of one side's path, to the middle of the line.
 * @return Pixels.
 */
float kgui_glow_length(void);

/**
 * @brief How far along its path the line climbs for a charge.
 *
 * The line's end stands at the charge's share of the glass's height. Only a
 * full battery takes the top straight, so the ring closes for it alone.
 *
 * @param pct The charge, percent; more than full is full.
 * @return Pixels along the path, half of the bottom straight at least.
 */
float kgui_glow_reach(uint8_t pct);

/**
 * @brief Where a piece begins along the path.
 * @param piece The piece; KGUI_GLOW_PIECES answers the path's end.
 * @return Pixels along the path.
 */
float kgui_glow_from(kgui_glow_piece_t piece);

/**
 * @brief A point of the right side's path; the left side's is its mirror.
 * @param s   Pixels along the path.
 * @param out Receives it.
 */
void kgui_glow_at(float s, kgui_glow_point_t *out);

/**
 * @brief The length nearest to one that can be drawn with no gap at its end.
 *
 * LVGL's arcs begin and end at whole degrees, so in a corner the line ends at
 * one; on a straight, at a whole pixel of it.
 *
 * @param s Pixels along the path.
 * @return Pixels along the path, half a degree away at most.
 */
float kgui_glow_snap(float s);

/**
 * @brief The box a stretch of the line is drawn in, on the right side.
 *
 * @param from Where it begins along the path; both ends in the same piece.
 * @param to   Where it ends.
 * @param out  Receives the box, a pixel over for the smoothing of the edges.
 */
void kgui_glow_stretch(float from, float to, kgui_glow_box_t *out);

/**
 * @brief The same box on the other side of the glass.
 * @param box The box, mirrored in place.
 */
void kgui_glow_mirror(kgui_glow_box_t *box);

/* ---- The moments ----------------------------------------------------------------- */

#define KGUI_GLOW_OPA_FULL     255U  /**< Solid. */
#define KGUI_GLOW_STEP_MS      33U   /**< Between two drawings while it moves: a refresh of the glass. */
#define KGUI_GLOW_CLIMB_MIN_MS 396U  /**< How long the shortest climb takes. */
#define KGUI_GLOW_CLIMB_MAX_MS 891U  /**< How long the whole of it takes. */
#define KGUI_GLOW_TAG_AT_MS    99U   /**< When the bolt and the figure begin to come in. */
#define KGUI_GLOW_TAG_IN_MS    198U  /**< How long they take. */
#define KGUI_GLOW_OUT_AT_MS    1650U /**< When all of it begins to go out. */
#define KGUI_GLOW_OUT_MS       363U  /**< How long it takes to go out. */
#define KGUI_GLOW_CUT_MS       165U  /**< How long it takes when the power leaves. */

/** @brief What the light shows at a moment. */
typedef struct {
    float   len;    /**< How much of each side's path is lit, in pixels. */
    uint8_t line;   /**< How solid the line is. */
    uint8_t tag;    /**< How solid the bolt and the figure are. */
    bool    over;   /**< It is out. */
} kgui_glow_look_t;

/**
 * @brief What the light shows a time after it began.
 *
 * @param reach    How far it climbs (kgui_glow_reach()).
 * @param since_ms How long ago it began.
 * @param cut      The power has left: it stops where it is and goes out.
 * @param cut_ms   How long after it began that was.
 * @param out      Receives it.
 */
void kgui_glow_look(float reach, uint32_t since_ms, bool cut, uint32_t cut_ms, kgui_glow_look_t *out);

/**
 * @brief How long until the light has to be drawn again.
 *
 * @param reach    How far it climbs.
 * @param since_ms How long ago it began.
 * @param cut      The power has left.
 * @return KGUI_GLOW_STEP_MS while anything moves; while it stands, the time
 *         left until it begins to go out.
 */
uint32_t kgui_glow_next(float reach, uint32_t since_ms, bool cut);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_GLOW_H */
