/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_fault.c
 * @brief The fault notice (kgui_fault.h).
 */
#include "kgui_fault.h"

#include <stddef.h>

#include "kgui_syscard.h"

/**
 * @brief Whether a class is one a record holds.
 * @param cls A kgui_fault_class_t.
 * @return true for CRASHED and HUNG.
 */
static bool fault_class_ok(uint8_t cls)
{
    return ((uint8_t)KGUI_FAULT_CRASHED == cls) || ((uint8_t)KGUI_FAULT_HUNG == cls);
}

uint8_t kgui_fault_pack(kgui_fault_rec_t r)
{
    uint8_t byte = 0U;

    if ( fault_class_ok(r.cls) )
    {
        byte = r.cls;
        if ( r.dump )
        {
            byte = (uint8_t)(byte | (uint8_t)KGUI_FAULT_DUMP_BIT);
        }
    }
    return byte;
}

bool kgui_fault_unpack(uint8_t byte, kgui_fault_rec_t *out)
{
    uint8_t const known = (uint8_t)(KGUI_FAULT_CLASS_MASK | KGUI_FAULT_DUMP_BIT);
    uint8_t const cls   = (uint8_t)(byte & (uint8_t)KGUI_FAULT_CLASS_MASK);
    bool const    ok    = (NULL != out) && (0U == (byte & (uint8_t)(~known)))
                          && fault_class_ok(cls);

    if ( ok )
    {
        out->cls  = cls;
        out->dump = (0U != (byte & (uint8_t)KGUI_FAULT_DUMP_BIT));
    }
    return ok;
}

const char *kgui_fault_words(uint8_t cls)
{
    const char *words = "";

    if ( (uint8_t)KGUI_FAULT_CRASHED == cls )
    {
        words = KGUI_STOPPED_CRASHED;
    }
    else if ( (uint8_t)KGUI_FAULT_HUNG == cls )
    {
        words = KGUI_STOPPED_HUNG;
    }
    else
    {
        /* No fault: no words. */
    }
    return words;
}

kgui_fault_verdict_t kgui_fault_verdict(const kgui_fault_net_t *n)
{
    kgui_fault_verdict_t verdict = KGUI_FAULT_RISE_OK;

    if ( (NULL == n) || (!n->offered) || (!n->dump) || (!n->built) || (!n->wifi_on) )
    {
        /* No offer, nothing to send, or no way to send it: OK alone, at once. */
    }
    else if ( (uint8_t)KGUI_FAULT_CHAN_UP == n->chan )
    {
        if ( n->link )
        {
            verdict = KGUI_FAULT_RISE_SEND;
        }
    }
    else if ( ((uint8_t)KGUI_FAULT_CHAN_COMING == n->chan)
              && ((uint32_t)KGUI_FAULT_NET_WAIT_MS > n->waited_ms) )
    {
        verdict = KGUI_FAULT_WAIT;
    }
    else
    {
        /* A channel that will not come, or the wait spent: OK alone. */
    }
    return verdict;
}

#if CONFIG_KODEOS_DUMP_HTTP
void kgui_fault_net_unheard(kgui_fault_net_t *n, bool wifi_heard, bool chan_heard)
{
    if ( NULL != n )
    {
        if ( !wifi_heard )
        {
            n->wifi_on = true;
        }
        if ( !chan_heard )
        {
            n->chan = (uint8_t)KGUI_FAULT_CHAN_COMING;
        }
    }
}
#endif

void kgui_fault_begin(kgui_fault_t *f, bool kept, uint8_t kept_byte,
                      kgui_fault_rec_t boot, uint32_t now_ms)
{
    if ( NULL != f )
    {
        kgui_fault_rec_t const none = { (uint8_t)KGUI_FAULT_NONE, false };
        kgui_fault_rec_t       held = none;

        f->rec    = none;
        f->owed   = false;
        f->store  = false;
        f->due    = false;
        f->due_ms = 0U;
        if ( fault_class_ok(boot.cls) )
        {
            f->rec   = boot;
            f->owed  = true;
            f->store = true;
        }
        else if ( kept && kgui_fault_unpack(kept_byte, &held) )
        {
            f->rec  = held;
            f->owed = true;
        }
        else
        {
            /* Nothing owed. */
        }
        if ( f->owed )
        {
            f->due    = true;
            f->due_ms = now_ms;
        }
    }
}

void kgui_fault_taken_down(kgui_fault_t *f)
{
    if ( NULL != f )
    {
        f->due = false;
    }
}

