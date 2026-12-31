/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_hint.c
 * @brief The hint (kgui_hint.h).
 */
#include "kgui_hint.h"

#include "kbsp_board.h"
#include "kode_log.h"
#include "kui.h"
#include "kgui_screens.h"

/** @brief Log tag: kgui's own. */
#define TAG "kgui"

#define HINT_PAD_X_PX  16            /**< The side padding of words over a picture (kgui_hint_dress()). */
#define HINT_PAD_Y_PX  6             /**< Their top and bottom padding. */
#define HINT_BG_PCT    90            /**< How solid their black is: pills and Kody show faintly through it. */
#define HINT_MAX_W_PX  KUI_PILL_W    /**< The widest box a label that wears the hint's look takes: the width of a pill (kgui_hint_dress()). */

static lv_obj_t   *s_hint;           /**< The hint, a capsule on the top layer. NULL until built. */
static lv_obj_t   *s_hint_band;      /**< The black it covers a title with, right behind it. */
static kgui_hint_title_fn s_hint_titled; /**< Says whether there is a title to cover. */
static lv_timer_t *s_hint_timer;     /**< Takes the hint away; paused while none is up or one is held. */
static const char *s_hint_held;      /**< The words of the hint held until it is cleared (kgui_hint_hold()), or NULL. */
static bool        s_hint_timed;     /**< A hint is up that ends by itself. */
static uint32_t    s_hint_from_ms;   /**< lv_tick_get() when it began. */
static uint32_t    s_hint_for_ms;    /**< How long it lasts. */

/**
 * @brief Take the hint away and stop its clock; a held hint is let go.
 */
static void hint_take_away(void)
{
    s_hint_held  = NULL;
    s_hint_timed = false;
    if ( NULL != s_hint_timer )
    {
        lv_timer_pause(s_hint_timer);
    }
    if ( NULL != s_hint )
    {
        lv_obj_set_hidden(s_hint, true);
        lv_obj_set_hidden(s_hint_band, true);
    }
}

/**
 * @brief Cover the title behind the hint while there is one.
 */
static void hint_band(void)
{
    bool const titled = (NULL != s_hint_titled) && s_hint_titled();

    if ( lv_obj_is_hidden(s_hint_band) == titled )
    {
        lv_obj_set_hidden(s_hint_band, !titled);
    }
}

/**
 * @brief Put the words at the top of the glass: the hint is shown.
 *
 * The caller starts or stops the clock. The capsule is as wide as its words,
 * KGUI_HINT_WORDS_W at the most.
 *
 * @param words The line.
 * @param alert The words say something failed: the capsule is red.
 */
