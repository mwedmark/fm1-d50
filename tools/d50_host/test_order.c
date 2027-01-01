/* SPDX-License-Identifier: GPL-3.0-or-later */
/* fm1base/midi_order.h (issue #112): a program change and the D-50's SysEx in the order they came in, however late the audio interrupt reads
 * the one and the main loop takes the other. Random streams go through a model of the platform: the USB interrupt takes a packet of 16 events
 * each 0.5 ms and leaves it while two frames wait, the audio interrupt reads the program changes each 2.9 ms, the main loop's pass takes one
 * frame and is at times as long as a save. cc -O2 -o test_order tools/d50_host/test_order.c && ./test_order */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../fm1base/midi_order.h"
static uint32_t rnd_s = 1;
static uint32_t rnd(uint32_t n) { rnd_s = rnd_s * 1664525u + 1013904223u; return (rnd_s >> 8) % n; }
typedef struct { int pc; uint32_t id, events, wait; } msg_t;   /* wait: polls before it is sent */
#define MSGS 400u
static msg_t m[MSGS];
static int run(uint32_t seed, int lost)          /* the messages out of order, or never taken (lost: with a frame now and then that is) */
{
    static uint32_t got[MSGS];
    static struct { uint32_t t, id; } ring[64];
    static uint32_t fq[4];
    uint32_t now, i, n = 0, at = 0, ev = 0, rw = 0, rr = 0, fw = 0, fr = 0, audio = 0, bad = 0, stall, hold = 0, last = 0;
    memset(&ord, 0, sizeof ord);
    rnd_s = seed;
    now = 0xFFFFFFFFu - rnd(4000000u);           /* (the clock wraps within some) */
    for (i = 0; i < MSGS; i++) {
        m[i].pc = rnd(3) == 0;
        m[i].id = i;
        m[i].events = m[i].pc ? 1u : rnd(4) ? 88u : 17u + rnd(60);
        m[i].wait = rnd(3) ? 0u : rnd(12);
    }
    hold = m[0].wait;
    stall = 0;
    for (i = 0; i < 400000u && (at < MSGS || fr != fw || rr != rw || ord.done != ord.asked); i++) {
        uint32_t k;
        now += 12000u;                           /* 0.5 ms */
        if (hold)
            hold--;
        else if (fw - fr < 2u)
            for (k = 0; k < 16u && at < MSGS && !hold; k++) {   /* a packet */
                if (m[at].pc) {
                    ring[rw % 64u].t = now;
                    ring[rw++ % 64u].id = at;
                    ev = 1;
                } else {
                    if (!ev) {
                        ord_byte(0xF0u, now + k);
                        ord_byte(0x41u, now + k);
                    }
                    if (++ev == m[at].events) {
                        ord_byte(0xF7u, now + k);
                        if (!lost || rnd(40)) {
                            if (fw - fr >= 4u)
                                return -1;
                            fq[fw++ % 4u] = at;
                        } else {
                            got[n++] = at;       /* (too long for the platform: never there) */
                        }
                    }
                }
                if (ev == m[at].events) {
                    ev = 0;
                    if (++at < MSGS)
                        hold = m[at].wait;
                }
            }
        if (++audio % 6u == 0u)
            while (rr != rw) {
                ord_program((int32_t)ring[rr % 64u].id, -1, ring[rr % 64u].t);
                rr++;
            }
        if (stall) {
            stall--;
            continue;
        }
        for (k = 0; k < 1u + rnd(3); k++) {      /* the main loop's passes */
            ord_asked_t a;
            if (fr != fw) {
                while (rr != rw) {
                    ord_program((int32_t)ring[rr % 64u].id, -1, ring[rr % 64u].t);
                    rr++;
                }
                if (ord_next(&a))
                    got[n++] = (uint32_t)a.program;
                ord_frame();
                got[n++] = fq[fr++ % 4u];
            }
            ord_pass();
            if (ord_next(&a))
                got[n++] = (uint32_t)a.program;
        }
        if (!rnd(200))
            stall = rnd(2000);
    }
    if (i >= 400000u)
        return -1;                               /* (something waits for good) */
    for (i = 0; i < n; i++) {                    /* rising: nothing overtook anything (of program changes in a row the last alone is made) */
        if (i && got[i] < last)
            bad++;
        last = got[i] > last ? got[i] : last;
    }
    for (i = 0; i < MSGS; i++) {                 /* each frame, and each program change with a frame behind it, there */
        uint32_t k;
        if (m[i].pc && (i + 1u == MSGS || m[i + 1u].pc))
            continue;
        for (k = 0; k < n && got[k] != i; k++)
            ;
        bad += k == n;
    }
    return (int)bad;
}
int main(void)
{
    uint32_t s, k, fail = 0;
    for (k = 0; k < 2u; k++) {
        uint32_t wrong = 0;
        for (s = 1; s <= 1000u; s++) {
            const int r = run(s * 7919u, (int)k);
            wrong += k ? r < 0 : r != 0;
        }
        printf("%s: %s, 1000 streams of %u messages: %u wrong\n", wrong ? "  FAIL" : "  ok",
               k ? "with frames the platform drops: no program change is held up for good" : "every message in its order", MSGS, wrong);
        fail += wrong != 0;
    }
    return fail != 0;
}
