/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file lvgl.h
 * @brief The part of LVGL a font file of the kit is written in, for the host.
 *
 * The host has no LVGL. A font is data, though, and its advances and its
 * kerning are what a word's width is made of: with these types the kit's own
 * font files compile here as they are, and kgui_text_px.c reads them.
 */
#ifndef KGUI_FONT_SHIM_LVGL_H
#define KGUI_FONT_SHIM_LVGL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LVGL_VERSION_MAJOR 9          /**< The LVGL the firmware is built with. */
#define LVGL_VERSION_MINOR 6          /**< Its minor version. */
#define LV_VERSION_CHECK(x, y, z) ((x) < 9 || ((x) == 9 && (y) <= 6)) /**< Whether it is x.y.z or later. */
#define LV_ATTRIBUTE_LARGE_CONST      /**< Nothing to place on the host. */
#define LV_FONT_SUBPX_NONE 0          /**< No subpixel drawing. */
#define LV_FONT_DECLARE(name) extern const lv_font_t name; /**< A font of the kit. */

/** @brief A glyph: its advance in sixteenths of a pixel, and its box. */
typedef struct {
    uint32_t bitmap_index;  /**< Where its bitmap starts. */
    uint32_t adv_w;         /**< The advance, in 1/16 px. */
    uint16_t box_w;         /**< The box's width. */
    uint16_t box_h;         /**< The box's height. */
    int16_t  ofs_x;         /**< The box from the pen, across. */
    int16_t  ofs_y;         /**< The box from the baseline. */
} lv_font_fmt_txt_glyph_dsc_t;

/** @brief How a range of characters names its glyphs. */
typedef enum {
    LV_FONT_FMT_TXT_CMAP_FORMAT0_FULL,  /**< An offset for each character. */
    LV_FONT_FMT_TXT_CMAP_SPARSE_FULL,   /**< A list of characters and one of offsets. */
    LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY,  /**< One after the other. */
    LV_FONT_FMT_TXT_CMAP_SPARSE_TINY    /**< A list of characters, in order. */
} lv_font_fmt_txt_cmap_type_t;

/** @brief A range of characters. */
typedef struct {
    uint32_t                    range_start;        /**< Its first character. */
    uint16_t                    range_length;       /**< How many it spans. */
    uint16_t                    glyph_id_start;     /**< The first one's glyph. */
    const uint16_t             *unicode_list;       /**< The characters it holds, from range_start. */
    const void                 *glyph_id_ofs_list;  /**< Their glyphs, from glyph_id_start. */
    uint16_t                    list_length;        /**< How many the lists hold. */
    lv_font_fmt_txt_cmap_type_t type;               /**< How it is written. */
} lv_font_fmt_txt_cmap_t;

/** @brief The kerning, by classes of glyphs. */
typedef struct {
    const int8_t  *class_pair_values;    /**< A value for each pair of classes. */
    const uint8_t *left_class_mapping;   /**< The left glyph's class. */
    const uint8_t *right_class_mapping;  /**< The right glyph's class. */
    uint8_t        left_class_cnt;       /**< How many left classes. */
    uint8_t        right_class_cnt;      /**< How many right classes. */
} lv_font_fmt_txt_kern_classes_t;

/** @brief A font's data. */
typedef struct {
    const uint8_t                     *glyph_bitmap;   /**< The bitmaps. */
    const lv_font_fmt_txt_glyph_dsc_t *glyph_dsc;      /**< The glyphs. */
    const lv_font_fmt_txt_cmap_t      *cmaps;          /**< The ranges. */
    const void                        *kern_dsc;       /**< The kerning. */
    uint16_t                           kern_scale;     /**< Its scale, 16 for one. */
    uint16_t                           cmap_num;       /**< How many ranges. */
    uint16_t                           bpp;            /**< Bits of a pixel. */
    uint16_t                           kern_classes;   /**< 1 when the kerning is by classes. */
    uint16_t                           bitmap_format;  /**< How the bitmaps are packed. */
    uint8_t                            stride;         /**< The bitmaps' line alignment. */
} lv_font_fmt_txt_dsc_t;

/** @brief A font. */
typedef struct lv_font {
    const void           *get_glyph_dsc;        /**< Not called here. */
    const void           *get_glyph_bitmap;     /**< Not called here. */
    int32_t               line_height;          /**< The line's height. */
    int32_t               base_line;            /**< The baseline from its foot. */
    int32_t               cap_height;           /**< A capital's height. */
    int32_t               x_height;             /**< A small letter's height. */
    uint8_t               subpx;                /**< Subpixel drawing. */
    int8_t                underline_position;   /**< The underline's place. */
    int8_t                underline_thickness;  /**< And its line. */
    uint8_t               static_bitmap;        /**< The bitmaps are constants. */
    const void           *dsc;                  /**< The font's data. */
    const struct lv_font *fallback;             /**< Where a character it lacks is looked for. */
    void                 *user_data;            /**< The owner's. */
} lv_font_t;

/** @brief An object, never seen inside: kgui's headers name it. */
typedef struct lv_obj lv_obj_t;

/** @brief An event, the same way. */
typedef struct lv_event lv_event_t;

/** @brief What an event calls. */
typedef void (*lv_event_cb_t)(lv_event_t *e);

/* What a font file names; nothing on the host calls them. */
extern const char lv_font_get_glyph_dsc_fmt_txt[];
extern const char lv_font_get_bitmap_fmt_txt[];

#endif /* KGUI_FONT_SHIM_LVGL_H */
