/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_text_px.h
 * @brief How wide a line of text is in a font of the kit, on the host.
 */
#ifndef KGUI_TEXT_PX_H
#define KGUI_TEXT_PX_H

#include <stdint.h>

#include "font_shim/lvgl.h"

LV_FONT_DECLARE(kui_font_body)
LV_FONT_DECLARE(kui_font_name)
LV_FONT_DECLARE(kui_font_title)
LV_FONT_DECLARE(kui_font_display_40)

/**
 * @brief The width of one line, as LVGL measures it: each glyph's advance
 *        with its kerning, rounded to the pixel, from the font's own data.
 *
 * @param font The font.
 * @param text The line, in UTF-8.
 * @return Its width in pixels; -1 when a character is in neither the font nor
 *         its fallbacks.
 */
int32_t kgui_text_px(const lv_font_t *font, const char *text);

#endif /* KGUI_TEXT_PX_H */
