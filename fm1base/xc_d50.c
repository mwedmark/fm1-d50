/* SPDX-License-Identifier: GPL-3.0-or-later */
/* XCHORD in the D-50: FM1-xchord (xchord/, its core and app, GPL-3.0-only: the firmware as a whole is GPL-3.0) as a mode of the
 * D-50 firmware. Included by app.c, after the platform and the rest of the app (gfx.c's canvas, set, tx, midi_msg in scope).
 *
 *   REC          XCHORD on / off. On, the keys, the buttons and the knobs are xchord's own (README.md, XCHORD), and the screen its
 *                pages; off, the FM-1 plays the D-50 as before (XCHORD's notes end, its sequencer stops)
 *   the notes    xchord's MIDI (its channel, CH on EDIT / GLO) plays the D-50 as MIDI in does (app.c midi_msg: the basic channel,
 *                omni, Separate's Upper and Lower channels, mono), and goes out over USB as xchord sends it
 *   the tempo    the CLOCK page's: SOURCE INT is xchord's INT sync at BPM, EXT its EXT sync (MIDI clock, Start, Stop). A change on
 *                xchord's SOUND page (SYNC, BPM) is the CLOCK page's too
 *   SAVE         xchord's (its preset slot), then the settings object: the D-50's record with xchord's state after it (app.c srec)
 *   timing       the sequencer and the strum run in the audio interrupt (app_render, once a block: 2.9 ms), the MIDI clock
 *                as it comes in (midi_in); the main loop's calls hold them off while they change the voices (xc_app_t.busy)
 * The preview sound (xc_synth) is not built: xchord/xc_synth.h is a stub, the SOUND page's SOUND item does nothing here. */

#include "xchord/xchord.c"
#include "xchord/xc_app.c"

static xc_app_t xa PLAT_POOL;
static uint8_t xc_ready;                         /* xa set up (from the settings object's XCHORD state, or new) */
static uint8_t xc_ctx;                           /* 1: in the audio interrupt, or the main loop under plat_lock */
static uint8_t xc_saving;                        /* SAVE pressed: p_save writes the settings object */
static uint8_t xc_full;                          /* the next frame draws the whole screen */
static uint8_t f_sync = 0xFFu, f_bpm;            /* the sync and tempo xchord had after the last follow (0xFF: none yet) */
static uint8_t rt_q[16];                         /* MIDI real-time bytes for xchord (the interrupt's own) */
static uint8_t rt_w, rt_r;

static void p_cv_begin(int32_t w, int32_t h, uint16_t bg) { cv_begin((uint32_t)w, (uint32_t)h, bg); }
static void p_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x, y, w, h, c); }
static void p_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t c) { cv_text(x, y, big ? &FONT_L : &FONT_S, s, c); }
static int32_t p_text_w(uint32_t big, const char *s) { return (int32_t)text_w(big ? &FONT_L : &FONT_S, s); }
static void p_cv_blit(int32_t x, int32_t y) { cv_blit((uint32_t)x, (uint32_t)y); }

/* xchord's lights (XL_*): lit bright, the glow dim, the in-scale keys at the third level (plat_lights_mid; light 1: the glow's) */
static uint32_t xb_of(uint32_t b) { return b < B_OCTDN ? b + 2u : b - B_OCTDN; }   /* B_* -> XB_* */
static void p_leds(const uint8_t *keys, const uint8_t *buttons, uint32_t light)
{
    uint32_t i, lb = 0, lk = 0, db = 0, dk = 0, mb = 0, mk = 0;
    for (i = 0; i < NB; i++) {
        const uint32_t v = buttons[xb_of(i)], bit = i == B_PLAY ? LED_PLAY_GREEN : 1u << i;
        if (v == XL_LIT)
            lb |= bit;
        else if (v == XL_GLOW || (v == XL_SCALE && light <= 1u))
            db |= bit;
        else if (v == XL_SCALE)
            mb |= bit;
    }
    for (i = 0; i < NKEYS; i++) {
        const uint32_t v = keys[i], bit = 1u << i;
        if (v == XL_LIT)
            lk |= bit;
        else if (v == XL_GLOW || (v == XL_SCALE && light <= 1u))
            dk |= bit;
        else if (v == XL_SCALE)
            mk |= bit;
    }
    plat_lights(lb, lk, db, dk, 1);
    plat_lights_mid(mb, mk);
}

