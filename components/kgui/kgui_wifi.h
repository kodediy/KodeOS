/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_wifi.h
 * @brief The words of the radios' rows: what Wi-Fi and Bluetooth are doing, what a
 *        network is and how it is heard, why a join failed, and what a press on the
 *        Kode online row asks for.
 */
#ifndef KGUI_WIFI_H
#define KGUI_WIFI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the radios' rows know, from AO_Radio's two state events. */
typedef struct {
    bool on;            /**< The person's switch.                            */
    bool linked;        /**< On a network, with an address (Wi-Fi only).     */
    bool reconnecting;  /**< Off the network, and joining one right now.     */
    bool relinking;     /**< The link to the radio chip is being built again. */
    bool gave_up;       /**< The radio chip stopped and nothing more is tried. */
} kgui_radio_view_t;

/**
 * @brief The words Wi-Fi says about itself where one line tells it all.
 *
 * @param v The view.
 * @return "Off", "Not working", "Connecting", "Not connected", or NULL when
 *         the row says the network it is on.
 */
const char *kgui_radio_words(kgui_radio_view_t const *v);

/**
 * @brief What the switch of the Wi-Fi page says under its name.
 *
 * The rows under it say which network the board is on and which one it is
 * joining, so the switch says neither.
 *
 * @param v        The view.
 * @param answered A sweep has reached its end since the radio came on.
 * @param heard    How many networks with a name the sweeps hear.
 * @return "Off", "Not working", "Connecting" while the radio chip comes back,
 *         "Searching", "No networks", "Not connected", or NULL on a network.
 */
const char *kgui_wifi_switch_words(kgui_radio_view_t const *v, bool answered, uint8_t heard);

/**
 * @brief What Bluetooth says about itself, on its page and in the settings.
 *
 * @param v       The view; it reads neither @c linked nor @c reconnecting.
 * @param visible A device that is not paired can find the board now.
 * @return "Off", "Not working", "Connecting", "Visible" or "On".
 */
const char *kgui_ble_words(kgui_radio_view_t const *v, bool visible);

/**
 * @brief The line under Pair new device on the Bluetooth page.
 *
 * The board has one link: with a device on it nothing is on the air, so a
 * pairing asked for starts when that one leaves.
 *
 * @param open   The time to pair is running.
 * @param wait   It was asked with a device connected and starts when that
 *               one leaves.
 * @param linked A device is connected now.
 * @return "Turn off the other", or NULL for no line.
 */
const char *kgui_ble_pair_words(bool open, bool wait, bool linked);

/** @brief Under this many dBm a network is heard weakly: its row says so, and a
 *         handshake that timed out is not said to be the password's doing. */
#define KGUI_WIFI_WEAK_DBM   (-75)

/** @brief How far over KGUI_WIFI_WEAK_DBM a weak network climbs before it stops
 *         being one, in dB: a strength that moves about the number does not
 *         change the row's words every two seconds. */
#define KGUI_WIFI_WEAK_MARGIN_DB  5

/** @brief A network nobody heard: one out of range, or a hidden one, whose name is typed. */
#define KGUI_WIFI_RSSI_NONE  0

/**
 * @brief Whether a network is heard weakly.
 *
 * @param was  It was weak when it was last heard; false for a first reading.
 * @param rssi How it is heard now, dBm, or KGUI_WIFI_RSSI_NONE.
 * @return true under KGUI_WIFI_WEAK_DBM, and for one that was weak, under
 *         KGUI_WIFI_WEAK_DBM plus KGUI_WIFI_WEAK_MARGIN_DB; a network nobody
 *         heard is never weak.
 */
bool kgui_wifi_weak(bool was, int8_t rssi);

/** @brief What a network of the Wi-Fi page is (kgui_wifi_net_words()). */
typedef enum {
    KGUI_NET_LINKED = 0,  /**< The one the board is on.                   */
    KGUI_NET_SAVED,       /**< Remembered, and not heard.                 */
    KGUI_NET_SAVED_NEAR,  /**< Remembered, and heard.                     */
    KGUI_NET_OPEN,        /**< Heard, and it asks for no password.        */
    KGUI_NET_SECURED,     /**< Heard, and it asks for a password.         */
    KGUI_NET_ENTERPRISE   /**< Heard, and it asks for a user too: the board
                           *   cannot join it.                            */
} kgui_net_t;

