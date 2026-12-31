/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_wcard.h
 * @brief What the card of a write says at each moment, and what the card of
 *        one that failed says and offers.
 *
 * Pure: no LVGL. AO_Gui tells what it knows of the write or of the failure,
 * and draws what is decided here.
 */
#ifndef KGUI_WCARD_H
#define KGUI_WCARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- A write ---------------------------------------------------------------- */

#define KGUI_WCARD_INSTALLING "Installing"          /**< An app that stays once it is written. */
#define KGUI_WCARD_OPENS      "Opens when done"     /**< An app that opens once it is written. */
#define KGUI_WCARD_OPENING    "Opening"             /**< Written: it opens now. */
#define KGUI_WCARD_INSTALLED  "Installed"           /**< Written: it stays. */
#define KGUI_WCARD_ROOM       "Making room"         /**< Other apps are copied to the card before the write. */
#define KGUI_WCARD_CONNECTING "Connecting"          /**< The download has not begun, or has stopped coming. */
#define KGUI_WCARD_MOVED      " moved to microSD"   /**< After the name of an app that made room. */
#define KGUI_WCARD_READY      "Getting ready"       /**< kodeOS, before its first share. */
#define KGUI_WCARD_RESTARTS   "Restarts when done"  /**< kodeOS, being written. */
#define KGUI_WCARD_WIFI       "Waiting for Wi-Fi"   /**< kodeOS, its download stopped. */
#define KGUI_WCARD_RESTARTING "Restarting"          /**< kodeOS or the radio, written. */
#define KGUI_WCARD_KEEP_ON    "Keep it on until it restarts" /**< The radio, being written: cut off, it keeps no way back. */
#define KGUI_WCARD_CANCEL     "Cancel"              /**< The one button of an app's write. */
#define KGUI_WCARD_RUN        "Opening "            /**< Before the name of an installed app that is run. */

#define KGUI_WCARD_NAME_MAX   64U    /**< An app's name, terminator included. */
#define KGUI_WCARD_LINE_MAX   96U    /**< The line under the name, terminator included. */
#define KGUI_WCARD_STALL_MS   5000U  /**< A share that has not moved for this long is a download that stopped. */

/** @brief What is written. */
typedef enum {
    KGUI_WCARD_APP = 0,  /**< An app. */
    KGUI_WCARD_OS,       /**< kodeOS. */
    KGUI_WCARD_RADIO     /**< The radio's firmware. */
} kgui_wcard_what_t;

/** @brief What is known of the write. */
typedef struct {
    kgui_wcard_what_t what;     /**< What is written. */
    uint8_t           pct;      /**< The share its writer reported last, 0 to 100. */
    bool              opens;    /**< The app opens once it is written. */
    bool              run;      /**< Nothing is written: an installed app is run. */
    bool              waiting;  /**< No report has come yet. */
    bool              net;      /**< It comes from the network. */
    bool              stalled;  /**< Its share stopped moving (kgui_wcard_stalled()). */
    bool              room;     /**< Other apps go before it is written. */
    bool              stream;   /**< A computer sends it, and only the computer stops it. */
    bool              done;     /**< Written: the edge closes. */
    const char       *moved;    /**< The app that made room, by its name; NULL or "" for none. */
} kgui_wcard_view_t;

/** @brief What the card shows. */
typedef struct {
    bool figure;                    /**< The share, with the edge drawing it; false for the turning edge. */
    bool cancel;                    /**< The Cancel button, with the figure small and no protagonist. */
    char line[KGUI_WCARD_LINE_MAX]; /**< The line under the name; "" for none. */
} kgui_wcard_t;

/** @brief When the share a writer reports moved last. */
typedef struct {
    uint8_t  pct;    /**< The share. */
    uint32_t t0_ms;  /**< When it was first reported. */
} kgui_wcard_pace_t;

/**
 * @brief Decide what the card of a write shows.
 *
 * @param view What is known; NULL gives a card with nothing on it.
 * @param out  Receives the decision.
 */
void kgui_wcard(const kgui_wcard_view_t *view, kgui_wcard_t *out);

