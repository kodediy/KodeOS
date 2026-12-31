/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_text_px.c
 * @brief How wide a line of text is in a font of the kit, on the host.
 */
#include "kgui_text_px.h"

const char lv_font_get_glyph_dsc_fmt_txt[] = "";
const char lv_font_get_bitmap_fmt_txt[]    = "";

/** @brief The glyph of a character in one font; 0 when it has none. */
static uint32_t glyph_of(const lv_font_fmt_txt_dsc_t *f, uint32_t letter)
{
    uint32_t gid = 0U;

    for ( uint16_t i = 0U; (i < f->cmap_num) && (0U == gid); ++i )
    {
        const lv_font_fmt_txt_cmap_t * const c = &f->cmaps[i];

        if ( (letter >= c->range_start) && ((letter - c->range_start) < c->range_length) )
        {
            uint32_t const at = letter - c->range_start;

            if ( LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY == c->type )
            {
                gid = c->glyph_id_start + at;
            }
            else if ( LV_FONT_FMT_TXT_CMAP_FORMAT0_FULL == c->type )
            {
                gid = c->glyph_id_start + ((const uint8_t *)c->glyph_id_ofs_list)[at];
            }
            else
            {
                for ( uint16_t n = 0U; n < c->list_length; ++n )
                {
                    if ( c->unicode_list[n] == at )
                    {
                        gid = (uint32_t)c->glyph_id_start + n;
                        if ( LV_FONT_FMT_TXT_CMAP_SPARSE_FULL == c->type )
                        {
                            gid = c->glyph_id_start
                                  + ((const uint16_t *)c->glyph_id_ofs_list)[n];
                        }
                    }
                }
            }
        }
    }
    return gid;
}

/** @brief The kerning between two glyphs, in 1/16 px. */
static int32_t kern_of(const lv_font_fmt_txt_dsc_t *f, uint32_t left, uint32_t right)
{
    int32_t value = 0;

    if ( (NULL != f->kern_dsc) && (1U == f->kern_classes) && (0U != right) )
    {
        const lv_font_fmt_txt_kern_classes_t * const k = f->kern_dsc;
        uint32_t const lc = k->left_class_mapping[left];
        uint32_t const rc = k->right_class_mapping[right];

        if ( (0U < lc) && (0U < rc) )
        {
            value = k->class_pair_values[((lc - 1U) * k->right_class_cnt) + (rc - 1U)];
        }
    }
    return (value * (int32_t)f->kern_scale) / 16;
}

/** @brief The next character of a UTF-8 line; 0 at its end. */
static uint32_t letter_next(const char **at)
{
    const unsigned char *s      = (const unsigned char *)*at;
    uint32_t             letter = s[0];

    if ( 0U != letter )
    {
        uint32_t more = 0U;

        if ( 0xF0U <= letter )
        {
            letter &= 0x07U;
            more    = 3U;
        }
        else if ( 0xE0U <= letter )
        {
            letter &= 0x0FU;
            more    = 2U;
        }
        else if ( 0xC0U <= letter )
        {
            letter &= 0x1FU;
            more    = 1U;
        }
        else
        {
            /* One byte. */
        }
        ++s;
        for ( ; (0U < more) && (0x80U == (*s & 0xC0U)); --more )
        {
            letter = (letter << 6U) | (*s & 0x3FU);
            ++s;
        }
        *at = (const char *)s;
    }
    return letter;
}

int32_t kgui_text_px(const lv_font_t *font, const char *text)
{
    int32_t     width  = 0;
    const char *at     = text;
    uint32_t    letter = letter_next(&at);

    while ( (0U != letter) && (0 <= width) )
    {
        uint32_t const               next = letter_next(&at);
        const lv_font_t             *f    = font;
        const lv_font_fmt_txt_dsc_t *d    = NULL;
        uint32_t                     gid  = 0U;

        while ( (NULL != f) && (0U == gid) )
        {
            d   = f->dsc;
            gid = glyph_of(d, letter);
            f   = f->fallback;
        }
        if ( 0U == gid )
        {
            width = -1;
        }
        else
        {
            uint32_t right = 0U;

            if ( 0U != next )
            {
                right = glyph_of(d, next);
            }
            width += ((int32_t)d->glyph_dsc[gid].adv_w + kern_of(d, gid, right) + 8) >> 4;
        }
        letter = next;
    }
    return width;
}
