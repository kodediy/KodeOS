/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_setrow.h
 * @brief What the rows of Settings and of its pages say of each setting.
 *
 * Pure: no LVGL, no board. A row of Settings says in a few words what its page
 * holds, and its disc is blue only while what it is about is on and working.
 */
#ifndef KGUI_SETROW_H
#define KGUI_SETROW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "kgui_haptic.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A radio as Settings sees it. */
typedef struct {
    bool on;        /**< The person's switch. */
    bool gave_up;   /**< The radio chip stopped answering, and nothing more is tried. */
    bool seeking;   /**< Getting back: the radio chip, or a network. */
    bool linked;    /**< On a network; Wi-Fi only. */
} kgui_setrow_radio_t;

/** @brief One supply of the header as its row sees it. */
typedef struct {
    bool on;     /**< It gives current. */
    bool asked;  /**< A switch of it waits for its answer. */
    bool want;   /**< What that switch asked for. */
    bool cable;  /**< A cable is in, and it runs on the battery only. */
} kgui_setrow_rail_t;

/**
 * @brief The Wi-Fi row's words.
 *
 * @param r The radio.
 * @return "Off", "Not responding", "Connecting", "Not connected", or NULL for
 *         the network's own name.
 */
const char *kgui_setrow_wifi(kgui_setrow_radio_t const *r);

/**
 * @brief The Bluetooth row's words.
 *
 * @param r The radio; `linked` is not read.
 * @return "Off", "Not responding", "Connecting" or "On".
 */
const char *kgui_setrow_ble(kgui_setrow_radio_t const *r);

/**
 * @brief Say the charge: "78%", or "78%, charging".
 *
 * @param known    Something measures the cell.
 * @param soc      The charge, in percent.
 * @param charging It is filling.
 * @param out      Receives the words; "No reading" while @p known is false.
 * @param cap      Its size.
 */
void kgui_setrow_battery(bool known, uint8_t soc, bool charging, char *out, size_t cap);

/**
 * @brief The Vibration row's words.
 *
 * @param level What the person chose.
 * @param muted The volume is at silence, which holds the motor off.
 * @return "Off", "Light" or "Normal", and "Off while muted" for a choice that
 *         silence holds back.
 */
const char *kgui_setrow_vibration(kgui_haptic_level_t level, bool muted);

/**
 * @brief The words of one supply's row.
 *
 * @param r The supply.
 * @return "Turning on" or "Turning off" while a switch waits, "On", "Only on
 *         battery" while a cable keeps it off, or "Off".
 */
const char *kgui_setrow_rail(kgui_setrow_rail_t const *r);

/**
 * @brief Where one supply's switch stands: where a press left it while its
 *        answer is on the way, and where the supply is otherwise.
 *
 * @param r The supply.
 * @return true for on.
 */
bool kgui_setrow_rail_switch(kgui_setrow_rail_t const *r);

/**
 * @brief The Pins row's words: which supplies are on.
 *
 * @param v33 The 3.3 V gives current.
 * @param v5  The 5 V gives current.
 * @return "Off", "3.3 V", "5 V" or "3.3 V and 5 V".
 */
const char *kgui_setrow_pins(bool v33, bool v5);

/**
 * @brief What a switch that did not happen says.
 *
 * @param v5   The 5 V; false for the 3.3 V.
 * @param want What the switch asked for.
 * @return The hint's words.
 */
const char *kgui_setrow_rail_failed(bool v5, bool want);

/**
 * @brief Say a time of day.
 *
 * @param hour 0 to 23.
 * @param min  0 to 59.
 * @param h12  true for "9:05 PM", false for "21:05".
 * @param out  Receives the words.
 * @param cap  Its size.
 */
void kgui_setrow_clock(int32_t hour, int32_t min, bool h12, char *out, size_t cap);

/**
 * @brief A month's short name.
 *
 * @param mon The month, 0 for January.
 * @return "Jan" to "Dec"; "" for a month out of range.
 */
const char *kgui_setrow_month(int32_t mon);

/**
 * @brief Say a time and its day: "10:09, 31 Dec".
 *
 * @param t   The local time; its hour, minute, day and month are read.
 * @param h12 true for "9:05 PM, 31 Dec".
 * @param out Receives the words.
 * @param cap Its size.
 */
void kgui_setrow_when(struct tm const *t, bool h12, char *out, size_t cap);

/**
 * @brief The Automatic row's words.
 *
 * @param on    A time server sets the clock.
 * @param known The clock was told the time.
 * @return "From Wi-Fi", "Needs Wi-Fi" while nothing has told it, or "Off".
 */
const char *kgui_setrow_auto(bool on, bool known);

/**
 * @brief Whether the Time page offers to set the clock by hand.
 *
 * @param on    A time server sets the clock.
 * @param known The clock was told the time.
 * @return true while no server sets it, or none has yet.
 */
bool kgui_setrow_by_hand(bool on, bool known);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_SETROW_H */
