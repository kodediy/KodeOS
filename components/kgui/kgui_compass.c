/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_compass.c
 * @brief When the compass is learnt and what is stored of it - see kgui_compass.h.
 */
#include "kgui_compass.h"

#include <math.h>
#include <string.h>

#define COMPASS_AXES       KDRV_QMC5883P_AXES
#define COMPASS_SCALE_ONE  1000   /* a scale of one, in the setting's thousandths */
#define COMPASS_ALL        100.0F /* per cent */
#define COMPASS_MOST       99.0F  /* per cent, while it is not over */

/** @brief Start the set over. */
static void compass_forget(kgui_compass_t *c)
{
    (void)memset(&c->poses, 0, sizeof(c->poses));
    c->known = false;
}

/** @brief Whether what the readings say can be the Earth's field and the Dot's own. */
static bool compass_sane(const kcompass_iron_t *iron)
{
    bool sane = (KGUI_COMPASS_EARTH_MIN_MG <= iron->radius_mg)
                && (KGUI_COMPASS_EARTH_MAX_MG >= iron->radius_mg)
                && ((KGUI_COMPASS_OFF_SHARE * iron->radius_mg) >= iron->off_mg);

    for ( uint32_t i = 0U; COMPASS_AXES > i; i++ )
    {
        sane = sane && ((float)KDRV_QMC5883P_CAL_OFFSET_MAX_MG >= fabsf(iron->centre_mg[i]));
    }
    return sane;
}

/** @brief The learning is over for now. */
static void compass_rest(kgui_compass_t *c, uint32_t now)
{
    compass_forget(c);
    c->resting = true;
    c->rest_ms = now;
    c->hand    = KGUI_COMPASS_HAND_NONE;
}

kgui_compass_ask_t kgui_compass_ask(kgui_compass_t *c, uint32_t now)
{
    kgui_compass_ask_t ask  = KGUI_COMPASS_ASK_MOVE;
    uint32_t           wait = KGUI_COMPASS_LOOK_MS;

    if ( (KGUI_COMPASS_HAND_TURNING == c->hand) && (KGUI_COMPASS_HAND_MAX_MS <= (now - c->hand_ms)) )
    {
        compass_rest(c, now);
        c->hand = KGUI_COMPASS_HAND_LATE;
    }
    if ( c->resting && (KGUI_COMPASS_REST_MS <= (now - c->rest_ms)) )
    {
        c->resting = false;
    }
    if ( c->lively && (KGUI_COMPASS_LIVELY_MS <= (now - c->moved_ms)) )
    {
        c->lively = false;
    }
    if ( KGUI_COMPASS_HAND_TURNING == c->hand )
    {
        ask  = KGUI_COMPASS_ASK_BOTH;
        wait = KGUI_COMPASS_HAND_MS;
    }
    else if ( c->resting )
    {
        ask = KGUI_COMPASS_ASK_NONE;
    }
    else if ( c->lively )
    {
        ask  = KGUI_COMPASS_ASK_BOTH;
        wait = KGUI_COMPASS_READ_MS;
    }
    else
    {
        /* Nobody moves it: a look now and then. */
    }
    if ( c->asked && (wait > (now - c->asked_ms)) )
    {
        ask = KGUI_COMPASS_ASK_NONE;
    }
    if ( KGUI_COMPASS_ASK_NONE != ask )
    {
        c->asked    = true;
        c->asked_ms = now;
    }
    return ask;
}

void kgui_compass_felt(kgui_compass_t *c, const int32_t accel_mg[KDRV_QMC5883P_AXES], uint32_t now)
{
    bool moved = false;

    for ( uint32_t i = 0U; COMPASS_AXES > i; i++ )
    {
        const int32_t by = accel_mg[i] - c->was_mg[i];

        moved = moved || (KGUI_COMPASS_MOVED_MG <= by) || (-KGUI_COMPASS_MOVED_MG >= by);
        c->was_mg[i] = accel_mg[i];
    }
    if ( c->had && moved )
    {
        c->lively   = true;
        c->moved_ms = now;
    }
    c->had = true;
}

