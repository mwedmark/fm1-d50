/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The D-50 on fm1-base: the panel, MIDI in, and the engine's 32 kHz stereo resampled to the platform's 44.1 kHz. The engine itself is
 * d50/ (d50.h, d50.cpp), compiled in d50_unit.cpp. Part of the platform's unity build (device/unity.c), after
 * the platform: gfx.c and announce.c are in scope. FM1-BASE.md. */
#include "../d50/d50.h"
#include "d50_view_font.h"            /* the FM-1 view's large faces (#107): tools/gen_view_font.py */
#include "xchord/xc_app.h"            /* FM1-xchord (REC: the XCHORD mode, xc_d50.c) */

#define SET_MAGIC 0x44353031u            /* "D501": the settings record */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t program;                     /* 0 .. 63, in the bank */
    uint8_t bank;                        /* 0 .. d50_banks() - 1 (issue #7; was a reserved byte, 0) */
    uint8_t lcd;                         /* the D-50's display (issues #23, #26; was a reserved byte, 0): the view, the low bits its dot pitch */
    uint8_t midi;                        /* the D-50's MIDI (issue #51; a record without it reads 0): the basic channel, and MIDI_OMNI_OFF */
    uint8_t setup;                       /* the FM-1 Setup page's (issue #22; was the record's padding, 0): SETUP_STORE_SAVE */
    int8_t vcurve;                       /* the keys' velocity curve, -5 .. +5 (issue #93; the record's padding, so an older one reads 0) */
    int8_t tune_off;                     /* Master Tune 0..100 less 50 (issue #57; 0, 440.0 Hz, in an older record) */
    int8_t transpose;                    /* Key Transpose -12..12 (issue #57; 0 in an older record) */
    uint8_t sep;                         /* the MIDI 2 page (ours; the record's padding, so an older one reads 0): SEP_ON, and the Upper's
                                          * channel less 2 (mod 16), so 0 is channel 2 */
    uint8_t sep_lower;                   /* the Lower's channel less 1 with SEP_ON (0: channel 1) */
    uint8_t clock;                       /* the CLOCK page (ours; 0 in an older record): CLOCK_EXT, the Chase and the Delay sync's division */
    int8_t bpm_off;                      /* the internal tempo less 120 (40 .. 240 BPM; 0, 120 BPM, in an older record) */
    uint8_t flags;                       /* ours (the record's spare byte, so an older one reads 0): FLAG_PRESSURE */
    uint8_t spare;
} settings_t;
#define PRESS_DEAD 19u                   /* the keys' pressure: below this (15 %) nothing */
#define PRESS_MS 8u                      /* the smoothing's step (a quarter of the way each: ~30 ms to 2/3) */
#define PRESS_HYST 3u                    /* a change smaller than this is not sent */
#define FLAG_PRESSURE 0x01u              /* the MIDI 2 page's Pressure: the keys' pressure as aftertouch (off, the default: none) */
#define CLOCK_EXT 0x80u                  /* the tempo from MIDI clock (24 a quarter note), the internal one when it stops */
#define CLOCK_CHASE_MASK 7u              /* Chase sync: DIV_* (0 OFF: the patch's Chase Time) */
#define CLOCK_DELAY_SHIFT 3u             /* Delay sync: DIV_* (0 OFF: the delay types' own times) */
#define CLOCK_DELAY_MASK (7u << CLOCK_DELAY_SHIFT)
#define SET_V3_BYTES 16u                 /* the record before the clock: it loads, with INT 120 and both syncs OFF */
#define SEP_ON 0x80u                     /* each tone on its own channel (d50.h d50_separate); off (the default): both on the basic channel */
#define SEP_UPPER_MASK 0x0Fu
typedef char settings_size_check[sizeof(settings_t) == 20u ? 1 : -1];   /* (sep and sep_lower are the V3 record's padding) */
#define SETUP_STORE_SAVE 0x01u           /* the internal memory kept in the flash only with SAVE; 0 (the default): by itself after a dump */
#define SETUP_VOICES_SHIFT 1u            /* the polyphony cap (issue #8): 16 less each tone's voices at most, so 0 (an older record) is 16 */
#define SETUP_VOICES_MASK (15u << SETUP_VOICES_SHIFT)
#define SETUP_OUT_D50 0x20u              /* the Output setting (ours): the D-50's routing; 0 (the default, and an older record) MIXED: d50.h d50_output_mixed */
#define SET_OLD_BYTES 8u                 /* the record before midi (one without it loads, with midi 0: channel 1, omni on) */
#define SET_V2_BYTES 12u                 /* the record before tune and transpose (#57): it loads, with 440.0 Hz and no transpose */
#define MIDI_CHANNEL 0x0Fu               /* the basic channel, 0 .. 15 (1 .. 16 on the screen): also the SysEx device ID, as the D-50's */
#define MIDI_OMNI_OFF 0x10u              /* omni off: only the basic channel plays. Omni on (the default): every channel, as before #51 */
#define MIDI_CONTROL_SHIFT 5u            /* the D-50's MIDI-1 Control (system byte 14, #60): the control channel in mono, 0 in an older record */
#define MIDI_CONTROL_MASK (3u << MIDI_CONTROL_SHIFT)
#define MIDI_LOCAL_OFF 0x80u             /* the D-50's Local off (system byte 12, #67): the keys only sent on TxCH. Local on (0 in an older record) */
enum { MIDI_CONTROL_BCH, MIDI_CONTROL_GCH, MIDI_CONTROL_MDEOFF };   /* the basic channel; the global one, below it; mode messages off */
#define LCD_TRUE 0x80u                   /* the LCD at true size, 2 x 40 (#23) */
#define LCD_FOLDED 0x40u                 /* the LCD folded, 4 x 20 (#26) */
#define LCD_SHOWN (LCD_TRUE | LCD_FOLDED)
#define LCD_SCHEME_SHIFT 3u              /* the LCD's colours (#26): d50_lcd.h lcd_colours */
#define LCD_SCHEME_MASK (3u << LCD_SCHEME_SHIFT)
#define LCD_PITCH_MIN 1u                 /* (a dot's height in pixels; it is one pixel wide) */
#define LCD_PITCH_MAX 6u
#define LCD_PITCH_DEFAULT 1u             /* square dots, as the D-50's */
static settings_t set;
static uint8_t set_dirty;
/* The settings object: the record above, then XCHORD's state (xc_d50.c) when there is one. An older firmware reads the first 20 bytes
 * (plat_store_load stops at its size), so the D-50's record is unchanged; a record of 20 bytes has no XCHORD state */
#define XREC_MAGIC 0x31484358u           /* "XCH1" */
typedef struct {
    uint32_t magic;                      /* XREC_MAGIC: s and store hold XCHORD's settings and its slots + sequence (packed) */
    uint16_t s_n, store_n;               /* sizeof (xc_settings_t), XC_STORE_SIZE */
    xc_settings_t s;
    uint8_t store[XC_STORE_SIZE];
} xrec_t;
/* Then HALL's settings (ours: the FX pages HALL and HALL 2, d50.h d50_hall), after XCHORD's place. An object without them (an older
 * firmware's) loads with the defaults; an older firmware reads up to its own size and leaves them. HALL_ON was the global switch to the
 * hall, which is reverb type 33 of a patch now: the byte stays in the object (the format unchanged) and is ignored */
#define HREC_MAGIC 0x314C4148u           /* "HAL1" */
enum { HALL_ON, HALL_SIZE, HALL_DECAY, HALL_PRE, HALL_TONE, HALL_EARLY, HALL_DIFFUSE, HALL_MOD, HALL_N };   /* d50_hall's bytes */
typedef struct {
    uint32_t magic;                      /* HREC_MAGIC */
    uint8_t v[HALL_N];
} hrec_t;
static const uint8_t hall_lo[HALL_N] = {0, 10, 2, 0, 0, 0, 0, 0}, hall_hi[HALL_N] = {1, 50, 100, 100, 100, 100, 100, 100};
static const uint8_t hall_default[HALL_N] = {0, 30, 17, 8, 50, 50, 90, 15};   /* (unused); Dragonfly Hall's Medium Clear Hall, about */
typedef struct {
    settings_t set;
    xrec_t x;
    hrec_t h;
} srec_t;
static srec_t srec PLAT_POOL;
typedef char srec_size_check[sizeof srec <= PLAT_STORE_MAX ? 1 : -1];
#define SREC_V1_BYTES ((uint32_t)__builtin_offsetof(srec_t, h))   /* the object before HALL */
static int settings_save(void)               /* SAVE: the record, XCHORD's state (magic 0 without one) and HALL's */
{
    srec.set = set;
    srec.h.magic = HREC_MAGIC;
    return plat_store_save(OBJ_SETTINGS, &srec, (uint32_t)sizeof srec);
}
static void xrec_load(void)                  /* (settings_load) XCHORD's state, and HALL's, if the object has them */
{
    uint32_t i;
    const int n = plat_store_load(OBJ_SETTINGS, &srec, sizeof srec);
    if (n < (int)SREC_V1_BYTES || srec.x.magic != XREC_MAGIC || srec.x.s_n != sizeof(xc_settings_t) || srec.x.store_n != XC_STORE_SIZE)
        srec.x.magic = 0;
    if (n != (int)sizeof srec || srec.h.magic != HREC_MAGIC)
        memcpy(srec.h.v, hall_default, HALL_N);
    for (i = 0; i < HALL_N; i++)
        if (srec.h.v[i] < hall_lo[i] || srec.h.v[i] > hall_hi[i])
            srec.h.v[i] = hall_default[i];
    srec.h.magic = HREC_MAGIC;
    d50_hall(srec.h.v);
}
#define VCURVE_MAX 5                     /* touch_curve's range (lib/touch.h): 0 as measured, + makes 127 harder to reach */
static uint32_t setup_voices(void) { return 16u - ((set.setup & SETUP_VOICES_MASK) >> SETUP_VOICES_SHIFT); }   /* 1..16 */
static uint32_t midi_control(void)
{
    uint32_t c = (set.midi & MIDI_CONTROL_MASK) >> MIDI_CONTROL_SHIFT;
    return c > MIDI_CONTROL_MDEOFF ? MIDI_CONTROL_BCH : c;
}

/* ------------------------------------------------------------------ the sound --- */
/* The engine renders at 32 kHz; a block of APP_BLOCK output frames takes 92 or 93 of its frames, resampled here
 * (d50/resample_table.inc from tools/make_resampler.js): 16-bit samples, one array a channel, after the last RESAMPLE_TAPS
 * frames before them; position is where output frame 0 of the next block sits, in frames, Q24. Silence skips the filter. */
#include "../d50/resample_table.inc"
enum { RS_HISTORY = RESAMPLE_TAPS, PLAYER_FRAMES = APP_BLOCK * D50_RATE / 44100u + 3u };
#define RS_STEP ((uint32_t)((((uint64_t)D50_RATE << 24) + 22050u) / 44100u))
static int32_t stereo[PLAYER_FRAMES * 2];
static int16_t left_in[RS_HISTORY + PLAYER_FRAMES], right_in[RS_HISTORY + PLAYER_FRAMES];
static uint32_t position = (uint32_t)(RESAMPLE_TAPS / 2 - 1) << 24;
static unsigned silent = RS_HISTORY;
static volatile int32_t program_asked = -1;  /* a program change from MIDI, for the main loop (building a program takes a while) */
static volatile int32_t bank_asked = -1;     /* CC0 (bank select): the bank the next program change picks (issue #7) */
static volatile uint32_t midi_count;
static volatile uint8_t xrun_forgive;            /* the flash was just busy (int_step, #22): the blocks it cost are not the CPU guard's */
static volatile uint32_t xrun_forgive_ms;        /* when (plat_ms) */

static inline __attribute__((always_inline)) int32_t sat24(int32_t v) { return v > 8388607 ? 8388607 : v < -8388608 ? -8388608 : v; }

/* the profiling (d50.cpp FM1_D50_PROF): [8] the conversion and resampling here; plat_ticks24 (TIMER4, 24 MHz, d50.cpp's clock) */
extern volatile uint32_t d50_prof_sum[9];
extern volatile unsigned d50_prof_skip;
extern volatile uint32_t d50_prof_max[2];

/* the 32 kHz frames to n output frames at 44.1 kHz from at, MASTER (Q12) applied: from RAM (PLAT_RAM_CODE), out of the way of the XIP
 * cache that the waves keep busy */
static PLAT_RAM_CODE uint32_t resample(int32_t *lr, uint32_t n, uint32_t at, int32_t gain)
{
    uint32_t j;
    for (j = 0; j < n; j++, at += RS_STEP) {
        const int16_t *c = resample_table[(at >> 16) & (RESAMPLE_PHASES - 1u)];
        const unsigned from = (at >> 24) - (RESAMPLE_TAPS / 2 - 1);
        const int16_t *xl = left_in + from, *xr = right_in + from;
        int32_t sl = 0, sr = 0;
        unsigned k;
        for (k = 0; k < RESAMPLE_TAPS; k++) {   /* Q15 samples times Q14 taps: within 31 bits */
            sl += xl[k] * c[k];
            sr += xr[k] * c[k];
        }
        /* Q23, then MASTER (Q12) times APP_USB_BOOST (the caller folds it into gain) without leaving 32 bits: Q17 times under 2^13.
         * Up to x1.75 of 2^23: the USB tap clamps it to 16 bits, the speaker's MASTER (APP_GAIN, divided by the boost) brings it back */
        lr[2 * j] = ((sat24(sl >> 6) >> 6) * gain) >> 6;
        lr[2 * j + 1] = ((sat24(sr >> 6) >> 6) * gain) >> 6;
    }
    return at;
}

/* The joystick's balances over MIDI (ours, as Chase Play's CC80: the D-50 has no controller for them), 0..127 over 0..100 (#58) */
#define D50_BALANCE_CC 81u
#define D50_PARTIAL_BALANCE_CC 82u
static volatile int8_t joy_asked[2] = {-1, -1};
static volatile int8_t omni_asked = -1;      /* CC 124 (0, omni off) or 125 (1, on), from midi_in (#59) */
static volatile int8_t local_asked = -1;     /* CC 122: 0 Local off, 1 on, from midi_in (#67) */
/* Active Sensing (#68), as the D-50's (0x4AE1, 0x4AFC, 0x2741, 0x574F): any message zeroes the time, an FE arms the watch, and 43 of the
 * firmware's ticks without one (16 ms assumed: about 0.69 s) end the notes and set the controllers back (d50_sensing_lost); disarmed
 * until the next FE */
#define SENSING_MS 688u
static volatile uint32_t sensing_ms;         /* plat_ms of the last message in */
static volatile uint8_t sensing_on;          /* an FE came since the last loss */
/* The D-50's mono mode (#60, docs/D50-FIRMWARE.md): MIDI's state, not kept (the D-50's is in RAM: power-on is neither mono nor poly) */
static volatile uint8_t mono_m;              /* mono's channel count, 1..8 (CC 126); 0 not mono */
static volatile uint8_t poly_rx;             /* a Poly (CC 127) came: the Solo key modes play polyphonically */
static volatile uint8_t mode_said;           /* a mode message for the main loop to show */
static void engine_mode(void)                /* the engine's mode from them and omni (the firmware's rows at 0x69EC): mono is mode 4 with omni off */
{
    if (mono_m && (set.midi & MIDI_OMNI_OFF))
        d50_mode(D50_MODE_MONO, mono_m);
    else
        d50_mode(mono_m || poly_rx ? D50_MODE_POLY : D50_MODE_NORMAL, 0);
}
static volatile uint32_t clk_ms, clk_beat_ms, clk_count;   /* MIDI clock (midi_in): the last tick, the beat's first, the ticks in it */
static volatile uint32_t ext_bpm10;              /* the tempo it gives, BPM x 10 (0: none yet) */
/* XCHORD (REC: xc_d50.c): on, the keys and buttons are FM1-xchord's; its MIDI real-time bytes and its sequencer's ms go
 * to it from here, the audio interrupt */
static volatile uint8_t xc_on;
static volatile uint32_t test_keys, test_btn;    /* the keys and buttons SysEx cmd 15 holds down (a test's), with the real ones */
static void xc_rt(uint32_t st);
static void xc_isr(void);
static int xc_input(uint32_t keys, uint32_t btn);   /* 1: the panel was XCHORD's this pass */
static void xc_frame(void);
static void xc_restored(void);

/* One channel message, as MIDI in plays it (the D-50's channel test, Separate, mono, the controls): midi_in's, and XCHORD's notes
 * (xc_d50.c; the main loop holds plat_lock) */
