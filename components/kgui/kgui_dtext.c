/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_dtext.c
 * @brief The words of an app's details (kgui_dtext.h).
 */
#include "kgui_dtext.h"

#include <stdio.h>
#include <string.h>

#include "kode_defs.h"
#include "kgui_syscard.h"   /* the word a busy owner's refusal says */

#define DT_BYTES_KB    1024U                  /**< Bytes in a KB. */
#define DT_BYTES_MB    (1024U * 1024U)        /**< Bytes in a MB. */
#define DT_TENTHS      10U                    /**< Tenths in a whole. */
#define DT_SEP         " \xC2\xB7 "           /**< Between the version and the category: a middle dot, one line in the caption face. */
#define DT_FILE_TAIL   ".bin"                 /**< An app file's ending. */
#define DT_RM_LEFT     "Couldn't delete it all" /**< A Remove that left a file or a folder behind. */
#define DT_RM_WHOLE    "Couldn't delete it"   /**< A Remove that took nothing. */
#define DT_RM_FILES    "Some files are left." /**< The card's sentence for one that left something. */
#define DT_RM_BUSY     "Busy. Try again."     /**< ...and for one its owner had no room for. */

/**
 * @brief Whether a character is a decimal digit.
 *
 * @param c The character.
 * @return true for 0 to 9.
 */
static bool dtx_digit(char c)
{
    return ('0' <= c) && ('9' >= c);
}

/**
 * @brief Whether a string says something.
 *
 * @param text A string; may be NULL.
 * @return true when it has at least one character.
 */
static bool dtx_known(const char *text)
{
    return (NULL != text) && ('\0' != text[0]);
}

void kgui_dtext_size(uint32_t bytes, char *out, size_t cap)
{
    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    out[0] = '\0';
    if ( 0U == bytes )
    {
        return;
    }
    uint32_t kb = bytes / DT_BYTES_KB;

    if ( (bytes % DT_BYTES_KB) >= (DT_BYTES_KB / 2U) )
    {
        ++kb;
    }
    if ( 0U == kb )
    {
        kb = 1U;
    }
    if ( DT_BYTES_KB > kb )
    {
        (void)snprintf(out, cap, "%u KB", (unsigned)kb);
    }
    else
    {
        uint32_t whole = bytes / DT_BYTES_MB;
        uint32_t tenth = (((bytes % DT_BYTES_MB) * DT_TENTHS) + (DT_BYTES_MB / 2U)) / DT_BYTES_MB;

        if ( DT_TENTHS <= tenth )
        {
            ++whole;
            tenth = 0U;
        }
        (void)snprintf(out, cap, "%u.%u MB", (unsigned)whole, (unsigned)tenth);
    }
}

/**
 * @brief Append a part of the details' line, with its separator.
 *
 * @param out  The line so far.
 * @param cap  Its size.
 * @param part What to add; nothing when it is NULL or empty.
 */
static void dtx_join(char *out, size_t cap, const char *part)
{
    size_t const used = strlen(out);

    if ( dtx_known(part) && (used < cap) )
    {
        const char *sep = "";

        if ( 0U < used )
        {
            sep = DT_SEP;
        }
        (void)snprintf(&out[used], cap - used, "%s%s", sep, part);
    }
}

void kgui_dtext_version(const char *version, char *out, size_t cap)
{
    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    out[0] = '\0';
    if ( dtx_known(version) )
    {
        size_t      n    = 0U;
        const char *at   = version;
        bool        lead = true;

        if ( ('v' == at[0]) || ('V' == at[0]) )
        {
            ++at;
        }
        for ( size_t i = 0U; ('\0' != at[i]) && ((n + 1U) < cap); ++i )
        {
            char const c    = at[i];
            bool const skip = lead && ('0' == c) && dtx_digit(at[i + 1U]);

            /* A zero ahead of another digit of its group goes. */
            if ( !skip )
            {
                out[n] = c;
                ++n;
                lead = ('.' == c);
            }
        }
        out[n] = '\0';
    }
}

void kgui_dtext_meta(const char *category, const char *version, const char *size, char *out,
                     size_t cap)
{
    char shown[KGUI_DTEXT_META_MAX];
    char cat[KGUI_DTEXT_META_MAX];

    if ( (NULL == out) || (0U == cap) )
    {
        return;
    }
    out[0] = '\0';
    cat[0] = '\0';
    if ( dtx_known(category) )
    {
        char first = category[0];

        if ( ('a' <= first) && ('z' >= first) )
        {
            first = (char)(first - ('a' - 'A'));
        }
        (void)snprintf(cat, sizeof(cat), "%c%s", first, &category[1]);
    }
    kgui_dtext_version(version, shown, sizeof(shown));
    dtx_join(out, cap, cat);
    dtx_join(out, cap, shown);
    dtx_join(out, cap, size);
}

