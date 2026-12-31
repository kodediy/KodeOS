/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_name.c
 * @brief An app's name made shorter (kgui_name.h).
 */
#include "kgui_name.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NAME_LETTERS    2U     /**< Letters on a disc. */
#define NAME_CASE_STEP  0x20U  /**< From a capital to its small letter, in ASCII and in Latin-1. */
#define NAME_TAIL_MASK  0xC0U  /**< The bits that tell a byte that continues a character. */
#define NAME_TAIL       0x80U  /**< What those bits are in one that does. */
#define NAME_LATIN1     0xC3U  /**< The first byte of the accented letters of Latin-1. */
#define NAME_SMALL_FROM 0xA0U  /**< Its second byte, from the first small letter... */
#define NAME_SMALL_TO   0xBEU  /**< ...to the last one with a capital in Latin-1. */
#define NAME_DIVIDE     0xB7U  /**< The division sign, which stands among them. */

/**
 * @brief How many bytes the character at a place takes.
 *
 * @param at The character's first byte.
 * @return Its bytes, 0 at the terminator.
 */
static size_t name_char_len(const char *at)
{
    size_t len = 0U;

    if ( '\0' != at[0] )
    {
        len = 1U;
        while ( NAME_TAIL == ((uint8_t)at[len] & NAME_TAIL_MASK) )
        {
            ++len;
        }
    }
    return len;
}

/**
 * @brief Whether a character stands between two words.
 *
 * @param c The character.
 * @return true for a space, a hyphen and an underscore.
 */
static bool name_is_gap(char c)
{
    return (' ' == c) || ('-' == c) || ('_' == c);
}

/**
 * @brief Whether a word may start with a character.
 *
 * @param c Its first byte.
 * @return true for a letter, a figure and anything past ASCII.
 */
static bool name_is_letter(char c)
{
    return (('a' <= c) && ('z' >= c)) || (('A' <= c) && ('Z' >= c)) || (('0' <= c) && ('9' >= c))
           || (NAME_TAIL <= (uint8_t)c);
}

/**
 * @brief Add a character to the letters, upper case.
 *
 * @param out Where the letters go, terminated.
 * @param at  The character.
 */
static void name_letter_add(char *out, const char *at)
{
    size_t const used = strlen(out);
    size_t const len  = name_char_len(at);

    if ( (used + len) < KGUI_NAME_LETTERS_MAX )
    {
        (void)memcpy(&out[used], at, len);
        out[used + len] = '\0';
        if ( ('a' <= out[used]) && ('z' >= out[used]) )
        {
            out[used] = (char)((uint8_t)out[used] - NAME_CASE_STEP);
        }
        else if ( (2U == len) && (NAME_LATIN1 == (uint8_t)out[used])
                 && (NAME_SMALL_FROM <= (uint8_t)out[used + 1U])
                 && (NAME_SMALL_TO >= (uint8_t)out[used + 1U])
                 && (NAME_DIVIDE != (uint8_t)out[used + 1U]) )
        {
            out[used + 1U] = (char)((uint8_t)out[used + 1U] - NAME_CASE_STEP);
        }
        else
        {
            /* It has no other case. */
        }
    }
}

void kgui_name_letters(const char *name, char *out)
{
    const char *word[NAME_LETTERS] = { NULL, NULL };
    size_t      words = 0U;
    bool        gap   = true;

    out[0] = '\0';
    if ( NULL != name )
    {
        for ( const char *at = name; ('\0' != at[0]) && (NAME_LETTERS > words); at += name_char_len(at) )
        {
            if ( gap && name_is_letter(at[0]) )
            {
                word[words] = at;
                ++words;
            }
            gap = name_is_gap(at[0]);
        }
        if ( 0U == words )
        {
            word[0] = name;
        }
        if ( NULL == word[1] )
        {
            word[1] = word[0] + name_char_len(word[0]);
        }
        name_letter_add(out, word[0]);
        name_letter_add(out, word[1]);
    }
}

bool kgui_name_cut(const char *name, size_t drop, char *out, size_t cap)
{
    size_t      keep = strlen(name);
    const char *dots = "";

    for ( size_t i = 0U; (i < drop) && (0U < keep); ++i )
    {
        --keep;
        while ( (0U < keep) && (NAME_TAIL == ((uint8_t)name[keep] & NAME_TAIL_MASK)) )
        {
            --keep;
        }
    }
    if ( 0U < drop )
    {
        dots = "...";
        while ( (0U < keep) && (' ' == name[keep - 1U]) )
        {
            --keep;
        }
    }
    out[0] = '\0';
    if ( (0U < keep) && ((keep + strlen(dots)) < cap) )
    {
        (void)memcpy(out, name, keep);
        (void)snprintf(&out[keep], cap - keep, "%s", dots);
    }
    return '\0' != out[0];
}