/* xchord's MIDI: out over USB as it sends it, and into the D-50 as MIDI in (midi_msg) */
static void p_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    tx(st, d1, d2);
    if (xc_ctx) {
        midi_msg(st, d1, d2);
    } else {
        const uint32_t f = plat_lock();
        midi_msg(st, d1, d2);
        plat_unlock(f);
    }
}

/* xchord's saves: into srec.x (RAM); the settings object only with SAVE (as the D-50's own settings: only SAVE saves). Its autosave
 * (2 s after a change) keeps them for the next SAVE and lights SAVE out of the mode */
static int p_save(const void *p, uint32_t n)
{
    if (n != sizeof srec.x.s)
        return -1;
    __builtin_memcpy(&srec.x.s, p, n);
    srec.x.magic = XREC_MAGIC;
    srec.x.s_n = (uint16_t)sizeof srec.x.s;
    srec.x.store_n = (uint16_t)XC_STORE_SIZE;
    if (xc_saving) {                             /* (save_now: the slots came first) */
        if (settings_save() != 0)
            return -1;
        set_dirty = 0;
        return 0;
    }
    set_dirty = 1;
    return 0;
}
static int p_save_presets(const void *p, uint32_t n)
{
    if (n != XC_STORE_SIZE)
        return -1;
    __builtin_memcpy(srec.x.store, p, n);
    set_dirty = 1;
    return 0;
}

static const xc_plat_t XC_PLAT = {p_cv_begin, p_cv_rect, p_cv_text, p_text_w, p_cv_blit, p_leds, p_midi, p_save,
                                  p_save_presets, 0, 0, "XCHORD", 1, 1};   /* (isr_poll: xc_isr; a band a frame) */

static void xc_start(void)                       /* the first time on: xchord from the settings object's state */
{
    const uint32_t now = plat_ms();
    if (srec.x.magic == XREC_MAGIC)
        xc_app_init(&xa, &XC_PLAT, &srec.x.s, sizeof srec.x.s, srec.x.store, XC_STORE_SIZE, now);
    else
        xc_app_init(&xa, &XC_PLAT, 0, 0, 0, 0, now);
    xc_seed(&xa.x, now * 2654435761u ^ plat_ticks24());
    __builtin_memcpy(&srec.x.s, &xa.x.s, sizeof srec.x.s);   /* (the state SAVE keeps, whole from now on) */
    xc_store_pack(&xa.x, xa.pre, srec.x.store);
    srec.x.magic = XREC_MAGIC;
    srec.x.s_n = (uint16_t)sizeof srec.x.s;
    srec.x.store_n = (uint16_t)XC_STORE_SIZE;
    f_sync = 0xFFu;
    xc_ready = 1;
}

static void xc_leave(void)
{
    const uint32_t f = plat_lock();
    xc_ctx = 1;
    xc_app_release(&xa);                         /* (every note off, the sequencer stopped) */
    xc_ctx = 0;
    xc_on = 0;
    plat_unlock(f);
    plat_lights_mid(0, 0);
    lcd_fill(0, 0, 240, 240, UI_BG);
    ui.redraw = 1;
    app_say("XCHORD", "OFF");
}

static void xc_restored(void)                    /* a restore: off, and xchord again from the restored object when it comes back */
{
    if (xc_on)
        xc_leave();
    xc_ready = 0;
}

/* the audio interrupt: a real-time byte (midi_in), the sequencer and the strum (app_render) */
static void xc_rt(uint32_t st)
{
    if ((uint8_t)(rt_w - rt_r) < sizeof rt_q)
        rt_q[rt_w++ % sizeof rt_q] = (uint8_t)st;
}
static void xc_isr(void)
{
    const uint32_t now = plat_ms();
    if (!xc_ready)
        return;
    xc_ctx = 1;
    while (rt_r != rt_w && xc_app_isr_clock(&xa, rt_q[rt_r % sizeof rt_q], now))
        rt_r++;                                  /* (busy: the rest next block) */
    xc_app_isr(&xa, now);
    xc_ctx = 0;
}

