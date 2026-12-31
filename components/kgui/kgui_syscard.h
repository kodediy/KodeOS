/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_syscard.h
 * @brief What the system cards say and when: a stopped app, a critical battery, a factory reset.
 */
#ifndef KGUI_SYSCARD_H
#define KGUI_SYSCARD_H

#include <stdbool.h>
#include <stdint.h>

#include "sdkconfig.h" /* CONFIG_KODEOS_DUMP_HTTP */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Every card ------------------------------------------------------------ */

#define KGUI_CARD_OK           "OK"                     /**< A card's plain answer, its one button: the card is left. */
#define KGUI_CARD_CLOSE        "Close"                  /**< The left pill of a failure that can be tried again: the card is left. */
#define KGUI_CARD_RETRY        "Retry"                  /**< ...and its right pill: the request is made again. */
#define KGUI_CARD_BUSY         "Busy. Try again"        /**< What a request says when its owner had no room for it, on a card or a hint. */

/* ---- Why something could not be done: a failure card's one line ------------- */

#define KGUI_WHY_SPACE         "Not enough space."      /**< The media or the flash has no room. */
#define KGUI_WHY_NETWORK       "No connection."         /**< The network is down or did not answer. */
#define KGUI_WHY_DAMAGED       "The file is damaged."   /**< The file does not read as what it says it is. */
#define KGUI_WHY_DEVICE        "Made for another device." /**< The image is another chip's. */
#define KGUI_WHY_POWER         "Battery too low."       /**< There is not the charge to do it. */
#define KGUI_WHY_BUSY          "Busy. Try again."       /**< Its owner was taken by other work. */

/* ---- The app that stopped -------------------------------------------------- */

#define KGUI_STOPPED_ANON      "An app"                 /**< The name when the app is not known. */
#define KGUI_STOPPED_SUB       "stopped"                /**< After the app's name, in the title. */
#define KGUI_STOPPED_AGAIN     "Run again"              /**< The card's right button. */
#define KGUI_STOPPED_CRASHED   "It crashed."            /**< Why, after a panic. */
#define KGUI_STOPPED_HUNG      "It stopped responding." /**< Why, after a watchdog. */
#define KGUI_STOPPED_BROWNOUT  "It lost power."         /**< Why, after a brownout. */

/**
 * @brief Whether the way an app ended raises the "stopped" card.
 *
 * @param end How AO_Boot says the app before this boot ended: a
 *            kboot_app_end_t, as an integer.
 * @return true for a panic, a watchdog or a brownout; false for a clean end,
 *         for a boot that is not back from an app and for a number that is
 *         none of them.
 */
bool kgui_stopped_is(int end);

/**
 * @brief The card's one line of why.
 *
 * @param end How the app ended: a kboot_app_end_t, as an integer.
 * @return KGUI_STOPPED_CRASHED, KGUI_STOPPED_HUNG or KGUI_STOPPED_BROWNOUT;
 *         "" for an end that raises no card. Never NULL.
 */
const char *kgui_stopped_reason(int end);

/* ---- kodeOS's own fault ---------------------------------------------------- */

#define KGUI_FAULT_NAME        "kodeOS restarted"       /**< The fault notice's title; the line under it is the Stopped card's why. */
#if CONFIG_KODEOS_DUMP_HTTP
#define KGUI_FAULT_REPORT      "Send a report to Kode?" /**< The notice's line when it offers to send the report. */
#define KGUI_FAULT_REPORT_SEND "Send"                   /**< The notice's right pill, beside Close: it sends the report. */
#define KGUI_FAULT_SENDING     "Sending report"         /**< The card while the report goes. */
#define KGUI_FAULT_SENDING_LINE "You can close this."   /**< ...and the line under it. */
#define KGUI_FAULT_SENT        "Report sent"            /**< ...once the service has it. */
#define KGUI_FAULT_UNSENT      "Couldn't send the report" /**< The failure's title. */
#define KGUI_FAULT_WHY_REFUSED "The service refused it" /**< In the log: the service answered something else. */
#define KGUI_FAULT_WHY_NO_ANSWER "No answer"            /**< In the log: no answer came. */
#define KGUI_FAULT_WHY_CHANNEL "No connection"          /**< In the log: the channel is down or names no link for reports. */
#define KGUI_FAULT_WHY_NONE    "Nothing to send"        /**< In the log: no dump of a kodeOS image is in flash. */
#endif

/* ---- The battery ----------------------------------------------------------- */

#define KGUI_BAT_CRIT_PCT        10U  /**< At or under this charge, and not charging, the battery is critical. */
#define KGUI_BAT_CRIT_REARM_PCT  3U   /**< The card rises again only after the charge climbs this far above critical, or the cable goes in. */
#define KGUI_CRIT_TITLE          "Battery low"        /**< The critical card's title. */
#define KGUI_CRIT_PLUG           "Plug in the cable." /**< Its line: what it asks for. */

/** @brief Whether the critical card has been raised for this entry into critical. */
typedef struct {
    bool shown;  /**< The card was raised and the battery has not recovered since. */
    bool armed;  /**< A reading above 0 % was seen: there is a cell to be critical. */
} kgui_crit_t;

/**
 * @brief Whether a battery reading is a new entry into critical.
 *
 * Once per entry: a reading that stays critical is due only the first time,
 * and a charge that wobbles around the line is not a new entry. The latch
 * opens again when the cable goes in, or the charge climbs
 * KGUI_BAT_CRIT_REARM_PCT above the line.
 *
 * Never due while the cable is in: the card asks for the cable.
 *
 * Nothing is due until a reading above 0 % has been seen. A board whose gauge
 * reads no cell says 0 % on every reading, and nothing in a reading says the
 * cell is there, so a charge that has never been above 0 is no cell's.
 *
 * @param c        The latch.
 * @param critical Whether this reading is critical: not charging and at or
 *                 under KGUI_BAT_CRIT_PCT.
 * @param cable    Whether the cable is in.
 * @param soc_pct  The charge, in percent.
 * @return true when the card is due. Call kgui_crit_taken() once it is raised.
 */