static void midi_msg(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t part = 0, play = 1, control = 1;
    if (st < 0xF0u) {                        /* the D-50's channel test (0x4B81, #51, #60): the channel less the basic channel is the part */
        const uint32_t own = set.sep & SEP_ON, basic = own ? set.sep_lower : set.midi & MIDI_CHANNEL, sc = d50_sep_channel(),
                       t = st & 0xF0u;
        if (sc && (st & 0x0Fu) == sc - 1u && t != 0xA0u && t != 0xC0u) {
            d50_sep(st, d1, d2);             /* SEP, SEP-S: the patch's SepCH plays the Upper (0x5DB7, #62). As on the D-50 the message also
                                              * goes through the test below: on the basic channel, or with omni on, it plays the Lower too */
            if (own && set.sep_lower != sc - 1u)   /* (the MIDI 2 page's Separate: the Upper's channel plays the Upper only, unless it
                                                    * is the Lower's too: then both) */
                return;
        }
        if (set.midi & MIDI_OMNI_OFF) {      /* (omni on: every channel is the basic channel's, part 0) */
            const uint32_t last = mono_m ? mono_m - 1u : 0u;
            part = ((st & 0x0Fu) - basic) & 0x0Fu;
            play = part <= last;             /* notes and the bender: the mono parts, or the basic channel */
            control = part == (mono_m && midi_control() == MIDI_CONTROL_GCH ? 15u : 0u);   /* the rest: Control's channel in mono */
        }
        if (!play && !control)
            return;
    }
    midi_count++;
    switch (st & 0xF0u) {
    case 0x90u: if (play) d50_note_ch(part, d1, d2); break;
    case 0x80u: if (play) d50_note_ch(part, d1, 0); break;
    case 0xE0u: if (play) d50_bend_ch(part, d1 | d2 << 7); break;
    case 0xC0u: if (control) program_asked = (int32_t)d1; break;
    case 0xB0u:
        if (d1 == 120u || d1 == 123u) {      /* all sound off, all notes off: ours, a panic on any channel it plays (the D-50 ignores 120 and,
                                              * with omni on, 123) */
            d50_panic();
        } else if (d1 >= 122u) {             /* the mode messages: on the basic channel only (0x4D3F), each ending with the notes off */
            if ((st & 0x0Fu) != (set.midi & MIDI_CHANNEL))
                break;
            if ((d1 == 124u || d1 == 125u) && d2 == 0u) {
                d50_panic();                 /* Omni Off/On, the D-50's (0x4F5A, 0x4F39; #59): value 0, notes off */
                omni_asked = (int8_t)(d1 - 124u);   /* the main loop sets omni, and the engine's mode with it */
            } else if (d1 == 126u && d2 <= 16u && midi_control() != MIDI_CONTROL_MDEOFF) {
                uint32_t m = d2 == 0u || d2 > 8u ? 8u : d2, basic = set.midi & MIDI_CHANNEL;   /* Mono (0x4EDF, 0x4F15) */
                if (basic + m > 16u)
                    m = 16u - basic;         /* (no further than channel 16) */
                mono_m = (uint8_t)m;
                poly_rx = 0;
                engine_mode();
                if (midi_control() == MIDI_CONTROL_GCH && (set.midi & MIDI_OMNI_OFF))
                    d50_rpn_reset();         /* (0x4F7E: with the global channel the RPN starts again, #66) */
                mode_said = 1;
            } else if (d1 == 127u && d2 == 0u && midi_control() != MIDI_CONTROL_MDEOFF) {
                mono_m = 0;                  /* Poly (0x4EAC) */
                poly_rx = 1;
                engine_mode();
                mode_said = 1;
            }
            if (d1 == 122u && (d2 == 0u || d2 == 127u))
                local_asked = (int8_t)(d2 ? 1 : 0);   /* Local Control (0x5F20, #67): 0 off, 127 on, others ignored; the main loop */
            break;
        }
        else if (!control)
            break;
        else if (d1 == D50_BALANCE_CC || d1 == D50_PARTIAL_BALANCE_CC)
            joy_asked[d1 - D50_BALANCE_CC] = (int8_t)d2;   /* the joystick's two axes, absolute (#58); the main loop does it */
        else if (d1 == 0u)
            bank_asked = (int32_t)d2;        /* (not the D-50's: its banks were cards; upstream PicoFaceD5's) */
        else
            d50_cc(d1, d2);                  /* the D-50's controls: d50.h d50_cc (issue #4) */
        break;
    case 0xD0u: if (control) d50_pressure(d1); break;   /* channel pressure: the D-50's aftertouch */
    }
}
static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        sensing_ms = plat_ms();                  /* (any message, the clock too: 0x4AE1) */
        if (st == 0xFEu)
            sensing_on = 1;                      /* Active Sensing: the watch armed (0x4AFC, #68) */
        if (st == 0xF8u) {                       /* MIDI clock (the CLOCK page's EXT): the tempo from each 24 */
            const uint32_t now = plat_ms();
            if (now - clk_ms > 1000u) {          /* (the first after a pause: a beat starts) */
                clk_count = 0;
                clk_beat_ms = now;
            }
            clk_ms = now;
            if (++clk_count >= 24u) {
                const uint32_t d = now - clk_beat_ms;
                if (d) {
                    const uint32_t b = 600000u / d;   /* BPM x 10 */
                    ext_bpm10 = ext_bpm10 ? (ext_bpm10 * 3u + b) / 4u : b;
                }
                clk_count = 0;
                clk_beat_ms = now;
            }
        }
        if (xc_on && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu))
            xc_rt(st);                           /* (XCHORD's sequencer: the clock, Start, Continue, Stop) */
        if (st == 0xF8u || st == 0xFEu)
            continue;
        midi_msg(st, d1, d2);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, j, at;
    unsigned m;
    int32_t gain = (int32_t)master_q12;          /* 0..4096 */
    midi_in();
    if (xc_on)
        xc_isr();                                /* (XCHORD's sequencer and strum: a block's ms) */
    if (n > APP_BLOCK)
        n = APP_BLOCK;
    /* the last output frame reads up to sample floor(last) + TAPS / 2, which must be the newest one: HISTORY + m - 1 */
    m = ((position + (n - 1u) * RS_STEP) >> 24) + RESAMPLE_TAPS / 2 + 1u - RS_HISTORY;
    for (i = 0; i < 2u * m; i++)
        stereo[i] = 0;
    d50_render(stereo, m);
    const uint32_t resample_t0 = plat_ticks24();
    {
        int16_t *l = left_in + RS_HISTORY, *r = right_in + RS_HISTORY;
        for (i = 0; i < m; i++) {                /* Q23 (saturated) to Q15 */
            l[i] = (int16_t)(stereo[2 * i] >> 8);
            r[i] = (int16_t)(stereo[2 * i + 1] >> 8);
            silent = (l[i] | r[i]) ? 0u : silent < RS_HISTORY + PLAYER_FRAMES ? silent + 1u : silent;
        }
    }
    at = position;
    if (silent < RS_HISTORY + m) {
        at = PLAT_FAR(resample)(lr, n, at, (gain * (int32_t)APP_USB_BOOST) >> 4);
    } else {
        for (j = 0; j < 2u * n; j++)
            lr[j] = 0;
        at += n * RS_STEP;
    }
    position = at - (m << 24);
    for (i = 0; i < RS_HISTORY; i++) {           /* the newest frames are the next block's history */
        left_in[i] = left_in[m + i];
        right_in[i] = right_in[m + i];
    }
    d50_prof_sum[8] += plat_ticks24() - resample_t0;
    {                                            /* the CPU guard (d50.cpp d50_guard): a block missed since the last counts as 100 % */
        static uint32_t xruns_seen;
        uint32_t x = plat_xruns(), pct = plat_cpu_pct();
        if (x != xruns_seen) {
            xruns_seen = x;
            if (!xrun_forgive || plat_ms() - xrun_forgive_ms > 100u)   /* (not the blocks a flash write cost: #22) */
                pct = 100u;
        }
        d50_guard(pct);
    }
}

void app_panic(void) { d50_panic(); }

/* ------------------------------------------------------- the time per block --- */
/* cmd 11 and 12 (the frames of the first build, on M-VAVE's SDK):
 *   F0 7D S F 02 0B 00 F7  ->  F0 7D S F 02 4B v0..v10 F7, each 5 x 7 bits (least significant first): v0..v8 d50_prof_sum (then from zero),
 *                              v9 CPU average | peak << 12 | CPU1's share << 24, v10 voices | limit << 8 | cores << 16,
 *                              v11 the audio blocks missed since the start (plat_xruns: a render past its half), v12 the longest
 *                              d50_render and v13 the longest of its MIDI events (note-ons and the rest), in TIMER4 ticks (24 MHz)
 *   F0 7D S F 02 0C bits F7 ->  F0 7D S F 02 4C 00 F7: leave out 1 the reverb, 2 the chorus, 4 the EQ
 *   F0 7D S F 02 0D c F7    ->  F0 7D S F 02 4D v0..v5 m0..m19 u0..u19 F7 (issue #84: the SysEx that came in): v0 the frames that
 *                              reached the app, v1 their DT1s, v2 the DT1s not of the D-50's 264 or 136 bytes; what the USB interrupt saw
 *                              (app_sysex_byte): v3 the F0s, v4 the F7s, v5 the bytes (5 x 7 bits each, as cmd 11's). m the 256-byte
 *                              places of the internal memory (02 00 00 + 256 k, k 0..135) a DT1 to the app began at, u those the
 *                              interrupt saw, 7 a byte (k 0 the lowest bit of m0). c 1: all of it from zero after the answer
 *   F0 7D S F 02 0E 00 F7   ->  F0 7D S F 02 4E n e0..e31 F7: the last DT1s that reached the app (#51), oldest first, n of them (0..32),
 *                              each 6 bytes: its address (3), its data bytes (2, 7 bits each, low first) and its first data byte */
static uint32_t cpu_peak;                        /* the highest plat_cpu_pct since the last cmd 11 (app_frame) */
#define SXLOG_PLACES 136u                        /* the internal memory and the reverb data in 256-byte DT1s: 02 00 00 .. 04 0E 7F */
static struct {
    uint32_t frames, dt1, odd;
    uint8_t at[(SXLOG_PLACES + 6u) / 7u];
} sxlog;
#define SXLOG_LAST 32u
static struct {                                  /* the last DT1s (cmd 14): address, data bytes, first data byte */
    uint8_t e[SXLOG_LAST][6];
    uint32_t n;
} sxlast;
static volatile struct {                         /* the USB interrupt's (app_sysex_byte) */
    uint32_t f0, f7, bytes, pos, addr;
    uint8_t at[(SXLOG_PLACES + 6u) / 7u];
} sxisr;
void app_sysex_byte(uint8_t b)                   /* every SysEx byte from USB, F0 and F7 too: USB interrupt (plat.h APP_SYSEX_BYTE) */
{
    const uint32_t pos = sxisr.pos;
    sxisr.bytes++;
    if (b == 0xF0u) {
        sxisr.f0++;
        sxisr.pos = 1;
        return;
    }
    if (b == 0xF7u) {
        sxisr.f7++;
        sxisr.pos = 0;
        return;
    }
    if (!pos)
        return;
    sxisr.pos = pos + 1u;                        /* F0 41 dev 14 12 a a a: the address in bytes 5..7 */
    if (pos >= 5u && pos <= 7u)
        sxisr.addr = (pos == 5u ? 0u : sxisr.addr << 7) | b;
    if (pos == 7u && sxisr.addr >= 0x8000u && (sxisr.addr - 0x8000u) % 256u == 0u && (sxisr.addr - 0x8000u) / 256u < SXLOG_PLACES) {
        const uint32_t k = (sxisr.addr - 0x8000u) / 256u;
        sxisr.at[k / 7u] = (uint8_t)(sxisr.at[k / 7u] | 1u << (k % 7u));
    }
}
static void sxlog_frame(const uint8_t *p, uint32_t n)   /* every frame app_sysex is given (#84) */
{
    sxlog.frames++;
    if (n >= 8u && p[0] == 0x41u && p[2] == 0x14u && p[3] == 0x12u) {
        const uint32_t a = (uint32_t)p[4] << 14 | (uint32_t)p[5] << 7 | p[6];
        sxlog.dt1++;
        {
            uint8_t *e = sxlast.e[sxlast.n++ % SXLOG_LAST];
            const uint32_t len = n - 8u;         /* (41 dev 14 12, the address, the data, the sum) */
            e[0] = p[4];
            e[1] = p[5];
            e[2] = p[6];
            e[3] = (uint8_t)(len & 0x7Fu);
            e[4] = (uint8_t)(len >> 7 & 0x7Fu);
            e[5] = n > 8u ? p[7] : 0u;
        }
        if (n != 264u && n != 136u)
            sxlog.odd++;
        if (a >= 0x8000u && (a - 0x8000u) % 256u == 0u && (a - 0x8000u) / 256u < SXLOG_PLACES) {
            const uint32_t k = (a - 0x8000u) / 256u;
            sxlog.at[k / 7u] = (uint8_t)(sxlog.at[k / 7u] | 1u << (k % 7u));
        }
    }
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    sxlog_frame(p, n);
    if (d50_sysex(p, n))                         /* the D-50's own: DT1 and RQ1 (d50.h, issue #6); its answers go out in app_frame */
        return 1;
    if (n == 10u && p[0] == 0x7Du && p[1] == 'S' && p[2] == 'F' && p[3] == 2u && p[4] == 15u) {
        /* F0 7D S F 02 0F t m0 m1 m2 m3 F7: the keys (t 0) or buttons (t 1) held down as if pressed, m 4 x 7 bits (least significant
         * first), until the next; for tests that play the panel (XCHORD's REC and keys) from a computer. No reply */
        const uint32_t m = (uint32_t)p[6] | (uint32_t)p[7] << 7 | (uint32_t)p[8] << 14 | (uint32_t)p[9] << 21;
        if (p[5] == 0u)
            test_keys = m;
        else
            test_btn = m;
        return 1;
    }
    if (n != 6u || p[0] != 0x7Du || p[1] != 'S' || p[2] != 'F' || p[3] != 2u)
        return 0;
    if (p[4] == 11u) {
        uint8_t r[6 + 14 * 5 + 1] = {0xF0, 0x7D, 'S', 'F', 2, 0x4B}, *d = r + 6;
        uint32_t v[14], i, k, f = plat_lock();
        for (i = 0; i < 9u; i++) {
            v[i] = d50_prof_sum[i];
            d50_prof_sum[i] = 0;
        }
        v[12] = d50_prof_max[0];
        v[13] = d50_prof_max[1];
        d50_prof_max[0] = d50_prof_max[1] = 0;
        plat_unlock(f);
        v[9] = plat_cpu_pct() | cpu_peak << 12 | d50_split_share() << 24;
        v[10] = d50_voices_sounding() | d50_voice_limit() << 8 | d50_cores() << 16;
        v[11] = plat_xruns();
        cpu_peak = 0;
        for (i = 0; i < 14u; i++)
            for (k = 0; k < 5u; k++)
                *d++ = (uint8_t)((v[i] >> (7u * k)) & 0x7Fu);
        *d = 0xF7;
        (void)plat_sysex_send(r, sizeof r);
        return 1;
    }
    if (p[4] == 13u) {
        uint8_t r[6 + 6 * 5 + 2 * sizeof sxlog.at + 1] = {0xF0, 0x7D, 'S', 'F', 2, 0x4D}, *d = r + 6;
        uint32_t v[6], i, k, f = plat_lock();
        v[0] = sxlog.frames;
        v[1] = sxlog.dt1;
        v[2] = sxlog.odd;
        v[3] = sxisr.f0;
        v[4] = sxisr.f7;
        v[5] = sxisr.bytes;
        for (i = 0; i < 6u; i++)
            for (k = 0; k < 5u; k++)
                *d++ = (uint8_t)((v[i] >> (7u * k)) & 0x7Fu);
        for (i = 0; i < sizeof sxlog.at; i++)
            *d++ = sxlog.at[i];
        for (i = 0; i < sizeof sxlog.at; i++)
            *d++ = sxisr.at[i];
        if (p[5] == 1u) {
            memset(&sxlog, 0, sizeof sxlog);
            sxisr.f0 = sxisr.f7 = sxisr.bytes = 0;  /* (pos and addr go on: a frame may be coming in) */
            for (i = 0; i < sizeof sxlog.at; i++)
                sxisr.at[i] = 0;
        }
        plat_unlock(f);
        *d = 0xF7;
        (void)plat_sysex_send(r, sizeof r);
        return 1;
    }
    if (p[4] == 14u) {
        uint8_t r[6 + 1 + SXLOG_LAST * 6u + 1] = {0xF0, 0x7D, 'S', 'F', 2, 0x4E}, *d = r + 7;
        const uint32_t have = sxlast.n < SXLOG_LAST ? sxlast.n : SXLOG_LAST;
        uint32_t i, k;
        r[6] = (uint8_t)have;
        for (i = 0; i < have; i++) {
            const uint8_t *e = sxlast.e[(sxlast.n - have + i) % SXLOG_LAST];
            for (k = 0; k < 6u; k++)
                *d++ = e[k];
        }
        *d++ = 0xF7;
        (void)plat_sysex_send(r, (uint32_t)(d - r));
        return 1;
    }
    if (p[4] == 12u) {
        static const uint8_t ok[] = {0xF0, 0x7D, 'S', 'F', 2, 0x4C, 0, 0xF7};
        d50_prof_skip = p[5] & 7u;
        (void)plat_sysex_send(ok, sizeof ok);
        return 1;
    }
    return 0;
}

/* -------------------------------------------------------------------- backup --- */
/* (the resource region's transfer is the restore's, so the backup is built: the settings are all it holds) */
static void settings_load(void);
static void tune_apply(void);
int app_backup_playing(void) { return d50_voices_sounding() != 0u; }
void app_backup_flush(void)
{
    if (set_dirty && settings_save() == 0)
        set_dirty = 0;
}
void app_backup_hold(int on) { (void)on; }       /* (only SAVE saves) */
void app_backup_restored(void)
{
    xc_restored();                               /* (XCHORD off, its state from the restored record next time) */
    settings_load();
    d50_bank(set.bank);
    d50_program(set.program);
    tune_apply();
}

/* ------------------------------------------------------------------ settings --- */
static uint32_t sep_upper(void) { return ((set.sep & SEP_UPPER_MASK) + 1u) & 15u; }   /* the Upper's channel, 0..15 */
static void sep_apply(void) { d50_separate(set.sep & SEP_ON ? sep_upper() + 1u : 0u); }
static void settings_load(void)
{
    int n;
    memset(&set, 0, sizeof set);
    n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    if ((n != (int)sizeof set && n != (int)SET_OLD_BYTES && n != (int)SET_V2_BYTES && n != (int)SET_V3_BYTES) || set.magic != SET_MAGIC || set.octave < -2 ||
        set.octave > 2 ||
        set.program > 63u) {
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
    }
    set.midi &= MIDI_CHANNEL | MIDI_OMNI_OFF | MIDI_CONTROL_MASK | MIDI_LOCAL_OFF;   /* (Control was masked away before: #60, #67) */
    set.setup &= SETUP_STORE_SAVE | SETUP_VOICES_MASK | SETUP_OUT_D50;
    d50_voices(setup_voices());
    d50_output_mixed(!(set.setup & SETUP_OUT_D50));
    if (set.vcurve < -VCURVE_MAX || set.vcurve > VCURVE_MAX)
        set.vcurve = 0;
    touch_curve(set.vcurve);                     /* (lib/touch.c keeps it over touch_on) */
    if (set.tune_off < -50 || set.tune_off > 50)
        set.tune_off = 0;
    if (set.transpose < -12 || set.transpose > 12)
        set.transpose = 0;
    d50_device(set.midi & MIDI_CHANNEL);         /* the SysEx device ID: the basic channel's (issue #51) */
    set.sep &= SEP_ON | SEP_UPPER_MASK;
    set.sep_lower &= 15u;
    xrec_load();
    set.flags &= FLAG_PRESSURE;
    set.clock &= CLOCK_EXT | CLOCK_CHASE_MASK | CLOCK_DELAY_MASK;
    if ((set.clock & CLOCK_CHASE_MASK) > 5u)
        set.clock &= ~CLOCK_CHASE_MASK;
    if ((set.clock & CLOCK_DELAY_MASK) >> CLOCK_DELAY_SHIFT > 5u)
        set.clock &= ~CLOCK_DELAY_MASK;
    if (set.bpm_off < -80 || set.bpm_off > 120)
        set.bpm_off = 0;
    sep_apply();
}

