/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_name.h
 * @brief An app's name made shorter: the letters of its disc, and the name cut with dots.
 */
#ifndef KGUI_NAME_H
#define KGUI_NAME_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_NAME_LETTERS_MAX 9U  /**< The letters of a disc, terminator included: two characters of up to 4 bytes. */

/**
 * @brief The letters that stand for an app that has no icon.
 *
 * The first character of each of its first two words, or the first two
 * characters of a name of one word, upper case. A word starts after a space,
 * a hyphen or an underscore, and one that starts with neither a letter nor a
 * figure is no word. A character is never cut. A name of one character gives
 * one letter.
 *
 * @param name The name, in UTF-8; NULL reads as "".
 * @param out  Receives the letters, terminated: KGUI_NAME_LETTERS_MAX bytes.
 */
void kgui_name_letters(const char *name, char *out);

/**
 * @brief A name without its last characters, and dots in their place.
 *
 * The spaces the cut leaves at the end go too.
 *
 * @param name The name, in UTF-8.
 * @param drop How many characters go; 0 copies the name whole, with no dots.
 * @param out  Receives the name, terminated.
 * @param cap  Its size.
 * @return true when something of the name is left; false, with "" in @p out,
 *         when nothing is or it does not fit.
 */
bool kgui_name_cut(const char *name, size_t drop, char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_NAME_H */