bool kgui_crit_due(kgui_crit_t *c, bool critical, bool cable, uint8_t soc_pct);

/**
 * @brief The card was raised: it is not due again until the battery recovers.
 *
 * @param c The latch.
 */
void kgui_crit_taken(kgui_crit_t *c);

/**
 * @brief Whether a card that is due has to wait for the glass.
 *
 * A due card that waits stays due (kgui_crit_taken() is not called), so the
 * reading or the wake that finds the way clear raises it.
 *
 * @param locked  A locked card is up: a write is running.
 * @param system  Another system card is up: it would take a question away.
 * @param yields  That card gives way - the offer of a newer kodeOS, or the
 *                fault notice while no send runs: the charge is the more
 *                urgent word.
 * @param guided  A guided test has the glass.
 * @param parked  The board rests with the glass handed over: nothing would
 *                answer the card, and nobody would see it.
 * @return true when the card has to wait.
 */
bool kgui_crit_waits(bool locked, bool system, bool yields, bool guided, bool parked);

/**
 * @brief Whether the auto-lock and Rest count under the sheet that is up.
 *
 * @param unasked The sheet rose with nobody asking for it.
 * @param tells   It is a card that only tells: the critical battery's, a full
 *                microSD card.
 * @param page    It is a settings page.
 * @param busy    The page is in the middle of something: locked, joining a
 *                network, waiting for a new device to pair.
 * @return true when the count goes on and its door takes the sheet down.
 */
bool kgui_sheet_sleeps(bool unasked, bool tells, bool page, bool busy);

/* ---- Turning off ----------------------------------------------------------- */

/** @brief Why a request to turn off was refused, as the card tells it. */
typedef enum {
    KGUI_OFF_NO_NONE = 0,  /**< It was not. */
    KGUI_OFF_NO_CABLE,     /**< A cable feeds the board: unplugging it is the way. */
    KGUI_OFF_NO_OTHER      /**< Anything else: asking again may do. */
} kgui_off_no_t;

/**
 * @brief Read the words a request to turn off was refused with.
 *
 * @param why "who: why", as LowPowerRefusedEvt carries it.
 * @return KGUI_OFF_NO_CABLE when the cable refused it; KGUI_OFF_NO_OTHER for
 *         any other words, and for NULL.
 */
kgui_off_no_t kgui_off_no(const char *why);

/* ---- The factory reset ----------------------------------------------------- */

#define KGUI_RESET_ROW         "Factory reset"            /**< About's row that asks for it. */
#define KGUI_RESET_ASK         "Factory reset?"           /**< The question's title. */
#define KGUI_RESET_ASK_DETAIL  "Removes apps, settings, networks and paired devices." /**< ...its body: what goes. */
#define KGUI_RESET_KEEP        "Keep"                     /**< The question's left pill: nothing is done. */
#define KGUI_RESET_BUTTON      "Reset"                    /**< The question's right pill: the reset. */
#define KGUI_RESET_TITLE       "Couldn't reset"           /**< The refusal's title. */
#define KGUI_RESET_WAIT_NAME   "Erasing"                  /**< The wait's name. */
#define KGUI_RESET_WAIT_DETAIL "Keep it on. It takes a few\nminutes and then restarts." /**< ...and what to do meanwhile. */
#define KGUI_RESET_CLOSE       "Close"                    /**< The refusal's left pill: it is left as it is. */
#define KGUI_RESET_RETRY       "Retry"                    /**< The refusal's right pill: the question again. */
#define KGUI_RESET_NOTHING     "Nothing was erased."      /**< The refusal's line, stopped before anything went. */
#define KGUI_RESET_SOME        "Some things were erased." /**< ...stopped once the erasing had begun. */
#define KGUI_RESET_GONE_TITLE  "All erased"               /**< The title when only the restart is left. */
#define KGUI_RESET_GONE        "Restart to finish."       /**< ...its line. */
#define KGUI_RESET_RESTART     "Restart"                  /**< ...and its one button. */

/** @brief How much a factory reset that stopped had erased. */
typedef enum {
    KGUI_RESET_LEFT_ALL = 0,   /**< Nothing was erased. */
    KGUI_RESET_LEFT_SOME,      /**< Some of it was, and some is still there. */
    KGUI_RESET_LEFT_RESTART    /**< Everything was: only the restart is left. */
} kgui_reset_left_t;

/**
 * @brief How much a factory reset that stopped had erased.
 *
 * The steps run what can fail first, so the step says it (kaos.h).
 *
 * @param step The step that stopped the reset: a kboot_reset_step_t, as an integer.
 * @return KGUI_RESET_LEFT_ALL up to and including the install step,
 *         KGUI_RESET_LEFT_RESTART at the closing request, and
 *         KGUI_RESET_LEFT_SOME for any other step, one nobody named included.
 */
kgui_reset_left_t kgui_reset_left(uint8_t step);

/**
 * @brief The line the factory reset's card shows when the reset did not end.
 *
 * One short sentence: the step and its status are in the log.
 *
 * @param step   The step that stopped the reset: a kboot_reset_step_t, as an integer.
 * @param status That step's kode_status_t, as an integer.
 * @return KGUI_RESET_NOTHING, KGUI_RESET_SOME or KGUI_RESET_GONE, by
 *         kgui_reset_left(); "" for KODE_OK. Never NULL.
 */
const char *kgui_reset_why(uint8_t step, uint32_t status);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_SYSCARD_H */