static uint32_t lcd_pitch(void)
{
    uint32_t p = set.lcd & 7u;
    return p < LCD_PITCH_MIN || p > LCD_PITCH_MAX ? LCD_PITCH_DEFAULT : p;
}

/* The D-50's data (d50.cpp fm1_flash_map): the resource region's payload. The FM-1's firmware has the region with resources_var (fm1.toml:
 * any data the host writes, the install page's own file; GitHub's build never holds Roland's data: issues #36, #47), so plat_res gives it
 * on the device. The browser emulator's data area is not plat_res's (the data you load: web/emu/app.js), so there the region is read as it
 * lies: the commit record (device/res.c: "RES1", the payload's length and CRC-32, the record's own CRC) and the payload checked against
 * it once. d50.cpp then checks its own header ("FMD5"). An update from GitHub keeps the data the FM-1 has and plays it. */
static uint32_t crc32_add(uint32_t c, const void *p, uint32_t n)   /* zlib's CRC-32, a bit at a time: c from 0xFFFFFFFF, the CRC its ~ */
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t k;
    while (n--) {
        c ^= *b++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return c;
}
static uint32_t res_crc32(const void *p, uint32_t n) { return ~crc32_add(0xFFFFFFFFu, p, n); }   /* (once, at the start) */
const uint8_t *app_d50_data(uint32_t *len)
{
#if FM1B_RES
    {
        uint32_t n = 0;
        const uint8_t *p = plat_res(&n);
        if (p && n) {
            if (len)
                *len = n;
            return p;
        }
    }
#endif
    static uint8_t checked;
    static uint32_t found;
    if (!checked) {
        const uint8_t *r = plat_data(APP_RES_BASE);   /* (read in place: plat_data on the device, the emulator's data area on the web) */
        uint32_t h[8];
        checked = 1;
        if (r) {
            memcpy(h, r, sizeof h);
            if (h[0] == 0x31534552u && h[7] == res_crc32(h, 28u) && h[1] && h[1] <= APP_RES_SECTORS * 4096u - 32u &&
                res_crc32(r + 32, h[1]) == h[2])
                found = h[1];
        }
    }
    if (len)
        *len = found;
    return found ? plat_data(APP_RES_BASE + 32u) : 0;
}

/* What the region holds, as its commit record says (the payload's CRC-32; 0 while it holds nothing): the data the engine was bound to
 * at the start. New data written over USB (the install page, tools/fm1_resources.py) changes it, and the engine is bound once: a restart
 * binds it (app_frame). */
static uint32_t res_stamp(void)
{
    uint32_t n = 0, crc = 0;
    const uint8_t *r = plat_data(APP_RES_BASE);
#if FM1B_RES
    (void)plat_res(&n);
#endif
    if (r && n)
        memcpy(&crc, r + 8, sizeof crc);
    return crc;
}

/* The internal memory kept (issue #22): bank 0 is the D-50's internal memory (the screen's I), and what SysEx writes into it (02 00 00, the
 * reverb data at 03 60 00 too) is kept in the flash, in PLAT_XDATA1, which an update and new D-50 data leave alone. Two copies, A and B; the
 * start reads the newer whole one (d50.h d50_internal_from), and without one bank 0 is the factory bank. A copy is INT_SECTORS sectors read
 * as one stream of INT_SPAN bytes a sector (0x000..0xEFF: bytes 0xF00..0xF07 of every sector in PLAT_XDATA1 stay erased, plat.h): a 32-byte
 * head, the 64 patches, the reverb data when a dump brought them. A save writes the other copy a sector at a time (int_step: an erase stops
 * the sound a moment, plat.h) and its head last, over a stream checked against RAM: a save cut short (the power, a new edit) leaves that copy
 * without a head, and the one before is read. */
#define INT_MAGIC 0x49303544u                    /* "D50I" */
#define INT_BASE PLAT_XDATA1_LO
#define INT_SECTORS 9u
#define INT_SPAN 0xF00u
#define INT_HEAD 32u
#define INT_PATCHES (D50_BANK_PATCHES * D50_PATCH_BYTES)
#define INT_FULL (INT_HEAD + INT_PATCHES + D50_REVERB_BYTES)   /* the stream with the reverb data; without them it ends after the patches */
_Static_assert(INT_FULL <= INT_SECTORS * INT_SPAN, "a copy holds the internal memory");
_Static_assert(INT_BASE + 2u * INT_SECTORS * 0x1000u <= PLAT_XDATA1_HI, "two copies in PLAT_XDATA1");
typedef struct {
    uint32_t magic, seq;                         /* seq: the newer of the two copies has the greater (as a wrapping count) */
    uint32_t bytes;                              /* the stream's, the head's included: INT_FULL, or without the reverb data */
    uint32_t crc;                                /* CRC-32 of the stream after the head */
    uint32_t rsv[3];
    uint32_t head_crc;                           /* CRC-32 of the 28 bytes before it */
} int_head_t;
_Static_assert(sizeof(int_head_t) == INT_HEAD, "the head");
static struct {
    int8_t now;                                  /* the copy that holds the internal memory, 0 (A) or 1 (B); -1 none: the factory bank */
    int8_t step;                                 /* a save under way: the next sector of the other copy, INT_SECTORS its head; -1 none */
    uint8_t failed_on;                           /* a save of serial failed: not tried again until the next edit */
    uint32_t seq;                                /* the copy's */
    uint32_t saved;                              /* d50_internal_serial that the copy holds (0 at the start: what was read) */
    uint32_t serial;                             /* a save's */
    uint32_t seen, seen_ms;                      /* the serial last seen, and when it changed (the quiet time before a save by itself) */
    uint32_t failed;
} istore = {-1, -1, 0, 0, 0, 0, 0, 0, 0};
static uint32_t int_addr(uint32_t copy, uint32_t at) { return INT_BASE + (copy * INT_SECTORS + at / INT_SPAN) * 0x1000u + at % INT_SPAN; }
/* n bytes of a copy's stream from at, in pieces that do not cross a sector's INT_SPAN: into dst, or (dst 0) into the CRC *c. 0: not readable */
static int int_walk(uint32_t copy, uint32_t at, uint32_t n, uint8_t *dst, uint32_t *c)
{
    while (n) {
        const uint8_t *p = plat_data(int_addr(copy, at));
        uint32_t run = INT_SPAN - at % INT_SPAN;
        if (!p)
            return 0;
        if (run > n)
            run = n;
        if (dst) {
            memcpy(dst, p, run);
            dst += run;
        } else {
            *c = crc32_add(*c, p, run);
        }
        at += run;
        n -= run;
    }
    return 1;
}
static int int_head(uint32_t copy, int_head_t *h)   /* the copy's head, if it is one */
{
    if (!int_walk(copy, 0, INT_HEAD, (uint8_t *)h, 0))
        return 0;
    return h->magic == INT_MAGIC && h->head_crc == ~crc32_add(0xFFFFFFFFu, h, INT_HEAD - 4u) &&
           (h->bytes == INT_FULL || h->bytes == INT_HEAD + INT_PATCHES);
}
static int int_whole(uint32_t copy, int_head_t *h)  /* the copy has a head, and the stream its CRC */
{
    uint32_t c = 0xFFFFFFFFu;
    return int_head(copy, h) && int_walk(copy, INT_HEAD, h->bytes - INT_HEAD, 0, &c) && ~c == h->crc;
}
static void int_pick(void)                       /* at the start: the newer whole copy */
{
    uint32_t k;
    int_head_t h;
    istore.now = -1;
    for (k = 0; k < 2u; k++)
        if (int_whole(k, &h) && (istore.now < 0 || (int32_t)(h.seq - istore.seq) > 0)) {
            istore.now = (int8_t)k;
            istore.seq = h.seq;
        }
}
static unsigned int_reader(uint8_t *patches, uint8_t *reverb)   /* d50.h d50_internal_from: bank 0 from the copy */
{
    int_head_t h;
    if (istore.now < 0 || !int_head((uint32_t)istore.now, &h) || !int_walk((uint32_t)istore.now, INT_HEAD, INT_PATCHES, patches, 0))
        return 0;
    if (h.bytes == INT_FULL && int_walk((uint32_t)istore.now, INT_HEAD + INT_PATCHES, D50_REVERB_BYTES, reverb, 0))
        return D50_INT_PATCHES | D50_INT_REVERB;
    return D50_INT_PATCHES;
}
static int int_write(uint32_t off, const uint8_t *src, uint32_t n)   /* through a buffer on the stack (plat_data_write: the source in RAM) */
{
    uint8_t b[256];
    while (n) {
        const uint32_t run = n < sizeof b ? n : (uint32_t)sizeof b;
        memcpy(b, src, run);
        if (plat_data_write(off, b, run) != 0)
            return 0;
        off += run;
        src += run;
        n -= run;
    }
    return 1;
}
static void int_forgive(void)                    /* (main loop, after the flash was busy) */
{
    xrun_forgive_ms = plat_ms();
    xrun_forgive = 1;
}
/* A save's next step, main loop: a sector of the other copy erased and written, then its head. 0: more to do; 1: saved; -1: the flash
 * failed (or the stream did not read back as RAM has it); -2: given up, the internal memory changed or went (no harm: the copy has no head) */
static int int_step(void)
{
    const uint8_t *rev, *pat = d50_internal(&rev);
    const uint32_t to = istore.now == 0 ? 1u : 0u, bytes = rev ? INT_FULL : INT_HEAD + INT_PATCHES, k = (uint32_t)istore.step;
    if (!pat || d50_internal_serial() != istore.serial) {
        istore.step = -1;
        return -2;
    }
    if (k < INT_SECTORS) {
        uint32_t lo = k * INT_SPAN, hi = lo + INT_SPAN, a;
        int ok = 1;
        istore.step++;
        if (lo >= bytes)
            return 0;                            /* (past the stream: nothing to write) */
        if (hi > bytes)
            hi = bytes;
        ok = plat_data_erase(int_addr(to, lo)) == 0;
        a = lo < INT_HEAD ? INT_HEAD : lo;       /* (the head's bytes stay erased: written last) */
        if (ok && a < INT_HEAD + INT_PATCHES) {
            const uint32_t e = hi < INT_HEAD + INT_PATCHES ? hi : INT_HEAD + INT_PATCHES;
            ok = int_write(int_addr(to, a), pat + (a - INT_HEAD), e - a);
            a = e;
        }
        if (ok && a < hi)
            ok = int_write(int_addr(to, a), rev + (a - INT_HEAD - INT_PATCHES), hi - a);
        int_forgive();
        if (!ok) {
            istore.step = -1;
            return -1;
        }
        return 0;
    }
    {                                            /* the head, once the stream reads back as RAM has it */
        int_head_t h;
        uint32_t c = 0xFFFFFFFFu, f = 0xFFFFFFFFu;
        istore.step = -1;
        c = crc32_add(c, pat, INT_PATCHES);
        if (rev)
            c = crc32_add(c, rev, D50_REVERB_BYTES);
        if (!int_walk(to, INT_HEAD, bytes - INT_HEAD, 0, &f) || f != c)
            return -1;
        memset(&h, 0, sizeof h);
        h.magic = INT_MAGIC;
        h.seq = istore.now < 0 ? 1u : istore.seq + 1u;
        h.bytes = bytes;
        h.crc = ~c;
        h.head_crc = ~crc32_add(0xFFFFFFFFu, &h, INT_HEAD - 4u);
        f = (uint32_t)int_write(int_addr(to, 0), (const uint8_t *)&h, INT_HEAD);
        int_forgive();
        if (!f || !int_head(to, &h))             /* (read back: a head) */
            return -1;
        istore.now = (int8_t)to;
        istore.seq = h.seq;
        istore.saved = istore.serial;
        return 1;
    }
}

static int bound;                            /* the D-50's data found and the engine started */
void app_init(void)
{
    plat_usb_audio_full(1);                  /* the USB recording at full level whatever MASTER says (app.h APP_USB_BOOST) */
    settings_load();
    int_pick();                              /* the internal memory kept (#22): bank 0 from it, when there is one */
    d50_internal_from(int_reader);
#if FM1_CPU1
    plat_cpu2_set(1);                        /* the second core renders every second sounding voice (d50.cpp split_begin); else one core */
#endif
    d50_bank(set.bank);                      /* (before the data: kept for the bind, which checks it) */
    d50_program(set.program);
    bound = d50_bind_flash();
    set.bank = (uint8_t)d50_current_bank();
    tune_apply();                            /* (after the bind: it empties the engine's queue) */
}

/* ------------------------------------------------------------------------ UI --- */
static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint8_t pressure;                            /* the aftertouch last sent from the keys (issue #5) */
    uint8_t redraw;
    uint8_t lcd_msg;                             /* the message in the LCD (#25): 0 the panel's, LCD_MSG_COMPLETE, LCD_MSG_ERROR | its number */
    uint8_t home_long;                         /* HOME held long enough to have shown or hidden the D-50's LCD (this press) */
    uint32_t home_ms;                            /* when HOME was pressed */
    uint8_t save_long;                           /* SAVE held long enough to have written the patch (this press: #83) */
    uint32_t save_ms;                            /* when SAVE was pressed */
    uint8_t write_to;                            /* a WRITE's save under way: the place it wrote, 1..64 (0 none: #83) */
    int8_t tune_off;                            /* Master Tune 0..100 (#54) less 50 (so 0 = 440.0 Hz): the panel's kept in set (#57), RPN 1's not */
    uint8_t tx_program;                         /* with Local off, the program change the encoders send (#67), 0..63 */
    int8_t transpose;                            /* Key Transpose -12..12 (#54) */
    uint8_t target;                              /* SEL's edit target: T_ALL, T_UPPER, T_LOWER (the joystick's X: the lower with T_LOWER) */
    uint8_t page;                                /* the page shown: P_* (P_HOME the preset browser) */
    uint8_t xfer_item;                           /* the Data Transfer page's item: d50.h D50_XFER_* (K1) */
    uint8_t xfer_on;                             /* a transfer started from the page is under way (d50_transfer) */
    uint32_t boot_until;                         /* the power-on message (#81) until this plat_ms; 0 when it has gone */
    uint32_t pop_until;                          /* a type's name over the page (reverb, chorus) until this plat_ms; 0 none */
    uint8_t pop_knob;                            /* the knob whose type the popup names */
} ui;

/* Master Tune and Key Transpose as SAVE kept them (issue #57). The D-50 keeps both over a power cycle: at start-up 0x233C copies its
 * system bytes from the battery-backed 0xBF00 into 0xC5C0 (defaults from 0x2374 only when one is out of range), and a panel change
 * goes into both (0x3BF0). RPN 1 (Fine Tuning) writes 0xC5C0 alone (0x4DC4), so a tune from MIDI is not kept: here neither. */
static void tune_apply(void)
{
    ui.tune_off = set.tune_off;
    ui.transpose = set.transpose;
    d50_tune((unsigned)(50 + ui.tune_off));
    d50_transpose(ui.transpose);
}
#define BOOT_MS 2000u                            /* how long the power-on message stays (ours: the D-50's time is not known) */
#include "d50_lcd.h"
/* A byte of the temporary area (the current patch, 7 blocks of 64: the upper's partial 1, partial 2 and common, the lower's, the patch block)
 * changed by step within lo..hi: a DT1 (d50_sysex, #6), so the sound follows. Returns the new value, -1 where there is no patch. */
static int32_t patch_edit(uint32_t at, int32_t step, int32_t lo, int32_t hi)
{
    const uint8_t *p = d50_patch_bytes();
    uint8_t f[9] = {0x41, 0, 0x14, 0x12, 0, 0, 0, 0, 0};       /* 41 dev 14 12, the address (three 7-bit bytes), the value, the sum */
    int32_t v;
    f[1] = (uint8_t)(set.midi & MIDI_CHANNEL);   /* (the device ID d50_sysex takes: issue #51) */
    if (!p)
        return -1;
    v = clamp((int32_t)p[at] + step, lo, hi);
    f[4] = (uint8_t)(at >> 14 & 127u);
    f[5] = (uint8_t)(at >> 7 & 127u);
    f[6] = (uint8_t)(at & 127u);
    f[7] = (uint8_t)v;
    f[8] = (uint8_t)((128u - ((f[4] + f[5] + f[6] + f[7]) & 127u)) & 127u);
    (void)d50_sysex(f, sizeof f);
    ui.redraw = 1;
    return v;
}
/* The MIDI page's values (issue #51): 0 the basic channel (0..15), 1 omni (1 on), 2 Control (#60), 3 Local (1 on, #67) */
static void midi_values(uint8_t *v)
{
    v[0] = (uint8_t)(set.midi & MIDI_CHANNEL);
    v[1] = (uint8_t)(set.midi & MIDI_OMNI_OFF ? 0u : 1u);
    v[2] = (uint8_t)midi_control();
    v[3] = (uint8_t)(set.midi & MIDI_LOCAL_OFF ? 0u : 1u);
}
static void local_keys_off(void);
/* The MIDI settings changed (the page, or CC 124/125), main loop: the device ID, and the mode as the D-50 has it (#60). Control set to
 * MdeOff returns to the power-on state (0x5829); mono's channels end at channel 16 (0x4F15). */