bool kgui_compass_field(kgui_compass_t *c, const int32_t field_mg[KDRV_QMC5883P_AXES], uint32_t now)
{
    bool worth = false;

    if ( c->had && !c->resting )
    {
        float doubt = KGUI_COMPASS_DOUBT_MG;

        if ( (0U < c->poses.n) && (KGUI_COMPASS_PLACE_MS <= (now - c->place_ms)) )
        {
            compass_forget(c);
        }
        if ( 0U == c->poses.n )
        {
            c->place_ms = now;
        }
        if ( kcompass_poses_add(&c->poses, field_mg, c->was_mg) )
        {
            c->known = kcompass_iron_fit(&c->poses, &c->iron) && compass_sane(&c->iron);
            worth    = c->known;
        }
        if ( KGUI_COMPASS_HAND_TURNING == c->hand )
        {
            doubt = KGUI_COMPASS_DOUBT_HAND_MG;
            worth = worth && (KGUI_COMPASS_HAND_POSES <= c->poses.n);
        }
        worth = worth && (doubt >= c->iron.doubt_mg);
    }
    return worth;
}

bool kgui_compass_settle(kgui_compass_t *c, uint32_t now, bool has, kdrv_qmc5883p_cal_t *stored)
{
    bool store = false;

    if ( c->known )
    {
        float share = 1.0F;
        float least = KGUI_COMPASS_CHANGE_DOUBTS * c->iron.doubt_mg;

        if ( KGUI_COMPASS_CHANGE_MG > least )
        {
            least = KGUI_COMPASS_CHANGE_MG;
        }
        store = (!has) || (KGUI_COMPASS_HAND_TURNING == c->hand);
        if ( store )
        {
            for ( uint32_t i = 0U; COMPASS_AXES > i; i++ )
            {
                stored->offset_mg[i]   = 0;
                stored->scale_milli[i] = COMPASS_SCALE_ONE;
            }
        }
        else
        {
            float gap = 0.0F;

            for ( uint32_t i = 0U; COMPASS_AXES > i; i++ )
            {
                const float d = c->iron.centre_mg[i] - (float)stored->offset_mg[i];

                gap += d * d;
            }
            store = (least <= sqrtf(gap));
            share = KGUI_COMPASS_SHARE;
        }
        for ( uint32_t i = 0U; store && (COMPASS_AXES > i); i++ )
        {
            const float was = (float)stored->offset_mg[i];

            stored->offset_mg[i] = (int32_t)lrintf(was + (share * (c->iron.centre_mg[i] - was)));
        }
        if ( store || (KGUI_COMPASS_DOUBT_HAND_MG >= c->iron.doubt_mg) )
        {
            compass_rest(c, now);
        }
    }
    return store;
}

void kgui_compass_hand(kgui_compass_t *c, uint32_t now, bool on)
{
    compass_forget(c);
    c->resting = false;
    c->hand    = KGUI_COMPASS_HAND_NONE;
    if ( on )
    {
        c->hand    = KGUI_COMPASS_HAND_TURNING;
        c->hand_ms = now;
        c->asked   = false;
    }
}

uint8_t kgui_compass_hand_percent(const kgui_compass_t *c)
{
    const float turned = ((float)c->poses.n * COMPASS_ALL) / (float)KGUI_COMPASS_HAND_POSES;
    float       done   = 0.0F;

    if ( c->known )
    {
        done = (KGUI_COMPASS_DOUBT_HAND_MG * COMPASS_ALL) / c->iron.doubt_mg;
    }
    if ( turned < done )
    {
        done = turned;
    }
    if ( COMPASS_MOST < done )
    {
        done = COMPASS_MOST;
    }
    return (uint8_t)done;
}