/**
 * @brief What a network nobody saved is, from the security it announces.
 *
 * @param auth wifi_auth_mode_t, as WifiScanEntryEvt carries it.
 * @return KGUI_NET_OPEN, KGUI_NET_SECURED or KGUI_NET_ENTERPRISE.
 */
kgui_net_t kgui_wifi_net_of_auth(uint8_t auth);

/**
 * @brief What a network's row says under its name.
 *
 * What the network is, or that it is heard weakly (kgui_wifi_weak()): the
 * disc says the rest, blue for the one in use and a lock for one that asks for
 * a password. Each answer fits one line of the row.
 *
 * @param net  What the network is.
 * @param weak It is heard weakly; a saved one nobody hears has no strength and
 *             ignores it, and so does one the board cannot join.
 * @return The words, or NULL when the disc says it all.
 */
const char *kgui_wifi_net_words(kgui_net_t net, bool weak);

/**
 * @brief Why a join failed, in the hint's words.
 *
 * A handshake that timed out is a wrong password or a signal that went during
 * it, and the stack gives one reason for both. How the network was heard when
 * it was chosen decides: weaker than KGUI_WIFI_WEAK_DBM it is the signal,
 * otherwise the password. Each answer fits one line of the hint.
 *
 * @param fail kdrv_wifi_fail_t, as WifiStateEvt carries it.
 * @param rssi How the network was heard when it was chosen, dBm, or
 *             KGUI_WIFI_RSSI_NONE.
 * @return "Wrong password", "Weak signal", "Network not found", or "Couldn't connect".
 */
const char *kgui_wifi_fail_words(uint8_t fail, int8_t rssi);

/**
 * @brief Whether a failed join is the password's doing.
 *
 * True for the failures kgui_wifi_fail_words() words as "Wrong password": the
 * ones a new password can mend.
 *
 * @param fail kdrv_wifi_fail_t, as WifiStateEvt carries it.
 * @param rssi How the network was heard when it was chosen, dBm, or
 *             KGUI_WIFI_RSSI_NONE.
 * @return true when the password is what failed.
 */
bool kgui_wifi_fail_is_password(uint8_t fail, int8_t rssi);

/** @brief What a state of the radio says about a join that was asked for
 *         (kgui_wifi_join_read()). */
typedef enum {
    KGUI_JOIN_OUT = 0,   /**< Nothing yet: the join is still out, or the state is another network's. */
    KGUI_JOIN_MADE,      /**< The network gave an address.                                          */
    KGUI_JOIN_TURNED,    /**< The network turned the board away; the state's `fail` says why.       */
    KGUI_JOIN_NOTHING    /**< It ended on no network: a timeout, or a request the radio did not take. */
} kgui_join_t;

/**
 * @brief What a state of the radio says about a join that was asked for.
 *
 * The answer to a join is the first state AO_Radio publishes once the join is
 * no longer out. An address on the network asked for is the join, and an
 * address on any other says nothing about it: the board was on that one
 * before. A state published while the join is out - a refresh of the
 * strength, a round's end - is not its answer. Off a network the radio names
 * none, so a network that turned the board away is known by the state alone.
 *
 * @param asked   The network the join was asked for.
 * @param state   kdrv_wifi_state_t, as WifiStateEvt carries it.
 * @param ssid    The network the state is about, as WifiStateEvt carries it.
 * @param joining The join has yet to end (WifiStateEvt.joining).
 * @return What the state says about the join.
 */
kgui_join_t kgui_wifi_join_read(const char *asked, uint8_t state, const char *ssid,
                                bool joining);

/**
 * @brief Whether the Kode channel's wait means the network reaches nothing.
 *
 * The channel's join is a request to Kode over HTTPS. When it ends with no
 * answer at all - nothing came back, or the broker cannot be reached - while
 * the network gave an address, the network goes nowhere: a sign-in page of a
 * hotel, a router with no line. So it does when whoever answered does not hold
 * Kode's certificate: the sign-in page answers in its place. A refusal, a busy
 * radio or a full memory is not that. It is one probe of one place, so an outage of Kode's own reads the
 * same; there is no other probe to tell the two apart.
 *
 * @param why The channel's word for its wait, as ChannelStateEvt carries it.
 * @return true for a wait that says the network goes nowhere.
 */