void kgui_fault_input(kgui_fault_t *f, uint32_t now_ms)
{
    if ( (NULL != f) && f->owed && (!f->due) )
    {
        f->due    = true;
        f->due_ms = now_ms;
    }
}

void kgui_fault_answered(kgui_fault_t *f)
{
    if ( NULL != f )
    {
        f->owed  = false;
        f->due   = false;
        f->store = false;
    }
}

bool kgui_fault_yields(uint8_t face)
{
    return ((uint8_t)KGUI_FAULT_FACE_NOTICE == face) || ((uint8_t)KGUI_FAULT_FACE_SENT == face)
           || ((uint8_t)KGUI_FAULT_FACE_FAILED == face) || ((uint8_t)KGUI_FAULT_FACE_ENDED == face);
}

#if CONFIG_KODEOS_DUMP_HTTP
const char *kgui_fault_send_words(uint8_t result)
{
    const char *words = KGUI_FAULT_WHY_NO_ANSWER;

    switch ( result )
    {
        case (uint8_t)KGUI_FAULT_SEND_OK: {
            words = KGUI_FAULT_SENT;
            break;
        }
        case (uint8_t)KGUI_FAULT_SEND_REFUSED: {
            words = KGUI_FAULT_WHY_REFUSED;
            break;
        }
        case (uint8_t)KGUI_FAULT_SEND_BUSY: {
            words = KGUI_CARD_BUSY;
            break;
        }
        case (uint8_t)KGUI_FAULT_SEND_CHANNEL: {
            words = KGUI_FAULT_WHY_CHANNEL;
            break;
        }
        case (uint8_t)KGUI_FAULT_SEND_NONE: {
            words = KGUI_FAULT_WHY_NONE;
            break;
        }
        default: {
            /* No answer, or an end this build does not know. */
            break;
        }
    }
    return words;
}

/**
 * @brief Whether sending the report again can end another way.
 * @param result A kgui_fault_send_t.
 * @return false when the service refused it or there is none to send.
 */
static bool fault_send_again(uint8_t result)
{
    return ((uint8_t)KGUI_FAULT_SEND_REFUSED != result) && ((uint8_t)KGUI_FAULT_SEND_NONE != result);
}

const char *kgui_fault_send_line(uint8_t result)
{
    const char *line = KGUI_WHY_NETWORK;

    if ( !fault_send_again(result) )
    {
        line = NULL;
    }
    else if ( (uint8_t)KGUI_FAULT_SEND_BUSY == result )
    {
        line = KGUI_WHY_BUSY;
    }
    else
    {
        /* No channel, or no answer. */
    }
    return line;
}

bool kgui_fault_on_answer(uint8_t *face, bool card_up, uint8_t result)
{
    bool const taken = (NULL != face) && card_up && ((uint8_t)KGUI_FAULT_FACE_SENDING == *face);

    if ( taken )
    {
        if ( (uint8_t)KGUI_FAULT_SEND_OK == result )
        {
            *face = (uint8_t)KGUI_FAULT_FACE_SENT;
        }
        else if ( !fault_send_again(result) )
        {
            *face = (uint8_t)KGUI_FAULT_FACE_ENDED;
        }
        else
        {
            *face = (uint8_t)KGUI_FAULT_FACE_FAILED;
        }
    }
    return taken;
}

kgui_fault_step_t kgui_fault_face_step(uint8_t face, uint32_t since_ms)
{
    kgui_fault_step_t step = KGUI_FAULT_STEP_STAY;

    if ( ((uint8_t)KGUI_FAULT_FACE_SENDING == face) && ((uint32_t)KGUI_FAULT_SEND_GUARD_MS <= since_ms) )
    {
        step = KGUI_FAULT_STEP_FAIL;
    }
    else if ( ((uint8_t)KGUI_FAULT_FACE_SENT == face) && ((uint32_t)KGUI_FAULT_SENT_MS <= since_ms) )
    {
        step = KGUI_FAULT_STEP_CLOSE;
    }
    else
    {
        /* The notice and the failure wait for a person; the rest wait on. */
    }
    return step;
}

/**
 * @brief The answer pill's press: what it asks for, or the refusal when a
 *        remote line made it.
 * @param asks   What the pill asks for: send or retry.
 * @param remote A remote line made the press.
 * @return @p asks, or KGUI_FAULT_DO_REFUSED.
 */
static kgui_fault_do_t fault_send_press(kgui_fault_do_t asks, bool remote)
{
    kgui_fault_do_t act = asks;

    if ( remote )
    {
        act = KGUI_FAULT_DO_REFUSED;
    }
    return act;
}