static void hint_put(const char *words, bool alert)
{
    lv_color_t ground = KUI_COLOR_SURFACE;
    lv_point_t size;

    if ( alert )
    {
        ground = KUI_COLOR_DANGER;
    }
    lv_text_get_size(&size, words, &kui_font_body, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if ( KGUI_HINT_WORDS_W < size.x )
    {
        size.x = KGUI_HINT_WORDS_W;
    }
    lv_obj_set_style_bg_color(s_hint, ground, LV_PART_MAIN);
    lv_label_set_text(s_hint, words);
    lv_obj_set_width(s_hint, size.x + (2 * KGUI_HINT_PAD_X));
    hint_band();
    lv_obj_set_hidden(s_hint, false);
}

/**
 * @brief Show words that end by themselves, and start their time.
 *
 * @param words The line, a literal or a string that stays for the call.
 * @param ms    How long they stay, in milliseconds.
 * @param alert The words say something failed.
 */
static void hint_timed(const char *words, uint32_t ms, bool alert)
{
    if ( NULL != words )
    {
        KLOG_I(TAG, "hint: %s", words);
        s_hint_held = NULL;
        if ( NULL != s_hint )
        {
            hint_put(words, alert);
            lv_timer_set_period(s_hint_timer, ms);
            lv_timer_reset(s_hint_timer);
            lv_timer_resume(s_hint_timer);
            s_hint_timed   = true;
            s_hint_from_ms = lv_tick_get();
            s_hint_for_ms  = ms;
        }
    }
}

/**
 * @brief The hint's time is up.
 *
 * @param timer The hint's timer.
 */
static void hint_expired(lv_timer_t *timer)
{
    (void)timer;
    hint_take_away();
}

/**
 * @brief Dress the hint's two objects, hidden. Neither takes a touch.
 */
static void hint_dress(void)
{
    lv_obj_remove_style_all(s_hint_band);
    lv_obj_set_size(s_hint_band, (int32_t)KBSP_LCD_H_RES, KGUI_HINT_BAND_H);
    lv_obj_set_style_bg_color(s_hint_band, KUI_COLOR_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_hint_band, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_clickable(s_hint_band, false);
    lv_obj_set_scrollable(s_hint_band, false);
    lv_obj_set_hidden(s_hint_band, true);

    lv_label_set_long_mode(s_hint, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(s_hint, KGUI_HINT_TALL);
    lv_obj_set_style_text_font(s_hint, &kui_font_body, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_hint, KUI_COLOR_TEXT_ON_BG, LV_PART_MAIN);
    lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_hint, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(s_hint, KGUI_HINT_TALL / 2, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(s_hint, KGUI_HINT_PAD_X, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(s_hint, (KGUI_HINT_TALL - lv_font_get_line_height(&kui_font_body)) / 2,
                             LV_PART_MAIN);
    lv_obj_align(s_hint, LV_ALIGN_TOP_MID, 0, KGUI_HINT_Y);
    lv_obj_set_clickable(s_hint, false);
    lv_obj_set_hidden(s_hint, true);
}

bool kgui_hint_create(lv_obj_t *parent, kgui_hint_title_fn titled)
{
    if ( NULL == s_hint )
    {
        s_hint_titled = titled;
        s_hint_band   = lv_obj_create(parent);
        s_hint        = lv_label_create(parent);
        s_hint_timer  = lv_timer_create(hint_expired, KGUI_HINT_MS, NULL);
        if ( (NULL != s_hint) && (NULL != s_hint_band) && (NULL != s_hint_timer) )
        {
            hint_dress();
            lv_timer_pause(s_hint_timer);
        }
        else
        {
            KLOG_E(TAG, "no room in LVGL's pool for the hint");
            if ( NULL != s_hint_timer )
            {
                lv_timer_delete(s_hint_timer);
            }
            if ( NULL != s_hint )
            {
                lv_obj_delete(s_hint);
            }
            if ( NULL != s_hint_band )
            {
                lv_obj_delete(s_hint_band);
            }
            s_hint_timer = NULL;
            s_hint       = NULL;
            s_hint_band  = NULL;
        }
    }
    return NULL != s_hint;
}

void kgui_hint_dress(lv_obj_t *label)
{
    static lv_style_t style;       /* A dark capsule round small cream words. */
    static bool       style_ready; /* style has been initialised. */

    if ( !style_ready )
    {
        lv_style_init(&style);
        lv_style_set_max_width(&style, HINT_MAX_W_PX);
        lv_style_set_text_font(&style, &kui_font_body);
        lv_style_set_text_color(&style, KUI_COLOR_TEXT_ON_BG);
        lv_style_set_text_align(&style, LV_TEXT_ALIGN_CENTER);
        lv_style_set_bg_color(&style, KUI_COLOR_BG);
        lv_style_set_bg_opa(&style, KUI_OPA_PCT(HINT_BG_PCT));
        lv_style_set_radius(&style, KUI_RADIUS_GLASS);
        lv_style_set_pad_hor(&style, HINT_PAD_X_PX);
        lv_style_set_pad_ver(&style, HINT_PAD_Y_PX);
        style_ready = true;
    }
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_add_style(label, &style, LV_PART_MAIN);
}

void kgui_hint_for(const char *words, uint32_t ms)
{
    hint_timed(words, ms, false);
}

void kgui_hint(const char *words)
{
    kgui_hint_for(words, KGUI_HINT_MS);
}

void kgui_hint_alert(const char *words)
{
    hint_timed(words, KGUI_HINT_ALERT_MS, true);
}

uint32_t kgui_hint_left_ms(void)
{
    uint32_t left = KGUI_HINT_NONE;

    if ( s_hint_timed )
    {
        uint32_t const gone = lv_tick_elaps(s_hint_from_ms);

        left = 0U;
        if ( gone < s_hint_for_ms )
        {
            left = s_hint_for_ms - gone;
        }
    }
    return left;
}

void kgui_hint_follow(void)
{
    if ( (NULL != s_hint) && !lv_obj_is_hidden(s_hint) )
    {
        hint_band();
    }
}

void kgui_hint_dismiss(void)
{
    if ( (NULL != s_hint) && !lv_obj_is_hidden(s_hint) )
    {
        hint_take_away();
    }
}

void kgui_hint_hold(const char *words)
{
    if ( (NULL != words) && (s_hint_held != words) )
    {
        KLOG_I(TAG, "hint: %s", words);
        if ( NULL != s_hint )
        {
            hint_put(words, false);
            lv_timer_pause(s_hint_timer);
            s_hint_held  = words;
            s_hint_timed = false;
        }
    }
}

void kgui_hint_clear(void)
{
    if ( NULL != s_hint_held )
    {
        hint_take_away();
    }
}