/**
 * @brief A write begins: its share counts from here.
 *
 * @param pace   The pace.
 * @param now_ms The clock.
 */
void kgui_wcard_begin(kgui_wcard_pace_t *pace, uint32_t now_ms);

/**
 * @brief A report arrived: whether the share has stopped moving.
 *
 * A writer that waits for its download reports the same share again every
 * second, so the reports alone tell.
 *
 * @param pace   The pace.
 * @param pct    The share reported.
 * @param now_ms The clock.
 * @return true when the share is the one of KGUI_WCARD_STALL_MS ago.
 */
bool kgui_wcard_stalled(kgui_wcard_pace_t *pace, uint8_t pct, uint32_t now_ms);

/* ---- A failure ---------------------------------------------------------------- */

#define KGUI_WFAIL_UNCHANGED  "Nothing was changed."      /**< kodeOS was not updated, and the one that runs is whole. */
#define KGUI_WFAIL_OS         "Couldn't update\nkodeOS"   /**< The failed update of kodeOS. */
#define KGUI_WFAIL_RADIO      "Couldn't update\nWi-Fi & Bluetooth" /**< ...and of the radio. */
#define KGUI_WFAIL_OPEN       "Couldn't open"            /**< Before the name of an app that did not open. */
#define KGUI_WFAIL_INSTALL    "Couldn't install"         /**< Before the name of an app that was not installed. */
#define KGUI_WFAIL_ANON       "the app"                   /**< The name when the app is not known. */
#define KGUI_WFAIL_TITLE_MAX  96U                         /**< The title, terminator included. */

/** @brief Why it failed, as far as it is known. */
typedef enum {
    KGUI_WFAIL_UNKNOWN = 0,  /**< Nobody said. */
    KGUI_WFAIL_BUSY,         /**< Its owner had other work. */
    KGUI_WFAIL_SPACE,        /**< It does not fit, whatever is removed. */
    KGUI_WFAIL_NETWORK,      /**< The download did not come. */
    KGUI_WFAIL_DAMAGED,      /**< The file holds no image that reads. */
    KGUI_WFAIL_DEVICE        /**< The image is another chip's. */
} kgui_wfail_t;

/** @brief What is known of a write that failed. */
typedef struct {
    bool busy;      /**< Its owner said it was busy, or did not answer. */
    bool big;       /**< Its owner said it does not fit. */
    bool net;       /**< It came from the network. */
    bool offline;   /**< The download had stopped, or Wi-Fi is down. */
    bool unread;    /**< The file's descriptor does not read. */
    bool foreign;   /**< The file's header names another chip. */
} kgui_wfail_view_t;

/**
 * @brief The cause of a failure.
 *
 * @param view What is known; NULL gives KGUI_WFAIL_UNKNOWN.
 * @return The first that holds, from what its owner said to what the file
 *         says of itself.
 */
kgui_wfail_t kgui_wfail_cause(const kgui_wfail_view_t *view);

/**
 * @brief The sentence under a failure's title.
 *
 * @param what  What was written.
 * @param cause Why it failed.
 * @return The words; NULL when there is nothing to say. The radio's failure
 *         never says anything.
 */
const char *kgui_wfail_line(kgui_wcard_what_t what, kgui_wfail_t cause);

/**
 * @brief Whether trying the same again can work.
 *
 * @param what  What was written.
 * @param cause Why it failed.
 * @return true for a busy owner and a lost download, and for kodeOS and the
 *         radio when nobody said why.
 */
bool kgui_wfail_repeats(kgui_wcard_what_t what, kgui_wfail_t cause);

/**
 * @brief Write a failure's title.
 *
 * @param what  What was written.
 * @param opens What was asked for was to open the app.
 * @param cause Why it failed: an app that does not fit, or is another
 *              chip's, could not be installed, whatever was asked for.
 * @param name  The app's name; NULL or "" when it is not known.
 * @param out   Receives the words, terminated.
 * @param cap   Its size; KGUI_WFAIL_TITLE_MAX fits every name.
 */
void kgui_wfail_title(kgui_wcard_what_t what, bool opens, kgui_wfail_t cause, const char *name,
                      char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_WCARD_H */
