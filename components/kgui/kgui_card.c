/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_card.c
 * @brief How a system card's buttons are sized (kgui_card.h).
 */
#include "kgui_card.h"

bool kgui_card_pair_large(int32_t left_px, int32_t right_px)
{
    return (KGUI_CARD_PAIR_WORD_W >= left_px) && (KGUI_CARD_PAIR_WORD_W >= right_px);
}

int32_t kgui_card_button_w(int32_t word_px)
{
    int32_t w = word_px + KGUI_CARD_BTN_PAD;

    if ( KGUI_CARD_BTN_W > w )
    {
        w = KGUI_CARD_BTN_W;
    }
    else if ( KGUI_CARD_BTN_MAX_W < w )
    {
        w = KGUI_CARD_BTN_MAX_W;
    }
    else
    {
        /* The word with its air. */
    }
    return w;
}