kgui_fault_do_t kgui_fault_press(uint8_t face, bool offer, uint8_t pill, bool remote)
{
    kgui_fault_do_t act = KGUI_FAULT_DO_NOTHING;

    if ( (uint8_t)KGUI_FAULT_FACE_SENT == face )
    {
        if ( (uint8_t)KGUI_FAULT_PILL_NONE >= pill )
        {
            act = KGUI_FAULT_DO_CLOSE;
        }
    }
    else if ( (uint8_t)KGUI_FAULT_FACE_NOTICE == face )
    {
        if ( (uint8_t)KGUI_FAULT_PILL_ANSWER == pill )
        {
            if ( offer )
            {
                act = fault_send_press(KGUI_FAULT_DO_SEND, remote);
            }
            else
            {
                act = KGUI_FAULT_DO_ANSWER;
            }
        }
        else if ( ((uint8_t)KGUI_FAULT_PILL_LEFT == pill) && offer )
        {
            act = KGUI_FAULT_DO_ANSWER;
        }
        else
        {
            /* Off the pills, or a left pill that does not stand. */
        }
    }
    else if ( (uint8_t)KGUI_FAULT_FACE_FAILED == face )
    {
        if ( (uint8_t)KGUI_FAULT_PILL_ANSWER == pill )
        {
            act = fault_send_press(KGUI_FAULT_DO_RETRY, remote);
        }
        else if ( (uint8_t)KGUI_FAULT_PILL_LEFT == pill )
        {
            act = KGUI_FAULT_DO_CLOSE;
        }
        else
        {
            /* Off the pills. */
        }
    }
    else if ( ((uint8_t)KGUI_FAULT_FACE_SENDING == face) || ((uint8_t)KGUI_FAULT_FACE_ENDED == face) )
    {
        /* One pill: Close while the report goes, OK when it cannot go. */
        if ( (uint8_t)KGUI_FAULT_PILL_ANSWER == pill )
        {
            act = KGUI_FAULT_DO_CLOSE;
        }
    }
    else
    {
        /* No face: no pill stands. */
    }
    return act;
}

kgui_fault_do_t kgui_fault_pad(uint8_t face, bool remote)
{
    kgui_fault_do_t act = KGUI_FAULT_DO_NOTHING;

    if ( (uint8_t)KGUI_FAULT_FACE_SENT == face )
    {
        act = KGUI_FAULT_DO_CLOSE;
    }
    else if ( ((uint8_t)KGUI_FAULT_FACE_NOTICE == face) || ((uint8_t)KGUI_FAULT_FACE_FAILED == face) )
    {
        if ( remote )
        {
            act = KGUI_FAULT_DO_STILL;
        }
        else
        {
            act = KGUI_FAULT_DO_FOCUS;
        }
    }
    else
    {
        /* One pill, or no face: the pad has nothing to move. */
    }
    return act;
}

const char *kgui_fault_pill_word(uint8_t face, bool offer, uint8_t pill)
{
    const char *word = NULL;

    if ( (uint8_t)KGUI_FAULT_FACE_NOTICE == face )
    {
        if ( (uint8_t)KGUI_FAULT_PILL_ANSWER == pill )
        {
            if ( offer )
            {
                word = KGUI_FAULT_REPORT_SEND;
            }
            else
            {
                word = KGUI_CARD_OK;
            }
        }
        else if ( ((uint8_t)KGUI_FAULT_PILL_LEFT == pill) && offer )
        {
            word = KGUI_CARD_CLOSE;
        }
        else
        {
            /* Off the pills, or a left pill that does not stand. */
        }
    }
    else if ( (uint8_t)KGUI_FAULT_FACE_FAILED == face )
    {
        if ( (uint8_t)KGUI_FAULT_PILL_ANSWER == pill )
        {
            word = KGUI_CARD_RETRY;
        }
        else if ( (uint8_t)KGUI_FAULT_PILL_LEFT == pill )
        {
            word = KGUI_CARD_CLOSE;
        }
        else
        {
            /* Off the pills. */
        }
    }
    else if ( ((uint8_t)KGUI_FAULT_FACE_SENDING == face) && ((uint8_t)KGUI_FAULT_PILL_ANSWER == pill) )
    {
        word = KGUI_CARD_CLOSE;
    }
    else if ( ((uint8_t)KGUI_FAULT_FACE_ENDED == face) && ((uint8_t)KGUI_FAULT_PILL_ANSWER == pill) )
    {
        word = KGUI_CARD_OK;
    }
    else
    {
        /* Sent, or off the pill: none stands there. */
    }
    return word;
}
#endif
