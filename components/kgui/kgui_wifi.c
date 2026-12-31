/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_wifi.c
 * @brief The words of the radios' rows (kgui_wifi.h).
 */
#include "kgui_wifi.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "kaos.h"
#include "kdrv_wifi.h"

const char *kgui_radio_words(kgui_radio_view_t const *v)
{
    const char *words = "Not connected";

    if ( (NULL == v) || (!v->on) )
    {
        words = "Off";
    }
    else if ( v->gave_up )
    {
        words = "Not working";
    }
    else if ( v->relinking )
    {
        words = "Connecting";
    }
    else if ( v->linked )
    {
        words = NULL;
    }
    else if ( v->reconnecting )
    {
        words = "Connecting";
    }
    else
    {
        /* On, and on no network: what it is. */
    }
    return words;
}

const char *kgui_wifi_switch_words(kgui_radio_view_t const *v, bool answered, uint8_t heard)
{
    const char *words = kgui_radio_words(v);

    if ( (NULL != v) && v->on && (!v->gave_up) && (!v->relinking) && (!v->linked) )
    {
        words = "Not connected";
        if ( v->reconnecting )
        {
            /* Its network's row says it is connecting. */
        }
        else if ( !answered )
        {
            words = "Searching";
        }
        else if ( 0U == heard )
        {
            words = "No networks";
        }
        else
        {
            /* There are networks to choose from. */
        }
    }
    return words;
}

const char *kgui_ble_words(kgui_radio_view_t const *v, bool visible)
{
    const char *words = "On";

    if ( (NULL == v) || (!v->on) || v->gave_up || v->relinking )
    {
        words = kgui_radio_words(v);
    }
    else if ( visible )
    {
        words = "Visible";
    }
    else
    {
        /* On, and only its paired devices find it. */
    }
    return words;
}

const char *kgui_ble_pair_words(bool open, bool wait, bool linked)
{
    const char *words = NULL;

    if ( wait || (open && linked) )
    {
        words = "Turn off the other";
    }
    else
    {
        /* Not asked for, or the switch says the board is visible. */
    }
    return words;
}

bool kgui_wifi_weak(bool was, int8_t rssi)
{
    int32_t under = (int32_t)KGUI_WIFI_WEAK_DBM;

    if ( was )
    {
        under += (int32_t)KGUI_WIFI_WEAK_MARGIN_DB;
    }
    return (int32_t)rssi < under;
}

bool kgui_wifi_fail_is_password(uint8_t fail, int8_t rssi)
{
    bool password = false;

    if ( (uint8_t)KDRV_WIFI_FAIL_PASSWORD == fail )
    {
        /* The network turned the password down, and said so. */
        password = true;
    }
    else if ( (uint8_t)KDRV_WIFI_FAIL_HANDSHAKE == fail )
    {
        /* The handshake did not finish. The stack gives one reason for a
         * wrong password and for a signal that went during it: a network
         * heard weakly lost the signal, any other had the password wrong. */
        password = !kgui_wifi_weak(false, rssi);
    }
    else
    {
        /* Not the password's doing. */
    }
    return password;
}

/** wifi_auth_mode_t's values for the securities this file tells apart: the C5's
 *  driver numbers them, and kdrv_wifi hands the number over as it is. */
#define KGUI_AUTH_OPEN              0U   /**< No password.                       */
#define KGUI_AUTH_ENTERPRISE        5U   /**< WPA2-Enterprise.                   */
#define KGUI_AUTH_WPA3_ENT_192     10U   /**< WPA3-Enterprise, 192-bit suite.    */
#define KGUI_AUTH_WPA3_ENTERPRISE  14U   /**< WPA3-Enterprise.                   */
#define KGUI_AUTH_WPA2_WPA3_ENT    15U   /**< WPA2 and WPA3-Enterprise together. */
#define KGUI_AUTH_WPA_ENTERPRISE   16U   /**< WPA-Enterprise.                    */

kgui_net_t kgui_wifi_net_of_auth(uint8_t auth)
{
    kgui_net_t net = KGUI_NET_SECURED;

    if ( KGUI_AUTH_OPEN == auth )
    {
        net = KGUI_NET_OPEN;
    }
    else if ( (KGUI_AUTH_ENTERPRISE == auth) || (KGUI_AUTH_WPA3_ENT_192 == auth)
              || (KGUI_AUTH_WPA3_ENTERPRISE == auth) || (KGUI_AUTH_WPA2_WPA3_ENT == auth)
              || (KGUI_AUTH_WPA_ENTERPRISE == auth) )
    {
        net = KGUI_NET_ENTERPRISE;
    }
    else
    {
        /* A password opens it. */
    }
    return net;
}

const char *kgui_wifi_net_words(kgui_net_t net, bool weak)
{
    const char *words = NULL;

    if ( KGUI_NET_ENTERPRISE == net )
    {
        words = "Not supported";
    }
    else if ( weak && (KGUI_NET_SAVED != net) )
    {
        words = "Weak signal";
    }
    else if ( KGUI_NET_LINKED == net )
    {
        words = "Connected";
    }
    else if ( KGUI_NET_OPEN == net )
    {
        words = "Open";
    }
    else if ( KGUI_NET_SECURED != net )
    {
        words = "Saved";
    }
    else
    {
        /* The lock on its disc says it asks for a password. */
    }
    return words;
}