static void midi_changed(uint32_t old)
{
    uint32_t f, m;
    d50_device(set.midi & MIDI_CHANNEL);
    if (set.midi == old)
        return;
    if ((set.midi & MIDI_LOCAL_OFF) && !(old & MIDI_LOCAL_OFF))
        local_keys_off();                        /* Local off: the keys' notes end (0x5773, #67) */
    f = plat_lock();
    if ((set.midi ^ old) & MIDI_CHANNEL)
        d50_rpn_reset();                         /* a basic channel change: the RPN null (0x5BEC, #66) */
    m = mono_m;
    if ((set.midi & MIDI_CONTROL_MASK) != (old & MIDI_CONTROL_MASK) && midi_control() == MIDI_CONTROL_MDEOFF) {
        m = 0xFFu;                               /* (the notes off even when nothing was mono or poly) */
        mono_m = poly_rx = 0;
    }
    if (mono_m && (set.midi & MIDI_CHANNEL) + mono_m > 16u)
        mono_m = (uint8_t)(16u - (set.midi & MIDI_CHANNEL));
    if (((set.midi ^ old) & MIDI_OMNI_OFF) || mono_m != m)
        engine_mode();                           /* (the notes off, as a mode change does on the D-50) */
    plat_unlock(f);
}
/* The Data Transfer page (the D-50's menu: d50.h d50_transfer): SAVE starts the chosen item, leaving the page or another item ends it */
static void transfer_stop(void)
{
    if (ui.xfer_on)
        d50_transfer_stop();
    ui.xfer_on = 0;
}
static void transfer_start(void)
{
    transfer_stop();
    if (d50_transfer(ui.xfer_item)) {
        ui.xfer_on = 1;
        app_say("TRANSFER", ui.xfer_item == D50_XFER_LOAD || ui.xfer_item == D50_XFER_LOAD_O ? "WAITING" : "SENDING");
        ui.msg_until = 0;                        /* (the page says it: SET_XSTATE) */
    } else {
        app_say("NO D-50 DATA", "");
    }
}
/* The panel's pages (the big-text GUI): a title, then the four knobs' values, K1 top left, K2 top right, K3 bottom left, K4 bottom
 * right. EDIT, ENV, LFO, FX, SEQ and GLO each open their first page, and step through their pages when pressed again; HOME is the
 * preset browser. A knob of a partial's or a tone's page edits the target SEL chose: ALL (the four partials, both tones), UPPER or
 * LOWER, each byte moved by the step within the D-50's range (a DT1 each: patch_edit), so a patch keeps its own balance between them;
 * the value shown is the target's first partial's or tone's. The bytes are the temporary area's (d5_patch_map.h, docs/D50-FIRMWARE.md). */
enum { W_NONE, W_PART, W_TONE, W_PATCH, W_SET, W_PART4, W_TONE2, W_MUTE };   /* (W_PART4, W_TONE2: all four partials, both tones, whatever the
                                                                        * target: the preset browser's; W_MUTE: a partial's bit of its tone's Partial Mute) */          /* where a knob's value is: none, the partials, the tone commons, the patch block,
                                                           * app.c's own (SET_*) */
enum { S_NUM, S_NUM1, S_CHASE, S_ONOFF, S_CONTROL, S_STORE, S_LF, S_HF, S_HQ, S_GAIN, S_CURVE, S_KEYMODE, S_NOTE, S_OUTPUT, S_TUNE,
       S_SIGNED, S_XFER, S_XSTATE, S_RTYPE, S_CTYPE, S_SRC, S_DIV, S_CTIME, S_METRE, S_SEC, S_MS };    /* how a value is shown (S_RTYPE, S_CTYPE: the reverb's and the chorus's
                                                           * type, its name when it fits, and in a popup while the knob turns) */
enum { SET_OUTPUT, SET_VOICES, SET_VCURVE, SET_STORE, SET_CHANNEL, SET_OMNI, SET_CONTROL, SET_LOCAL, SET_TUNE, SET_TRANSPOSE, SET_XFER,
       SET_XSTATE, SET_CHASE, SET_SEP, SET_SEP_UPPER, SET_SEP_LOWER, SET_CLK_SRC, SET_BPM, SET_CHASE_SYNC, SET_DELAY_SYNC, SET_PRESSURE,
       SET_HALL };                                         /* SET_HALL + HALL_*: HALL's bytes (srec.h) */
enum { T_ALL, T_UPPER, T_LOWER, T_TARGETS };               /* SEL's edit target (ui.target) */
enum { CHIP_TARGET, CHIP_PATCH, CHIP_GLOBAL };             /* the header's chip: the target, or what the page edits */
enum { G_HOME, G_EDIT, G_ENV, G_LFO, G_FX, G_SEQ, G_GLO };
enum { P_HOME, P_FILTER, P_TONE, P_PARTIALS, P_FENV, P_AENV, P_LFO, P_REVERB, P_CHORUS, P_EQ, P_EQQ, P_HALL, P_HALL2, P_CHASE, P_SETUP, P_MIDI, P_MIDI2, P_CLOCK, P_TUNE,
       P_XFER, P_PAGES };
typedef struct {
    const char *label;
    uint8_t where, byte, n, lo, hi, show;                  /* n: the bytes from byte the step moves together (an envelope's Decay) */
} knob_t;
typedef struct {
    const char *title;
    uint8_t group, chip;
    knob_t k[4];
} gpage_t;
#define K_NONE {"", W_NONE, 0, 0, 0, 0, S_NUM}
/* The envelopes (partial bytes 22..31 the TVF's, 39..48 the TVA's: T1..T5, L1..L3, the sustain level, the end level) in four knobs:
 * Attack T1, Decay T2..T4 together (shown: T2), Sustain the sustain level, Release T5. */
static const gpage_t pages[P_PAGES] = {
    {"", G_HOME, CHIP_PATCH,                               /* the preset browser: the joystick's Y and X (#43, #58), the filter of all four */
     {{"Upper / Lower", W_PATCH, 33, 1, 0, 100, S_NUM}, {"Partial 1 / 2", W_TONE2, 47, 1, 0, 100, S_NUM},
      {"Cutoff (all)", W_PART4, 13, 1, 0, 100, S_NUM}, {"Reso (all)", W_PART4, 14, 1, 0, 30, S_NUM}}},
    {"FILTER", G_EDIT, CHIP_TARGET,
     {{"CUTOFF", W_PART, 13, 1, 0, 100, S_NUM}, {"RESONANCE", W_PART, 14, 1, 0, 30, S_NUM}, {"ENV DEPTH", W_PART, 18, 1, 0, 100, S_NUM},
      {"KEY FOLLOW", W_PART, 15, 1, 0, 14, S_NUM}}},
    {"TONE", G_EDIT, CHIP_TARGET,
     {{"TONE BAL", W_PATCH, 33, 1, 0, 100, S_NUM}, {"PARTIAL BAL", W_TONE, 47, 1, 0, 100, S_NUM},
      {"KEY MODE", W_PATCH, 18, 1, 0, 8, S_KEYMODE}, {"SPLIT", W_PATCH, 19, 1, 0, 60, S_NOTE}}},
    {"PARTIALS", G_EDIT, CHIP_PATCH,                       /* the tone commons' Partial Mute (byte 46: bit 0 partial 1, bit 1 partial 2) */
     {{"UPPER 1", W_MUTE, 0, 1, 0, 1, S_ONOFF}, {"UPPER 2", W_MUTE, 1, 1, 0, 1, S_ONOFF}, {"LOWER 1", W_MUTE, 2, 1, 0, 1, S_ONOFF},
      {"LOWER 2", W_MUTE, 3, 1, 0, 1, S_ONOFF}}},
    {"FILTER ENV", G_ENV, CHIP_TARGET,
     {{"ATTACK", W_PART, 22, 1, 0, 100, S_NUM}, {"DECAY", W_PART, 23, 3, 0, 100, S_NUM}, {"SUSTAIN", W_PART, 30, 1, 0, 100, S_NUM},
      {"RELEASE", W_PART, 26, 1, 0, 100, S_NUM}}},
    {"AMP ENV", G_ENV, CHIP_TARGET,
     {{"ATTACK", W_PART, 39, 1, 0, 100, S_NUM}, {"DECAY", W_PART, 40, 3, 0, 100, S_NUM}, {"SUSTAIN", W_PART, 47, 1, 0, 100, S_NUM},
      {"RELEASE", W_PART, 43, 1, 0, 100, S_NUM}}},
    {"LFO", G_LFO, CHIP_TARGET,                            /* LFO-1 of the tone common (bytes 25..28), P-Mod LFO Depth (22), TVF LFO depth */
     {{"RATE", W_TONE, 26, 1, 0, 100, S_NUM}, {"DELAY", W_TONE, 27, 1, 0, 100, S_NUM}, {"PITCH DEPTH", W_TONE, 22, 1, 0, 100, S_NUM},
      {"FILTER DEPTH", W_PART, 33, 1, 0, 100, S_NUM}}},
    {"REVERB", G_FX, CHIP_PATCH,                           /* the Output Mode Edit page's (0x6F9C): the level is the patch's volume */
     {{"TYPE", W_PATCH, 30, 1, 0, 32, S_RTYPE},   /* 0..31 the D-50's, 32 ours: Dragonfly Hall (REVERB_HALL) */ {"LEVEL", W_PATCH, 32, 1, 0, 100, S_NUM}, {"BALANCE", W_PATCH, 31, 1, 0, 100, S_NUM},
      {"OUT MODE", W_PATCH, 29, 1, 0, 3, S_NUM1}}},
    {"CHORUS", G_FX, CHIP_TARGET,
     {{"TYPE", W_TONE, 42, 1, 0, 7, S_CTYPE}, {"RATE", W_TONE, 43, 1, 0, 100, S_NUM}, {"DEPTH", W_TONE, 44, 1, 0, 100, S_NUM},
      {"BALANCE", W_TONE, 45, 1, 0, 100, S_NUM}}},
    {"EQ", G_FX, CHIP_TARGET,
     {{"LOW FREQ", W_TONE, 37, 1, 0, 15, S_LF}, {"LOW GAIN", W_TONE, 38, 1, 0, 24, S_GAIN}, {"HIGH FREQ", W_TONE, 39, 1, 0, 21, S_HF},
      {"HIGH GAIN", W_TONE, 41, 1, 0, 24, S_GAIN}}},
    {"EQ Q", G_FX, CHIP_TARGET, {{"HIGH Q", W_TONE, 40, 1, 0, 8, S_HQ}, K_NONE, K_NONE, K_NONE}},
    {"HALL", G_FX, CHIP_GLOBAL,                            /* ours (d50/hall.h): reverb type 33's settings, global, kept with SAVE */
     {{"SIZE", W_SET, SET_HALL + HALL_SIZE, 1, 10, 50, S_METRE}, {"DECAY", W_SET, SET_HALL + HALL_DECAY, 1, 2, 100, S_SEC},
      {"PRE-DELAY", W_SET, SET_HALL + HALL_PRE, 1, 0, 100, S_MS}, {"TONE", W_SET, SET_HALL + HALL_TONE, 1, 0, 100, S_NUM}}},
    {"HALL 2", G_FX, CHIP_GLOBAL,
     {{"EARLY", W_SET, SET_HALL + HALL_EARLY, 1, 0, 100, S_NUM}, {"DIFFUSE", W_SET, SET_HALL + HALL_DIFFUSE, 1, 0, 100, S_NUM},
      {"MOD", W_SET, SET_HALL + HALL_MOD, 1, 0, 100, S_NUM}, K_NONE}},
    {"CHASE", G_SEQ, CHIP_PATCH,
     {{"MODE", W_PATCH, 34, 1, 0, 2, S_CHASE}, {"LEVEL", W_PATCH, 35, 1, 0, 100, S_NUM}, {"TIME", W_PATCH, 36, 1, 0, 100, S_CTIME},
      {"CHASE", W_SET, SET_CHASE, 1, 0, 1, S_ONOFF}}},
    {"SETUP", G_GLO, CHIP_GLOBAL,
     {{"OUTPUT", W_SET, SET_OUTPUT, 1, 0, 1, S_OUTPUT}, {"VOICES", W_SET, SET_VOICES, 1, 1, 16, S_NUM},
      {"VEL CURVE", W_SET, SET_VCURVE, 1, 0, 10, S_CURVE}, {"STORE", W_SET, SET_STORE, 1, 0, 1, S_STORE}}},
    {"MIDI", G_GLO, CHIP_GLOBAL,
     {{"CHANNEL", W_SET, SET_CHANNEL, 1, 0, 15, S_NUM1}, {"OMNI", W_SET, SET_OMNI, 1, 0, 1, S_ONOFF},
      {"CONTROL", W_SET, SET_CONTROL, 1, 0, 2, S_CONTROL}, {"LOCAL", W_SET, SET_LOCAL, 1, 0, 1, S_ONOFF}}},
    {"MIDI 2", G_GLO, CHIP_GLOBAL,                         /* each tone on its own channel (d50.h d50_separate), kept with SAVE */
     {{"SEPARATE", W_SET, SET_SEP, 1, 0, 1, S_ONOFF}, {"UPPER CH", W_SET, SET_SEP_UPPER, 1, 0, 15, S_NUM1},
      {"LOWER CH", W_SET, SET_SEP_LOWER, 1, 0, 15, S_NUM1}, {"PRESSURE", W_SET, SET_PRESSURE, 1, 0, 1, S_ONOFF}}},
    {"CLOCK", G_GLO, CHIP_GLOBAL,                          /* the tempo (ours: the D-50 has no MIDI sync), kept with SAVE */
     {{"SOURCE", W_SET, SET_CLK_SRC, 1, 0, 1, S_SRC}, {"BPM", W_SET, SET_BPM, 1, 40, 240, S_NUM},
      {"CHASE SYNC", W_SET, SET_CHASE_SYNC, 1, 0, 5, S_DIV}, {"DELAY SYNC", W_SET, SET_DELAY_SYNC, 1, 0, 5, S_DIV}}},
    {"TUNE", G_GLO, CHIP_GLOBAL,
     {{"MASTER TUNE", W_SET, SET_TUNE, 1, 0, 100, S_TUNE}, {"TRANSPOSE", W_SET, SET_TRANSPOSE, 1, 0, 24, S_SIGNED}, K_NONE, K_NONE}},
    {"TRANSFER", G_GLO, CHIP_GLOBAL,                       /* the Data Transfer menu (d50.h d50_transfer): K1 the item, SAVE as Enter */
     {{"DATA TRANSFER", W_SET, SET_XFER, 1, 0, 3, S_XFER}, {"SAVE", W_SET, SET_XSTATE, 1, 0, 2, S_XSTATE}, K_NONE, K_NONE}},
};
static const uint16_t target_part[4] = {0u, 64u, 192u, 256u};   /* upper 1, upper 2, lower 1, lower 2 in the temporary area */
static const uint16_t target_tone[2] = {2u * 64u, 5u * 64u};
#define MUTE_AT(i) (target_tone[(i) >> 1] + 46u)            /* the Partial Mute byte of partial i's tone (0..3) */   /* the upper's common, the lower's */
static uint32_t knob_bytes(const knob_t *k, const uint16_t **at)   /* where the target's bytes of the knob start: the count */
{
    const uint32_t all = ui.target == T_ALL || k->where == W_PART4 || k->where == W_TONE2;
    if (k->where == W_PART || k->where == W_PART4) {
        *at = target_part + (all ? 0 : ui.target == T_LOWER ? 2 : 0);
        return all ? 4u : 2u;
    }
    *at = target_tone + (all ? 0 : ui.target == T_LOWER ? 1 : 0);
    return all ? 2u : 1u;
}
/* The knob's value (lo..hi), or -1 where there is none */
static int32_t knob_value(const knob_t *k)
{
    const uint8_t *p = d50_patch_bytes();
    const uint16_t *at;
    uint8_t v[4];
    int32_t r;
    switch (k->where) {
    case W_PART:
    case W_TONE:
    case W_PART4:
    case W_TONE2:
        if (!p)
            return -1;
        (void)knob_bytes(k, &at);
        r = p[at[0] + k->byte];
        break;
    case W_PATCH:
        if (!p)
            return -1;
        r = p[6u * 64u + k->byte];
        break;
    case W_MUTE:                                 /* partial k->byte (0, 1 the upper's, 2, 3 the lower's): on when its bit is set */
        if (!p)
            return -1;
        return p[MUTE_AT(k->byte)] >> (k->byte & 1u) & 1;
    case W_SET:
        switch (k->byte) {
        case SET_OUTPUT: return set.setup & SETUP_OUT_D50 ? 1 : 0;
        case SET_VOICES: return (int32_t)setup_voices();
        case SET_VCURVE: return set.vcurve + VCURVE_MAX;
        case SET_STORE: return set.setup & SETUP_STORE_SAVE ? 1 : 0;
        case SET_TUNE: return 50 + ui.tune_off;
        case SET_TRANSPOSE: return 12 + ui.transpose;
        case SET_XFER: return ui.xfer_item;
        case SET_XSTATE: return ui.xfer_on ? (ui.xfer_item == D50_XFER_LOAD || ui.xfer_item == D50_XFER_LOAD_O ? 1 : 2) : 0;
        case SET_CHASE: return d50_chase_on() ? 1 : 0;
        case SET_SEP: return set.sep & SEP_ON ? 1 : 0;
        case SET_CLK_SRC: return set.clock & CLOCK_EXT ? 1 : 0;
        case SET_BPM: return 120 + set.bpm_off;
        case SET_CHASE_SYNC: return (int32_t)(set.clock & CLOCK_CHASE_MASK);
        case SET_DELAY_SYNC: return (int32_t)((set.clock & CLOCK_DELAY_MASK) >> CLOCK_DELAY_SHIFT);
        case SET_SEP_UPPER: return (int32_t)sep_upper();
        case SET_SEP_LOWER: return set.sep_lower;
        case SET_PRESSURE: return set.flags & FLAG_PRESSURE ? 1 : 0;
        default:
            if (k->byte >= SET_HALL)
                return srec.h.v[k->byte - SET_HALL];
            midi_values(v);
            return v[k->byte - SET_CHANNEL];
        }
    default:
        return -1;
    }
    return r < k->lo ? k->lo : r > k->hi ? k->hi : r;
}
static void chase_set(uint32_t on)               /* the D-50's CHASE button (d50.h, issue #18) */
{
    uint32_t f = plat_lock();
    d50_cc(D50_CHASE_CC, on ? 127u : 0u);
    plat_unlock(f);
    app_say("CHASE", on ? "ON" : "OFF");
}
/* A knob turned on a page: the patch's bytes (DT1s), or the settings (kept with SAVE) */
/* A knob of the partials or the tone commons (a macro): its bytes as they were when it began (base), and one offset the turns move. Each
 * byte is base + offset within the D-50's range, so a byte pinned at the end of its range comes back only once the offset is back within
 * it, and turning back to where the knob began restores every byte as it was (upper cutoff 20, lower 90: +20 gives 40, 100; back -20
 * gives 20, 90). The offset stops where every byte is pinned. A new patch, page or target, or a byte changed from outside (SysEx),
 * begins the macro again from the bytes as they are then. */
