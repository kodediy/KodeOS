/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_glowview.h
 * @brief The charge's light on the glass: the line along its edge, and the
 *        bolt and the figure at its foot.
 *
 * Drawn on LVGL's system layer, over every screen and every card, and out of
 * the way of every touch. It has no timer of its own: AO_Gui's tick moves it,
 * so it runs at Rest too, where LVGL's own timers do not count. Each drawing
 * repaints the stretch of the line that changed and nothing else. While it
 * is off nothing of it exists.
 * Called from AO_Gui's thread only, as all of LVGL.
 */
#ifndef KGUI_GLOWVIEW_H
#define KGUI_GLOWVIEW_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Begin the light, from the start if it was running.
 *
 * Nothing is drawn before the next kgui_glowview_tick().
 *
 * @param pct    The charge it climbs to, percent.
 * @param now_ms The clock.
 */
void kgui_glowview_start(uint8_t pct, uint32_t now_ms);

/**
 * @brief The power has left: the light goes out from where it stands.
 * @param now_ms The clock.
 */
void kgui_glowview_cut(uint32_t now_ms);

/** @brief Take the light off the glass at once. */
void kgui_glowview_stop(void);

/**
 * @brief Whether the light is on.
 * @return true from kgui_glowview_start() until it is out.
 */
bool kgui_glowview_runs(void);

/**
 * @brief Move the light to its moment.
 *
 * What is refused once stays off until the light is out: a line that came
 * back half way would jump onto the glass.
 *
 * @param now_ms The clock.
 * @param line   The edge of the glass is free for the line.
 * @param tag    The foot of the glass is free for the bolt and the figure.
 */
void kgui_glowview_tick(uint32_t now_ms, bool line, bool tag);

/**
 * @brief How long the next tick may wait while the light is on.
 *
 * @param now_ms The clock.
 * @param next   The wait the tick would take.
 * @return @p next, or the time left to the next drawing when that is less.
 */
uint32_t kgui_glowview_wait(uint32_t now_ms, uint32_t next);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_GLOWVIEW_H */