/* the CLOCK page and xchord's sync and tempo kept the same: a change on xchord's page goes to the CLOCK page, else the CLOCK page's
 * values go to xchord (EXT: its EXT sync, which follows MIDI Start / Stop and the clock) */
static void xc_follow(void)
{
    xc_t *x = &xa.x;
    uint32_t sync = (set.clock & CLOCK_EXT) ? XC_SYNC_EXT : XC_SYNC_INT, bpm = (uint32_t)(120 + set.bpm_off);
    if (f_sync != 0xFFu) {
        if (x->s.sync != f_sync) {
            sync = x->s.sync;
            set.clock = (uint8_t)(sync == XC_SYNC_EXT ? set.clock | CLOCK_EXT : set.clock & ~CLOCK_EXT);
            set_dirty = 1;
        }
        if (x->s.bpm != f_bpm) {
            bpm = x->s.bpm;
            set.bpm_off = (int8_t)((int32_t)bpm - 120);
            set_dirty = 1;
        }
    }
    if (x->s.sync != sync || x->s.bpm != bpm) {
        const uint32_t f = plat_lock();
        xc_ctx = 1;
        if (x->s.sync != sync)
            xc_set_sync(x, sync);
        if (x->s.bpm != bpm)
            xc_set_bpm(x, bpm);
        xc_ctx = 0;
        plat_unlock(f);
    }
    f_sync = x->s.sync;
    f_bpm = x->s.bpm;
}

/* input(): REC turns the mode on or off; on, every key, button and knob goes to xchord. 1: the panel was xchord's this pass */
static int xc_input(uint32_t keys, uint32_t btn)
{
    static const uint8_t xk[NE] = {XK_SELECT, XK_ALGORITHM, XK_PRESETS, XK_K1, XK_K2, XK_K3, XK_K4};   /* EN_* -> XK_* */
    uint32_t k;
    int32_t e;
    if ((btn & 1u << B_REC) && !(ui.btn & 1u << B_REC)) {
        if (xc_on) {
            xc_leave();
            return 1;
        }
        local_keys_off();                        /* (the D-50's keys' notes end) */
        if (!xc_ready)
            xc_start();
        xa.led_valid = 0;
        xa.page = XP_PERF;
        rt_r = rt_w;
        xc_on = 1;
        xc_full = 1;
        return 1;
    }
    if (!xc_on)
        return 0;
    xa.now = plat_ms();
    for (k = 0; k < NKEYS; k++) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            xc_app_key(&xa, k, 1, touch_vel(k));
        else if (!(keys & bit) && (ui.keys & bit))
            xc_app_key(&xa, k, 0, 0);
    }
    for (k = 0; k < NB; k++) {
        const uint32_t bit = 1u << k;
        if (k == B_REC || !((btn ^ ui.btn) & bit))
            continue;
        if (k == B_SAVE && (btn & bit)) {        /* xchord's SAVE (its slot), then the settings object (p_save) */
            xc_saving = 1;
            xc_app_button(&xa, XB_SAVE, 1);
            xc_saving = 0;
            continue;
        }
        xc_app_button(&xa, xb_of(k), (btn & bit) != 0);
    }
    for (k = 0; k < NE; k++)
        if ((e = plat_enc((int)k)) != 0)
            xc_app_enc(&xa, xk[k], e);
    return 1;
}

static void xc_frame(void)                       /* app_frame, the mode on */
{
    const uint32_t now = plat_ms();
    xa.now = now;
    xc_follow();
    xc_app_tick(&xa, now);
    if (xc_full)
        lcd_fill(0, 0, 240, 240, XC_PAL[xa.x.s.scheme == 1u].bg);
    xc_app_draw(&xa, xc_full);
    xc_full = 0;
}