#define MACRO_BYTES 12u                          /* four partials of three bytes (an envelope's Decay) at most */
static struct {
    uint8_t on, n, bank, program;
    int16_t offset;
    uint16_t at[MACRO_BYTES];
    uint8_t base[MACRO_BYTES], now[MACRO_BYTES];
} macro[4];
static void macro_reset(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        macro[i].on = 0;
}
static void macro_turn(uint32_t slot, const knob_t *k, int32_t step)
{
    const uint8_t *p = d50_patch_bytes();
    const uint16_t *at;
    uint32_t n, i, j;
    int32_t bmin = 255, bmax = 0;
    if (!p || slot >= 4u)
        return;
    if (macro[slot].on && (macro[slot].bank != set.bank || macro[slot].program != set.program))
        macro[slot].on = 0;
    for (i = 0; macro[slot].on && i < macro[slot].n; i++)
        if (p[macro[slot].at[i]] != macro[slot].now[i])
            macro[slot].on = 0;                  /* (changed from outside: begin again) */
    if (!macro[slot].on) {
        n = knob_bytes(k, &at);
        macro[slot].n = 0;
        for (i = 0; i < n; i++)
            for (j = 0; j < k->n && macro[slot].n < MACRO_BYTES; j++) {
                const uint32_t a = at[i] + k->byte + j;
                macro[slot].at[macro[slot].n] = (uint16_t)a;
                macro[slot].base[macro[slot].n] = (uint8_t)clamp((int32_t)p[a], k->lo, k->hi);
                macro[slot].now[macro[slot].n] = p[a];
                macro[slot].n++;
            }
        macro[slot].offset = 0;
        macro[slot].bank = set.bank;
        macro[slot].program = set.program;
        macro[slot].on = 1;
    }
    for (i = 0; i < macro[slot].n; i++) {
        if (macro[slot].base[i] < bmin)
            bmin = macro[slot].base[i];
        if (macro[slot].base[i] > bmax)
            bmax = macro[slot].base[i];
    }
    macro[slot].offset = (int16_t)clamp((int32_t)macro[slot].offset + step, (int32_t)k->lo - bmax, (int32_t)k->hi - bmin);
    for (i = 0; i < macro[slot].n; i++) {
        const uint32_t a = macro[slot].at[i];
        const int32_t v = clamp((int32_t)macro[slot].base[i] + macro[slot].offset, k->lo, k->hi);
        if (v != (int32_t)p[a])
            (void)patch_edit(a, v - (int32_t)p[a], k->lo, k->hi);   /* (a DT1 only for a byte that changes) */
        macro[slot].now[i] = p[a];
    }
}
/* Knob acceleration: a fast turn moves more than one step a detent. The time a detent took (since the knob's last turn, over the
 * detents that came in it) sets the factor: 40 ms or more 1 (slow turns stay one step a detent), 25..40 ms 2, 12..25 ms 4, under 12 ms 8.
 * A pause (250 ms) or a turn the other way starts again at 1. The factor is capped by the knob's range (range / 12: 0..7 and 0..15
 * stay at 1, 0..30 at 2, 0..100 at 8), so short lists and switches never jump. */
static int32_t knob_accel(uint32_t slot, const knob_t *k, int32_t e)
{
    static uint32_t last_ms[4];
    static int8_t last_dir[4];
    const uint32_t now = plat_ms();
    const int32_t n = e < 0 ? -e : e, dir = e < 0 ? -1 : 1;
    int32_t f = 1, cap = ((int32_t)k->hi - (int32_t)k->lo) / 12;
    uint32_t dt;
    if (slot >= 4u || e == 0)
        return e;
    dt = now - last_ms[slot];
    if (last_dir[slot] == dir && dt < 250u) {
        const uint32_t per = dt / (uint32_t)n;   /* ms a detent */
        f = per < 12u ? 8 : per < 25u ? 4 : per < 40u ? 2 : 1;
    }
    last_ms[slot] = now;
    last_dir[slot] = (int8_t)dir;
    if (cap > 8)
        cap = 8;
    if (f > cap)
        f = cap < 1 ? 1 : cap;
    return e * f;
}
static void knob_edit(uint32_t slot, const knob_t *k, int32_t step)
{
    uint32_t i;
    uint8_t v[4];
    if (k->show == S_CTIME && (set.clock & CLOCK_CHASE_MASK)) {   /* Chase sync on: Time is the division (1/4 .. 1/16T) */
        set.clock = (uint8_t)((set.clock & ~CLOCK_CHASE_MASK) |
                              (uint32_t)clamp((int32_t)(set.clock & CLOCK_CHASE_MASK) + (step > 0 ? 1 : -1), 1, 5));
        set_dirty = 1;
        ui.redraw = 1;
        return;
    }
    if (k->show == S_RTYPE || k->show == S_CTYPE) {   /* the type's name over the page a moment */
        ui.pop_until = (plat_ms() + 1200u) | 1u;
        ui.pop_knob = (uint8_t)slot;
    }
    switch (k->where) {
    case W_PART:
    case W_TONE:
    case W_PART4:
    case W_TONE2:
        macro_turn(slot, k, step);
        return;
    case W_PATCH:
        (void)patch_edit(6u * 64u + k->byte, step, k->lo, k->hi);
        return;
    case W_MUTE: {                               /* a DT1 of the tone common's byte 46, so WRITE keeps it */
        const uint8_t *p = d50_patch_bytes();
        const uint32_t at = MUTE_AT(k->byte), bit = 1u << (k->byte & 1u);
        if (p) {
            const uint32_t v = step > 0 ? (p[at] & 3u) | bit : (p[at] & 3u) & ~bit;
            if (v != p[at])
                (void)patch_edit(at, (int32_t)v - (int32_t)p[at], 0, 3);
        }
        return;
    }
    case W_SET:
        break;
    default:
        return;
    }
    switch (k->byte) {
    case SET_OUTPUT:                             /* ours: MIXED (0, the default) or D-50 (d50.h d50_output_mixed) */
        set.setup = (uint8_t)(step > 0 ? set.setup | SETUP_OUT_D50 : set.setup & ~SETUP_OUT_D50);
        d50_output_mixed(!(set.setup & SETUP_OUT_D50));
        break;
    case SET_VOICES: {                           /* the polyphony cap (#8) */
        uint32_t c = (uint32_t)clamp((int32_t)setup_voices() + step, k->lo, k->hi);
        set.setup = (uint8_t)((set.setup & ~SETUP_VOICES_MASK) | (16u - c) << SETUP_VOICES_SHIFT);
        d50_voices(c);
        break;
    }
    case SET_VCURVE:                             /* the keys' velocity curve (#93) */
        set.vcurve = (int8_t)clamp((int32_t)set.vcurve + step, -VCURVE_MAX, VCURVE_MAX);
        touch_curve(set.vcurve);
        break;
    case SET_STORE:                              /* Store (#22): Auto, or with SAVE */
        set.setup = (uint8_t)(step > 0 ? set.setup | SETUP_STORE_SAVE : set.setup & ~SETUP_STORE_SAVE);
        break;
    case SET_TUNE:                               /* Master Tune (#54), kept with SAVE (#57) */
        ui.tune_off = (int8_t)clamp((int32_t)ui.tune_off + step, -50, 50);
        d50_tune((unsigned)(50 + ui.tune_off));
        set.tune_off = ui.tune_off;
        break;
    case SET_TRANSPOSE:                          /* Key Transpose (#54) */
        ui.transpose = (int8_t)clamp((int32_t)ui.transpose + step, -12, 12);
        d50_transpose(ui.transpose);
        set.transpose = ui.transpose;
        break;
    case SET_XFER: {                             /* the item; another one ends a transfer under way */
        uint32_t item = (uint32_t)clamp((int32_t)ui.xfer_item + (step > 0 ? 1 : -1), 0, 3);
        if (item != ui.xfer_item) {
            transfer_stop();
            ui.xfer_item = (uint8_t)item;
        }
        ui.redraw = 1;
        return;
    }
    case SET_XSTATE:
        return;
    case SET_CLK_SRC:
        set.clock = (uint8_t)(step > 0 ? set.clock | CLOCK_EXT : set.clock & ~CLOCK_EXT);
        break;
    case SET_BPM:
        set.bpm_off = (int8_t)(clamp(120 + set.bpm_off + step, 40, 240) - 120);
        break;
    case SET_CHASE_SYNC:
        set.clock = (uint8_t)((set.clock & ~CLOCK_CHASE_MASK) |
                              (uint32_t)clamp((int32_t)(set.clock & CLOCK_CHASE_MASK) + (step > 0 ? 1 : -1), 0, 5));
        break;
    case SET_DELAY_SYNC:
        set.clock = (uint8_t)((set.clock & ~CLOCK_DELAY_MASK) |
                              (uint32_t)clamp((int32_t)((set.clock & CLOCK_DELAY_MASK) >> CLOCK_DELAY_SHIFT) + (step > 0 ? 1 : -1), 0, 5)
                                  << CLOCK_DELAY_SHIFT);
        break;
    case SET_SEP:
    case SET_SEP_UPPER:
    case SET_SEP_LOWER: {                        /* the MIDI 2 page: the notes off, then the engine's spec again (d50_separate) */
        const uint8_t old = set.sep, old_lower = set.sep_lower;
        if (k->byte == SET_SEP)
            set.sep = (uint8_t)(step > 0 ? set.sep | SEP_ON : set.sep & ~SEP_ON);
        else if (k->byte == SET_SEP_UPPER)
            set.sep = (uint8_t)((set.sep & SEP_ON) | (((uint32_t)clamp((int32_t)sep_upper() + (step > 0 ? 1 : -1), 0, 15) + 15u) & 15u));
        else
            set.sep_lower = (uint8_t)clamp((int32_t)set.sep_lower + (step > 0 ? 1 : -1), 0, 15);
        if (set.sep != old || set.sep_lower != old_lower) {
            uint32_t f = plat_lock();
            d50_panic();
            plat_unlock(f);
            sep_apply();
        }
        break;
    }
    case SET_PRESSURE:                           /* the keys' aftertouch on or off (off: input() sends 0 once, then nothing) */
        set.flags = (uint8_t)(step > 0 ? set.flags | FLAG_PRESSURE : set.flags & ~FLAG_PRESSURE);
        break;
    case SET_CHASE:
        if ((uint32_t)(step > 0) != d50_chase_on())
            chase_set(step > 0);
        ui.redraw = 1;
        return;
    default: {
        if (k->byte >= SET_HALL) {               /* HALL: the engine takes the bytes in its next block (d50_hall) */
            i = k->byte - SET_HALL;
            srec.h.v[i] = (uint8_t)clamp((int32_t)srec.h.v[i] + step, k->lo, k->hi);
            d50_hall(srec.h.v);
            break;
        }                                   /* the MIDI settings (#51, #60, #67) */
        const uint32_t old = set.midi;
        midi_values(v);
        i = k->byte - SET_CHANNEL;
        v[i] = (uint8_t)clamp((int32_t)v[i] + (step > 0 ? 1 : -1), k->lo, k->hi);
        set.midi = (uint8_t)((v[0] & MIDI_CHANNEL) | (v[1] ? 0u : MIDI_OMNI_OFF) | (uint32_t)v[2] << MIDI_CONTROL_SHIFT |
                             (v[3] ? 0u : MIDI_LOCAL_OFF));
        midi_changed(old);
        break;
    }
    }
    set_dirty = 1;
    ui.redraw = 1;
}
/* The tempo (the CLOCK page): MIDI clock's with EXT while it comes (a tick within 1 s), else the internal one; BPM x 10 */
static void uint_text(uint32_t v, char *b);
static uint32_t text_len(const char *s);
static void text_cat(char *d, const char *s);
static const char *const div_names[6] = {"OFF", "1/4", "1/8", "1/8T", "1/16", "1/16T"};
static const uint8_t div_per_beat[6] = {0, 1, 2, 3, 4, 6};     /* the steps a quarter note */
static int clock_ext(void) { return (set.clock & CLOCK_EXT) && ext_bpm10 && plat_ms() - clk_ms < 1000u; }
static uint32_t tempo10(void)
{
    uint32_t t = clock_ext() ? ext_bpm10 : (uint32_t)(120 + set.bpm_off) * 10u;
    return t < 200u ? 200u : t > 3000u ? 3000u : t;
}
static void clock_text(char *t)                  /* "INT 120", "EXT 128" */
{
    t[0] = 0;
    text_cat(t, clock_ext() ? "EXT " : "INT ");
    uint_text((tempo10() + 5u) / 10u, t + text_len(t));
}
/* The syncs into the engine when they change (main loop): Chase Play's step and the delay types' echo, the division at the tempo */
static void clock_poll(void)
{
    static uint32_t chase_was = 1u, delay_was = 1u;
    const uint32_t t = tempo10(), c = set.clock & CLOCK_CHASE_MASK, d = (set.clock & CLOCK_DELAY_MASK) >> CLOCK_DELAY_SHIFT;
    const uint32_t chase = c ? D50_RATE * 600u / (t * div_per_beat[c]) : 0u;
    const uint32_t delay = d ? 60000000u / (t * div_per_beat[d]) : 0u;   /* hundredths of a ms */
    if (chase != chase_was || delay != delay_was) {
        chase_was = chase;
        delay_was = delay;
        d50_sync(chase, delay);
    }
}
/* A page button: its group's first page, or the next one when the page shown is already the group's (after the last the first) */
static void page_button(uint32_t group)
{
    uint32_t first = 0;
    while (pages[first].group != group)
        first++;
    if (pages[ui.page].group == group && ui.page + 1u < P_PAGES && pages[ui.page + 1u].group == group)
        ui.page++;
    else
        ui.page = (uint8_t)first;
    macro_reset();
    ui.pop_until = 0;
}
static void uint_text(uint32_t v, char *b);
/* The D-50's joystick on the play screen (#43), as its firmware has it (docs/D50-FIRMWARE.md, #58): K1 the stick's X, the balance between
 * the partials of the selected tone (that tone's common byte 47, parameter 0x66), K2 its Y, the balance between the upper and the lower
 * tone (the patch block's byte 33, parameter 0x8A, what the LCD shows as Bal). SEL's target selects the tone, as the D-50's UPPER and LOWER keys
 * (LOWER the lower, ALL and UPPER the upper). Edits of the current patch, as the edit pages' are: they last until another program is chosen, and SysEx reads
 * them back. */
enum { PATCH_COMMON_UPPER = 2u * 64u, PATCH_COMMON_LOWER = 5u * 64u, COMMON_PARTIAL_BALANCE = 47u, PATCH_TONE_BALANCE = 6u * 64u + 33u };
enum { JOY_X, JOY_Y };
static uint32_t joystick_byte(uint32_t axis)
{
    if (axis == JOY_Y)
        return PATCH_TONE_BALANCE;
    return (ui.target == T_LOWER ? PATCH_COMMON_LOWER : PATCH_COMMON_UPPER) + COMMON_PARTIAL_BALANCE;
}
static void joystick(uint32_t axis, int32_t step)
{
    char t[12];
    int32_t v = patch_edit(joystick_byte(axis), step, 0, 100);
    if (v < 0)
        return;
    if (axis == JOY_Y && (set.lcd & LCD_SHOWN))  /* (the LCD shows the tone balance itself, as Bal; the partial balance it has no place for) */
        return;
    uint_text((uint32_t)v, t);
    app_say(axis == JOY_Y ? "TONE BAL" : ui.target == T_LOWER ? "L PART BAL" : "U PART BAL", t);
}
static void joystick_to(uint32_t axis, int32_t v127)      /* a MIDI value of the axis: 0..127 over 0..100 */
{
    const uint8_t *p = d50_patch_bytes();
    int32_t d;
    if (!p)
        return;
    d = (v127 * 100 + 63) / 127 - (int32_t)p[joystick_byte(axis)];
    if (d != 0)
        joystick(axis, d);
}
#define HOME_LONG_MS 3000u
#define SAVE_LONG_MS 2000u                       /* SAVE held this long: WRITE (#83) */
#define LCD_MSG_COMPLETE 1u
#define LCD_MSG_ERROR 0x80u
static uint32_t lcd_scheme_of(void)
{
    uint32_t s = (set.lcd & LCD_SCHEME_MASK) >> LCD_SCHEME_SHIFT;
    return s < LCD_SCHEMES ? s : 0u;
}