const char *kgui_wifi_fail_words(uint8_t fail, int8_t rssi)
{
    const char *words = "Couldn't connect";

    if ( kgui_wifi_fail_is_password(fail, rssi) )
    {
        words = "Wrong password";
    }
    else if ( (uint8_t)KDRV_WIFI_FAIL_HANDSHAKE == fail )
    {
        words = "Weak signal";
    }
    else if ( (uint8_t)KDRV_WIFI_FAIL_NOT_FOUND == fail )
    {
        words = "Network not found";
    }
    else
    {
        /* Anything else: the network would not have us, for a reason the
         * person cannot act on. */
    }
    return words;
}

kgui_join_t kgui_wifi_join_read(const char *asked, uint8_t state, const char *ssid,
                                bool joining)
{
    kgui_join_t read = KGUI_JOIN_OUT;

    if ( (uint8_t)KDRV_WIFI_GOT_IP == state )
    {
        if ( (NULL != asked) && (NULL != ssid) && (strcmp(asked, ssid) == 0) )
        {
            read = KGUI_JOIN_MADE;
        }
    }
    else if ( joining )
    {
        /* Not its answer: the join is still out. */
    }
    else if ( (uint8_t)KDRV_WIFI_DISCONNECTED == state )
    {
        read = KGUI_JOIN_TURNED;
    }
    else if ( (uint8_t)KDRV_WIFI_IDLE == state )
    {
        read = KGUI_JOIN_NOTHING;
    }
    else
    {
        /* Still connecting. */
    }
    return read;
}

bool kgui_wifi_goes_nowhere(const char *why)
{
    static const char * const NOWHERE[] = {
        "timeout", "no_reply", "broker_unreachable", "broker_timeout",
        "cert_refused",
    };
    bool found = false;

    if ( NULL != why )
    {
        for ( size_t i = 0U; (!found) && (i < (sizeof(NOWHERE) / sizeof(NOWHERE[0]))); ++i )
        {
            found = (strcmp(why, NOWHERE[i]) == 0);
        }
    }
    return found;
}

kgui_scan_next_t kgui_wifi_scan_next(bool ok, bool cut, bool own_join)
{
    kgui_scan_next_t next = KGUI_SCAN_NEXT_CYCLE;

    if ( (!ok) && ((!cut) || own_join) )
    {
        next = KGUI_SCAN_NEXT_SOON;
    }
    return next;
}

bool kgui_wifi_chan_on(uint8_t state)
{
    return (uint8_t)CHAN_OFF != state;
}

const char *kgui_wifi_chan_words(uint8_t state, bool nowhere)
{
    const char *words = "Connecting";

    if ( (uint8_t)CHAN_OFF == state )
    {
        words = "Off";
    }
    else if ( (uint8_t)CHAN_UP == state )
    {
        words = "Connected";
    }
    else if ( ((uint8_t)CHAN_REFUSED == state) || ((uint8_t)CHAN_NO_IDENTITY == state) )
    {
        words = "Get support";
    }
    else if ( nowhere )
    {
        words = "Not connected";
    }
    else
    {
        /* Joining, or waiting to try again. */
    }
    return words;
}

/**
 * @brief The byte where the character @p k of a text begins.
 *
 * @param text UTF-8.
 * @param k    Which character; past the last one is the text's end.
 * @return Its place, in bytes.
 */
static size_t kgui_wifi_char_at(const char *text, size_t k)
{
    size_t at   = 0U;
    size_t left = k;

    while ( (0U < left) && ('\0' != text[at]) )
    {
        ++at;
        while ( 0x80U == ((uint8_t)text[at] & 0xC0U) )
        {
            ++at;   /* The rest of the same character. */
        }
        --left;
    }
    return at;
}

void kgui_wifi_name_cut(char *out, size_t cap, const char *name, int32_t room,
                        kgui_wifi_px_t px, const void *ctx)
{
    size_t chars = 0U;

    while ( '\0' != name[kgui_wifi_char_at(name, chars)] )
    {
        ++chars;
    }
    size_t head = (chars + 1U) / 2U;
    size_t tail = chars / 2U;

    (void)snprintf(out, cap, "%s", name);
    while ( (room < px(out, ctx)) && (0U < head) )
    {
        /* The longer side gives a character first, so both stay even. */
        (void)snprintf(out, cap, "%.*s...%s", (int)kgui_wifi_char_at(name, head), name,
                       &name[kgui_wifi_char_at(name, chars - tail)]);
        if ( head > tail )
        {
            --head;
        }
        else
        {
            --tail;
        }
    }
}

uint8_t kgui_wifi_scan_place(int8_t const *rssi, uint8_t n, uint8_t max, int8_t heard,
                             bool settled)
{
    uint8_t at = n;

    if ( !settled )
    {
        while ( (0U < at) && (rssi[at - 1U] < heard) )
        {
            --at;
        }
    }
    else if ( (max <= n) && (0U < n) && (rssi[n - 1U] < heard) )
    {
        at = (uint8_t)(n - 1U);
    }
    else
    {
        /* Last, or nowhere when the list is full. */
    }
    return at;
}