bool kgui_wifi_goes_nowhere(const char *why);

/** @brief When the Wi-Fi page asks for its next sweep (kgui_wifi_scan_next()). */
typedef enum {
    KGUI_SCAN_NEXT_CYCLE = 0,  /**< At the page's own period.                */
    KGUI_SCAN_NEXT_SOON        /**< Soon: the last question taught nothing.  */
} kgui_scan_next_t;

/**
 * @brief When the Wi-Fi page asks for its next sweep, from how the last one ended.
 *
 * A sweep that reached its end is followed at the page's period. So is one
 * somebody else's newer Wi-Fi request ended early - a scan, a join, Wi-Fi
 * switched: whoever ended it has the radio, and a sweep asked for at once
 * would end theirs in turn. A refusal or a failure taught nothing and took
 * nobody's place, so the page asks again soon. So it does after a sweep the
 * page's own join ended: the list is wanted back once the join is made, and
 * a sweep waits for a join instead of ending it.
 *
 * @param ok       The sweep reached its end (WifiScanEndEvt.ok).
 * @param cut      It was ended early for a newer request (WifiScanEndEvt.cut).
 * @param own_join The page asked for a join while the sweep was out.
 * @return KGUI_SCAN_NEXT_CYCLE or KGUI_SCAN_NEXT_SOON.
 */
kgui_scan_next_t kgui_wifi_scan_next(bool ok, bool cut, bool own_join);

/**
 * @brief Whether the Kode online row's switch is drawn on.
 *
 * It is the person's switch and not the channel's luck: on through every try,
 * wait and refusal, and off only when somebody turned it off. A press asks for
 * the other side of it.
 *
 * @param state chan_state_t, as ChannelStateEvt carries it.
 * @return true for every state but off; one this build does not know is on.
 */
bool kgui_wifi_chan_on(uint8_t state);

/**
 * @brief What the Kode online row says about the channel.
 *
 * One word for every try and every wait between tries. No identity and a
 * refusal read the same: whatever the reason, Kode support is who can mend it.
 *
 * @param state   chan_state_t, as ChannelStateEvt carries it.
 * @param nowhere The network reaches nothing (kgui_wifi_goes_nowhere()).
 * @return "Connected", "Connecting", "Not connected", "Get support" or "Off".
 */
const char *kgui_wifi_chan_words(uint8_t state, bool nowhere);

/** @brief Room for a network's name with its middle cut, terminator included:
 *         a whole name and the three dots. */
#define KGUI_WIFI_CUT_BYTES  36U

/**
 * @brief How wide a text is.
 *
 * @param text The text.
 * @param ctx  What the caller of kgui_wifi_name_cut() handed over: its font.
 * @return Its width, in pixels.
 */
typedef int32_t (*kgui_wifi_px_t)(const char *text, const void *ctx);

/**
 * @brief A network's name cut in the middle, so it fits and still shows its end.
 *
 * Two networks of one house differ in how they end, so the dots take the
 * middle. No character is split.
 *
 * @param out  Where the name goes, whole when it fits.
 * @param cap  Its size, KGUI_WIFI_CUT_BYTES for a network's name.
 * @param name The name.
 * @param room How wide it may be, in pixels.
 * @param px   Measures a text.
 * @param ctx  Handed to @p px as it is.
 */
void kgui_wifi_name_cut(char *out, size_t cap, const char *name, int32_t room,
                        kgui_wifi_px_t px, const void *ctx);

/**
 * @brief Where a network the page did not know goes in its list.
 *
 * While the first sweep runs the list is kept strongest first. Once one has
 * ended the rows stay where they are and a new network goes last; with the
 * list full it takes the last place when it is heard better than who holds it.
 *
 * @param rssi    The strengths of the list, dBm, in its order.
 * @param n       How many it holds.
 * @param max     How many it can hold.
 * @param heard   How the new one is heard, dBm.
 * @param settled A sweep has reached its end.
 * @return Its place; @p max when it has none.
 */
uint8_t kgui_wifi_scan_place(int8_t const *rssi, uint8_t n, uint8_t max, int8_t heard,
                             bool settled);

#ifdef __cplusplus
}
#endif

#endif /* KGUI_WIFI_H */