bool kgui_dtext_internal(const char *name)
{
    bool internal = (NULL != name) && ('\0' != name[0]);

    for ( size_t i = 0U; internal && ('\0' != name[i]); ++i )
    {
        internal = (' ' != name[i]) && !(('A' <= name[i]) && ('Z' >= name[i]));
    }
    return internal;
}

void kgui_dtext_name(const char *raw, char *out, size_t cap)
{
    size_t used = 0U;
    size_t len  = 0U;
    bool   gap  = false;

    if ( 0U == cap )
    {
        return;
    }
    if ( NULL != raw )
    {
        size_t const tail = sizeof(DT_FILE_TAIL) - 1U;

        len = strlen(raw);
        if ( (tail < len) && (0 == strcmp(&raw[len - tail], DT_FILE_TAIL)) )
        {
            len -= tail;
        }
    }
    for ( size_t i = 0U; len > i; ++i )
    {
        char const c = raw[i];

        if ( ('_' == c) || ('-' == c) || (' ' == c) )
        {
            /* Written before the next letter: none stands at either end. */
            gap = (0U != used);
        }
        else
        {
            if ( gap && ((cap - 1U) > used) )
            {
                out[used] = ' ';
                ++used;
            }
            gap = false;
            if ( (cap - 1U) > used )
            {
                out[used] = c;
                ++used;
            }
        }
    }
    out[used] = '\0';
    if ( ('a' <= out[0]) && ('z' >= out[0]) )
    {
        out[0] = (char)(out[0] - 'a' + 'A');
    }
}

void kgui_dtext_meta_fit(const char *category, const char *version, const char *size,
                         kgui_dtext_px_fn px, int32_t room, char *out, size_t cap)
{
    kgui_dtext_meta(category, version, size, out, cap);
    if ( (NULL != out) && (0U < cap) && (NULL != px) && (room < px(out)) )
    {
        kgui_dtext_meta(NULL, version, size, out, cap);
    }
}

int32_t kgui_dtext_words_lines(int32_t name_lines)
{
    int32_t lines = KGUI_DTEXT_LINES - name_lines;

    if ( KGUI_DTEXT_WORDS_LINES < lines )
    {
        lines = KGUI_DTEXT_WORDS_LINES;
    }
    return lines;
}

kgui_remove_end_t kgui_dtext_remove_end(uint8_t status, bool image, uint32_t files)
{
    kgui_remove_end_t end = KGUI_REMOVE_FAILED;

    if ( ((uint8_t)KODE_OK == status) || ((uint8_t)KODE_ERROR == status) )
    {
        /* KODE_ERROR is an erase that found nothing of that name. */
        end = KGUI_REMOVE_GONE;
    }
    else if ( image || (0U < files) )
    {
        end = KGUI_REMOVE_PART;
    }
    else if ( (uint8_t)KODE_DENIED == status )
    {
        end = KGUI_REMOVE_BUSY;
    }
    else
    {
        /* Nothing would go, or no answer came. */
    }
    return end;
}

void kgui_dtext_remove_title(kgui_remove_end_t end, const char *name, char *out, size_t cap)
{
    const char *format = "Couldn't delete %s";

    if ( KGUI_REMOVE_GONE == end )
    {
        format = "%s deleted";
    }
    else if ( KGUI_REMOVE_PART == end )
    {
        format = "Couldn't delete all of %s";
    }
    else
    {
        /* The whole app is still there. */
    }
    (void)snprintf(out, cap, format, name);
}

const char *kgui_dtext_remove_line(kgui_remove_end_t end)
{
    const char *line = NULL;

    if ( KGUI_REMOVE_PART == end )
    {
        line = DT_RM_FILES;
    }
    else if ( KGUI_REMOVE_BUSY == end )
    {
        line = DT_RM_BUSY;
    }
    else
    {
        /* The title says it all. */
    }
    return line;
}

const char *kgui_dtext_remove_hint(kgui_remove_end_t end)
{
    const char *words = DT_RM_WHOLE;

    if ( KGUI_REMOVE_GONE == end )
    {
        words = NULL;
    }
    else if ( KGUI_REMOVE_PART == end )
    {
        words = DT_RM_LEFT;
    }
    else if ( KGUI_REMOVE_BUSY == end )
    {
        words = KGUI_CARD_BUSY;
    }
    else
    {
        /* Nothing is known to have gone. */
    }
    return words;
}
