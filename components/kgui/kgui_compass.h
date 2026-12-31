/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_compass.h
 * @brief How kodeOS learns the magnets of the Dot it runs on, for the compass.
 *
 * Every Dot carries its own magnets, the speaker's and the back connector's,
 * and the compass needs their field taken away: AO_Imu's `mag_cal` setting,
 * which every app reads through kode_mag_read(). kodeOS keeps it right while
 * the glass is lit and the Dot moves in the hand, with nobody asked, and
 * measures it at once when a person asks for it in Settings.
 *
 * This is the part that decides: when the two chips are read, which readings
 * go together, and whether what they say is worth storing. It asks nothing of
 * anyone: AO_Gui does.
 *
 * What a person measures is not undone: a stored calibration moves only when
 * the readings contradict it by several times their own doubt, and then only
 * part of the way.
 */
#ifndef KGUI_COMPASS_H
#define KGUI_COMPASS_H

#include <stdbool.h>
#include <stdint.h>

#include "kcompass_iron.h"
#include "kdrv_qmc5883p.h"

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_COMPASS_LOOK_MS    3000U     /**< Between two looks at whether the Dot moves; the chips rest between them. */
#define KGUI_COMPASS_READ_MS    200U      /**< Between two readings while it moves.               */
#define KGUI_COMPASS_HAND_MS    100U      /**< Between two readings of a calibration by hand.     */
#define KGUI_COMPASS_MOVED_MG   60        /**< A change of the acceleration this large is a move. */
#define KGUI_COMPASS_LIVELY_MS  2000U     /**< How long after a move the readings go on.          */
#define KGUI_COMPASS_PLACE_MS   600000U   /**< The longest a set of readings is of one place.     */
#define KGUI_COMPASS_REST_MS    3600000U  /**< After an answer, how long before learning again.   */
#define KGUI_COMPASS_HAND_MAX_MS 60000U   /**< The longest a calibration by hand goes on.         */

#define KGUI_COMPASS_DOUBT_MG       20.0F /**< The most doubt a first calibration is stored with.  */
#define KGUI_COMPASS_DOUBT_HAND_MG  5.0F  /**< And one by hand.                                    */
#define KGUI_COMPASS_HAND_POSES     24U   /**< The fewest readings of one by hand.                 */
#define KGUI_COMPASS_CHANGE_MG      20.0F /**< The least a stored one is moved for.                */
#define KGUI_COMPASS_CHANGE_DOUBTS  4.0F  /**< And the least, in doubts of the readings.           */
#define KGUI_COMPASS_SHARE          0.3F  /**< The share of the difference it is moved by.         */
#define KGUI_COMPASS_EARTH_MIN_MG   200.0F /**< The weakest field taken for the Earth's.           */
#define KGUI_COMPASS_EARTH_MAX_MG   700.0F /**< And the strongest.                                 */
#define KGUI_COMPASS_OFF_SHARE      0.1F  /**< The most the readings are off their sphere, of its radius. */

/** @brief What is asked of the chips now. */
typedef enum {
    KGUI_COMPASS_ASK_NONE = 0,  /**< Nothing.                              */
    KGUI_COMPASS_ASK_MOVE,      /**< The acceleration: does the Dot move?  */
    KGUI_COMPASS_ASK_BOTH       /**< The acceleration and the field.       */
} kgui_compass_ask_t;

/** @brief How a calibration by hand stands. */
typedef enum {
    KGUI_COMPASS_HAND_NONE = 0,  /**< None goes on.                          */
    KGUI_COMPASS_HAND_TURNING,   /**< The Dot is to be turned.               */
    KGUI_COMPASS_HAND_LATE       /**< It ran out of time; the last word said. */
} kgui_compass_hand_t;

/** @brief The learning's state. Zeros is the start. */
typedef struct {
    kcompass_poses_t    poses;       /**< The readings of this place.                    */
    kcompass_iron_t     iron;        /**< What they say; read while @c known.            */
    int32_t             was_mg[KDRV_QMC5883P_AXES]; /**< The last acceleration.          */
    uint32_t            asked_ms;    /**< When the chips were last asked.                */
    uint32_t            moved_ms;    /**< When the Dot last moved.                       */
    uint32_t            place_ms;    /**< When the set was started.                      */
    uint32_t            rest_ms;     /**< When the last answer was given.                */
    uint32_t            hand_ms;     /**< When the calibration by hand began.            */
    kgui_compass_hand_t hand;        /**< The calibration by hand.                       */
    bool                asked;       /**< @c asked_ms counts.                            */
    bool                had;         /**< @c was_mg holds one.                           */
    bool                lively;      /**< @c moved_ms counts.                            */
    bool                known;       /**< @c iron holds what the readings say.           */
    bool                resting;     /**< Learnt: nothing is read until @c rest_ms is old. */
} kgui_compass_t;

/**
 * @brief What to ask of the chips now. Call it on the tick, with the glass lit.
 * @param c   The state.
 * @param now khal_time_ms().
 * @return The ask, counted as made.
 */
kgui_compass_ask_t kgui_compass_ask(kgui_compass_t *c, uint32_t now);

/**
 * @brief Take an acceleration.
 * @param c        The state.
 * @param accel_mg The QMI8658A's reading, mg.
 * @param now      khal_time_ms().
 */
void kgui_compass_felt(kgui_compass_t *c, const int32_t accel_mg[KDRV_QMC5883P_AXES], uint32_t now);

/**
 * @brief Take a field, read right after the last acceleration.
 * @param c        The state.
 * @param field_mg The QMC5883P's reading, uncorrected, mG.
 * @param now      khal_time_ms().
 * @return true when the readings may be worth storing: ask for the stored
 *         calibration and call kgui_compass_settle() with it.
 */
bool kgui_compass_field(kgui_compass_t *c, const int32_t field_mg[KDRV_QMC5883P_AXES], uint32_t now);

/**
 * @brief Whether the readings change the stored calibration, and into what.
 * @param c   The state.
 * @param now khal_time_ms().
 * @param has Whether one is stored.
 * @param stored The stored one when @p has; the one to store when the answer is true.
 * @return true when @p stored is to be stored.
 */
bool kgui_compass_settle(kgui_compass_t *c, uint32_t now, bool has, kdrv_qmc5883p_cal_t *stored);

/**
 * @brief Start a calibration by hand, or give up the one that goes on.
 * @param c   The state.
 * @param now khal_time_ms().
 * @param on  true to start.
 */
void kgui_compass_hand(kgui_compass_t *c, uint32_t now, bool on);

/**
 * @brief How far along a calibration by hand is.
 * @param c The state.
 * @return Per cent, 0 to 99; it is over at 100.
 */
uint8_t kgui_compass_hand_percent(const kgui_compass_t *c);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_COMPASS_H */
