/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_dtext.h
 * @brief The words of an app's details: its size and the line under its name.
 */
#ifndef KGUI_DTEXT_H
#define KGUI_DTEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_DTEXT_SIZE_MAX 12U  /**< A size's words, terminator included: "4096.0 MB". */
#define KGUI_DTEXT_META_MAX 64U  /**< The line under the name, terminator included: a 15 character category, a 15 character version and a size, with two " · " of 4 bytes each between. */
#define KGUI_DTEXT_DELETE_BODY "It's deleted with its files." /**< The body of the question before Delete. */
#define KGUI_DTEXT_DELETE      "Delete"                       /**< The details' red pill and the question's. */
#define KGUI_DTEXT_KEEP        "Keep"                         /**< The question's left pill: nothing is done. */
#define KGUI_DTEXT_GONE_LINE   "It's no longer in Apps."      /**< The body of the details of an app that has left the list. */

#define KGUI_DTEXT_TITLE_MAX   64U  /**< A Delete card's title, terminator included: the longest words and a 31 character name. */
#define KGUI_DTEXT_NAME_LINES  2    /**< Most lines the app's name takes on its details. */
#define KGUI_DTEXT_WORDS_LINES 3    /**< Most lines the app's own words take there. */
#define KGUI_DTEXT_LINES       4    /**< Most lines the two take together. */

/**
 * @brief What measures a line of the details in the body face.
 *
 * @param text The line.
 * @return Its width, in pixels.
 */
typedef int32_t (*kgui_dtext_px_fn)(const char *text);

/**
 * @brief Say a size: whole KB under 1 MB, MB with one decimal from there.
 *
 * A size that rounds to 1024 KB is said as 1.0 MB, and a size under half a KB
 * as 1 KB: no size reads 0. A size of 0 is not known and gives "".
 *
 * @param bytes The size.
 * @param out   Receives the words, terminated.
 * @param cap   Its size.
 */
void kgui_dtext_size(uint32_t bytes, char *out, size_t cap);

/**
 * @brief Say a version without its `v` and without the leading zeros of each
 *        group: `00.07.05` is `0.7.5`.
 *
 * @param version The version as the system has it; may be NULL.
 * @param out     Receives the words, terminated.
 * @param cap     Its size.
 */
void kgui_dtext_version(const char *version, char *out, size_t cap);

/**
 * @brief The line under the app's name: `<Category> · <version> · <size>`.
 *
 * Each part is left out when it is not known, with its dot. The version
 * loses a leading `v` or `V` and the leading zeros of each of its groups
 * (`00.07.05` is `0.7.5`), and the category's first letter is made a capital.
 * It says the folder's title as the list writes it, so the two never differ.
 *
 * @param category The group's title (kgui_group_title()); may be NULL or "".
 * @param version  The version as the system has it; may be NULL or "".
 * @param size     The size's words (kgui_dtext_size()); may be NULL or "".
 * @param out      Receives the words, terminated.
 * @param cap      Its size.
 */
void kgui_dtext_meta(const char *category, const char *version, const char *size, char *out,
                     size_t cap);

/**
 * @brief Say an internal name as a name: `kody_fight.bin` is `Kody fight`.
 *
 * For an app whose data folder gave no name: a `.bin` at the end goes, each
 * run of dashes, underscores and spaces is one space, and the first letter is
 * made a capital.
 *
 * @param raw The project's name or the file's; NULL reads as "".
 * @param out Receives the name, terminated; it may not be @p raw.
 * @param cap Its size.
 */
void kgui_dtext_name(const char *raw, char *out, size_t cap);

/**
 * @brief Whether a name is an internal one: no capital letter and no space.
 *
 * A name somebody wrote for a person to read has one or the other, and stays
 * as it was written.
 *
 * @param name The name; NULL is not one.
 * @return true for a name kgui_dtext_name() should write.
 */
bool kgui_dtext_internal(const char *name);

/**
 * @brief The same line, short enough for its room: the category goes when the
 *        whole of it is too wide.
 *
 * @param category The group's title; may be NULL or "".
 * @param version  The version as the system has it; may be NULL or "".
 * @param size     The size's words; may be NULL or "".
 * @param px       What measures a line, in pixels.
 * @param room     The widest the line may be.
 * @param out      Receives the words, terminated.
 * @param cap      Its size.
 */
void kgui_dtext_meta_fit(const char *category, const char *version, const char *size,
                         kgui_dtext_px_fn px, int32_t room, char *out, size_t cap);

/**
 * @brief How many lines the app's own words may take under its name.
 *
 * @param name_lines The lines the name takes, 1 or KGUI_DTEXT_NAME_LINES.
 * @return KGUI_DTEXT_WORDS_LINES, or fewer when the name takes more than one:
 *         the two never pass KGUI_DTEXT_LINES.
 */
int32_t kgui_dtext_words_lines(int32_t name_lines);

/** @brief How a Delete ended, for the person who asked for it. */
typedef enum {
    KGUI_REMOVE_GONE = 0,  /**< Nothing of the app is left, or there was nothing. */
    KGUI_REMOVE_PART,      /**< Something of it went and something stayed. */
    KGUI_REMOVE_BUSY,      /**< Nothing was touched: its owner was busy. */
    KGUI_REMOVE_FAILED     /**< Nothing is known to have gone. */
} kgui_remove_end_t;

/**
 * @brief How a Delete ended, from what the erase says of itself
 *        (AppEraseDoneEvt).
 *
 * An erase that did not take everything is said by what it did, not by its
 * status: one that stopped with the image already gone left files behind,
 * and one that touched nothing left the app as it was.
 *
 * @param status The erase's status, a kode_status_t.
 * @param image  The installed image went.
 * @param files  How many of its files went.
 * @return How it ended.
 */
kgui_remove_end_t kgui_dtext_remove_end(uint8_t status, bool image, uint32_t files);

/**
 * @brief The title of the card a Delete ends on.
 *
 * @param end  How it ended.
 * @param name The app's name.
 * @param out  Receives the words, terminated.
 * @param cap  Its size.
 */
void kgui_dtext_remove_title(kgui_remove_end_t end, const char *name, char *out, size_t cap);

/**
 * @brief The sentence under that title.
 *
 * @param end How it ended.
 * @return The sentence; NULL when the title says it all.
 */
const char *kgui_dtext_remove_line(kgui_remove_end_t end);

/**
 * @brief What a hint says of a Delete whose card has been left.
 *
 * @param end How it ended.
 * @return The hint's words; NULL when everything went, which needs none.
 */
const char *kgui_dtext_remove_hint(kgui_remove_end_t end);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_DTEXT_H */
