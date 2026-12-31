/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_selftest.h
 * @brief What the Self-test says about the last run: its checks, its
 *        verdict, and the words of its page, its card and its notices.
 *
 * Pure: no LVGL and no QP. AO_Gui hands over the rows of the kept report and
 * everything said about them is decided here.
 */
#ifndef KGUI_SELFTEST_H
#define KGUI_SELFTEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- The words ---------------------------------------------------------------- */

#define KGUI_SELFTEST_VERDICT_MAX 16U                    /**< A verdict's bytes, terminator included: "255 not checked" is the longest. */
#define KGUI_SELFTEST_NEVER       "Never run"            /**< No run kept: the Settings row and the page say it alike. */
#define KGUI_SELFTEST_ALL_GOOD    "All good"             /**< Nothing failed and nothing was left to check. */
#define KGUI_SELFTEST_WORD_GOOD   "Good"                 /**< A check that passed. */
#define KGUI_SELFTEST_WORD_BAD    "Not working"          /**< One that failed. */
#define KGUI_SELFTEST_WORD_OPEN   "Not checked"          /**< One nobody judged. */
/** Under a run with a failure: who to ask next. */
#define KGUI_SELFTEST_HELP        "Still failing?\nContact Kode support."
#define KGUI_SELFTEST_ASK         "Self-test"            /**< The card before the first run: its title. */
#define KGUI_SELFTEST_ASK_LINE    "Takes a few minutes. Have the charger ready." /**< ...and what the run takes. */
#define KGUI_SELFTEST_LATER       "Later"                /**< ...its way out. */
#define KGUI_SELFTEST_START       "Start"                /**< ...and its action. */
#define KGUI_SELFTEST_BUSY        "Busy. Try again"      /**< The notice when another test runs. */
#define KGUI_SELFTEST_STOPPED     "Test stopped"         /**< The notice when a run was stopped. */

/* ---- The checks --------------------------------------------------------------- */

/** @brief How a check ended. */
typedef enum {
    KGUI_SELFTEST_GOOD = 0,  /**< It passed. */
    KGUI_SELFTEST_SPARED,    /**< What it needs is a thing not everybody has, and it was not there. */
    KGUI_SELFTEST_OPEN,      /**< Nobody judged it. */
    KGUI_SELFTEST_BAD        /**< It failed. */
} kgui_selftest_state_t;

/** @brief Two rows of a run that are one check to the owner of the board. */
typedef struct {
    uint8_t main;  /**< The row that names the check. */
    uint8_t part;  /**< The row that goes into it. */
} kgui_selftest_pair_t;

/** @brief A row of a run, or a check made of one or two. */
typedef struct {
    uint8_t               id;     /**< The row that names it. */
    uint8_t               again;  /**< The row to run to try it again. */
    kgui_selftest_state_t state;  /**< How it ended. */
} kgui_selftest_check_t;

/**
 * @brief Make a run's rows into the checks the page lists.
 *
 * A row that is part of another (@p pairs) goes into it when both are in the
 * run, and alone it goes under the name of the other. The worse of the two
 * states stands, and trying the check again runs the row that has it. The
 * checks that failed come first, then those nobody judged, then the rest,
 * each in the run's order.
 *
 * @param rows  The run's rows, changed in place: the checks take their first places.
 * @param n     How many rows.
 * @param pairs The rows that are one check.
 * @param n_pairs How many pairs.
 * @return How many checks there are.
 */
uint8_t kgui_selftest_fold(kgui_selftest_check_t *rows, uint8_t n,
                           const kgui_selftest_pair_t *pairs, uint8_t n_pairs);

/**
 * @brief How many checks a run in flight has.
 *
 * @param rows    The run's rows.
 * @param n_pairs How many pairs a whole run has.
 * @return The checks; a single row is one, and so is a run too short for its pairs.
 */
uint8_t kgui_selftest_total(uint8_t rows, uint8_t n_pairs);

/**
 * @brief Whether a row that begins goes on with a check already counted.
 *
 * The part of a pair runs before the row that names it.
 *
 * @param id      The row.
 * @param rows    The run's rows: a single row is always a check of its own.
 * @param pairs   The rows that are one check.
 * @param n_pairs How many pairs.
 * @return true for the second row of a pair.
 */
bool kgui_selftest_goes_on(uint8_t id, uint8_t rows, const kgui_selftest_pair_t *pairs,
                           uint8_t n_pairs);

/**
 * @brief The row whose name a row's check has.
 *
 * @param id      The row.
 * @param pairs   The rows that are one check.
 * @param n_pairs How many pairs.
 * @return The pair's main row for its part; @p id for any other.
 */
uint8_t kgui_selftest_named(uint8_t id, const kgui_selftest_pair_t *pairs, uint8_t n_pairs);

/**
 * @brief What a check's row says.
 *
 * @param state How it ended.
 * @return "Good", "Not working" or "Not checked".
 */
const char *kgui_selftest_word(kgui_selftest_state_t state);

/* ---- The verdict --------------------------------------------------------------- */

/** @brief How the checks of a run ended, counted. */
typedef struct {
    uint8_t rows;    /**< Checks in the run; 0: no run kept. */
    uint8_t failed;  /**< Checks that failed. */
    uint8_t open;    /**< Checks nobody judged; one that was spared is not among them. */
} kgui_selftest_tally_t;

/**
 * @brief Count a run's checks.
 *
 * @param checks The checks.
 * @param n      How many.
 * @return The tally.
 */
kgui_selftest_tally_t kgui_selftest_count(const kgui_selftest_check_t *checks, uint8_t n);

/**
 * @brief The verdict on the run: "Never run", "All good", "N problems" when
 *        a check failed, else "N not checked".
 *
 * @param t   The tally.
 * @param out Receives the words, always terminated; left as it was when NULL or when @p cap is 0.
 * @param cap Bytes @p out holds, terminator included; KGUI_SELFTEST_VERDICT_MAX holds every verdict.
 */
void kgui_selftest_verdict(const kgui_selftest_tally_t *t, char *out, size_t cap);

/**
 * @brief What the page's row of every check says: how many there are, or how
 *        many failed.
 *
 * @param t   The tally.
 * @param out Receives the words, always terminated; left as it was when NULL or when @p cap is 0.
 * @param cap Bytes @p out holds, terminator included; KGUI_SELFTEST_VERDICT_MAX holds them all.
 */
void kgui_selftest_list(const kgui_selftest_tally_t *t, char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_SELFTEST_H */
