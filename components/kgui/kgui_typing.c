/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_typing.c
 * @brief The keypad's typing (kgui_typing.h), over the kit's multitap.
 */
#include "kgui_typing.h"

#include <string.h>

/** Every character key, in the order of the digits. */
static const kui_multitap_key_t TYPING_KEYS[KUI_MULTITAP_CHAR_KEYS] = {
    KUI_MULTITAP_KEY_0, KUI_MULTITAP_KEY_1, KUI_MULTITAP_KEY_2, KUI_MULTITAP_KEY_3,
    KUI_MULTITAP_KEY_4, KUI_MULTITAP_KEY_5, KUI_MULTITAP_KEY_6, KUI_MULTITAP_KEY_7,
    KUI_MULTITAP_KEY_8, KUI_MULTITAP_KEY_9
};

/** Every mode, in the order the mode key steps them. */
static const kui_multitap_mode_t TYPING_MODES[KUI_MULTITAP_MODES] = {
    KUI_MULTITAP_MODE_LOWER, KUI_MULTITAP_MODE_UPPER, KUI_MULTITAP_MODE_DIGITS,
    KUI_MULTITAP_MODE_SYMBOLS
};

/**
 * @brief Fix the pending character: the same key adds another one from here on.
 *
 * @param t      The text.
 * @param now_ms The clock of the press that typed it, or a later one.
 */
static void typing_commit(kgui_typing_t *t, uint32_t now_ms)
{
    kui_multitap_tick(&t->mt, now_ms + KUI_MULTITAP_MS);
}

/**
 * @brief Press the mode key until the mode is the one wanted.
 *
 * @param t      The text.
 * @param mode   The mode.
 * @param now_ms The clock now.
 */
static void typing_mode_to(kgui_typing_t *t, kui_multitap_mode_t mode, uint32_t now_ms)
{
    /* One press more than there are modes: the first one goes back to the
     * lower case when something was typed in another. */
    for ( unsigned int i = 0U; (KUI_MULTITAP_MODES >= i) && (mode != kui_multitap_mode(&t->mt)); i++ )
    {
        (void)kui_multitap_press(&t->mt, KUI_MULTITAP_KEY_MODE, now_ms);
    }
}

/**
 * @brief End the capitals when the one they were for is fixed.
 *
 * @param t      The text.
 * @param now_ms The clock now.
 * @return true when the mode changed.
 */
static bool typing_case_end(kgui_typing_t *t, uint32_t now_ms)
{
    bool const spent = t->lettered && !t->locked
                       && (KUI_MULTITAP_MODE_UPPER == kui_multitap_mode(&t->mt));

    if ( spent )
    {
        typing_mode_to(t, KUI_MULTITAP_MODE_LOWER, now_ms);
        t->lettered = false;
    }
    return spent;
}

/**
 * @brief Whether the last character of the text is a capital.
 *
 * @param t The text.
 * @return true for A to Z.
 */
static bool typing_ends_in_capital(const kgui_typing_t *t)
{
    size_t const len = kui_multitap_len(&t->mt);
    bool capital = false;

    if ( 0U < len )
    {
        char const last = kui_multitap_text(&t->mt)[len - 1U];

        capital = ('A' <= last) && ('Z' >= last);
    }
    return capital;
}

/**
 * @brief Type one character as its key would, and fix it.
 *
 * @param t The text.
 * @param c The character; one that no key types adds nothing.
 */
static void typing_put(kgui_typing_t *t, char c)
{
    bool found = false;

    for ( size_t m = 0U; (KUI_MULTITAP_MODES > m) && !found; m++ )
    {
        for ( size_t k = 0U; (KUI_MULTITAP_CHAR_KEYS > k) && !found; k++ )
        {
            const char *const chars = kui_multitap_chars(TYPING_KEYS[k], TYPING_MODES[m]);
            const char *const at    = strchr(chars, (int)c);

            if ( NULL != at )
            {
                size_t const place = (size_t)(at - chars);

                typing_mode_to(t, TYPING_MODES[m], 0U);
                for ( size_t i = 0U; place >= i; i++ )
                {
                    (void)kui_multitap_press(&t->mt, TYPING_KEYS[k], 0U);
                }
                typing_commit(t, 0U);
                found = true;
            }
        }
    }
}

