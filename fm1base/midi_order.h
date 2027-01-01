/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A program change and the D-50's SysEx in the order they came in (issue #112). The platform brings them two ways: a program change with the
 * other messages, read by the audio interrupt a block later (2.9 ms), a SysEx frame through a queue of its own to the main loop. So a bank
 * chosen and a dump right behind it came out the other way round, and the dump's first frame was written into the bank that was left.
 *
 * Here every D-50 frame has the time its F0 came in and every program change the time it landed (plat_ticks24's clock, fm1.toml midi_stamp),
 * and the main loop takes a program change only before the frames that came after it, and after the ones that came before it. A frame's F0 in
 * the same USB packet as the program change counts as after it (a bank chosen and a short request: the other way round is a frame of less
 * than 48 bytes and a program change sent at once). No other order is kept: notes and controllers are played as they come.
 * Test: tools/d50_host/test_order.c. */
#define ORD_FRAMES 16u                           /* the frames waiting whose time is kept (the platform's queue holds two of 256 bytes) */
#define ORD_ASKED 16u
#define ORD_IDLE 16u
typedef struct { uint32_t t; int32_t program, bank; } ord_asked_t;   /* bank: CC0's, -1 none came */
static struct {
    volatile uint32_t in;                        /* the D-50 frames that came in whole: the USB interrupt's */
    volatile uint32_t at[ORD_FRAMES];
    volatile uint32_t f0;                        /* the last SysEx's */
    uint32_t pos, d50;
    uint32_t taken;                              /* the ones the main loop was given */
    uint32_t seen, idle;
    ord_asked_t q[ORD_ASKED];                    /* the program changes: written by the audio interrupt, read under plat_lock */
    volatile uint32_t asked;
    uint32_t done;
} ord;
static void ord_byte(uint8_t b, uint32_t now)    /* every SysEx byte from USB: USB interrupt */
{
    if (b == 0xF0u) {
        ord.f0 = now;
        ord.pos = 1;
        ord.d50 = 0;
    } else if (b == 0xF7u) {
        if (ord.pos && ord.d50) {
            ord.at[ord.in % ORD_FRAMES] = ord.f0;
            ord.in++;
        }
        ord.pos = 0;
    } else if (ord.pos == 1u) {
        ord.d50 = b == 0x41u;
        ord.pos = 2;
    }
}
static void ord_program(int32_t program, int32_t bank, uint32_t t)   /* a program change that landed at t: audio interrupt, or under plat_lock */
{
    const uint32_t n = ord.asked - ord.done;
    ord_asked_t *a = &ord.q[(ord.asked - 1u) % ORD_ASKED];
    if (n && (n >= ORD_ASKED || (int32_t)(ord.f0 - a->t) < 0))   /* (no SysEx since the one before, or full: it gives way) */
        ord.asked--;
    a = &ord.q[ord.asked % ORD_ASKED];
    a->t = t;
    a->program = program;
    a->bank = bank;
    ord.asked++;
}
static int ord_next(ord_asked_t *a)              /* the program change due now, the last of several: 0 none. Main loop, under plat_lock */
{
    const uint32_t in = ord.in, n = in - ord.taken;
    const uint32_t t = ord.at[(n > ORD_FRAMES ? in - ORD_FRAMES : ord.taken) % ORD_FRAMES];   /* the oldest frame waiting, with n */
    int got = 0;
    while (ord.done != ord.asked && (!n || (int32_t)(t - ord.q[ord.done % ORD_ASKED].t) >= 0)) {
        *a = ord.q[ord.done++ % ORD_ASKED];
        got = 1;
    }
    return got;
}
static void ord_frame(void)                      /* the main loop has the oldest D-50 frame, and its program changes are made */
{
    if (ord.taken != ord.in)
        ord.taken++;
}
static void ord_pass(void)                       /* each main loop pass, which takes a frame when one waits: a frame counted here that never
                                                  * comes (too long for the platform's queue) does not hold the program changes up */
{
    if (ord.taken == ord.in || ord.taken != ord.seen) {
        ord.seen = ord.taken;
        ord.idle = 0;
    } else if (++ord.idle >= ORD_IDLE) {
        ord.taken = ord.in;
        ord.idle = 0;
    }
}