static uint32_t text_len(const char *s)       /* (the device's str_len is not in the host or web build) */
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while ((*d++ = *s++) != 0) {
    }
}
static void uint_text(uint32_t v, char *b)
{
    char t[12];
    int i = 0, k = 0;
    do {
        t[i++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (i)
        b[k++] = t[--i];
    b[k] = 0;
}

void app_say(const char *a, const char *b)
{
    unsigned i;
    for (i = 0; i < 23u && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u;
    ui.lcd_msg = 0;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        char t[48];
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

/* MIDI out (#65), what the D-50 sends on TxCH (docs/D50-FIRMWARE.md): the patch's byte 37, B (0: the basic channel) or 1..16. The
 * FM-1's keys (0x5FA0, 0x603D: moved by Key Transpose, a note-off as velocity 0, CC 123 All Notes Off when the last is released), their
 * aftertouch (0x3232), and a patch chosen with the encoders (0x551B; not one MIDI asked for). On a TxCH change (0x58AA) the held keys'
 * note-offs and All Notes Off go out on the old channel, then CC 124 Omni Off and CC 127 Poly on the new (0x56FA). Over USB, main loop. */
static uint8_t tx_ch = 0xFFu;                    /* the channel the last went out on, 0..15; 0xFF before the first look */
static uint8_t tx_key[128];                      /* a key's sent note + 1, for its note-off; 0: none out */
static void tx(uint32_t st, uint32_t d1, uint32_t d2)   /* a USB-MIDI packet, cable 0: CIN, status, data */
{
    plat_midi_out((st >> 4 & 15u) | (st & 0xFFu) << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24);
}
static uint32_t tx_keys_out(void)
{
    uint32_t n, c = 0;
    for (n = 0; n < 128u; n++)
        c += tx_key[n] ? 1u : 0u;
    return c;
}
static void tx_check(void)                       /* TxCH from the current patch, and its change */
{
    const uint8_t *p = d50_patch_bytes();
    uint32_t t = p ? p[6u * 64u + 37u] : 0u, n;
    t = t >= 1u && t <= 16u ? t - 1u : (set.midi & MIDI_CHANNEL);
    if (tx_ch == 0xFFu) {                        /* (the first: nothing to change from) */
        tx_ch = (uint8_t)t;
        ui.tx_program = set.program;             /* (Local off: the encoders' program changes start here, #67) */
        return;
    }
    if (t == tx_ch)
        return;
    if (tx_keys_out()) {                         /* the held keys end on the old channel (0x61D6) */
        for (n = 0; n < 128u; n++)
            if (tx_key[n]) {
                tx(0x90u | tx_ch, tx_key[n] - 1u, 0);
                tx_key[n] = 0;
            }
        tx(0xB0u | tx_ch, 123u, 0);
    }
    tx_ch = (uint8_t)t;
    tx(0xB0u | tx_ch, 124u, 0);                  /* Omni Off, Poly: a receiver on it plays in mode 3 */
    tx(0xB0u | tx_ch, 127u, 0);
}
static void tx_note(uint32_t n, uint32_t vel)
{
    if (vel) {
        const int32_t s = clamp((int32_t)n + ui.transpose, 0, 127);
        if (tx_key[n])                           /* (struck again before its note-off) */
            tx(0x90u | tx_ch, tx_key[n] - 1u, 0);
        tx_key[n] = (uint8_t)(s + 1);
        tx(0x90u | tx_ch, (uint32_t)s, vel);
    } else if (tx_key[n]) {
        tx(0x90u | tx_ch, tx_key[n] - 1u, 0);
        tx_key[n] = 0;
        if (!tx_keys_out())
            tx(0xB0u | tx_ch, 123u, 0);          /* the last key up: All Notes Off (0x602D) */
    }
}

/* Local (#67, the D-50's system byte 12): with it off the keys are only sent (0x5FB4). local_key: the keys whose note sounds here, so that
 * a key pressed with Local on ends its note when it is lifted after Local went off, and Local off ends them all at once (0x5773). */
static uint8_t local_key[128];
static uint32_t local_on(void) { return !(set.midi & MIDI_LOCAL_OFF); }
static void local_keys_off(void)
{
    uint32_t n, f = plat_lock();
    for (n = 0; n < 128u; n++)
        if (local_key[n]) {
            d50_key(n, 0);
            local_key[n] = 0;
        }
    d50_pressure(0);
    plat_unlock(f);
    ui.tx_program = set.program;                 /* (the encoders' program changes start from the patch that sounds) */
}
static void note(uint32_t note, uint32_t vel)    /* main loop: the queue is the interrupt's too. The FM-1's keys: Key Transpose moves them (#64) */
{
    if (vel ? local_on() : local_key[note]) {
        uint32_t f = plat_lock();
        d50_key(note, vel);
        plat_unlock(f);
        local_key[note] = (uint8_t)(vel != 0);
    }
    tx_note(note, vel);                          /* and on TxCH (#65), whatever Local is */
}
/* The note each key started (+ 1; 0: none), which its key-up ends whatever the octave is by then. An octave change ends the held keys'
 * notes before it moves (#122): the key-up came for a note an octave away, and the one that sounded went on for ever. */
static uint8_t key_note[NKEYS];
static void key_down(uint32_t k, uint32_t n, uint32_t vel)
{
    key_note[k] = (uint8_t)(n + 1u);
    note(n, vel);
}
static void key_up(uint32_t k)
{
    if (key_note[k])
        note(key_note[k] - 1u, 0u);
    key_note[k] = 0;
}
static void octave_step(int32_t by)
{
    uint32_t k;
    for (k = 0; k < NKEYS; k++)
        key_up(k);
    set.octave = (int8_t)(set.octave + by);
    set_dirty = 1;
}

/* The internal memory kept (#22, int_step above): by itself (the FM-1 Setup page's Store Auto, the default) once SysEx has been quiet
 * INT_QUIET_MS after its last write into it and no transfer of the Data Transfer page is under way, so a whole dump is saved once; or with
 * SAVE (Store SAVE). Leaving bank 0 saves first what Auto would have (with Store SAVE, what was not saved is lost, as on a card). */
#define INT_QUIET_MS 1500u
static int int_dirty(void) { return d50_internal(0) && d50_internal_serial() != istore.saved; }
static void write_place(char *t)                 /* "WRITE I-11" .. "WRITE I-88": the place a WRITE wrote (ui.write_to) */
{
    const uint32_t p = ui.write_to - 1u;
    text_cat(t, "WRITE I-");
    t += text_len(t);
    t[0] = (char)('1' + p / 8u);
    t[1] = (char)('1' + p % 8u);
    t[2] = 0;
}
static void int_result(int r)
{
    char t[16] = "";
    if (r && ui.write_to)
        write_place(t);
    if (r)
        ui.write_to = 0;
    if (r == 1) {
        istore.failed_on = 0;
        app_say(t[0] ? t : "INTERNAL", "SAVED");
        ui.lcd_msg = LCD_MSG_COMPLETE;           /* (the LCD says it as the D-50 after a write) */
    } else if (r == -1) {
        istore.failed = istore.serial;
        istore.failed_on = 1;
        app_say(t[0] ? t : "INTERNAL", "SAVE FAILED");
        ui.lcd_msg = LCD_MSG_ERROR;              /* (Error  Reject) */
    }
}
static void int_save_start(void)
{
    uint32_t f;
    if (istore.step >= 0 || !d50_internal(0))
        return;
    istore.serial = d50_internal_serial();
    istore.step = 0;
    f = plat_lock();
    d50_panic();                                 /* (the notes end: each step stops the sound a moment) */
    plat_unlock(f);
    if (ui.write_to) {
        char t[16] = "";
        write_place(t);
        app_say(t, "SAVING");
    } else {
        app_say("INTERNAL", "SAVING");
    }
}
static void int_save_now(void)                   /* the whole save at once (before bank 0 is left) */
{
    int r = 0;
    int_save_start();
    while (istore.step >= 0)
        r = int_step();
    int_result(r);
}
static void int_poll(uint32_t now)               /* each main loop pass */
{
    const uint32_t s = d50_internal_serial();
    if (s != istore.seen) {
        istore.seen = s;
        istore.seen_ms = now;
    }
    if (istore.step >= 0) {
        int_result(int_step());
        return;
    }
    if ((set.setup & SETUP_STORE_SAVE) || !int_dirty() || now - istore.seen_ms < INT_QUIET_MS || (istore.failed_on && s == istore.failed) ||
        (ui.xfer_on && d50_transfer_state() == D50_XFER_RUN))
        return;
    int_save_start();
}
/* WRITE (#83), as the D-50's: SAVE held SAVE_LONG_MS writes the current patch with its edits (the temporary area) into its own place of
 * the internal memory (bank 1, I), and it is saved in the flash at once, whatever Store is. The cards are read-only. */
static void patch_write(void)
{
    if (istore.step >= 0)                        /* (a save under way first: the write is a new one after it) */
        int_save_now();
    if (!d50_write()) {
        app_say("WRITE", "ONLY TO BANK I");
        ui.lcd_msg = LCD_MSG_ERROR;
        return;
    }
    ui.write_to = (uint8_t)(d50_current_program() + 1u);
    int_save_start();
}
static void bank_to(uint32_t b)                  /* d50_bank, bank 0's edits kept first (Store Auto, or a save under way) */
{
    if (b != d50_current_bank() && (istore.step >= 0 || (int_dirty() && !(set.setup & SETUP_STORE_SAVE))))
        int_save_now();
    d50_bank(b);
}

static void program_step(int32_t to)         /* to: the patch over every bank, bank * 64 + program (the encoders walk them all) */
{
    uint32_t per = d50_programs(), banks = d50_banks() ? d50_banks() : 1u, n = per * banks, i;
    i = (uint32_t)(((to % (int32_t)n) + (int32_t)n) % (int32_t)n);
    set.bank = (uint8_t)(i / per);
    set.program = (uint8_t)(i % per);
    macro_reset();
    set_dirty = 1;
    bank_to(set.bank);
    d50_program(set.program);
    ui.redraw = 1;
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    int xc;
    tx_check();                                  /* MIDI out's channel, TxCH (#65) */
    touch_poll();                                /* the sensed keys' presses and velocities (lib/touch.h) */
    keys = touch_keys() | test_keys;             /* (test_keys, test_btn: SysEx cmd 15, the panel pressed from a computer) */
    btn |= test_btn;
    xc = xc_input(keys, btn);                    /* REC: XCHORD on or off; on, the keys, buttons and knobs are its own */
    for (k = 0; k < NKEYS && !xc; k++) {         /* key 0 is F3 (MIDI 53) */
        uint32_t bit = 1u << k, n = (uint32_t)(53 + (int32_t)k + 12 * set.octave);
        if ((keys & bit) && !(ui.keys & bit))
            key_down(k, n, touch_vel(k));        /* (1..127; the top row's through the LED probe, else 100) */
        else if (!(keys & bit) && (ui.keys & bit))
            key_up(k);
    }
    {                                            /* the keys' pressure as the D-50's channel aftertouch, with the MIDI 2 page's Pressure on
                                                  * (off, the default: none; many patches bend or vibrato with aftertouch, and a resting
                                                  * finger's reading wanders): the hardest-pressed held key (lib/touch.h touch_pressure, 0 at
                                                  * rest; the top row has none), below PRESS_DEAD nothing, the rest scaled to 0..127, smoothed
                                                  * (a one-pole every PRESS_MS) and sent when it moves PRESS_HYST or reaches 0. XCHORD: none */
        static uint32_t ps, pms;                 /* the smoothed value, Q8; when it was last stepped */
        uint32_t p = 0, now = plat_ms();
        if ((set.flags & FLAG_PRESSURE) && !xc_on) {
            for (k = 0; k < NKEYS; k++)
                if ((keys & 1u << k) && touch_pressure(k) > p)
                    p = touch_pressure(k);
            p = p <= PRESS_DEAD ? 0u : (p - PRESS_DEAD) * 127u / (127u - PRESS_DEAD);
        }
        if (!p) {
            ps = 0;                              /* (let go, or off: at once) */
        } else if (now - pms >= PRESS_MS) {
            pms = now;
            ps += (int32_t)((p << 8) - ps) / 4;
        }
        p = (ps + 128u) >> 8;
        if (p && p != ui.pressure && (p > ui.pressure ? p - ui.pressure : ui.pressure - p) < PRESS_HYST)
            p = ui.pressure;                     /* (a step smaller than the hysteresis: kept) */
        if (p != ui.pressure && !xc) {
            if (local_on()) {                    /* (Local off: only sent, #67) */
                uint32_t f = plat_lock();
                d50_pressure(p);
                plat_unlock(f);
            }
            tx(0xD0u | tx_ch, p, 0);             /* and on TxCH (#65, 0x3232) */
            ui.pressure = (uint8_t)p;
        }
    }
    for (k = 0; k < NB && !xc; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_OCTDN && set.octave > -2) {
            octave_step(-1);
        } else if (k == B_OCTUP && set.octave < 2) {
            octave_step(1);
        } else if (k == B_ARP) {                 /* the D-50's CHASE button: Chase Play on or off (d50.h, issue #18) */
            chase_set(!d50_chase_on());
        } else if ((k == B_EDIT || k == B_ENV || k == B_LFO || k == B_FX || k == B_SEQ) && bound) {   /* the patch's pages */
            page_button(k == B_EDIT ? G_EDIT : k == B_ENV ? G_ENV : k == B_LFO ? G_LFO : k == B_FX ? G_FX : G_SEQ);
        } else if (k == B_GLO) {                 /* the settings' pages */
            page_button(G_GLO);
        } else if (k == B_SEL) {                 /* the edit target: ALL, UPPER, LOWER */
            ui.target = (uint8_t)((ui.target + 1u) % T_TARGETS);
            macro_reset();
        } else if (k == B_HOME) {                /* (on its release, or after HOME_LONG_MS held: below) */
            ui.home_ms = plat_ms();
            ui.home_long = 0;
        } else if (k == B_SAVE && ui.page == P_XFER) {   /* the D-50's Enter on its Data Transfer menu */
            transfer_start();
            ui.save_long = 1;                    /* (this press is the menu's: nothing on its release) */
        } else if (k == B_SAVE) {                /* (on its release, or after SAVE_LONG_MS held: below) */
            ui.save_ms = plat_ms();
            ui.save_long = 0;
        }
        ui.redraw = 1;
    }
    /* SAVE (#83): a press saves the settings (and bank 1, when SysEx changed it), on its release; held SAVE_LONG_MS it is WRITE instead */
    if (xc) {
        /* (XCHORD's: SAVE, HOME and the knobs) */
    } else if ((btn & 1u << B_SAVE) && !ui.save_long && plat_ms() - ui.save_ms >= SAVE_LONG_MS) {
        ui.save_long = 1;
        patch_write();
        ui.redraw = 1;
    } else if (!(btn & 1u << B_SAVE) && (ui.btn & 1u << B_SAVE) && !ui.save_long) {
        if (int_dirty())                         /* the internal memory too, when SysEx changed it (#22; then it says SAVED) */
            int_save_start();
        if (settings_save() == 0) {
            set_dirty = 0;
            app_say("SAVED", "");
            ui.lcd_msg = LCD_MSG_COMPLETE;       /* (the LCD says it as the D-50 after WRITE) */
        } else {
            app_say("SAVE", "FAILED");
        }
        ui.redraw = 1;
    }
    /* HOME: a press shows the preset browser; held HOME_LONG_MS it shows the D-50's LCD there instead (folded, issue #26), or hides it */
    if (xc) {
    } else if ((btn & 1u << B_HOME) && !ui.home_long && plat_ms() - ui.home_ms >= HOME_LONG_MS) {
        ui.home_long = 1;
        set.lcd = (uint8_t)(set.lcd & LCD_SHOWN ? set.lcd & ~LCD_SHOWN : set.lcd | LCD_FOLDED);
        set_dirty = 1;
        ui.page = P_HOME;
        macro_reset();
        app_say("LCD", set.lcd & LCD_SHOWN ? "ON" : "OFF");
    } else if (!(btn & 1u << B_HOME) && (ui.btn & 1u << B_HOME) && !ui.home_long) {
        if (ui.page != P_HOME)
            macro_reset();
        ui.page = P_HOME;
        ui.redraw = 1;
    }
    for (k = 0; k < 2u; k++) {                   /* CC81 the tone balance (Y), CC82 the selected tone's partial balance (X) (#58) */
        int32_t v = joy_asked[k];
        if (v >= 0) {
            joy_asked[k] = -1;
            joystick_to(k == 0u ? JOY_Y : JOY_X, v);
        }
    }
    {                                            /* CC 124/125: the MIDI Channel page's Omni, as the D-50's MIDI-1 page (#59) */
        int32_t o = omni_asked;
        if (o >= 0) {
            omni_asked = -1;
            if ((uint32_t)o != ((set.midi & MIDI_OMNI_OFF) ? 0u : 1u)) {
                const uint32_t old = set.midi;
                set.midi = (uint8_t)(o ? set.midi & ~MIDI_OMNI_OFF : set.midi | MIDI_OMNI_OFF);
                midi_changed(old);               /* (mono plays as mode 4 only with omni off: #60) */
                set_dirty = 1;
                ui.redraw = 1;
            }
            app_say("OMNI", o ? "ON" : "OFF");
        }
    }
    {                                            /* Master Tune set by RPN 1 (#66): the TUNE/FUNCTION page follows */
        static unsigned seen;
        const unsigned v = d50_midi_tune();
        if (v >> 8 != seen >> 8) {
            seen = v;
            ui.tune_off = (int8_t)((int32_t)(v & 255u) - 50);
            ui.redraw = 1;
        }
    }
    {                                            /* Active Sensing lost (#68): the sender or the cable is gone */
        const uint32_t last = sensing_ms;        /* (read before the time: a message landing between them cannot look 4 billion ms old) */
        if (sensing_on && (int32_t)(plat_ms() - last) >= (int32_t)SENSING_MS) {
            uint32_t f = plat_lock(), lost = sensing_on && sensing_ms == last;
            if (lost) {
                sensing_on = 0;
                d50_sensing_lost();
            }
            plat_unlock(f);
            if (lost)
                app_say("MIDI", "SENSING LOST");
        }
    }
    {                                            /* CC 122: the MIDI Channel page's Local, as the D-50's MIDI-1 page (#67) */
        int32_t l = local_asked;
        if (l >= 0) {
            local_asked = -1;
            if ((uint32_t)l != local_on()) {
                const uint32_t old = set.midi;
                set.midi = (uint8_t)(l ? set.midi & ~MIDI_LOCAL_OFF : set.midi | MIDI_LOCAL_OFF);
                midi_changed(old);
                set_dirty = 1;
                ui.redraw = 1;
            }
            app_say("LOCAL", l ? "ON" : "OFF");
        }
    }
    if (mode_said) {                             /* CC 126/127 (#60) */
        char t[8] = "POLY";
        mode_said = 0;
        if (mono_m) {
            t[0] = (char)('0' + mono_m);
            t[1] = ' ';
            t[2] = 'C';
            t[3] = 'H';
            t[4] = 0;
        }
        app_say(mono_m ? "MONO" : "MIDI", t);
        ui.redraw = 1;
    }
    {                                            /* K1..K4: the page's knobs (the preset browser's too: pages[P_HOME]) */
        static const uint8_t knob[4] = {EN_K1, EN_K2, EN_K3, EN_K4};
        for (k = 0; k < 4u && !xc; k++)
            if ((e = plat_enc(knob[k])) != 0)
                knob_edit(k, &pages[ui.page].k[k], knob_accel(k, &pages[ui.page].k[k], e));
    }
    if (!xc && ((e = plat_enc(EN_SELECT)) != 0 || (e = plat_enc(EN_PRESET)) != 0)) {
        if (local_on()) {
            program_step((int32_t)(set.bank * d50_programs() + set.program) + e);
            tx_check();                          /* the new patch's TxCH first, then its program change on it (0x25B6, #65) */
            tx(0xC0u | tx_ch, set.program, 0);
            ui.tx_program = set.program;
        } else {                                 /* Local off: only the program change goes out, the sound stays (0x25B6, #67) */
            char t[4];
            ui.tx_program = (uint8_t)(((int32_t)ui.tx_program + e % 64 + 64) % 64);
            tx(0xC0u | tx_ch, ui.tx_program, 0);
            t[0] = (char)('1' + ui.tx_program / 8u);
            t[1] = (char)('1' + ui.tx_program % 8u);
            t[2] = 0;
            app_say("PROG OUT", t);
        }
    }
    if (program_asked >= 0) {
        int32_t p = program_asked, b = bank_asked >= 0 ? bank_asked : (int32_t)set.bank;
        program_asked = -1;
        if (b >= (int32_t)(d50_banks() ? d50_banks() : 1u))
            b = set.bank;                        /* (a bank there is not: the current one) */
        program_step(b * (int32_t)d50_programs() + p % (int32_t)d50_programs());
    }
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    if (xc_on)
        return;                                  /* (XCHORD's lights: xc_d50.c) */
    plat_glow(1);
    plat_leds(btn | (set_dirty || ((set.setup & SETUP_STORE_SAVE) && int_dirty()) ? 1u << B_SAVE : 0u), keys);
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------- the FM-1 view's large text (#107) --- */
/* The screen's colours (owner-approved): a near-black green background, darker cells, the LCD's green for the text, a darker green for the
 * labels, a pale green for the values, and the D-50 logo's blue for the bars, the target chip and the popup's title */
#define UI_BG RGB(0x0B, 0x0E, 0x0B)
#define UI_CELL RGB(0x12, 0x16, 0x12)
#define UI_TEXT RGB(0x8C, 0xE6, 0x5A)
#define UI_LABEL RGB(0x5F, 0xAE, 0x3E)
#define UI_VALUE RGB(0xC8, 0xF7, 0xA8)
#define UI_BLUE RGB(0x4F, 0x9B, 0xE8)
#define UI_TRACK RGB(0x1D, 0x2A, 0x3A)
#define UI_RED RGB(0xF0, 0x40, 0x38)                  /* reverb type 33, Dragonfly Hall: ours, not a D-50 type (type_colour) */
/* The screen's bands: the header (0..31, as before), the middle (the patch, or the D-50's LCD) and the status lines below */
#define VIEW_MID_Y 34u
#define VIEW_MID_H 144u
#define VIEW_LOW_Y 180u
#define VIEW_LOW_H 60u

static uint32_t view_glyph(const view_face_t *f, uint32_t ch)
{
    if (ch < f->first || ch > f->last)
        ch = ch >= 'a' && ch <= 'z' && f->last < 'a' ? ch - 32u : '?';
    if (ch < f->first || ch > f->last)
        ch = '?';
    return ch - f->first;
}
static int32_t view_width(const view_face_t *f, const char *s, uint32_t n)
{
    int32_t w = 0;
    for (; n && *s; s++, n--)
        w += f->adv[view_glyph(f, (uint8_t)*s)];
    return w;
}
/* n characters of s at (x, y), y the line's top, each pixel's coverage blended over the canvas (as cv_text); returns the end x */
static int32_t view_text_n(int32_t x, int32_t y, const view_face_t *f, const char *s, uint32_t n, uint16_t c)
{
    const uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    for (; n && *s; s++, n--) {
        const uint32_t gi = view_glyph(f, (uint8_t)*s);
        const uint8_t *d = f->data + f->off[gi];
        const int32_t bx = x + (int8_t)d[0], by = y + d[1] + cv_oy;
        const uint32_t w = d[2], rows = d[3], bpr = (w + 1u) / 2u;
        uint32_t i, j;
        d += 4;
        for (j = 0; j < rows; j++) {
            const int32_t py = by + (int32_t)j;
            if (py < cv_y0 || py >= cv_y1)
                continue;
            for (i = 0; i < w; i++) {
                const int32_t px = bx + (int32_t)i;
                const uint32_t a = (uint32_t)(d[j * bpr + i / 2u] >> (i & 1u ? 0 : 4)) & 15u;
                uint16_t *q;
                if (!a || (uint32_t)px >= cv_w)
                    continue;
                q = &cv_px[(uint32_t)py * cv_w + (uint32_t)px];
                if (a == 15u) {
                    *q = swap16(c);
                } else {
                    const uint32_t bg = swap16(*q), br = bg >> 11, bgg = (bg >> 5) & 63u, bb = bg & 31u;
                    *q = swap16(((r * a + br * (15u - a)) / 15u) << 11 | ((g * a + bgg * (15u - a)) / 15u) << 5 |
                                (b * a + bb * (15u - a)) / 15u);
                }
            }
        }
        x += f->adv[gi];
    }
    return x;
}
static int32_t view_text(int32_t x, int32_t y, const view_face_t *f, const char *s, uint16_t c)
{
    return view_text_n(x, y, f, s, 0xFFFFu, c);
}
/* a status item in M (#107: twice its first size): its label in grey, a space, its value in white; returns the end x
 * (without draw: where it would end) */
static int32_t view_item(int32_t x, int32_t y, const char *label, const char *value, int draw)
{
    const int32_t sp = (int32_t)text_w(&FONT_M, " ");
    if (!draw)
        return x + (int32_t)text_w(&FONT_M, label) + sp + (int32_t)text_w(&FONT_M, value);
    x = cv_text(x, y, &FONT_M, label, UI_LABEL);
    return cv_text(x + sp, y, &FONT_M, value, UI_TEXT);
}
/* The patch name in the large face, on one line or two (#107): a break at a space first, else after a hyphen or before a
 * capital that follows a small letter (DigitalNative/Dance), the two lines as even as they can be; else as much as fits */
static void view_name(const char *name)
{
    const uint8_t *hg = VIEW_NAME.data + VIEW_NAME.off['H' - VIEW_NAME.first];   /* the capitals' top row and height */
    const int32_t maxw = 228, top = hg[1], cap = hg[3], pitch = cap + 14;
    uint32_t n = 0, i, best = 0, kind;
    int32_t bw = 0x7FFFFFFF;
    while (name[n])
        n++;
    while (n && name[n - 1] == ' ')
        n--;
    if (view_width(&VIEW_NAME, name, n) <= maxw) {
        view_text_n(6, (int32_t)(VIEW_MID_H - (uint32_t)(cap + 10)) / 2 - top, &VIEW_NAME, name, n, UI_TEXT);
        return;
    }
    for (kind = 0; kind < 2u && !best; kind++)   /* 0: the spaces, 1: hyphens and capitals */
        for (i = 1; i < n; i++) {
            const int at_space = name[i] == ' ';
            const int other = name[i - 1] == '-' ||
                              (name[i] >= 'A' && name[i] <= 'Z' && name[i - 1] >= 'a' && name[i - 1] <= 'z');
            uint32_t j = i;
            int32_t w1, w2, m;
            if (kind == 0u ? !at_space : !other)
                continue;
            while (j < n && name[j] == ' ')
                j++;
            w1 = view_width(&VIEW_NAME, name, i);
            w2 = view_width(&VIEW_NAME, name + j, n - j);
            m = w1 > w2 ? w1 : w2;
            if (m <= maxw && m < bw) {
                bw = m;
                best = i;
            }
        }
    if (!best)                                   /* no break fits: as many characters as fit, then the rest */
        for (best = n - 1u; best > 1u && view_width(&VIEW_NAME, name, best) > maxw; best--)
            ;
    {
        const int32_t y = (int32_t)(VIEW_MID_H - (uint32_t)(pitch + cap + 10)) / 2 - top;
        uint32_t j = best;
        while (j < n && name[j] == ' ')
            j++;
        view_text_n(6, y, &VIEW_NAME, name, best, UI_TEXT);
        view_text_n(6, y + pitch, &VIEW_NAME, name + j, n - j, UI_TEXT);
    }
}

/* the D-50's 11..88; with several banks "2-37" (issue #7) */
static void patch_number(char *t, uint32_t p)
{
    uint32_t j = 0;
    if (d50_banks() > 1u) {
        t[j++] = (char)('1' + set.bank);
        t[j++] = '-';
    }
    t[j++] = (char)('1' + p / 8u);
    t[j++] = (char)('1' + p % 8u);
    t[j] = 0;
}
/* ------------------------------------------------------------------- the pages' screen --- */
/* The reverb's types by the D-50 Owner's Manual's names: 1..16 the D-50's own, 17..32 the factory reverb data's, which the engine plays
 * for them whatever the bank (d5_effects.h kReverbTypes), then 33 ours, Dragonfly Hall (d50/hall.h, d5_effects.h kReverbAltType), shown in
 * UI_RED so it is not taken for a D-50 type (a real D-50 has no such type: a dump sends it as 3, Large Hall, d50.cpp value_out); the
 * chorus's eight (d5_effects.h kChorusTypes, Owner's Manual p. 29) */
#define REVERB_HALL 32
static const char *const reverb_names[REVERB_HALL + 1] = {
    "Small Hall", "Medium Hall", "Large Hall", "Chapel", "Box", "Small Metal Room", "Small Room", "Medium Room", "Medium Large Room",
    "Large Room", "Single Delay", "Cross Delay", "Cross Delay", "Cross Delay", "Short Gate", "Long Gate", "Bright Hall", "Large Cave",
    "Steel Pan", "Delay", "Delay", "Cross Delay", "Cross Delay", "Cross Delay", "Gate Reverb", "Reverse Gate", "Reverse Gate", "Slap Back",
    "Slap Back", "Slap Back", "Twisted Space", "Space", "Dragonfly Hall"};
static const char *const chorus_names[8] = {"Chorus 1", "Chorus 2", "Flanger 1", "Flanger 2", "Feedback Chorus", "Tremolo",
                                            "Chorus Tremolo", "Dimension"};
static const char *type_name(const knob_t *k, int32_t v)
{
    return v < 0 ? "-" : k->show == S_RTYPE ? reverb_names[v > REVERB_HALL ? REVERB_HALL : v] : chorus_names[v & 7];
}
static uint16_t type_colour(const knob_t *k, int32_t v)   /* a type's name and number: UI_RED for the hall, not a D-50 type */
{
    return k->show == S_RTYPE && v == REVERB_HALL ? UI_RED : UI_VALUE;
}
/* A knob's value as the page shows it (t: 12 characters at least) */
static void knob_text(const knob_t *k, int32_t v, char *t)
{
    static const char *const keymode[9] = {"WHOLE", "DUAL", "SPLIT", "SEP", "WHOL-S", "DUAL-S", "SPL-US", "SPL-LS", "SEP-S"};   /* 0x7C80 */
    static const char *const chase[3] = {"U-L", "U-L-L", "U-L-U"};                           /* (0x7B98) */
    static const char *const control[3] = {"B.CH", "G.CH", "MDEOFF"};                         /* (0x7CB6) */
    static const char *const xfer[4] = {"DUMP", "LOAD", "DUMP.O", "LOAD.O"};                 /* d50.h D50_XFER_* */
    static const char *const xstate[3] = {"START", "WAITING", "SENDING"};
    static const char notes[] = "C C#D D#E F F#G G#A A#B ";                                 /* 2 each (0x3F35) */
    /* the EQ's tables, 3 each (0x7B1D): the high Q 0..8, then the frequencies: the low 0..15 (Hz) from the first, the high 0..21 (kHz) from
     * the ninth */
    static const char eq_q[] = "0.30.50.71.01.42.03.04.26.0";
    static const char eq_f[] = "63 74 88 105125150175210250300350420500600700840" "1.01.21.41.72.02.42.83.44.04.85.76.78.09.5";
    uint32_t n = 0, a;
    const char *s = 0;
    t[0] = 0;
    if (v < 0) {
        t[0] = '-';
        t[1] = 0;
        return;
    }
    switch (k->show) {
    case S_NUM1:
    case S_RTYPE:
    case S_CTYPE: uint_text((uint32_t)v + 1u, t); return;
    case S_CHASE: s = chase[v]; break;
    case S_ONOFF: s = v ? "ON" : "OFF"; break;
    case S_CONTROL: s = control[v]; break;
    case S_STORE: s = v ? "SAVE" : "AUTO"; break;
    case S_KEYMODE: s = keymode[v]; break;
    case S_OUTPUT: s = v ? "D-50" : "MIXED"; break;
    case S_METRE:
    case S_MS:
        uint_text((uint32_t)v, t);
        text_cat(t, k->show == S_METRE ? "m" : "ms");
        return;
    case S_SEC:                                  /* tenths of a second */
        uint_text((uint32_t)v / 10u, t);
        n = text_len(t);
        t[n++] = '.';
        t[n++] = (char)('0' + (uint32_t)v % 10u);
        t[n++] = 's';
        t[n] = 0;
        return;
    case S_SRC: s = v ? "EXT" : "INT"; break;
    case S_DIV: s = div_names[v > 5 ? 0 : v]; break;
    case S_CTIME:                                /* (Chase sync on: the division in place of the patch's Time) */
        if (set.clock & CLOCK_CHASE_MASK) {
            s = div_names[(set.clock & CLOCK_CHASE_MASK) > 5u ? 0u : set.clock & CLOCK_CHASE_MASK];
            break;
        }
        uint_text((uint32_t)v, t);
        return;
    case S_XFER: s = xfer[v]; break;
    case S_XSTATE: s = xstate[v]; break;
    case S_LF:
    case S_HF:
    case S_HQ:
        s = k->show == S_HQ ? eq_q + 3 * v : eq_f + 3 * (v + (k->show == S_HF ? 8 : 0));
        for (n = 0; n < 3u && s[n] != ' '; n++)
            t[n] = s[n];
        if (k->show == S_HF)
            t[n++] = 'K';
        t[n] = 0;
        return;
    case S_NOTE:                                 /* the split point 0..60: C2 .. C7 */
        a = 36u + (uint32_t)v;
        t[n++] = notes[2u * (a % 12u)];
        if (notes[2u * (a % 12u) + 1u] == '#')
            t[n++] = '#';
        t[n++] = (char)('0' + a / 12u - 1u);
        t[n] = 0;
        return;
    case S_TUNE: {                               /* 0..100 as 427.5 .. 452.6 Hz (0.251 Hz a step) */
        const uint32_t hz = 4275u + (uint32_t)v * 251u / 100u;
        uint_text(hz / 10u, t);
        n = text_len(t);
        t[n++] = '.';
        t[n++] = (char)('0' + hz % 10u);
        t[n] = 0;
        return;
    }
    case S_GAIN:
    case S_CURVE:
    case S_SIGNED: {                             /* (signed about the middle) */
        const int32_t m = k->show == S_GAIN ? 12 : k->show == S_CURVE ? 5 : 12, d = v - m;
        t[0] = d < 0 ? '-' : d > 0 ? '+' : 0;
        t[1] = 0;
        uint_text((uint32_t)(d < 0 ? -d : d), t + text_len(t));
        return;
    }
    default: uint_text((uint32_t)v, t); return;
    }
    while (s[n] && n < 11u) {
        t[n] = s[n];
        n++;
    }
    t[n] = 0;
}
/* The screen's bands for a page: the header (the title, the chip), the knobs' two rows, the footer (the patch, the page) */
#define PG_HEAD_H 40
#define PG_ROW_H 84
#define PG_FOOT_Y (PG_HEAD_H + 2 * PG_ROW_H)
#define PG_FOOT_H (240 - PG_FOOT_Y)
/* s in the largest face that fits w (VIEW_NAME, L, M, B), its capitals' top at y + the space's middle (h high) */
static void big_text(int32_t x, int32_t y, int32_t w, int32_t h, const char *s, uint16_t c)
{
    const uint8_t *hg = VIEW_NAME.data + VIEW_NAME.off['H' - VIEW_NAME.first];
    if (view_width(&VIEW_NAME, s, 0xFFFFu) <= w) {
        view_text(x, y + (h - (int32_t)hg[3]) / 2 - (int32_t)hg[1], &VIEW_NAME, s, c);
    } else if ((int32_t)text_w(&FONT_L, s) <= w) {
        cv_text(x, y + (h - (int32_t)FONT_L.h) / 2, &FONT_L, s, c);
    } else if ((int32_t)text_w(&FONT_M, s) <= w) {
        cv_text(x, y + (h - (int32_t)FONT_M.h) / 2, &FONT_M, s, c);
    } else {
        cv_text(x, y + (h - (int32_t)FONT_B.h) / 2, &FONT_B, s, c);
    }
}
/* The popup's name (pop_draw): on one line in the largest face that fits, else on two (a break at a space) */
static int32_t pop_width(uint32_t face, const char *s, uint32_t n)
{
    char b[24];
    uint32_t i;
    if (face == 0u)
        return view_width(&VIEW_NAME, s, n);
    for (i = 0; i < n && s[i] && i < sizeof b - 1u; i++)
        b[i] = s[i];
    b[i] = 0;
    return (int32_t)text_w(face == 1u ? &FONT_L : &FONT_M, b);
}
static void pop_line(uint32_t face, int32_t y, const char *s, uint32_t n, uint16_t c)   /* centred, y the capitals' top, colour c */
{
    const uint8_t *hg = VIEW_NAME.data + VIEW_NAME.off['H' - VIEW_NAME.first];
    const int32_t x = (240 - pop_width(face, s, n)) / 2;
    char b[24];
    uint32_t i;
    if (face == 0u) {
        view_text_n(x, y - (int32_t)hg[1], &VIEW_NAME, s, n, c);
        return;
    }
    for (i = 0; i < n && s[i] && i < sizeof b - 1u; i++)
        b[i] = s[i];
    b[i] = 0;
    cv_text(x, y - (face == 1u ? 6 : 4), face == 1u ? &FONT_L : &FONT_M, b, c);
}
/* The type's name over the page while its knob turns (ui.pop_until): a 240 x 144 box from PG_HEAD_H + 12 */
static void pop_draw(void)
{
    const knob_t *k = &pages[ui.page].k[ui.pop_knob & 3u];
    const int32_t v = knob_value(k);
    const char *name = type_name(k, v);
    char t[24];
    uint32_t face, n = text_len(name), i, best;
    cv_begin(240, 144, UI_BG);
    cv_rect(4, 0, 232, 144, UI_BLUE);
    cv_rect(6, 2, 228, 140, UI_CELL);
    t[0] = 0;
    text_cat(t, k->show == S_RTYPE ? "REVERB " : "CHORUS ");
    uint_text((uint32_t)(v < 0 ? 0 : v) + 1u, t + text_len(t));
    cv_text((240 - (int32_t)text_w(&FONT_B, t)) / 2, 12, &FONT_B, t, UI_BLUE);
    for (face = 0; face < 3u; face++) {
        if (pop_width(face, name, n) <= 220) {
            pop_line(face, 64, name, n, type_colour(k, v));
            break;
        }
        for (best = 0, i = 1; i < n; i++)        /* two lines: the most even break at a space where both fit */
            if (name[i] == ' ' && pop_width(face, name, i) <= 220 && pop_width(face, name + i + 1, n - i - 1u) <= 220 &&
                (!best || (i > n / 2 ? i - n / 2 : n / 2 - i) < (best > n / 2 ? best - n / 2 : n / 2 - best)))
                best = i;
        if (best) {
            pop_line(face, 46, name, best, type_colour(k, v));
            pop_line(face, 96, name + best + 1, n - best - 1u, type_colour(k, v));
            break;
        }
    }
    cv_blit(0, PG_HEAD_H + 12);
}
/* A row of the knobs' grid (r 0: K1 K2, 1: K3 K4), h high from y: each knob's label, its value large, a bar for where it is in its range */
static void knob_row(const gpage_t *g, uint32_t r, int32_t y, int32_t h)
{
    char t[40];
    uint32_t i;
    cv_begin(240, (uint32_t)h, UI_BG);
    for (i = 0; i < 2u; i++)                     /* the two cells, a gap of the background around them */
        cv_rect((int32_t)i * 120 + 2, 2, 116, h - 4, UI_CELL);
    for (i = 0; i < 2u; i++) {
        const knob_t *k = &g->k[2u * r + i];
        const int32_t x0 = (int32_t)i * 120 + 8, v = k->where == W_NONE ? -1 : knob_value(k);
        cv_text(x0, 4, &FONT_XS, k->label, UI_LABEL);
        knob_text(k, v, t);
        if ((k->show == S_RTYPE || k->show == S_CTYPE) && v >= 0 && (int32_t)text_w(&FONT_M, type_name(k, v)) <= 104) {
            t[0] = 0;                            /* (the name, where it fits) */
            text_cat(t, type_name(k, v));
        }
        big_text(x0, 20, 104, h - 34, t, v < 0 ? UI_LABEL : type_colour(k, v));
        if (v >= 0 && k->hi > k->lo && k->show != S_XSTATE && !(k->show == S_CTIME && (set.clock & CLOCK_CHASE_MASK))) {
            cv_rect(x0, h - 10, 104, 4, UI_TRACK);
            cv_rect(x0, h - 10, 104 * (v - k->lo) / (k->hi - k->lo), 4, UI_BLUE);
        }
    }
    cv_blit(0, (uint32_t)y);
}
/* The preset browser (HOME): the load and the octave above, the patch's number and name large, then the four knobs' grid */
#define HM_HEAD_H 24
#define HM_PATCH_H 72
#define HM_ROW_H 72
static void home_draw(void)
{
    char v[12], t[32];
    const char *name = d50_program_name(set.program);
    uint32_t n;
    int32_t x;
    cv_begin(240, HM_HEAD_H, UI_BG);
    if (plat_ms() < ui.msg_until) {
        x = cv_text(8, 4, &FONT_B, ui.msg[0], UI_TEXT);
        cv_text(x + 8, 4, &FONT_B, ui.msg[1], UI_VALUE);
    } else {
        uint_text(d50_voices_sounding(), v);
        x = cv_text(8, 4, &FONT_B, "VOICES", UI_LABEL);
        x = cv_text(x + 6, 4, &FONT_B, v, UI_TEXT);
        uint_text(plat_cpu_pct(), v);
        text_cat(v, "%");
        x = cv_text(x + 14, 4, &FONT_B, "CPU", UI_LABEL);
        cv_text(x + 6, 4, &FONT_B, v, UI_TEXT);
        v[0] = set.octave < 0 ? '-' : set.octave > 0 ? '+' : 0;
        v[1] = 0;
        uint_text((uint32_t)(set.octave < 0 ? -set.octave : set.octave), v + text_len(v));
        x = 232 - (int32_t)text_w(&FONT_B, v);
        cv_text(x, 4, &FONT_B, v, UI_TEXT);
        cv_text(x - 6 - (int32_t)text_w(&FONT_B, "OCT"), 4, &FONT_B, "OCT", UI_LABEL);
    }
    cv_rect(0, HM_HEAD_H - 1, 240, 1, UI_CELL);
    cv_blit(0, 0);
    cv_begin(240, HM_PATCH_H, UI_BG);
    patch_number(t, set.program);
    x = cv_text(8, 0, &FONT_L, t, UI_VALUE);
    if (d50_chase_on())
        cv_text(x + 12, 10, &FONT_XS, "CHASE", UI_BLUE);
    clock_text(t);                               /* the tempo at the right: "INT 120", "EXT 128" */
    cv_text(232 - (int32_t)text_w(&FONT_B, t), 8, &FONT_B, t, UI_LABEL);
    for (n = 0; name[n] && n < sizeof t - 1u; n++)
        t[n] = name[n];
    while (n && t[n - 1u] == ' ')
        n--;
    t[n] = 0;
    big_text(8, 32, 224, 36, t, UI_TEXT);
    cv_rect(0, HM_PATCH_H - 1, 240, 1, UI_CELL);
    cv_blit(0, HM_HEAD_H);
    knob_row(&pages[P_HOME], 0, HM_HEAD_H + HM_PATCH_H, HM_ROW_H);
    knob_row(&pages[P_HOME], 1, HM_HEAD_H + HM_PATCH_H + HM_ROW_H, HM_ROW_H);
}
static void page_draw(void)
{
    const gpage_t *g = &pages[ui.page];
    static const char *const targets[T_TARGETS] = {"ALL", "UPPER", "LOWER"};
    const char *chip = g->chip == CHIP_TARGET ? targets[ui.target] : g->chip == CHIP_PATCH ? "PATCH" : "GLOBAL";
    char t[40];
    uint32_t i, r, first = 0, count = 0;
    int32_t x, cw;
    cv_begin(240, PG_HEAD_H, UI_BG);           /* the header: the title large (or a message), the chip at the right */
    cw = (int32_t)text_w(&FONT_B, chip) + 14;
    cv_rect(232 - cw, 8, cw, 24, UI_BLUE);
    cv_text(232 - cw + 7, 12, &FONT_B, chip, UI_BG);
    if (plat_ms() < ui.msg_until) {
        x = cv_text(8, 12, &FONT_B, ui.msg[0], UI_TEXT);
        cv_text(x + 8, 12, &FONT_B, ui.msg[1], UI_VALUE);
    } else if ((int32_t)text_w(&FONT_L, g->title) <= 232 - cw - 16) {
        cv_text(8, (PG_HEAD_H - (int32_t)FONT_L.h) / 2, &FONT_L, g->title, UI_TEXT);
    } else {
        cv_text(8, (PG_HEAD_H - (int32_t)FONT_M.h) / 2, &FONT_M, g->title, UI_TEXT);
    }
    cv_rect(0, PG_HEAD_H - 1, 240, 1, UI_CELL);
    cv_blit(0, 0);
    if (ui.pop_until) {                          /* the popup, the rows around it blank */
        cv_begin(240, 12, UI_BG);
        cv_blit(0, PG_HEAD_H);
        cv_blit(0, PG_HEAD_H + 12 + 144);
        pop_draw();
    }
    for (r = 0; r < 2u && !ui.pop_until; r++)   /* the knobs: K1 K2 above, K3 K4 below */
        knob_row(g, r, PG_HEAD_H + (int32_t)r * PG_ROW_H, PG_ROW_H);
    cv_begin(240, PG_FOOT_H, UI_BG);           /* the footer: the patch's number and name, the page in its group */
    for (i = 0; i < P_PAGES; i++)
        if (pages[i].group == g->group) {
            if (!count)
                first = i;
            count++;
        }
    uint_text(ui.page - first + 1u, t);
    text_cat(t, "/");
    uint_text(count, t + text_len(t));
    x = 232 - (int32_t)text_w(&FONT_B, t);
    cv_text(x, (PG_FOOT_H - (int32_t)FONT_B.h) / 2, &FONT_B, t, UI_LABEL);
    patch_number(t, set.program);
    if (bound) {
        const char *name = d50_program_name(set.program);
        uint32_t n = text_len(t);
        t[n++] = ' ';
        for (i = 0; name[i] && n < sizeof t - 1u; i++)
            t[n++] = name[i];
        while (n && t[n - 1u] == ' ')
            n--;
        t[n] = 0;
        while (n && (int32_t)text_w(&FONT_B, t) > x - 16)   /* (what fits before the page) */
            t[--n] = 0;
    }
    cv_text(8, (PG_FOOT_H - (int32_t)FONT_B.h) / 2, &FONT_B, t, UI_TEXT);
    cv_blit(0, (uint32_t)PG_FOOT_Y);
}
static void draw(void)
{
    char t[32];
    uint32_t now = plat_ms(), p = set.program;
    const int own_view = bound && !ui.boot_until && !(set.lcd & LCD_SHOWN);   /* the FM-1 view */
    static uint8_t paged;                        /* the last screen was a page's: its bands are not the browser's */
    if (ui.page != P_HOME && !ui.boot_until) {   /* a page (EDIT, ENV, LFO, FX, SEQ, GLO): page_draw */
        page_draw();
        paged = 1;
        return;
    }
    if (own_view && ui.page == P_HOME) {         /* the preset browser: home_draw */
        home_draw();
        paged = 1;
        return;
    }
    if (paged) {                                 /* (the rows between the browser's bands) */
        paged = 0;
        lcd_fill(0, 0, 240, 240, UI_BG);
    }
    cv_begin(240, 32, UI_BG);
    if (now < ui.msg_until && !(bound && (set.lcd & LCD_SHOWN))) {   /* (with the LCD, the message is in it) */
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], UI_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], UI_VALUE);
    } else if (own_view) {                       /* the FM-1 view (#107): the patch number large, then D-50 at the right */
        int32_t x;
        patch_number(t, p);
        x = cv_text(8, 0, &FONT_L, t, UI_VALUE);
        if (d50_chase_on())
            cv_text(x + 12, 10, &FONT_XS, "CHASE", UI_VALUE);
        cv_text(232 - (int32_t)text_w(&FONT_B, "D-50"), 6, &FONT_B, "D-50", UI_TEXT);
    } else {
        cv_text(10, 6, &FONT_B, "D-50", UI_TEXT);
        cv_text(70, 10, &FONT_XS, "fm1-base", UI_LABEL);
        if ((set.lcd & LCD_SHOWN) && d50_banks() > 1u) {   /* (the LCD says I or C: which card is this screen's to say) */
            char b[8] = "BANK  ";
            b[5] = (char)('1' + set.bank);
            cv_text(120, 10, &FONT_XS, b, UI_LABEL);
        }
        if (d50_chase_on())
            cv_text(180, 10, &FONT_XS, "CHASE", UI_VALUE);
    }
    cv_blit(0, 0);
    cv_begin(240, VIEW_MID_H, UI_BG);
    if (ui.boot_until) {                         /* the D-50's power-on message (#81): always the LCD at true size, whatever the view */
        uint32_t pitch = lcd_pitch();
        lcd_scheme = lcd_scheme_of();
        lcd_boot_screen();
        lcd_draw((int32_t)(VIEW_MID_H - lcd_height(pitch)) / 2, pitch);
    } else if (!bound) {
        cv_text(10, 20, &FONT_M, "NO D-50 DATA", UI_VALUE);
    } else if (set.lcd & LCD_SHOWN) {            /* the D-50's play screen (HOME held: issues #23, #26); bank 1 the internal memory, the
                                                  * others cards */
        uint32_t pitch = lcd_pitch();
        const uint8_t *pb = d50_patch_bytes();
        lcd_scheme = lcd_scheme_of();
        if (!pb)
            lcd_clear();
        else
            lcd_play_screen(set.bank ? 'C' : 'I', p, pb);
        if (now < ui.msg_until) {
            if (ui.lcd_msg & LCD_MSG_ERROR)
                lcd_error_screen(ui.lcd_msg & ~LCD_MSG_ERROR);
            else if (ui.lcd_msg == LCD_MSG_COMPLETE)
                lcd_complete_screen();
            else
                lcd_message(ui.msg[0], ui.msg[1]);
        }
        if (set.lcd & LCD_TRUE)
            lcd_draw((int32_t)(VIEW_MID_H - lcd_height(pitch)) / 2, pitch);
        else
            lcd_draw_folded((int32_t)(VIEW_MID_H - LCD_FOLDED_HEIGHT) / 2);
    } else {
        view_name(d50_program_name(p));          /* the FM-1 view (#107): the name large, on one line or two */
    }
    cv_blit(0, VIEW_MID_Y);
    cv_begin(240, VIEW_LOW_H, UI_BG);          /* the status (#107): two lines in M, twice the size they had */
    {
        char v[12];
        int32_t w;
        uint_text(d50_voices_sounding(), v);
        view_item(8, 2, "VOICES", v, 1);
        {                                        /* (the right-hand item's label only when it fits beside the left-hand one) */
            const int32_t end = view_item(8, 0, "VOICES", v, 0) + 14;
            uint_text(plat_cpu_pct(), v);
            text_cat(v, "%");
            w = view_item(0, 0, "CPU", v, 0);
            if (232 - w >= end)
                view_item(232 - w, 2, "CPU", v, 1);
            else
                cv_text(232 - (int32_t)text_w(&FONT_M, v), 2, &FONT_M, v, UI_TEXT);
        }
        v[0] = set.octave < 0 ? '-' : set.octave > 0 ? '+' : 0;
        v[1] = 0;
        uint_text((uint32_t)(set.octave < 0 ? -set.octave : set.octave), v + text_len(v));
        view_item(8, 30, "OCT", v, 1);
        uint_text(d50_voice_limit(), v);
        w = view_item(0, 30, d50_reverb() ? "LIMIT" : "DRY", v, 0);
        view_item(232 - w, 30, d50_reverb() ? "LIMIT" : "DRY", v, 1);
    }
    cv_blit(0, VIEW_LOW_Y);
}

void app_ui_init(void)
{
    touch_on(1);                                 /* velocity: the keys' readings on */
    lcd_fill(0, 0, 240, 240, UI_BG);
    ui.boot_until = (plat_ms() + BOOT_MS) | 1u;  /* (| 1: never 0, which means gone) */
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t last_ms, last_midi;
    uint32_t now = plat_ms();
    static uint32_t stamp0, restart_at;
    static uint8_t stamped;
    if (!stamped) {
        stamped = 1;
        stamp0 = res_stamp();
    } else if (!restart_at && res_stamp() != stamp0)   /* new D-50 data was written: say so a moment, then start on it */
        restart_at = (now + 2500u) | 1u;
    if (restart_at && (int32_t)(now - restart_at) >= 0)
        plat_restart();
    input();
    if (d50_edit_poll())                         /* a SysEx edit of the current patch: the sound, and its name on the screen */
        ui.redraw = 1;
    {                                            /* a D-50 SysEx frame refused: the D-50's error on the screen (#25) */
        uint32_t fault = d50_sysex_error();
        if (fault) {
            app_say("ERROR", lcd_error_lines[fault < 8u ? fault : 0u]);
            ui.lcd_msg = (uint8_t)(LCD_MSG_ERROR | fault);
            ui.msg_until = now + 2500u;
        }
    }
    if (ui.xfer_on) {                            /* a transfer the Data Transfer page started: how it went, or the page left */
        uint32_t st = d50_transfer_state();
        if (ui.page != P_XFER) {
            transfer_stop();
        } else if (st == D50_XFER_DONE || st == D50_XFER_FAIL) {
            transfer_stop();
            app_say("TRANSFER", st == D50_XFER_DONE ? "COMPLETE" : "FAILED");
            ui.lcd_msg = st == D50_XFER_DONE ? LCD_MSG_COMPLETE : (uint8_t)(LCD_MSG_ERROR | 0u);   /* (as the D-50: Complete, or Error Reject) */
            ui.msg_until = now + 2500u;
        }
    }
    clock_poll();                                /* the CLOCK page's syncs (d50_sync) */
    d50_handshake_poll(now);                     /* (an ACK that never came in: the dump goes on after 200 ms) */
    int_poll(now);                               /* the internal memory kept in the flash (#22) */
    while (plat_sysex_room() >= D50_SYSEX_REPLY_MAX) {   /* an RQ1's answer, a DT1 at a time as the computer reads */
        static uint8_t f[D50_SYSEX_REPLY_MAX];
        uint32_t len = d50_sysex_reply(f);
        if (!len)
            break;
        (void)plat_sysex_send(f, len);
    }
    if (plat_cpu_pct() > cpu_peak)
        cpu_peak = plat_cpu_pct();
    if (now - last_ms >= 250u) {                 /* the voices and the load, four times a second */
        last_ms = now;
        ui.redraw = 1;
    }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw = 1;
    }
    if (ui.pop_until && (int32_t)(now - ui.pop_until) >= 0) {
        ui.pop_until = 0;
        ui.redraw = 1;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.boot_until && (int32_t)(now - ui.boot_until) >= 0) {   /* the power-on message gone: the chosen view */
        ui.boot_until = 0;
        ui.redraw = 1;
    }
    if (xc_on) {
        ui.redraw = 0;
        xc_frame();                              /* XCHORD's screen, its sequencer's state, its lights */
    } else if (ui.redraw) {
        ui.redraw = 0;
        draw();
    }
}

#include "xc_d50.c"                          /* XCHORD: FM1-xchord in the D-50 (REC) */
