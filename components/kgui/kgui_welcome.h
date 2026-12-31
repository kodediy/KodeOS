/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_welcome.h
 * @brief The way back from Welcome is not cold: the landing on the face.
 */
#ifndef KGUI_WELCOME_H
#define KGUI_WELCOME_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_WELCOME_KEY      "welcome"                      /**< The key, in the apps' namespace (KODE_NVS_NAMESPACE), where the app writes it. */
#define KGUI_WELCOME_PENDING  "pending"                      /**< The app reached its last screen. */
#define KGUI_WELCOME_DONE     "done"                         /**< The person was greeted. */
#define KGUI_WELCOME_TEXT     "Hi! Join Wi-Fi in Settings."  /**< What Kody reads: the next step, on one line of the face's notice. */

#define KGUI_WELCOME_GREET_MS 1800U  /**< From Kody being put in his scene to the greeting: kshell's GREET_DELAY_MS. */

/** @brief The landing's mark, read once at boot. */
typedef struct {
    bool     pending;  /**< The key said `pending`, and the greeting has not come. */
    bool     armed;    /**< Kody has been put in his scene: the clock runs. */
    uint32_t woke_ms;  /**< When he was. */
    bool     said;     /**< The greeting went to the face this boot, and its line is not through. */
    bool     seen;     /**< Its line has been on the glass. */
} kgui_welcome_t;

/**
 * @brief Take what the store said.
 *
 * @param w    The mark.
 * @param word The key's value; NULL for no key.
 */
void kgui_welcome_load(kgui_welcome_t *w, const char *word);

/**
 * @brief Whether this boot lands from Welcome: the face is its first frame.
 *
 * @param w The mark.
 * @return true until the greeting has come or the mark was dropped.
 */
bool kgui_welcome_pending(const kgui_welcome_t *w);

/**
 * @brief Drop the mark for this boot.
 *
 * @param w The mark.
 */
void kgui_welcome_drop(kgui_welcome_t *w);

/**
 * @brief Whether the greeting goes now. It answers true once.
 *
 * @param w      The mark.
 * @param woke   Kody has been put in his scene, waking up or in his loop.
 * @param bare   Nothing covers the face.
 * @param now_ms The clock.
 * @return true when KGUI_WELCOME_GREET_MS have passed since he was and the
 *         face is bare; the mark is spent then.
 */
bool kgui_welcome_due(kgui_welcome_t *w, bool woke, bool bare, uint32_t now_ms);

/**
 * @brief The greeting's line is on the glass.
 *
 * @param w The mark.
 * @return true the first time, while the greeting is said: the key may say so.
 */
bool kgui_welcome_seen(kgui_welcome_t *w);

/**
 * @brief The face's notices, read on every tick: the greeting's line is
 *        through once no notice waits for the face or shows on it.
 *
 * A line that is through and was never on the glass is owed again: a card or
 * another notice took its place.
 *
 * @param w      The mark.
 * @param notice A notice waits for the face or is on it.
 */
void kgui_welcome_notice(kgui_welcome_t *w, bool notice);

/**
 * @brief Whether the greeting still has the face: owed, or said and its line
 *        not through.
 *
 * @param w      The mark.
 * @param notice A notice waits for the face or is on it.
 * @return true while the greeting is owed, and from the tick it is said
 *         until no notice is left on the face.
 */
bool kgui_welcome_greeting(const kgui_welcome_t *w, bool notice);

/**
 * @brief Whether the console may write a word in the key.
 *
 * @param word The word.
 * @return true for `pending` and `done`.
 */
bool kgui_welcome_word_ok(const char *word);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_WELCOME_H */
