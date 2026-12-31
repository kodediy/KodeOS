/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_testcard.h
 * @brief What each step of the Self-test asks of the owner: the words, the
 *        drawing and the buttons of its card.
 *
 * Pure: no LVGL and no QP. kgui_testview.h draws the card.
 */
#ifndef KGUI_TESTCARD_H
#define KGUI_TESTCARD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KGUI_TESTCARD_LINE_MAX  80U                         /**< A card's sentence, in bytes, terminator included. */
#define KGUI_TESTCARD_COUNT_MAX 12U                         /**< "255 of 255" and its terminator. */
#define KGUI_TESTCARD_STOPPING  "Stopping after this check" /**< The sentence of any step once the run is stopping. */

/** @brief What stands at the top of a card. */
typedef enum {
    KGUI_TESTART_NONE = 0,  /**< The words alone. */
    KGUI_TESTART_DISC,      /**< A disc of the colour the words name. */
    KGUI_TESTART_PILE       /**< A battery. */
} kgui_testart_t;

/** @brief The colour of what stands at the top. */
typedef enum {
    KGUI_TESTINK_CREAM = 0, /**< The ink of the words. */
    KGUI_TESTINK_RED,       /**< The red button, and the light's red. */
    KGUI_TESTINK_GREEN,     /**< The light's green. */
    KGUI_TESTINK_BLUE,      /**< The blue button, and the light's blue. */
    KGUI_TESTINK_CHARGE     /**< A battery that charges. */
} kgui_testink_t;

/** @brief A button of the board, in kdrv_button_t's order. */
typedef enum {
    KGUI_TESTBTN_UP = 0,  /**< The pad's up. */
    KGUI_TESTBTN_DOWN,    /**< The pad's down. */
    KGUI_TESTBTN_LEFT,    /**< The pad's left. */
    KGUI_TESTBTN_RIGHT,   /**< The pad's right. */
    KGUI_TESTBTN_BLUE,    /**< The top button. */
    KGUI_TESTBTN_RED,     /**< The bottom button. */
    KGUI_TESTBTN_COUNT    /**< How many there are. */
} kgui_testbtn_t;

/** @brief A colour of the light, in LED_COLOUR_*'s order. */
typedef enum {
    KGUI_TESTLIGHT_RED = 0,  /**< Red. */
    KGUI_TESTLIGHT_GREEN,    /**< Green. */
    KGUI_TESTLIGHT_BLUE,     /**< Blue. */
    KGUI_TESTLIGHT_COUNT     /**< How many there are. */
} kgui_testlight_t;

/** @brief A step of the charger's check. */
typedef enum {
    KGUI_TESTPLUG_IN = 0,  /**< The charger is waited for. */
    KGUI_TESTPLUG_BUSY,    /**< It is in, and it is being checked. */
    KGUI_TESTPLUG_OUT      /**< It has to go. */
} kgui_testplug_t;

/** @brief A step's card. */
typedef struct {
    kgui_testart_t art;    /**< What stands at the top. */
    kgui_testink_t ink;    /**< ...and its colour. */
    const char    *title;  /**< What to do. */
    const char    *left;   /**< The left button's word; NULL for none. */
    const char    *right;  /**< The right button's, or the only one's; NULL for none. */
    char           line[KGUI_TESTCARD_LINE_MAX]; /**< The sentence under the title; "" for none. */
} kgui_testcard_t;

/**
 * @brief Write where a run is: "5 of 18".
 *
 * @param at    The one in flight, from 1.
 * @param total How many there are.
 * @param out   Receives the words; "" for a run of one.
 */
void kgui_testcard_count(uint8_t at, uint8_t total, char out[KGUI_TESTCARD_COUNT_MAX]);

/**
 * @brief The card between the two halves of a run: "Your turn".
 *
 * @param c Receives it.
 */
void kgui_testcard_turn(kgui_testcard_t *c);

/**
 * @brief The card of a step of the charger's check.
 *
 * @param c    Receives it.
 * @param step Which one.
 */
void kgui_testcard_plug(kgui_testcard_t *c, kgui_testplug_t step);

/**
 * @brief The card that asks for something held to the back of the board.
 *
 * @param c   Receives it.
 * @param fob true for a 125 kHz door fob, false for an NFC card.
 */
void kgui_testcard_hold(kgui_testcard_t *c, bool fob);

/**
 * @brief The card that asks for a button.
 *
 * @param c      Receives it.
 * @param button Which one; past the last, "Press the button".
 * @param step   Its place, from 1.
 * @param total  How many are asked for.
 * @param slip   The last press was another button.
 */
void kgui_testcard_button(kgui_testcard_t *c, uint8_t button, uint8_t step, uint8_t total,
                          bool slip);

/**
 * @brief The card that asks about the light.
 *
 * @param c      Receives it.
 * @param colour Which colour is lit; past the last, "Is the light on?".
 */
void kgui_testcard_light(kgui_testcard_t *c, uint8_t colour);

/**
 * @brief The card before the screen's five colours.
 *
 * Each colour covers the glass and is answered with the board's own buttons,
 * so this card is where that is said.
 *
 * @param c Receives it.
 */
void kgui_testcard_colors(kgui_testcard_t *c);

/**
 * @brief The words of a target to touch.
 *
 * @param c     Receives them.
 * @param step  Its place, from 1.
 * @param total How many there are.
 * @param slip  The last tap was outside it.
 */
void kgui_testcard_target(kgui_testcard_t *c, uint8_t step, uint8_t total, bool slip);

/**
 * @brief Say on a card that the run ends with this step.
 *
 * Its buttons stay: an answer ends the step, and the run with it.
 *
 * @param c The card.
 */
void kgui_testcard_stopping(kgui_testcard_t *c);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_TESTCARD_H */
