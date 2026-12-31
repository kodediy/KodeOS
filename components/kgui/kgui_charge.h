/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_charge.h
 * @brief What a board on a cable is doing with it, in words a person reads.
 */
#ifndef KGUI_CHARGE_H
#define KGUI_CHARGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the cable is doing. */
typedef enum {
    KGUI_CHARGE_NO_CABLE = 0,  /**< No cable. */
    KGUI_CHARGE_ON,            /**< The cell is filling. */
    KGUI_CHARGE_FULL,          /**< The cell is full. */
    KGUI_CHARGE_WARM,          /**< Held: the pack is too warm. */
    KGUI_CHARGE_COLD,          /**< Held: the pack is too cold. */
    KGUI_CHARGE_IDLE           /**< A cable, no charge, and no reason known. */
} kgui_charge_t;

#define KGUI_CHARGE_NEAR_FULL_PCT 95U   /**< From this charge on, a cable that adds nothing is a cell that is full: the chip tops it up now and then. */
#define KGUI_CHARGE_CELL_MIN_MV   2500U /**< Under this voltage nothing is measured: what the charger's converter reads with no cell stands below it. */

/** @brief What the Battery page says under its bar. */
typedef struct {
    const char *title;  /**< What the cell is doing. */
    const char *line;   /**< Why, or what to do; NULL for nothing. */
    bool        cable;  /**< It is about the cable: the row wears the plug and not the battery. */
    bool        full;   /**< The cell is full. */
} kgui_charge_page_t;

/**
 * @brief Read a battery reading.
 * @param vbus A good input is present.
 * @param chrg kdrv_bq25896_chrg_stat_t.
 * @param ntc  kdrv_bq25896's NTC_FAULT: 0 normal, 2 warm, 3 cool, 5 cold, 6 hot.
 * @param soc  The charge, percent.
 * @return What the cable is doing.
 */
kgui_charge_t kgui_charge_state(bool vbus, uint8_t chrg, uint8_t ntc, uint8_t soc);

/**
 * @brief Whether a state is a charge held for the pack's temperature.
 * @param state The state.
 * @return true for KGUI_CHARGE_WARM and KGUI_CHARGE_COLD.
 */
bool kgui_charge_held(kgui_charge_t state);

/**
 * @brief The few words a state is said in.
 * @param state The state.
 * @param soc   The charge, percent.
 * @param out   Receives them; empty for KGUI_CHARGE_NO_CABLE.
 * @param cap   Bytes in @p out.
 */
void kgui_charge_words(kgui_charge_t state, uint8_t soc, char *out, size_t cap);

/**
 * @brief Whether the charge that was read is a cell's.
 *
 * A gauge that measures no cell says 0 % on every reading. A charge above 0,
 * or a charge that is running, is a cell's; so is a 0 % once a charge above it
 * was seen, and a 0 % on battery with the voltage of a cell behind it.
 *
 * @param state   What the cable is doing.
 * @param soc     The charge, percent.
 * @param vbat_mv The cell's voltage, millivolts.
 * @param seen    A charge above 0 % was read before.
 * @return true when the charge can be shown.
 */
bool kgui_charge_read(kgui_charge_t state, uint8_t soc, uint16_t vbat_mv, bool seen);

/**
 * @brief The words of the Battery page.
 *
 * @param state   What the cable is doing.
 * @param soc     The charge, percent.
 * @param low     The charge is low, or critical.
 * @param read    The charge is a cell's (kgui_charge_read()).
 * @param settled The cable has been in long enough to know what it does: until
 *                then an idle cable is not blamed.
 * @return The words, in static strings.
 */
kgui_charge_page_t kgui_charge_page(kgui_charge_t state, uint8_t soc, bool low, bool read, bool settled);

/**
 * @brief Whether this reading has something to say, and what.
 *
 * A cable coming in owes a notice, which is said with the first reading that
 * knows what the cable is doing: the chip takes a moment to start the charge, so
 * a first look that sees nothing happening waits for one more. A charge that
 * comes to be held later is said when it does.
 *
 * @param was     The state of the reading before.
 * @param now     This reading's state.
 * @param plugged The cable has just come in.
 * @param owed    Whether a cable's notice is still owed, kept by the caller.
 * @param soc     The charge, percent.
 * @param out     Receives the words when true is returned.
 * @param cap     Bytes in @p out.
 * @return true when there is something to say.
 */
bool kgui_charge_notice(kgui_charge_t was, kgui_charge_t now, bool plugged, bool *owed,
                        uint8_t soc, char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_CHARGE_H */