void kgui_typing_init(kgui_typing_t *t, uint8_t cap, const char *text)
{
    kui_multitap_init(&t->mt, cap);
    t->key      = KUI_MULTITAP_KEY_0;
    t->lettered = false;
    t->locked   = false;
    if ( NULL != text )
    {
        for ( size_t i = 0U; ('\0' != text[i]) && (kui_multitap_len(&t->mt) < (size_t)cap); i++ )
        {
            typing_put(t, text[i]);
        }
        typing_mode_to(t, KUI_MULTITAP_MODE_LOWER, 0U);
    }
}

void kgui_typing_clear(kgui_typing_t *t)
{
    kui_multitap_clear(&t->mt);
    t->key      = KUI_MULTITAP_KEY_0;
    t->lettered = false;
    t->locked   = false;
}

kui_multitap_result_t kgui_typing_press(kgui_typing_t *t, kui_multitap_key_t key, uint32_t now_ms)
{
    kui_multitap_result_t res;

    kui_multitap_tick(&t->mt, now_ms);
    if ( (KUI_MULTITAP_KEY_MODE == key) || (KUI_MULTITAP_KEY_DELETE == key) )
    {
        res = kui_multitap_press(&t->mt, key, now_ms);
        if ( KUI_MULTITAP_KEY_MODE == key )
        {
            t->locked   = false;
            t->lettered = false;
        }
    }
    else
    {
        if ( !(kui_multitap_pending(&t->mt) && (t->key == key)) )
        {
            (void)typing_case_end(t, now_ms);
        }
        res = kui_multitap_press(&t->mt, key, now_ms);
        if ( (KUI_MULTITAP_TYPED == res) || (KUI_MULTITAP_CYCLED == res) )
        {
            t->key      = key;
            t->lettered = typing_ends_in_capital(t);
        }
    }
    return res;
}

kui_multitap_result_t kgui_typing_hold(kgui_typing_t *t, kui_multitap_key_t key, uint32_t now_ms)
{
    kui_multitap_result_t res = KUI_MULTITAP_IGNORED;

    if ( KUI_MULTITAP_KEY_MODE == key )
    {
        typing_commit(t, now_ms);
        typing_mode_to(t, KUI_MULTITAP_MODE_UPPER, now_ms);
        t->locked   = true;
        t->lettered = false;
        res = KUI_MULTITAP_STEPPED;
    }
    else if ( KUI_MULTITAP_KEY_DELETE == key )
    {
        res = KUI_MULTITAP_EMPTY;
        while ( kui_multitap_press(&t->mt, KUI_MULTITAP_KEY_DELETE, now_ms) == KUI_MULTITAP_DELETED )
        {
            res = KUI_MULTITAP_DELETED;
        }
    }
    else
    {
        const char *const chars = kui_multitap_chars(key, kui_multitap_mode(&t->mt));

        if ( NULL != chars )
        {
            size_t const n = strlen(chars);

            /* What is pending is text already, this key's too. */
            typing_commit(t, now_ms);
            (void)typing_case_end(t, now_ms);
            res = kui_multitap_press(&t->mt, key, now_ms);
            if ( KUI_MULTITAP_TYPED == res )
            {
                /* The digit ends the key's cycle in every mode. */
                for ( size_t i = 1U; n > i; i++ )
                {
                    (void)kui_multitap_press(&t->mt, key, now_ms);
                }
                typing_commit(t, now_ms);
                t->key = key;
            }
        }
    }
    return res;
}

bool kgui_typing_tick(kgui_typing_t *t, uint32_t now_ms)
{
    bool changed = false;

    kui_multitap_tick(&t->mt, now_ms);
    if ( !kui_multitap_pending(&t->mt) )
    {
        changed = typing_case_end(t, now_ms);
    }
    return changed;
}

bool kgui_typing_enough(size_t len, uint8_t min, bool empty_ok)
{
    return (len >= (size_t)min) || (empty_ok && (0U == len));
}
