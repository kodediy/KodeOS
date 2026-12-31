/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_typing.h
 * @brief What a press and a hold of the keypad's twelve keys do to the text: the kit's multitap, with a capital that lasts one letter and a hold that types the digit.
 */
#ifndef KGUI_TYPING_H
#define KGUI_TYPING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "kui_multitap.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A text being typed. It is a secret: the caller neither logs it nor copies it around. */
typedef struct {
    kui_multitap_t mt;      /**< The text and the multitap's own rules; read it with the kit's getters. */
    kui_multitap_key_t key; /**< The last key that typed. */
    bool lettered;          /**< A capital was typed in this turn of the capitals. */
    bool locked;            /**< The capitals stay until the mode key is pressed. */
} kgui_typing_t;

/**
 * @brief Start a text.
 *
 * What was there is wiped. The characters of @p text are typed one by one, so
 * a character no key types is left out, and what is past @p cap too.
 *
 * @param t    The text.
 * @param cap  The most characters it may hold (kui_multitap_init()).
 * @param text What it starts with; NULL or "" for nothing.
 */
void kgui_typing_init(kgui_typing_t *t, uint8_t cap, const char *text);

/**
 * @brief Wipe the text and go back to the lower case; the cap stays.
 *
 * @param t The text.
 */
void kgui_typing_clear(kgui_typing_t *t);

/**
 * @brief Press a key.
 *
 * As kui_multitap_press(), but a capital ends the capitals: the next key
 * types in lower case, unless they are locked.
 *
 * @param t      The text.
 * @param key    The key.
 * @param now_ms The clock now, in milliseconds.
 * @return What the press did.
 */
kui_multitap_result_t kgui_typing_press(kgui_typing_t *t, kui_multitap_key_t key, uint32_t now_ms);

/**
 * @brief Hold a key.
 *
 * A key with characters types its digit, committed at once. The mode key goes
 * to the capitals and locks them. Delete empties the text; the mode stays.
 *
 * @param t      The text.
 * @param key    The key.
 * @param now_ms The clock now, in milliseconds.
 * @return KUI_MULTITAP_TYPED, KUI_MULTITAP_FULL, KUI_MULTITAP_STEPPED,
 *         KUI_MULTITAP_DELETED, KUI_MULTITAP_EMPTY, or KUI_MULTITAP_IGNORED
 *         for a key outside the keypad.
 */
kui_multitap_result_t kgui_typing_hold(kgui_typing_t *t, kui_multitap_key_t key, uint32_t now_ms);

/**
 * @brief Commit what is pending once its time has passed (kui_multitap_tick()).
 *
 * @param t      The text.
 * @param now_ms The clock now, in milliseconds.
 * @return true when the mode changed with it: a capital that is fixed ends the
 *         capitals.
 */
bool kgui_typing_tick(kgui_typing_t *t, uint32_t now_ms);

/**
 * @brief Whether a text can be sent.
 *
 * @param len      How many characters it holds.
 * @param min      The fewest that are valid.
 * @param empty_ok No characters at all are valid too, whatever @p min says.
 * @return true when it can.
 */
bool kgui_typing_enough(size_t len, uint8_t min, bool empty_ok);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_TYPING_H */
