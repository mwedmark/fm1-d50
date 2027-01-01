// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Michi71
//
// The rest of the common block: equalizer and chorus per tone, reverb per
// patch. The signal path is the one the tone diagram on page 3 of the
// Advanced Course draws -- partials, then equalizer, then chorus -- with the
// reverb sitting behind the patch, after both tones have been mixed.
//
// The equalizer and the chorus follow the panel: the low band is a shelf with
// sixteen frequencies and +/-12 dB, the high band a peak with its own Q from
// 0.3 to 6.0, and the chorus has eight types plus rate, depth and balance.
//
// The reverb does not, and cannot. The D-50 puts it in a dedicated chip
// (M8B7126-006 in the parts list) whose 32 types are 188 coefficients each;
// those live in silicon and in the patch data, not in anything readable here.
// What stands in for it is the reverb of its sister machine: the MT-32's
// board carries a Boss reverb chip (the RRV-10 family) whose data lines
// have been read out and modelled exactly (the munt project's
// BReverbModel, thanks to Lord_Nightmare, balrog and Mok, LGPL-2.1+). The
// topology below follows that model -- an entrance delay with damped
// injection, three series allpasses with half gain, three parallel combs
// carrying one-pole damping and per-time feedback, and left/right read at
// different tap positions inside the three loops, which is where the
// stereo field of these machines comes from. The thirty-two panel types of
// the D-50 map onto the Boss room, hall and plate cores plus a tapped
// delay line for the delay family; the calibrated T60 anchors from the
// reference recordings carry over. It remains a stand-in for the real
// chip, but now a stand-in with a Roland-era circuit in it.
#pragma once

#include <cmath>
#include <cstdint>

#include "d5_engine/d5_fastmath.h"
#include "d5_engine/d5_hot.h"

namespace d5 {

// ------------------------------------------------------------------ biquad

class Biquad {
public:
    // Roland's D-50 VST plays the low EQ as a FIRST-order shelf: pole at
    // the table frequency, zero at freq * 10^(gain/20), unity above -- so
    // +12 dB at 250 Hz is still +9.6 at 262 Hz and +2.2 at 1 kHz, a 3 dB
    // per octave slope across four octaves (measured per harmonic at three
    // notes; a -12 dB cut mirrors it, -6 dB at 131 Hz for lf 8). A second-
    // order shelf at the same corner was a full octave narrower and lost
    // 2-6 dB of level on every boosted patch.
    void set_low_shelf(float freq, float gain_db, float sr) {
        const float g = std::pow(10.0f, gain_db / 20.0f);
        const float wp = std::tan(kPi * freq / sr);
        float fz = freq * g;
        if (fz > 0.45f * sr) fz = 0.45f * sr;
        const float wz = std::tan(kPi * fz / sr);
        // H(s) = (s + wz) / (s + wp), bilinear with s = (1 - z^-1)/(1 + z^-1)
        set(1.0f + wz, wz - 1.0f, 0.0f, 1.0f + wp, wp - 1.0f, 0.0f);
    }

    void set_peaking(float freq, float q, float gain_db, float sr) {
        const float A = std::pow(10.0f, gain_db / 40.0f);
        const float w = 2.0f * kPi * freq / sr;
        const float cs = std::cos(w), sn = std::sin(w);
        const float alpha = sn / (2.0f * (q < 0.05f ? 0.05f : q));
        set(1 + alpha * A, -2 * cs, 1 - alpha * A,
            1 + alpha / A, -2 * cs, 1 - alpha / A);
    }

    // fm1-d50 (issue #97): a cut in the high band as a shelf (RBJ, slope S = 1) at the band's frequency: it holds from there to the top.
    // Pizzagogo's Upper (High 1.4 kHz, Q 0.3, -10 dB) through the peak gave back the top octave (-2 dB at 8 kHz, 0 at 15 kHz), and its
    // pizzicato kept treble a reference recording has not; as a shelf it sits at or under the reference, and the user heard it closer.
    void set_high_shelf(float freq, float gain_db, float sr) {
        const float A = std::pow(10.0f, gain_db / 40.0f);
        const float w = 2.0f * kPi * freq / sr;
        const float cs = std::cos(w), alpha = std::sin(w) * 0.70710678f;
        const float sA = std::pow(10.0f, gain_db / 80.0f);   // sqrt(A) (fm1-base has no sqrtf)
        set(A * ((A + 1) + (A - 1) * cs + 2 * sA * alpha), -2 * A * ((A - 1) + (A + 1) * cs),
            A * ((A + 1) + (A - 1) * cs - 2 * sA * alpha),
            (A + 1) - (A - 1) * cs + 2 * sA * alpha, 2 * ((A - 1) - (A + 1) * cs), (A + 1) - (A - 1) * cs - 2 * sA * alpha);
    }

    void reset() { z1_ = z2_ = 0.0f; }

    float D5_HOT(process)(float x) {
        const float y = b0_ * x + z1_;
        z1_ = b1_ * x - a1_ * y + z2_;
        z2_ = b2_ * x - a2_ * y;
        return y;
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;

    void set(float b0, float b1, float b2, float a0, float a1, float a2) {
        b0_ = b0 / a0; b1_ = b1 / a0; b2_ = b2 / a0;
        a1_ = a1 / a0; a2_ = a2 / a0;
    }

    float b0_ = 1.0f, b1_ = 0.0f, b2_ = 0.0f, a1_ = 0.0f, a2_ = 0.0f;
    float z1_ = 0.0f, z2_ = 0.0f;
};

// --------------------------------------------------------------- equalizer

// Panel value to Hz, the tables printed in the MIDI implementation.
inline constexpr float kLowEqFreq[16] = {
    63, 75, 88, 105, 125, 150, 175, 210, 250, 300, 350, 420, 500, 600, 700, 840};
#ifndef D5_EQ_HIGH_SHELF
#define D5_EQ_HIGH_SHELF 0   // fm1-d50: 0 every high band the peak with its Q (VC-1 and the VST: a cut is a dip, -12 at 2 kHz Q 4 reads -7.4 / -7.2 / -1.8 dB at 1.6 / 2.5 / 4 kHz on the VST, -8.1 / -7.9 / -2.7 here; the shelf read -3.7 / -8.3 / -11.0); 1 the shelf of issue #97
#endif
// fm1-d50: the centres Roland's D-50 VST puts its high band at (fitted, cut 12 dB, Q byte 4, a 33 Hz comb from 33 Hz to 14 kHz),
// the top four lifted by what 32 kHz takes off them here; the panel's 250 / 300 / 350 kept (the VST's fits there are poor).
inline constexpr float kHighEqFreq[22] = {
    250, 300, 350, 402, 490, 582, 689, 821, 956, 1156, 1399, 1656,
    2000, 2377, 2824, 3358, 3986, 4736, 5658, 6675, 8070, 9621};
inline constexpr float kHighEqQ[9] = {0.3f, 0.5f, 0.7f, 1.0f, 1.4f,
                                      2.0f, 3.0f, 4.2f, 6.0f};

struct EqSpec {
    int low_freq = 8;         // index into kLowEqFreq
    float low_gain_db = 0.0f; // -12 .. +12
    int high_freq = 12;       // index into kHighEqFreq
    int high_q = 3;           // index into kHighEqQ
    float high_gain_db = 0.0f;
};

class Equalizer {
public:
    void configure(const EqSpec& spec, float sr) {
        retune(spec, sr);
        low_.reset();
        sh_x1_ = sh_y1_ = 0.0f;
        high_.reset();
    }

    // New coefficients, same filter state: turning an EQ knob while a chord
    // rings must not restart the filters, which would step the output.
    void retune(const EqSpec& spec, float sr) {
        const int lf = clamp_index(spec.low_freq, 16);
        const int hf = clamp_index(spec.high_freq, 22);
        const int hq = clamp_index(spec.high_q, 9);
        low_.set_low_shelf(kLowEqFreq[lf], spec.low_gain_db, sr);
#if D5_EQ_HIGH_SHELF
        if (spec.high_gain_db < 0.0f)            // a cut: the shelf (issue #97; its Q unused), a boost the peak as before
            high_.set_high_shelf(kHighEqFreq[hf], spec.high_gain_db, sr);
        else
            high_.set_peaking(kHighEqFreq[hf], kHighEqQ[hq], spec.high_gain_db, sr);
#else
        // fm1-d50: the band's Q is that of its denominator, 1.66 x the table's for a boost and 0.59 x for a cut (RBJ Q = that / A,
        // A = 10^(gain / 40)): Roland's D-50 VST fitted at 2 kHz, Q byte 4 (1.4), gains -12 / -9 / -6 / -3 / -2 / +2 / +3 / +6 /
        // +9 / +12 dB reads RBJ Q 1.65 / 1.39 / 1.17 / 0.99 / 0.93 / 2.07 / 2.00 / 1.66 / 1.40 / 1.17 (this law: 1.65 / 1.39 / 1.17 /
        // 0.98 / 0.93 / 2.07 / 1.95 / 1.64 / 1.38 / 1.16), the same factors at Q 0.3 and 6 and at 700 Hz. The plain RBJ Q made
        // every boost too wide and every cut too narrow (a Calliope-style +12 dB band at 420 Hz: the low skirt 3.5 dB short).
        {
            const float g = spec.high_gain_db;
            const float qd = kHighEqQ[hq] * (g >= 0.0f ? 1.66f : 0.59f);
            high_.set_peaking(kHighEqFreq[hf], qd * std::pow(10.0f, -g / 40.0f), g, sr);
        }
#endif
        // A boost costs headroom: Roland's D-50 VST pulls the whole signal
        // down by half the boost (+12 dB low shelf: shelf +5.5, the rest
        // -6.2; +6: +2.5 and -3.5), cuts leave the rest alone. Shape,
        // corner frequencies and Q match ours without it.
        const float boost = (spec.low_gain_db > 0.0f ? spec.low_gain_db : 0.0f)
                          + (spec.high_gain_db > 0.0f ? spec.high_gain_db : 0.0f);
        makeup_ = std::pow(10.0f, -0.5f * boost / 20.0f);
        // fm1-d50: both bands at 0 dB are exact identities (b == a), so the two biquads are skipped
        flat_ = spec.low_gain_db == 0.0f && spec.high_gain_db == 0.0f;
        // fm1-d50: the tone's fixed low shelf, there with the EQ flat. Roland's D-50 VST has every tone 2.3 dB down at DC, 1 dB at
        // 110 Hz and 0.3 at 300 against the engine (synth and PCM partials alike, saw/square notes 24/36, PCM waves 61/76/100 at
        // note 36: fitted within 0.5 dB from 32 to 570 Hz): a first-order shelf, H(s) = (s + G w) / (s + w), G -2.3 dB, w 2 pi 137 Hz.
#ifndef D5_TONE_SHELF_DB
#define D5_TONE_SHELF_DB -2.6f   // fm1-d50: -2.6 since s36 (suite scan -2.0 / -2.3 / -2.6 / -2.9)
#endif
        {
            const float G = std::pow(10.0f, D5_TONE_SHELF_DB / 20.0f);
            const float k = std::tan(kPiE * 137.0f / sr);
            sh_b0_ = (1.0f + G * k) / (1.0f + k);
            sh_b1_ = (G * k - 1.0f) / (1.0f + k);
            sh_a1_ = (k - 1.0f) / (1.0f + k);
        }
    }

    float D5_HOT(process)(float x) {
        const float y = sh_b0_ * x + sh_b1_ * sh_x1_ - sh_a1_ * sh_y1_;
        sh_x1_ = x; sh_y1_ = y;
        return flat_ ? y : makeup_ * high_.process(low_.process(y));
    }

private:
    float makeup_ = 1.0f;
    bool flat_ = false;
    static constexpr float kPiE = 3.14159265358979323846f;
    float sh_b0_ = 1.0f, sh_b1_ = 0.0f, sh_a1_ = 0.0f, sh_x1_ = 0.0f, sh_y1_ = 0.0f;
    D5_INL static int clamp_index(int v, int n) { return v < 0 ? 0 : (v >= n ? n - 1 : v); }
    Biquad low_{};
    Biquad high_{};
};

// ------------------------------------------------------------------ chorus

// The eight panel types by the Owner's Manual's names (p. 29): Chorus 1,
// Chorus 2, Flanger 1, Flanger 2, Feedback Chorus, Tremolo, Chorus Tremolo,
// Dimension.
// fm1-d50: every type is measured on Roland's D-50 VST (one sawtooth partial at 16 Hz, chorus balance 100 against 0, reverb
// off, fresh-process renders): the wet against the dry as a time-varying impulse response, static at depth 0 and tracked
// over time at depth 50 on a slow rate, plus the wet's pitch and envelope tracks at rates 0..100 and depths 0..100. Each
// type is a set of taps on one delay line, each still or riding a sweep (a triangle or a sine; the right side's sweep half a
// turn from the left's), an optional feedback into the line from a still delay or from one of the taps, and for types 6 and
// 7 a counter-phased tremolo on its own rate law. Gains are the wet's: the left output is dry + wet_l, the right dry - wet_r;
// the tap shapes are the impulse responses', the levels set so each side's wet-to-dry RMS meets the VST's within 0.5 dB.
struct ChorusTap {
    float ms;            // delay at rest
    float swing;         // sweep (+- ms) at panel depth 100, linear in depth; < 0: kChorus1Swing
    float g;             // gain into the side's wet
    unsigned char side;  // 0 left, 1 right
    unsigned char turn;  // 0: the sweep as is, 1: half a turn on (the counter-sweep)
};

struct ChorusType {
    int taps;
    ChorusTap tap[4];
    float rate_off;      // the sweep's rate law: 0.0985 Hz a panel step above this panel value, at least 0.0985 Hz
    bool tri;            // triangle sweep (else a sine)
    float min_ms;        // no sweep reads nearer than this (the flangers bottom out there on the VST)
    float fb;            // feedback into the line ...
    float loop_ms;       // ... from this still delay, or
    int loop_tap;        // ... from this tap (>= 0)
    float am_off;        // < 0: no tremolo; else the tremolo's rate law like rate_off
    float am_m0, am_md;  // tremolo: the wet's gain 1 +- (am_m0 + am_md * panel depth, at most 1)
    float d_off;         // the sweep's depth law: still up to this panel depth, then the tap's swing x d_gain per 100 steps
    float d_gain;
};

inline constexpr ChorusType kChorusTypes[8] = {
    // 1  Chorus 1: -0.60 at 15.5 ms (still) and +0.73 at 31 ms on a triangle, the right side the mirror image half a turn
    //    behind; the swing by kChorus1Swing
    {4, {{15.5f, 0.0f, -0.60f, 0, 0}, {31.0f, -1.0f, 0.73f, 0, 0}, {15.5f, 0.0f, -0.60f, 1, 0}, {31.0f, -1.0f, 0.73f, 1, 1}},
     46.0f, true, 0.0f, 0.0f, 0.0f, -1, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    // 2  Chorus 2: left -0.29 at 19.5 (still) and -0.58 at 29.0 on a triangle; right -0.57 at 27.5 (the counter-sweep) and
    //    -0.29 at 28.5; the right tap feeds back at 0.47 (echoes at 2 x 27.5 and 19.5 + 27.5). The tap tracks swing +-1.0 ms at
    //    depth 50; +-1.3 / 1.1 here meet the wet's pitch wobble (VST 147 / 79 cents at rate 75, 222 / 119 at 100)
    {4, {{19.5f, 0.0f, -0.29f, 0, 0}, {29.0f, 2.6f, -0.58f, 0, 0}, {27.5f, 2.9f, -0.57f, 1, 1}, {28.5f, 0.0f, -0.29f, 1, 0}},
     23.0f, true, 0.0f, 0.47f, 0.0f, 2, -1.0f, 0.0f, 0.0f, 39.0f, 3.3f},
    // 3  Flanger 1: -0.70 at 2.0 (+-3.1 ms at depth 50, a triangle, not nearer than 0.7) and -0.57 still beside it (left 2.5,
    //    right 3.5), the line fed back from 3.5 ms at 0.5
    {4, {{2.0f, 6.2f, -0.78f, 0, 0}, {2.5f, 0.0f, -0.63f, 0, 0}, {2.0f, 6.2f, -0.80f, 1, 1}, {3.5f, 0.0f, -0.62f, 1, 0}},
     46.0f, true, 0.7f, 0.5f, 3.5f, -1, -1.0f, 0.0f, 0.0f, 36.0f, 2.6f},
    // 4  Flanger 2: -0.87 at 5.0 left / 6.0 right (a triangle, not nearer than 1.0; +-2.0 ms at depth 50 meets the VST's pitch
    //    wobble, 169 cents at rate 75, 274 at 100) and -0.42 still at 2.5 / 3.5, the line fed back from 6.05 ms at 0.45
    {4, {{5.0f, 4.0f, -1.09f, 0, 0}, {2.5f, 0.0f, -0.53f, 0, 0}, {6.0f, 4.0f, -1.09f, 1, 1}, {3.5f, 0.0f, -0.51f, 1, 0}},
     41.0f, true, 1.0f, 0.45f, 6.05f, -1, -1.0f, 0.0f, 0.0f, 37.0f, 4.3f},
    // 5  Feedback Chorus: one tap a side, -0.75 at 9.55 left and -0.86 at 2.0 right, +-0.25 ms sine at depth 50 in counter-
    //    sweep (pitch tracks -1.00); no echo above -30 dB at depth 0
    {2, {{9.55f, 0.5f, -0.93f, 0, 0}, {2.0f, 0.5f, -0.95f, 1, 1}, {}, {}},
     25.0f, false, 0.0f, 0.0f, 0.0f, -1, -1.0f, 0.0f, 0.0f, 47.0f, 19.8f},
    // 6  Tremolo: the dry inverted 0.5 ms late, no sweep; counter-phased tremolo at 0.0985 Hz a step above 21, the gain
    //    1 +- 0.38 at depth 0 (6.9 dB p2p), 0.74 at 50 (17 dB), near 1 from 75
    {2, {{0.5f, 0.0f, -1.0f, 0, 0}, {0.5f, 0.0f, -1.0f, 1, 0}, {}, {}},
     46.0f, false, 0.0f, 0.0f, 0.0f, -1, 21.0f, 0.38f, 0.72f, 0.0f, 1.0f},
    // 7  Chorus Tremolo: -0.87 at 15.5 (+-0.67 ms sine at depth 50: 34 cents at rate 75, counter-sweep right, rate above 45)
    //    and -0.28 at 0.5;
    //    tremolo above 20, 5 dB p2p at depth 0, 11 at 50, 20 at 75
    {4, {{15.5f, 1.35f, -0.87f, 0, 0}, {0.5f, 0.0f, -0.28f, 0, 0}, {15.5f, 1.35f, -0.82f, 1, 1}, {0.5f, 0.0f, -0.28f, 1, 0}},
     36.0f, false, 0.0f, 0.0f, 0.0f, -1, 20.0f, 0.27f, 0.6f, 47.0f, 8.0f},
    // 8  Dimension: one tap, -0.87 at 3.5 ms, +-0.5 ms sine at depth 50 (pitch 30 cents at 2.8 Hz), right in counter-sweep;
    //    the depth law still to 40, then x6 per 100 steps (the VST's L/R correlation 0.45 / 0.55 at depth 50 / 100)
    {2, {{3.5f, 1.0f, -1.0f, 0, 0}, {3.5f, 1.0f, -1.0f, 1, 1}, {}, {}},
     46.0f, false, 0.0f, 0.0f, 0.0f, -1, -1.0f, 0.0f, 0.0f, 40.0f, 6.0f},
};

// fm1-d50: Chorus 1's swing (+- ms) at panel depth 0, 12.5, 25 .. 100, interpolated. The VST: still up to about 12 (no pitch
// movement, no level movement at 10), +-0.95 ms at 25 and +-2.97 at 50 (delay tracks of the moving tap); above 50 the tracks smear
// and the points are set so the wet's pitch wobble meets the VST's (p2p 108 cents at 75, 193 at 100, rate 50). At 100 the tap
// reaches 47.5 ms, the end of the line.
inline constexpr float kChorus1Swing[9] = {0.0f, 0.05f, 1.05f, 2.1f, 3.2f, 5.3f, 9.7f, 13.3f, 16.5f};

struct ChorusSpec {
    int type = 0;             // 0..7, panel 1..8
    float rate = 0.35f;       // 0..1
    float depth = 0.5f;       // 0..1
    float balance = 0.5f;     // 0..1, dry to wet
};

template <int kMaxDelay = 1536>
class Chorus {
public:
    void configure(const ChorusSpec& spec, float sr) {
        spec_ = spec;
        mix_gains();
        sr_ = sr;
        phase_ = am_phase_ = 0.0f;
        primed_ = false;
        stride_ = tstride_ = 0;
        set_rates();
        for (int i = 0; i < kMaxDelay; ++i) buf_[i] = 0.0f;
        write_ = 0;
    }

    // Changing the mix must not touch the delay line: turning a knob while a
    // chord rings should not restart the chorus.
    void set_balance(float b) { spec_.balance = clamp01(b); mix_gains(); }
    // Type and depth are read per sample, the rate only sets the LFO step:
    // none of them needs the delay line cleared, so a knob turn is silent.
    void set_type(int t) { spec_.type = t < 0 ? 0 : (t > 7 ? 7 : t); primed_ = false; set_rates(); }   // fm1-d50: re-primes the strided delays; the rate law is the type's
    void set_depth(float d) { spec_.depth = clamp01(d); }
    void set_rate(float r) {
        spec_.rate = clamp01(r);
        set_rates();
    }

    // fm1-d50: the VST, rendered with its parameters settled, runs Chorus 1 at 0.39 Hz at panel 50, 2.86 at 75, 5.31 at 100 and
    // 0.1 Hz anywhere below 47: 0.0985 Hz a step above a per-type offset (ChorusType::rate_off), each type its own; the
    // tremolos' amplitude on a law of the same kind (am_off).
    static float rate_hz(float r, int type = 0) { return step_hz(r, kChorusTypes[clamp_index(type, 8)].rate_off); }
    static float step_hz(float r, float off) {
        const float steps = clamp01(r) * 100.0f - off;
        return 0.0985f * (steps > 1.0f ? steps : 1.0f);
    }

    // Mono is the L/MONO jack of the real unit: dry + wet, exactly what the
    // left side carries. Averaging l and r would cancel the anti-phase wet
    // and the chorus would vanish from every mono path.
    float D5_HOT(process)(float x) {
        float l, r;
        process(x, l, r);
        return l;
    }

    // Stereo the way the Roland effects of the era do it, and the way the
    // VST measures: the left side takes dry + wet, the right side dry minus
    // its own wet. The reverb no longer sees this pair -- it has its own mono
    // send (Reverb::process).
    void D5_HOT(process)(float x, float& l, float& r) {
        const ChorusType& t = kChorusTypes[clamp_index(spec_.type, 8)];
        const float d = clamp01(spec_.depth);
        // fm1-d50: the delays are worked out every kStride samples and interpolated in between: the sweep moves by about a
        // tenth of a sample per sample at the fastest, so the line is within 1e-3 sample of the sweep.
        if (stride_ == 0) {
            if (d != sw_d_ || spec_.type != sw_t_) {   // fm1-d50: the swings once per depth or type change, not per stride
                sw_d_ = d;
                sw_t_ = spec_.type;
                const float x8 = d * 8.0f;
                const int i = x8 >= 7.0f ? 7 : static_cast<int>(x8);
                const float table = kChorus1Swing[i] + (kChorus1Swing[i + 1] - kChorus1Swing[i]) * (x8 - static_cast<float>(i));
                // fm1-d50: types 2-5, 7, 8 sweep nothing up to a per-type depth (the ROM's offset at 0xB966, VC-1 and VST alike),
                // then grow linearly per step; a sweep wider than its tap's distance to the floor rides up from the floor.
                const float dd = t.d_off > 0.0f ? t.d_gain * 0.01f * (d * 100.0f > t.d_off ? d * 100.0f - t.d_off : 0.0f) : d;
                for (int k = 0; k < t.taps; ++k) {
                    sw_ms_[k] = t.tap[k].swing < 0.0f ? table : t.tap[k].swing * dd;
                    ctr_ms_[k] = sw_ms_[k] > t.tap[k].ms - t.min_ms ? t.min_ms + sw_ms_[k] : t.tap[k].ms;
                }
                am_m_ = t.am_m0 + t.am_md * d;
                if (am_m_ > 1.0f) am_m_ = 1.0f;
            }
            const float ahead = phase_ + kStride * inc_;
            const float ms_sr = 0.001f * sr_;
            const float lfo0 = t.tri ? tri(ahead) : fast_sin(ahead);
            const float lfo1 = t.tri ? tri(ahead + 0.5f) : fast_sin(ahead + 0.5f);
            for (int k = 0; k < t.taps; ++k) {
                const ChorusTap& c = t.tap[k];
                float ms = ctr_ms_[k] + sw_ms_[k] * (c.turn ? lfo1 : lfo0);
                if (ms < t.min_ms) ms = t.min_ms;
                const float at = ms * ms_sr;
                if (!primed_) dl_[k] = at;
                step_[k] = (at - dl_[k]) * (1.0f / kStride);
            }
            primed_ = true;
            stride_ = kStride;
        }
        --stride_;
        float w[2] = {0.0f, 0.0f}, fbv = 0.0f;
        for (int k = 0; k < t.taps; ++k) {
            dl_[k] += step_[k];
            const float v = read(dl_[k]);
            w[t.tap[k].side] += t.tap[k].g * v;
            if (k == t.loop_tap) fbv = v;
        }
        if (t.fb != 0.0f && t.loop_tap < 0) fbv = read(t.loop_ms * 0.001f * sr_);
        float wl = w[0], wr = w[1];
        if (t.am_off >= 0.0f) {
            // fm1-d50: the VST's tremolo (types 6 and 7): the two sides in counter-phase (envelope correlation -1.00), on its
            // own rate (am_off) beside the sweep's, its depth from am_m0 at panel depth 0.
            if (tstride_ == 0) { sq_ = fast_sin(am_phase_); tstride_ = kStride; }
            --tstride_;
            wl *= 1.0f + am_m_ * sq_;
            wr *= 1.0f - am_m_ * sq_;
            am_phase_ += am_inc_;
            if (am_phase_ >= 1.0f) am_phase_ -= 1.0f;
        }

        buf_[write_] = x + fbv * t.fb;
        if (++write_ >= kMaxDelay) write_ = 0;

        phase_ += inc_;
        if (phase_ >= 1.0f) phase_ -= 1.0f;

        const float dry = x * dry_g_;
        l = dry + wl * wet_g_;
        r = dry - wr * wet_g_;
    }

private:
    void set_rates() {
        const ChorusType& t = kChorusTypes[clamp_index(spec_.type, 8)];
        inc_ = step_hz(spec_.rate, t.rate_off) / sr_;
        am_inc_ = t.am_off >= 0.0f ? step_hz(spec_.rate, t.am_off) / sr_ : 0.0f;
        sw_t_ = -1;   // the swings and the tremolo depth again
    }
    // fm1-d50 (issue #103) had the reverb's crossfade here, scaled to the plain fade's power, from Synthmania's real D-50 demos (38
    // factory patches on Chorus 1 were narrower than those with the plain fade); the VST's law below keeps that wet share (its
    // dry-to-wet ratio is within 1 dB of it) and adds the VST's level. D5_CHORUS_PLAIN_FADE restores the plain fade.
    void mix_gains() {
        const float b = clamp01(spec_.balance);
#ifdef D5_CHORUS_PLAIN_FADE
        dry_g_ = 1.0f - b;
        wet_g_ = b;
#else
        // fm1-d50: Roland's D-50 VST (Chorus 1, one tone; the balance-50 render is 0.80 dry + 0.80 wet-only to -55 dB, and the
        // dry and wet taps of balance 10 and 25 against the dry read 0.96 / 0.17 and 0.90 / 0.43): the wet rises 1.6 x balance to
        // 0.8 at 50 while the dry falls to 0.8, and the upper half mirrors it. Width as the VST's at 25 / 50 / 75 (side to mid
        // -9.4 / -3.2 / +1.0 dB VST, -8.4 / -3.1 / +0.9 here); the level at 50 now 1 dB above 25 and 75, as there.
        const float lo = b < 0.5f ? b : 1.0f - b;
        const float near = 1.0f - 0.4f * lo, far = 1.6f * lo;
        dry_g_ = b < 0.5f ? near : far;
        wet_g_ = b < 0.5f ? far : near;
#endif
    }
    float dry_g_ = 0.5f, wet_g_ = 0.5f;

    static constexpr float kPi = 3.14159265358979323846f;
    D5_INL static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    D5_INL static int clamp_index(int v, int n) { return v < 0 ? 0 : (v >= n ? n - 1 : v); }
    // a triangle of period 1 in phase, -1..1, peaks where the sine peaks
    D5_INL static float tri(float ph) {
        ph -= static_cast<float>(static_cast<int>(ph));
        if (ph < 0.0f) ph += 1.0f;
        return ph < 0.25f ? 4.0f * ph : (ph < 0.75f ? 2.0f - 4.0f * ph : 4.0f * ph - 4.0f);
    }

    D5_INL float read(float delay_samples) const {
        if (delay_samples < 1.0f) delay_samples = 1.0f;
        if (delay_samples > kMaxDelay - 2) delay_samples = kMaxDelay - 2;
        float pos = static_cast<float>(write_) - delay_samples;
        if (pos < 0.0f) pos += kMaxDelay;      // fm1-d50: delay <= kMaxDelay-2, so once is enough
        // A hair below zero rounds UP to exactly kMaxDelay in float32 (the
        // ulp at 1536 is ~1.2e-4, wider than the negative numbers that
        // land here), and pos == kMaxDelay would index one slot past the
        // ring -- a single garbage sample, audible as a pop. Wrap it back.
        if (pos >= kMaxDelay) pos -= kMaxDelay;
        const int i0 = static_cast<int>(pos);
        const int i1 = i0 + 1 >= kMaxDelay ? 0 : i0 + 1;
        const float f = pos - static_cast<float>(i0);
        return buf_[i0] + (buf_[i1] - buf_[i0]) * f;
    }

    static constexpr int kStride = 4;
    bool primed_ = false;
    int stride_ = 0, tstride_ = 0;
    float sq_ = 0.0f, am_m_ = 0.0f;
    float sw_d_ = -1.0f, sw_ms_[4] = {0, 0, 0, 0}, ctr_ms_[4] = {0, 0, 0, 0};
    int sw_t_ = -1;
    float dl_[4] = {0, 0, 0, 0}, step_[4] = {0, 0, 0, 0};
    ChorusSpec spec_{};
    float sr_ = 32000.0f;
    float phase_ = 0.0f, am_phase_ = 0.0f;
    float inc_ = 0.0f, am_inc_ = 0.0f;
    float buf_[kMaxDelay] = {};
    int write_ = 0;
};

// ------------------------------------------------------------------ reverb

// The thirty-two panel types, mapped onto the Boss core of the sister
// machine (see the file header) plus a tapped delay line for the delay
// family. Type names follow the panel list; rows are zero-based (pb30),
// the panel shows row + 1. Decay times are calibrated on Roland's D-50
// VST (one note, reverb balance 100, per type), as the slope of the late
// tail 0.8 to 2.6 s after the note -- the same metric on both sides; an
// energy-decay fit from the first 100 ms reads 30 % shorter on this
// core: Small Hall 1.6 s, Medium Hall 2.9, Large Hall 3.2, Chapel 6.4,
// Medium Large Room 2.0, Large Room 2.1 (fm1-d50: its sides read inverted,
// -0.95, only while the parameters glided; settled, 0.00); the VST's tail decays alike in every band; the short rooms and the
// gates hide under the source's own 55 dB/s release there, so they only
// carry an upper bound of about a second. The delay types (mode 3) are
// fm1-d50's reading of the VST with its lines flushed (a short burst, one
// echo at a time by matched filter): no direct copy on either side, every
// echo in phase with the dry, the first one at the dry's level at balance
// 100; tap positions, repeats and gains in the rows. The Boss loop is stable only
// below fb 0.625 (DC loop gain fb/(1 - 0.375)); the wet column holds the
// steady-state level of the wet part near -3 dB re the send at balance 1,
// the delays' right side included.
// fm1-d50: the reverse gates' convolution (Reverb::process): K scales the convolved send energy against the hall's output
// energy, FLOOR adds that much of a model of the hall's energy (the send's, decaying LAM per 4 ms bin, about a 2 s tail) to
// the measured one so the first bins, before the hall answers, are not lifted; GMAX bounds the gain. Fitted on Roland's
// D-50 VST, a 150 ms burst into 26 / 27 (suite reverb, ir 18.97 / 23.75 -> 1.88 / 2.69). Then FLOOR 0.01 -> 0.02 and GMAX 8 -> 2.5
// for held notes, which the burst fit left 2.5 / 1.9 dB loud on average (t/rvnote.py, five notes, cutoff 40 / 70): now 2.0 / 1.4,
// the bursts' ir 2.07 / 2.75 -> 2.07 / 2.41 (GMAX 1.2 or FLOOR 0.04 take more off the held notes and break the bursts).
#ifndef D5_REV_CONV_GMAX
#define D5_REV_CONV_GMAX 2.5f
#endif
#ifndef D5_REV_CONV_LAM
#define D5_REV_CONV_LAM 0.9727f
#endif
#ifndef D5_REV_CONV_FLOOR
#define D5_REV_CONV_FLOOR 0.02f
#endif
#ifndef D5_REV_CONV_K
#define D5_REV_CONV_K 0.085f
#endif
struct ReverbType {
    int mode;               // 0 room, 1 hall, 2 plate, 3 tapped delay
    int time;               // Boss feedback index 0..7 (modes 0..2)
    float wet;              // steady-state level normalization
    float tap_l_ms;         // mode 3: the left tap and the loop length; cross: the left line's length
    float tap_r_ms;         // mode 3: the right tap of the same line; cross: the right line's length
    float fb;               // mode 3: the loop's feedback; cross: the gain from the left line back into the right
    float gate_ms;          // >0: wet is cut this long after the note starts
    float reverse_ms;       // >0: wet rises over this window, then cuts
    float fb_ov;            // >0, modes 0..2: fine feedback override. The Boss
                            // chip quantizes time to eight steps; the D-50
                            // decay anchors (measured tail dB/s of the
                            // reference recordings) land between them, so
                            // these interpolate while keeping the geometry.
    float echo = 1.0f;      // mode 3: gain of the left tap (cross: of the
                            // left line's echoes); the right side is at 1
    float pol_r = 1.0f;     // polarity of the right wet side (-1 inverts)
    bool cross = false;     // fm1-d50 (#9): mode 3, a ping-pong: the echoes go right, left, right .. (VST; a recording of a real
                            // D-50's Cross Delay bounces between the sides); tap_l_ms the left line, tap_r_ms the right (0: as the left)
    float pre_ms = 0.0f;    // fm1-d50 (#9): modes 0..2, the pre-delay: the send reaches the room this long after the note (0: none, no
                            // cost). At most about 54 ms at 32 kHz (the free words of the first pool segment). Nothing is measured yet:
                            // all types are 0 until a reference gives the first reflection's time. The gates follow the undelayed send.
    float damp = 1.0f;      // fm1-d50 (#9): modes 0..2, the damping of the three tail loops: the Boss chip's filter coefficient times
                            // this (1 = the chip's; above 1 darker, below 1 brighter). Kept where each loop's feedback stays stable.
    float onset_ms = -1.0f; // fm1-d50: modes 0..2, the first arrival of the wet (VST: 5 ms bins of the impulse response): the room's
                            // entrance is tapped there instead of at its end (22 ms room, 30 ms hall); < 0: the end
    float early = 1.0f;     // fm1-d50: modes 0..2, the early part's gain over kEarlyMix
    bool cluster = false;   // fm1-d50: mode 3, a diffuse cluster instead of an echo (the VST's slap backs): the send tap_l_ms late
                            // through two allpasses into a 37 ms loop at fb, read at two taps a side; plus one early
                            // reflection a side at er_l_ms / er_r_ms, echo times the send
    float er_l_ms = 0.0f;
    float er_r_ms = 0.0f;
    float fade_db = 0.0f;   // fm1-d50: gates and reverse gates, the wet's fall in dB per 100 ms once the gate closes (VST); 0: the 5 ms cut
    float size = 1.0f;      // fm1-d50: modes 0..2, the allpasses, the three tail loops and their output taps scaled to this share
                            // of the Boss geometry (the small rooms: the VST's energy peaks 20-40 ms, the full allpasses put it at 60)
};

#ifndef D5_REVERB_TABLE_CONST
#define D5_REVERB_TABLE_CONST constexpr   // host fitting builds define it empty and patch rows at run time
#endif
inline D5_REVERB_TABLE_CONST ReverbType kReverbTypes[32] = {
    {1, 1, 1.462f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4176f, 1.00f, 1.00f, false, 0.00f, 0.89f, 12.00f, 0.37f, false, 0.00f, 0.00f, 0.00f, 0.938f}, //  1 Small Hall   (VST late tail 1.6 s)
    {1, 6, 1.30f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.480f, 1.00f, 1.00f, false, 0.00f, 1.00f, 7.00f, 0.74f, false, 0.00f, 0.00f, 0.00f}, //  2 Medium Hall  (VST late tail 2.9 s)
    {1, 5, 0.951f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4956f, 1.00f, 1.00f, false, 0.00f, 1.05f, 7.00f, 0.77f, false, 0.00f, 0.00f, 0.00f, 0.986f}, //  3 Large Hall   (VST late tail 3.2 s)
    {1, 5, 0.95f, 0, 0, 0.0f, 0.0f, 0.0f, 0.568f, 1.0f, 1.0f, false, 0.0f, 1.0f, 12.0f, 0.69f}, //  4 Chapel       (VST late tail 6.4 s)
    {0, 0, 0.774f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.2691f, 1.00f, 1.00f, false, 0.00f, 1.01f, 11.00f, 2.31f, false, 0.00f, 0.00f, 0.00f, 0.563f}, //  5 Box (geometry x0.575: VST energy peaks 20-40 ms)
    {2, 2, 0.440f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.5944f, 1.00f, 1.00f, false, 0.00f, 1.16f, 3.00f, 1.91f, false, 0.00f, 0.00f, 0.00f, 0.470f}, //  6 Small Metal Room (plate ring, geometry x0.56)
    {0, 1, 0.331f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4386f, 1.00f, 1.00f, false, 0.00f, 0.91f, 16.00f, 4.26f, false, 0.00f, 0.00f, 0.00f, 0.597f}, //  7 Small Room   (T60 0.9, geometry x0.66)
    {0, 3, 0.926f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.3413f, 1.00f, 1.00f, false, 0.00f, 1.06f, 14.00f, 1.38f, false, 0.00f, 0.00f, 0.00f, 0.989f}, //  8 Medium Room  (VST: under the 55 dB/s source; 1.0 s)
    {1, 2, 0.579f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4650f, 1.00f, 1.00f, false, 0.00f, 0.83f, 7.00f, 1.42f, false, 0.00f, 0.00f, 0.00f, 1.000f}, //  9 Medium Large Room (VST late tail 2.0 s)
    {0, 3, 1.180f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4375f, 1.00f, 1.00f, false, 0.00f, 1.07f, 7.00f, 0.32f, false, 0.00f, 0.00f, 0.00f, 0.966f}, // 10 Large Room (VST late tail 2.1 s; L/R correlation 0.00 with settled parameters)
    {3, 0, 1.00f, 113.7f, 112.6f, 0.027f, 0.0f, 0.0f, 0.0000f, 1.00f}, // 11 Single Delay (VST: left 113.7, right 112.6; the repeats 31 dB down each)
    {3, 0, 1.00f, 179.9f, 180.1f, 0.09f, 0.0f, 0.0f, 0.0000f, 0.30f, 1.0f, true}, // 12 Cross Delay (VST: R 180.1, L 360.0 x0.30, R 540 x0.09)
    {3, 0, 1.00f, 225.0f, 225.1f, 0.13f, 0.0f, 0.0f, 0.0000f, 0.36f, 1.0f, true}, // 13 Cross Delay (VST: R 225.1, L 450.1 x0.36, R 675 x0.13)
    {3, 0, 1.00f, 297.0f, 148.6f, 0.19f, 0.0f, 0.0f, 0.0000f, 0.75f, 1.0f, true}, // 14 Cross Delay (VST: R 148.6, L 445.6 x0.75, R 594 x0.19)
    {1, 6, 1.70f, 0.00f, 0.00f, 0.0f, 150.0f, 0.0f, 0.5500f, 1.0f, 1.0f, false, 0.0f, 0.98f, 22.0f, 1.51f, false, 0.0f, 0.0f, 30.0f, 0.983f}, // 15 Short Gate (VST: flat to 170 ms, then 35 dB / 100 ms; 30 here meets its RT60 better. fb_ov 0.61 rang up: a held C3 climbed 11 dB over 2.5 s)
    {1, 6, 2.40f, 0.00f, 0.00f, 0.0f, 360.0f, 0.0f, 0.5500f, 1.0f, 1.0f, false, 0.0f, 1.08f, 45.0f, 0.41f, false, 0.0f, 0.0f, 16.0f, 0.978f}, // 16 Long Gate (VST: flat to 400 ms, then 17.5 dB / 100 ms)
    {1, 5, 0.670f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.6141f, 1.00f, 1.00f, false, 0.00f, 0.76f, 22.00f, 0.64f, false, 0.00f, 0.00f, 0.00f, 0.997f}, // 17 Bright Hall (2.7 s, easier damping x0.85)
    {1, 6, 0.496f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4334f, 1.00f, 1.00f, false, 0.00f, 1.22f, 3.00f, 1.96f, false, 0.00f, 0.00f, 0.00f, 0.983f}, // 18 Large Cave (dark: loop damping x1.25, T60 4.4; fb < 0.53 or it rings)
    {2, 5, 0.261f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.4984f, 1.00f, 1.00f, false, 0.00f, 1.18f, -1.00f, 4.29f, false, 0.00f, 0.00f, 0.00f, 0.918f}, // 19 Steel Pan (plate, metallic)
    {3, 0, 1.00f, 248.0f, 11.34f, 0.50f, 0.0f, 0.0f, 0.0000f, 0.50f}, // 20 Delay (VST: L 248.5 x0.5 and repeats x0.5; R 11.34 x1 then the same: the tail R vs L cross-correlation peaks at 11.34 ms)
    {3, 0, 1.00f, 343.2f, 337.6f, 0.31f, 0.0f, 0.0f, 0.0000f, 1.00f}, // 21 Delay (VST: L 343.2, R 337.6, repeats x0.31)
    {3, 0, 1.00f, 157.5f, 156.6f, 0.13f, 0.0f, 0.0f, 0.0000f, 0.36f, 1.0f, true}, // 22 Cross Delay (VST: R 156.6, L 314.1 x0.36, R 472 x0.13)
    {3, 0, 1.00f, 253.1f, 253.2f, 0.19f, 0.0f, 0.0f, 0.0000f, 0.44f, 1.0f, true}, // 23 Cross Delay (VST: R 253.2, L 506.3 x0.44, R 760 x0.19)
    {3, 0, 1.00f, 137.2f, 274.6f, 0.42f, 0.0f, 0.0f, 0.0000f, 0.89f, 1.0f, true}, // 24 Cross Delay (VST: R 274.6, L 411.8 x0.89, R 686 x0.42)
    {1, 6, 2.090f, 0.00f, 0.00f, 0.0f, 260.0f, 0.0f, 0.6381f, 1.0f, 1.0f, false, 0.0f, 0.74f, 37.0f, 1.00f, false, 0.0f, 0.0f, 27.0f, 0.999f}, // 25 Gate Reverb (VST: flat to 300 ms, then 27 dB / 100 ms)
    {1, 6, 2.03f, 0, 0, 0.0f, 0.0f, 320.0f, 0.0000f, 1.0f, 1.0f, false, 0.0f, 1.0f, 22.0f, 1.0f, false, 0.0f, 0.0f, 17.0f}, // 26 Reverse Gate (VST: -38 dB to 0 over 320 ms, then 17 dB / 100 ms)
    {1, 6, 2.46f, 0, 0, 0.0f, 0.0f, 440.0f, 0.0000f, 1.0f, 1.0f, false, 0.0f, 1.0f, 22.0f, 1.0f, false, 0.0f, 0.0f, 17.0f}, // 27 Reverse Gate (VST: -38 dB to 0 over 400 ms, then 17 dB / 100 ms; as a convolution kernel 440 ms fits best)
    // 28-30 Slap Back (fm1-d50, VST: no single echo but a diffuse cluster that starts 170 / 160 / 150 ms after the note, peaks 50 /
    // 20 / 50 ms later and falls 20 / 11 / 4 dB per 100 ms, L/R correlation 0.00, its energy within 2 dB of the dry's; one or two
    // reflections 6..28 ms first, 6..15 dB under the cluster's peak)
    {3, 0, 1.00f, 170,   0, 0.45f,  0.0f,   0.0f, 0.0000f,  0.081f, 1.0f, false, 0.0f, 1.0f, -1.0f, 1.0f, true,  2.0f,  3.0f}, // 28 Slap Back (short; wet 1.00 / fb 0.45: held note -4.2 -> 0.0 dB, RT60 0.40 -> 0.33 s, VST 0.26)
    {3, 0, 0.64f, 160,   0, 0.66f,  0.0f,   0.0f, 0.0000f,  0.27f, 1.0f, false, 0.0f, 1.0f, -1.0f, 1.0f, true,  7.1f,  6.3f}, // 29 Slap Back (mid)
    {3, 0, 0.50f, 150,   0, 0.84f,  0.0f,   0.0f, 0.0000f,  0.38f, 1.0f, false, 0.0f, 1.0f, -1.0f, 1.0f, true, 11.8f, 10.5f}, // 30 Slap Back (long)
    {1, 7, 0.92f, 0.00f, 0.00f, 0.0f, 0.0f, 0.0f, 0.562f, 1.00f, 1.00f, false, 0.00f, 0.98f, -1.00f, 1.68f, false, 0.00f, 0.00f, 0.00f, 0.999f}, // 31 Twisted Space (T60 ~14 s)
    {1, 6, 0.38f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.6522f, 1.00f, 1.00f, false, 0.00f, 1.02f, 21.00f, 2.21f, false, 0.00f, 0.00f, 0.00f, 0.901f}, // 32 Space (6.2 s)
};

#ifdef D5_REVERB_TABLE_EXPERIMENT
// fm1-d50 (#9) EXPERIMENT, not measured: the pre-delay (ms) of an outside, unsourced table of the 32 types (AI-compiled, no provenance; it
// also disagrees with the VST on several decay times). Rows as kReverbTypes; 0: no pre-delay. Pre-delays above the pool's free words (~54 ms at
// 32 kHz) are cut to it. -DD5_REVERB_TABLE_TOTAL_ONSET as well: the pre-delay is taken as the total onset, less the model's own entrance delay.
// The table's damping column was tried and dropped: it did not fit the VST-calibrated brightness of the halls (see #70).
inline constexpr float kExpPreMs[32] = {
    15, 25, 40, 35,  0,  2,  5, 10, 15, 20,   // 1..10
     0,  0,  0,  0,  5, 10, 30, 65,  0,  0,   // 11..20 (delays: none; 15, 16 gates; 17 Bright Hall; 18 Large Cave; 19 Steel Pan)
     0,  0,  0,  0,  5,  0,  0,  0,  0,  0,   // 21..30 (25 Gate Reverb)
    45, 50};                                  // 31, 32
#endif

struct ReverbSpec {
    int type = 4;             // 0..31, panel 1..32
    float balance = 0.3f;     // 0..1, panel "Reverb Balance"
};

// fm1-d50: D5_REVERB_INT16 stores the delay lines as 16-bit words instead of floats, which halves the pool to 42 KB: Q15 (+-1.0; the largest
// value over the factory bank's 64 patches is 0.23), truncated toward zero so that every tail ends (reverb_store, issue #117). Against the float
// lines the wet part differs by 30..54 dB under itself, 41 in the median (16 factory patches, a two-note chord and its tail); rounded to the
// nearest it was 36..59, 45 in the median, and a tail is about 1 dB lower a second after the release. D5_REVERB_EXTERNAL_POOL takes
// the pool from the caller as two segments (Reverb::attach), for the FM-1's idle effect memory, which has the SDK's state words between them.
#ifndef D5_REVERB_SCALE
#define D5_REVERB_SCALE 32768.0f
#endif
#ifdef D5_REVERB_INT16
using ReverbSample = int16_t;
inline float reverb_load(ReverbSample s) { return static_cast<float>(s) * (1.0f / D5_REVERB_SCALE); }
inline ReverbSample reverb_store(float v) {
    // fm1-d50: truncated toward zero, not rounded: rounding let the comb loops hold a limit cycle at -74 dBFS for ever after a note
    // (Box, a short burst: the VST silent after 0.5 s, this flat), which also kept the idle test below from ever stopping the reverb
    const float x = v * D5_REVERB_SCALE;
    return static_cast<ReverbSample>(x > 32767.0f ? 32767 : (x < -32767.0f ? -32767 : static_cast<int>(x)));
}
#else
using ReverbSample = float;
inline float reverb_load(ReverbSample s) { return s; }
#ifdef D5_REVERB_PROBE
inline float reverb_peak = 0.0f;                        // the largest value written, for choosing D5_REVERB_SCALE
inline ReverbSample reverb_store(float v) { const float a = v < 0 ? -v : v; if (a > reverb_peak) reverb_peak = a; return v; }
#else
inline ReverbSample reverb_store(float v) { return v; }
#endif
#endif

// Delay-line slices carved from one pool, so the tapped-delay types can use
// the same memory as the comb banks (only one mode is ever live).
class ReverbLine {
public:
    void bind(ReverbSample* buf, int size) { buf_ = buf; size_ = size; i_ = 0; }
    void clear() { for (int i = 0; i < size_; ++i) buf_[i] = 0; i_ = 0; }
    D5_INL float next() {
        if (++i_ >= size_) i_ = 0;
        return reverb_load(buf_[i_]);
    }
    D5_INL float at(int pos) const {
        int j = i_ - pos;
        if (j < 0) j += size_;
        return reverb_load(buf_[j]);
    }
    D5_INL float cur() const { return reverb_load(buf_[i_]); }
    D5_INL void put(float v) { buf_[i_] = reverb_store(v); }
    ReverbSample* buf_ = nullptr;
    int size_ = 0;
    int i_ = 0;
};

// Boss allpass, both gains one half: store in - out/2, emit out + stored/2.
class ReverbAllpass {
public:
    void bind(ReverbSample* buf, int size) { line_.bind(buf, size); line_.clear(); }
    float D5_HOT(process)(float in) {
        const float out = line_.next();
        line_.put(in - 0.5f * out);
        return out + 0.5f * line_.cur();
    }
private:
    ReverbLine line_;
};

// Boss comb: one-pole damped feedback loop; the output taps can read any
// position, and the two channels read different ones.
class ReverbComb {
public:
    void bind(ReverbSample* buf, int size, float filter, float feedback) {
        line_.bind(buf, size);
        line_.clear();
        filt_ = filter;
        fb_ = feedback;
    }
    void D5_HOT(process)(float in) {
        const float last = line_.cur();
        const float filter_in = in + fb_ * line_.next();
        line_.put(filt_ * last - filter_in);
    }
    D5_INL float out_at(int pos) const { return line_.at(pos); }
private:
    ReverbLine line_;
    float filt_ = 0.375f, fb_ = 0.5f;
};

// Entrance: delay with a damped injection (what the chip does with one of
// its combs).
class ReverbEntrance {
public:
    void bind(ReverbSample* buf, int size, float filter, float amp) {
        line_.bind(buf, size);
        line_.clear();
        filt_ = filter;
        amp_ = amp;
    }
    void D5_HOT(process)(float in) {
        const float last = line_.cur();
        line_.next();
        line_.put(amp_ * (filt_ * last + in));
    }
    D5_INL float out_at(int pos) const { return line_.at(pos); }
private:
    ReverbLine line_;
    float filt_ = 0.5f, amp_ = 0.375f;
};

// CM-32L / LAPC-I geometry, the newer revision of the Boss chip: three
// modes (0 room, 1 hall, 2 plate), feedback by time index 0..7.
struct BossMode {
    int all_sizes[3];
    int comb_sizes[4];        // entrance + three tail loops
    int out_l[3];
    int out_r[3];
    uint8_t filter[4];        // per loop, /256
    uint8_t feedback[8];      // by time index (same for the three loops)
    uint8_t lpf_amp;
};

inline const BossMode& boss_mode(int mode) {
    static constexpr BossMode kModes[3] = {
        {{994, 729, 78}, {706, 2349, 2839, 3632}, {2349, 141, 1960},
         {1174, 1570, 145}, {0xA0, 0x60, 0x60, 0x60},
         {0x28, 0x48, 0x60, 0x78, 0x80, 0x88, 0x90, 0x98}, 0x60},
        {{1324, 809, 176}, {962, 2619, 3545, 4519}, {2618, 1760, 4518},
         {1300, 3532, 2274}, {0x80, 0x60, 0x60, 0x60},
         {0x28, 0x48, 0x60, 0x70, 0x78, 0x80, 0x90, 0x98}, 0x60},
        {{969, 644, 157}, {117, 2259, 2839, 3539}, {2259, 718, 1769},
         {1136, 2128, 1}, {0, 0x20, 0x20, 0x20},
         {0x30, 0x58, 0x78, 0x88, 0xA0, 0xB8, 0xC0, 0xD0}, 0x80},
    };
    return kModes[(mode < 0 || mode > 2) ? 1 : mode];
}

#ifdef D5_NO_REVERB
// fm1-d50: the reverb's 84 KB pool does not fit the FM-1's SRAM yet. This stand-in passes the dry signal through.
class Reverb {
public:
    void configure(const ReverbSpec& spec, float) { spec_ = spec; }
    void set_balance(float b) { spec_.balance = b; }
    void set_sync(float) {}
    void note_activity() {}
    void process(float, float xl, float xr, float& l, float& r) { l = xl; r = xr; }
private:
    ReverbSpec spec_{};
};
#else
#ifdef D5_REVERB_ALT
// fm1-d50: another algorithm as a 33rd reverb type (kReverbAltType, panel type 33 after the D-50's 32): the platform's (d50/hall.h).
// A patch whose reverb type is kReverbAltType plays it while reverb_alt is on (the platform has its lines): Reverb::process gives it the
// room's input and takes its wet pair; the patch's send, balance and level apply as for any type. With reverb_alt off the type plays as
// kReverbAltRow (Large Hall). Reverb::configure calls reverb_alt_reset, which empties its lines (the same memory as this reverb's).
// A real D-50 has no such type: the platform maps it to kReverbAltRow in what it sends out (d50/d50.cpp).
constexpr int kReverbAltType = 32;
constexpr int kReverbAltRow = 2;
extern bool reverb_alt;
void reverb_alt_reset();
void reverb_alt_process(float x, float& l, float& r);
#endif
class Reverb {
public:
    // pre_ms and damp < 0: the type's own. Other values (calibration and tests): this pre-delay in ms, this damping scale.
    void configure(const ReverbSpec& spec, float sr, float pre_ms = -1.0f, float damp = -1.0f) {
        spec_ = spec;
        sr_ = sr;
#ifdef D5_REVERB_ALT
        const int row = spec.type == kReverbAltType ? kReverbAltRow : clamp_index(spec.type, 32);
#else
        const int row = clamp_index(spec.type, 32);
#endif
        const ReverbType& t = kReverbTypes[row];
        wet_ = t.wet;
        echo_ = t.echo;
        pol_r_ = t.pol_r;
        mode_ = t.mode < 3 ? t.mode : 3;
        age_ = 0;
        follow_ = 0.0f;
        hold_ = 0;
        gain_ = 0.0f;
        gate_ = static_cast<int>(t.gate_ms * 0.001f * sr);
        reverse_ = static_cast<int>(t.reverse_ms * 0.001f * sr);
        // fm1-d50: the gates' fall after the hold, and the reverse gates' rise (-38 dB to unity in dB steps over the window)
        fade_k_ = t.fade_db > 0.0f ? std::pow(10.0f, -t.fade_db / 20.0f / (0.1f * sr)) : 0.0f;
        rise_k_ = reverse_ > 0 ? std::pow(10.0f, 1.9f / static_cast<float>(reverse_)) : 1.0f;
        peak_ = 0.0f;
        rev_g_ = 0.0f;
        // fm1-d50: the reverse gates' convolution (process): 4 ms bins, the window's rising weights and the fall per bin
        rv_bin_ = static_cast<int>(0.004f * sr + 0.5f);
        rv_nb_ = reverse_ > 0 ? static_cast<int>(t.reverse_ms / 4.0f + 0.5f) : 0;
        if (rv_nb_ > kRvBins - 1) rv_nb_ = kRvBins - 1;
        for (int k = 0; k < rv_nb_; ++k) rv_w_[k] = std::pow(10.0f, -3.8f * (1.0f - static_cast<float>(k) / rv_nb_));
        rv_fall_ = std::pow(10.0f, -t.fade_db / 10.0f * 0.04f);
        for (int k = 0; k < kRvBins; ++k) rv_ring_[k] = 0.0f;
        rv_i_ = rv_n_ = 0;
        rv_ex_ = rv_eh_ = rv_f_ = rv_h_ = rv_hm_ = rv_gt_ = 0.0f;
        rv_gs_ = 1.0f / (0.004f * sr);
#ifdef D5_REVERB_ALT
        alt_ok_ = spec.type == kReverbAltType;
#endif
        if (mode_ < 3) {
            const BossMode& m = boss_mode(mode_);
            // Panel types 17 and 18 (rows 16/17) tune the damping: the bright
            // hall eases both, the cave tightens the loop. (Rows, not panel
            // numbers: the swapped comparison once gave Bright Hall the
            // cave's damping, and it rang at 140 Hz forever.)
            // fm1-d50 (#9): those two factors are the table's `damp` now (the same values).
            damp_ = damp >= 0.0f ? damp : t.damp;
            const float lpf = (row == 16 ? 0x80 : m.lpf_amp) / 256.0f;
            const float scale = sr / 32000.0f;  // geometry is 32 kHz native
            const float sz = t.size > 0.0f && t.size < 1.0f ? t.size : 1.0f;
            for (int a = 0; a < 3; ++a) {
                const int n = static_cast<int>(m.all_sizes[a] * scale * sz);
                ap_[a].bind(slot(1950 * a, 1950), n < 1 ? 1 : n);
            }
            entr_.bind(slot(5850, 1050), static_cast<int>(m.comb_sizes[0] * scale),
                       m.filter[0] / 256.0f, lpf);
            const float fb = t.fb_ov > 0.0f
                ? t.fb_ov
                : m.feedback[t.time < 0 ? 0 : (t.time > 7 ? 7 : t.time)] / 256.0f;
            for (int c = 0; c < 3; ++c) {
                comb_[c].bind(slot(6900 + 4600 * c, 4600),
                              static_cast<int>(m.comb_sizes[1 + c] * scale * sz),
                              comb_filter(m.filter[1 + c], damp_, fb), fb);
            }
            // fm1-d50 (#9): the pre-delay line in the words the allpasses' slots leave free (after the third allpass, up to the entrance)
            pre_n_ = 0;
            float pre = pre_ms >= 0.0f ? pre_ms : t.pre_ms;
#ifdef D5_REVERB_TABLE_EXPERIMENT
            if (pre_ms < 0.0f && pre == 0.0f) {
                pre = kExpPreMs[row];
#ifdef D5_REVERB_TABLE_TOTAL_ONSET
                // the table's figure as the whole time to the first wet sample: the entrance delay (22 ms room, 30 ms hall, 3.7 ms plate)
                // is already in the model, so only what is more than that is added
                pre -= (m.comb_sizes[0] * scale - 1.0f) * 1000.0f / sr;
                if (pre < 0.0f) pre = 0.0f;
#endif
            }
#endif
            if (pre > 0.0f) {
                const int off = 3900 + static_cast<int>(m.all_sizes[2] * scale) + 2;
                int room = 5850 - off - 2;               // the longest delay in samples
                int n = static_cast<int>(pre * 0.001f * sr + 0.5f);
                if (n > room) n = room;
                if (n > 0) {
                    pre_.bind(slot(off, n + 2), n + 2);
                    pre_.clear();
                    pre_n_ = n;
                }
            }
            boss_ = &m;
            sr_scale_ = scale;
            // fm1-d50: the tap positions, which process() computed from floats every sample
            tap_entr_ = static_cast<int>(m.comb_sizes[0] * scale) - 1;
            if (t.onset_ms >= 0.0f) {
                const int on = static_cast<int>(t.onset_ms * 0.001f * sr);
                tap_entr_ = on < 1 ? 1 : (on < tap_entr_ ? on : tap_entr_);
            }
            early_ = kEarlyMix * t.early;
            // fm1-d50: the right side's early part, the left's before its last allpass, delayed 0.6 of that allpass
            // (no lag of the left's impulse response): in the words after the second allpass, which nothing else uses
            rdel_n_ = static_cast<int>(m.all_sizes[2] * scale * sz * 0.6f);
            {
                const int off = 1950 + static_cast<int>(m.all_sizes[1] * scale) + 2;
                if (rdel_n_ > 3900 - off - 4) rdel_n_ = 3900 - off - 4;
                rdel_.bind(slot(off, rdel_n_ + 2), rdel_n_ + 2);
                rdel_.clear();
            }
            for (int k = 0; k < 3; ++k) {
                tap_ol_[k] = static_cast<int>(m.out_l[k] * scale * sz) - 1;
                tap_or_[k] = static_cast<int>(m.out_r[k] * scale * sz) - 1;
                if (tap_ol_[k] < 0) tap_ol_[k] = 0;
                if (tap_or_[k] < 0) tap_or_[k] = 0;
            }
        } else {
            // at(1) is the word just written: a 0 ms tap is the direct copy
            tap_l_ = static_cast<int>(t.tap_l_ms * 0.001f * sr) + 1;
            tap_r_ = static_cast<int>(t.tap_r_ms * 0.001f * sr) + 1;
            const bool sync = sync_ms_ > 0.0f;   // fm1-d50: Delay sync (set_sync): the lines as long as the memory allows, the taps from it
            tap_fb_ = t.fb;
            tap_l_own_ = tap_l_;
            tap_r_own_ = tap_r_;
            cross_ = t.cross;
            cluster_ = t.cluster;
            if (cluster_) {
                // the send line in the first segment, as long as the cluster's delay; the allpasses and the loop in the second
                int need = tap_l_ + 2;
                tap_line_.bind(slot(0, need), need);
                tap_line_.clear();
                er_l_ = static_cast<int>(t.er_l_ms * 0.001f * sr) + 1;
                er_r_ = static_cast<int>(t.er_r_ms * 0.001f * sr) + 1;
                const float sc = sr / 32000.0f;
                cl_ap_[0].bind(slot(11500, 260), static_cast<int>(241 * sc));
                cl_ap_[1].bind(slot(11800, 110), static_cast<int>(97 * sc));
                cl_n_ = static_cast<int>(1184 * sc);
                cl_line_.bind(slot(12000, cl_n_ + 2), cl_n_ + 2);
                cl_line_.clear();
                return;
            }
            cross_r_ = 0.0f;
            if (cross_) {
                // two lines, one a side, each as long as its delay: the left in the first segment, the right in the second
                tap_r_ = static_cast<int>((t.tap_r_ms > 0.0f ? t.tap_r_ms : t.tap_l_ms) * 0.001f * sr) + 1;
#ifdef D5_REVERB_EXTERNAL_POOL
                int nl = sync ? seg_n_[0] : tap_l_ + 2, nr = sync ? seg_n_[1] : tap_r_ + 2;
                if (nl > seg_n_[0]) nl = seg_n_[0];
                if (nr > seg_n_[1]) nr = seg_n_[1];
                if (tap_l_ >= nl) tap_l_ = nl - 1;
                if (tap_r_ >= nr) tap_r_ = nr - 1;
                tap_line_.bind(seg_[0], nl);
                tap_line2_.bind(seg_[1], nr);
#else
                tap_line_.bind(pool_, 10500);
                tap_line2_.bind(pool_ + 10500, 10500);
#endif
                tap_line_.clear();
                tap_line2_.clear();
                if (sync) sync_taps();
                return;
            }
#ifdef D5_REVERB_EXTERNAL_POOL
            // fm1-d50: only as long as the farthest tap needs (10 817 words for 338 ms at 32 kHz), which fits the first segment
            int need = sync ? seg_n_[0] : (tap_l_ > tap_r_ ? tap_l_ : tap_r_) + 2;
            if (need > seg_n_[0]) need = seg_n_[0];
            if (tap_l_ >= need) tap_l_ = need - 1;
            if (tap_r_ >= need) tap_r_ = need - 1;
            tap_line_.bind(seg_[0], need);
#else
            tap_line_.bind(pool_, 16200);
#endif
            tap_line_.clear();
            if (sync) sync_taps();
        }
#ifdef D5_REVERB_ALT
        if (alt_ok_ && reverb_alt) reverb_alt_reset();
#endif
    }

    // fm1-d50: Delay sync (the FM-1's CLOCK page): the delay types' echo (the left tap; both lines of a cross delay) at ms, as far as the
    // line reaches (about 359 ms, a cross delay's 287 ms, at 32 kHz); 0 the type's own. Turning it on or off rebinds the lines (configure
    // empties them, as a type change does); a new time while it is on only moves the taps.
    void set_sync(float ms) {
        const bool was = sync_ms_ > 0.0f;
        sync_ms_ = ms > 0.0f ? ms : 0.0f;
        if (mode_ < 3) return;
        if (was != (sync_ms_ > 0.0f)) configure(spec_, sr_);
        else if (was) sync_taps();
    }
    void sync_taps() {
        const int n = static_cast<int>(sync_ms_ * 0.001f * sr_) + 1;
        if (tap_line_.size_ >= 2) tap_l_ = n < tap_line_.size_ - 1 ? n : tap_line_.size_ - 1;
        if (cross_ && tap_line2_.size_ >= 2) tap_r_ = n < tap_line2_.size_ - 1 ? n : tap_line2_.size_ - 1;
        // fm1-d50: a plain delay's right tap keeps its distance from the left (Delay 338: 5.6 ms ahead); a short one (Delay 248's
        // 12.3 ms) is no echo and stays where it is
        if (!cross_ && tap_r_own_ > tap_l_own_ / 2) {
            const int r = tap_l_ - (tap_l_own_ - tap_r_own_);
            tap_r_ = r < 1 ? 1 : r;
        }
    }

#ifdef D5_REVERB_EXTERNAL_POOL
    // The pool as two segments: the first takes the allpasses, the entrance and the first comb (11 500 words) or the tap line, the second the other
    // two combs (9 200 words), at 32 kHz. Before attach, or with segments too small, the reverb passes the dry signal only.
    void attach(ReverbSample* seg0, int n0, ReverbSample* seg1, int n1) {
        const bool fits = seg0 && seg1 && n0 >= 11500 && n1 >= 9200;
        seg_[0] = fits ? seg0 : nullptr;
        seg_[1] = fits ? seg1 : nullptr;
        seg_n_[0] = fits ? n0 : 0;
        seg_n_[1] = fits ? n1 : 0;
    }
    bool attached() const { return seg_[0] != nullptr; }
#endif

    void set_balance(float b) { spec_.balance = clamp01(b); }

    // Rebind the three tail loops with another feedback, geometry and
    // damping unchanged. Calibration and tests only: it clears the loops.
    void set_feedback(float fb, float damp_scale = 1.0f) {
        if (mode_ >= 3) return;
        const BossMode& m = *boss_;
        for (int c = 0; c < 3; ++c) {
            comb_[c].bind(slot(6900 + 4600 * c, 4600),
                          static_cast<int>(m.comb_sizes[1 + c] * sr_scale_),
                          comb_filter(m.filter[1 + c], damp_ * damp_scale, fb), fb);
        }
    }

    void note_activity() { age_ = 0; }      // a gate restarts with the note

    float D5_HOT(process)(float x) {
        float l, r;
        process(x, x, x, l, r);
        return l;
    }

    // The chip folds its stereo input to mono and builds the field of the
    // reverb from tap positions; the dry side passes straight through, so
    // the chorus width of the tones lives in the dry part of the mix.
    // `send` feeds the room (the tones' L/MONO signals, dry + chorus wet,
    // summed by the patch); xl and xr are what passes to the outputs dry.
    // The Boss chip folds to mono at its input, and so does this -- but
    // from a send that cannot cancel, not from the stereo pair, whose
    // chorus halves are exact inverses now.
    void D5_HOT(process)(float send, float xl, float xr, float& l, float& r) {
        float wl, wr;
        // 0.316: the VST's wet-only sits 7.5 dB under the dry alone (Medium
        // Hall on a held C4, Arco Upper P1), which 0.595 reproduced -- at
        // 262 Hz. Three combs at a loop gain near 0.75 give this core a
        // steady-state gain that swings 22 dB between neighbouring
        // frequencies (sines 50..1000 Hz: mean -2.4 dB, 262 Hz -7.9), so a
        // one-note calibration lands on a dip; the send is set 5.5 dB lower
        // to put the mean where the VST's C4 sits. A sweep of the loop
        // length by a few samples did nothing to the ripple (the modes move
        // 0.3 %); smoothing it would take tens of samples, audible chorusing.
        const float x = 0.316f * send;
#ifdef D5_REVERB_EXTERNAL_POOL
        if (!seg_[0]) { l = xl; r = xr; return; }   // fm1-d50: no pool attached, dry only
#endif
        // fm1-d50: no send for half a second and the wet part under -100 dB: the room has rung out, and only the dry part passes (with the
        // balance's dry factor) until a send comes. The FM-1's CPU spent a tenth of its time on the reverb of silence.
        if (send == 0.0f && idle_ >= kIdleSamples) {
            const float bi = clamp01(spec_.balance);
            const float dry_only = bi > 0.5f ? 2.0f * (1.0f - bi) : 1.0f;
            l = xl * dry_only;
            r = xr * dry_only;
            return;
        }
        float wet_k = wet_, pol_r = pol_r_;
#ifdef D5_REVERB_ALT
        if (alt_ok_ && reverb_alt) {
            reverb_alt_process(x, wl, wr);
            wet_k = 1.0f;
            pol_r = 1.0f;
        } else
#endif
        if (mode_ < 3) {
            const BossMode& m = *boss_;
            float xin = x;
            if (pre_n_ > 0) {                    // fm1-d50 (#9): the pre-delay; at(1) is the word just written
                pre_.put(x);
                pre_.next();
                xin = pre_.at(pre_n_ + 1);
            }
            entr_.process(xin);
            float link = entr_.out_at(tap_entr_);
            link = ap_[0].process(link);
            link = ap_[1].process(link);
            // fm1-d50: the right early part is the left's input to its last allpass, delayed 0.6 of that allpass: no lag where the
            // left's impulse response has a tap, so the two sides' early parts no longer correlate (VST: L/R correlation 0.00 .. 0.05 on
            // every hall and room; before, 0.14 .. 0.37 here, the early parts sharing two of their three allpasses at lag 0)
            rdel_.put(link);
            rdel_.next();
            const float early_r = rdel_.at(rdel_n_ + 1);
            link = ap_[2].process(link);
            const float out_l1 = comb_[0].out_at(tap_ol_[0]);
            for (int c = 0; c < 3; ++c) comb_[c].process(link);
            // Early part plus tail. Roland's D-50 VST puts most of the wet
            // energy into the first tens of milliseconds and keeps the
            // diffuse tail some 20 dB below it (Medium Hall on a held Arco
            // note: the wet follows the dry's own release for 0.4 s before
            // the 20 dB/s tail shows; a plucked Jazz Guitar Duo leaves a
            // tail 28 dB under its peak). The Boss core alone is all tail
            // -- normalized to the same steady level it rang 15-20 dB too
            // loud after every note. The early signal is the diffused
            // input: after three allpasses on the left, two on the right.
            wl = kTailMix * (1.5f * (out_l1 + comb_[1].out_at(tap_ol_[1] + 1))
                             + comb_[2].out_at(tap_ol_[2] + 1))
               + early_ * link;
            wr = kTailMix * (1.5f * (comb_[0].out_at(tap_or_[0] + 1)
                                     + comb_[1].out_at(tap_or_[1] + 1))
                             + comb_[2].out_at(tap_or_[2] + 1))
               + early_ * early_r;
        } else if (cluster_) {
            const float xt = kTapSend * send;
            tap_line_.put(xt);
            tap_line_.next();
            float d = cl_ap_[0].process(tap_line_.at(tap_l_));
            d = cl_ap_[1].process(d);
            const float loop = cl_line_.at(cl_n_);
            cl_line_.put(d + tap_fb_ * loop);
            cl_line_.next();
            // two taps a side inside the loop, none shared and none at a lag the other side reads
            wl = kClusterGain * (cl_line_.at(1 + cl_n_ * 29 / 100) - cl_line_.at(1 + cl_n_ * 83 / 100)) + echo_ * tap_line_.at(er_l_);
            // fm1-d50: the right pair the other way round (11 % minus 47 %): the VST's slap backs read L/R correlation +0.43 / -0.01 /
            // +0.31 on the suite's burst, this side's old order -0.43 / -0.52 / -0.46
            wr = kClusterGain * (cl_line_.at(1 + cl_n_ * 11 / 100) - cl_line_.at(1 + cl_n_ * 47 / 100)) + echo_ * tap_line_.at(er_r_);
        } else if (cross_) {
            // fm1-d50 (#9): the ping-pong. The left line takes the send and the right line's echo, the right line the left's: the echoes
            // come left (T), right (2T), left (3T) .., each one fb under the last; the right side also passes the send direct, as before.
            // fm1-d50: as the VST measures every cross delay (a burst, its lines flushed): the right line takes the send and the left
            // line's echo, the left line the right's output. Echoes come right (tap_r), left (tap_r + tap_l, x echo), right (x fb) ..;
            // no direct copy on either side.
            const float xt = kTapSend * send;
            tap_line2_.put(xt + tap_fb_ * cross_r_);
            tap_line2_.next();
            const float ro = tap_line2_.at(tap_r_);
            tap_line_.put(ro);
            tap_line_.next();
            cross_r_ = tap_line_.at(tap_l_);     // the left line's echo (fed back to the right)
            wl = echo_ * cross_r_;
            wr = ro;
        } else {
            // Tapped delay: one line, two read positions, the left tap feeds
            // back so cross delays alternate sides.
            // fm1-d50: through reverb_store, as the other lines: with D5_REVERB_INT16 the plain assignment truncated the float to 0 and the
            // delay types (11-14, 20-24, 28-30) were silent on the FM-1 (issue #9)
            // fm1-d50: the loop is tap_l long; the right side reads its own tap of the same line (VST: Delay 338's right echoes sit
            // 5.6 ms ahead of the left's, the width of that type; Delay 248's right side is the send 12.3 ms late, then the repeats).
            const float xt = kTapSend * send;
            tap_line_.put(xt + tap_fb_ * tap_line_.at(tap_l_));
            tap_line_.next();
            wl = echo_ * tap_line_.at(tap_l_);
            wr = tap_line_.at(tap_r_);
        }

        // Gates work on the wet part, the way a gated reverb does: Short
        // and Long Gate hold full level and then cut; the reverse gates
        // rise over their window and cut at its end. The cut is a 5 ms
        // close, not a switch: the analog gate has a closing time, and a
        // one-sample cut of a sounding tail reads as a pop.
        float g = 1.0f;
        if (gate_ > 0 || reverse_ > 0) {
            // fm1-d50: the gates' two sides share part of their wet (VST impulse responses: L/R correlation 0.28 .. 0.39 on the five
            // gate and reverse-gate types, 0.00 on every hall and room); each side takes this much of the other's
            const float t = wl;
            wl += kGateXmix * wr;
            wr += kGateXmix * t;
        }
        if (gate_ > 0) {
            // The gate follows the send, not the note: a gated reverb opens
            // while its input is above the threshold and closes the gate
            // time after it fell below. Intruder FX is the proof -- Long
            // Gate at balance 100 (no dry at all) under an Upper tone that
            // swells in over seconds and releases over more: cut 480 ms
            // after the note starts, the patch was a half-second blip and
            // then digital silence under the held key. Followed, the tail
            // rides through, and the release is cut 480 ms after it sinks
            // under the threshold -- the tone after the key that the VST
            // plays. Threshold and hold are PLAUSIBLE, not measured.
            // fm1-d50: the hold starts when the send falls 30 dB under its recent peak (a 3 ms follower against a 1 s peak), not
            // when it reaches -100 dBFS: an impulse into Short Gate kept the wet 440 ms here against the VST's 170 ms flat and
            // 35 dB / 100 ms fall. After the hold the wet falls at the type's fade_db (the VST's), not in a 5 ms cut. A tone that
            // swells and releases slowly (Intruder FX) stays within 30 dB of its peak and keeps the gate open, as before.
            const float a = x < 0.0f ? -x : x;
            follow_ = a > follow_ ? a : follow_ * kFollowDecay;
            peak_ = follow_ > peak_ ? follow_ : peak_ * kPeakDecay;
            if (follow_ > kGateThreshold && follow_ > 0.03f * peak_) {
                hold_ = gate_;
            } else if (hold_ > 0) {
                --hold_;
            }
            const float step = 1.0f / (sr_ * 0.005f);   // 5 ms ramps
            if (hold_ > 0) {
                gain_ += 1.0f - gain_ < step ? 1.0f - gain_ : step;
            } else if (fade_k_ > 0.0f) {
                gain_ = gain_ < 1e-5f ? 0.0f : gain_ * fade_k_;
            } else {
                gain_ -= gain_ < step ? gain_ : step;
            }
            g = gain_;
        } else if (reverse_ > 0) {
            if (fade_k_ > 0.0f) {
                // fm1-d50: the VST's reverse gate rises from -38 dB to unity evenly in dB over the window, then falls at fade_db
#ifndef D5_NO_REV_CONV
                // fm1-d50: Roland's D-50 VST plays its reverse gates as an impulse response the send is convolved with (rising
                // -38 dB to unity over the window, then falling at fade_db): a 150 ms burst into 26 / 27 peaks 340-420 ms and falls
                // after window + burst, and a held note keeps a steady wet. Here the wet's energy is steered to that convolution,
                // done on the send's energy in 4 ms bins: the gain is the square root of the convolved send energy over the
                // hall's own (smoothed) output energy. A burst once peaked 100 ms early and 12 dB low with the gain timed from
                // the note.
                rv_ex_ += x * x;
                rv_eh_ += wl * wl + wr * wr;
                if (++rv_n_ >= rv_bin_) {
                    rv_n_ = 0;
                    rv_i_ = (rv_i_ + 1) & (kRvBins - 1);
                    rv_ring_[rv_i_] = rv_ex_;
                    float c = 0.0f;
                    for (int k = 0; k < rv_nb_; ++k) c += rv_w_[k] * rv_ring_[(rv_i_ - k) & (kRvBins - 1)];
                    rv_f_ = rv_f_ * rv_fall_ + rv_ring_[(rv_i_ - rv_nb_) & (kRvBins - 1)];
                    c += rv_f_;
                    rv_h_ += 0.25f * (rv_eh_ - rv_h_);
                    rv_hm_ = rv_hm_ * D5_REV_CONV_LAM + rv_ex_;
                    c *= D5_REV_CONV_K;
                    // the square root through exp2 / log2: the FM-1's libm has no sqrtf (the link failed on it)
                    const float q = c / (rv_h_ + D5_REV_CONV_FLOOR * rv_hm_ + c * (1.0f / (D5_REV_CONV_GMAX * D5_REV_CONV_GMAX)) + 1e-12f);
                    const float gt = q > 1e-20f ? fast_exp2(0.5f * fast_log2(q)) : 0.0f;
                    rv_gt_ = gt;
                    rv_ex_ = rv_eh_ = 0.0f;
                }
                rev_g_ += rv_gs_ * (rv_gt_ - rev_g_);
                g = rev_g_;
#else
                if (age_ == 0) rev_g_ = 0.0126f;
                else if (age_ < reverse_) rev_g_ *= rise_k_;
                else rev_g_ = rev_g_ < 1e-5f ? 0.0f : rev_g_ * fade_k_;
                g = rev_g_;
#endif
            } else {
                const int fade = static_cast<int>(sr_ * 0.005f);
                g = age_ < reverse_ ? static_cast<float>(age_) / reverse_
                    : (age_ < reverse_ + fade
                           ? static_cast<float>(reverse_ + fade - age_) / fade
                           : 0.0f);
            }
            if (age_ < 0x7FFFFFF) ++age_;
        }

        // The D-50's crossfade (EPROM page 2, the send rows at 0xB64C with
        // R6 from the balance): below 50 the wet rises linearly and the dry
        // stays, above 50 the dry falls linearly and the wet stays. Roland's
        // D-50 VST measures the same, Medium Hall on one note: wet -6.8 dB
        // at 25 re 50, dry -7 dB at 75 re 0, both flat on their other half.
        // The old x^1.8 amount curve on a 1-b/b mix was 15 dB short of wet
        // at 25 and 50 -- the bank's median balance is 40.
        // fm1-d50: the wet keeps rising above 50, linearly to twice its level at 50. Measured on the VST with its delay lines flushed
        // before each render (pedalboard's reset leaves the previous render in them, which is what read as a flat top half): the
        // tail energy of a short burst rises +6.3 dB from 50 to 100 on Medium Hall (+6.0 on Delay 338), +3.7 dB 50 to 75, and the
        // first echo of Delay 338 is 0.25 / 0.50 / 0.75 / 1.00 of the dry at 25 / 50 / 75 / 100. The dry half was right.
        const float b = clamp01(spec_.balance);
        const float dry = b > 0.5f ? 2.0f * (1.0f - b) : 1.0f;
        const float wet = 2.0f * b;
        l = xl * dry + wl * wet * wet_k * g;
        r = xr * dry + pol_r * wr * wet * wet_k * g;
        if (send == 0.0f && (wl < 0.0f ? -wl : wl) + (wr < 0.0f ? -wr : wr) < 1e-5f) { if (idle_ < kIdleSamples) ++idle_; }
        else idle_ = 0;
    }

private:
    // fm1-d50: the delay types' send, so that their first echo is the dry's level at balance 100 (half of it at 50), as on the VST
    static constexpr float kTapSend = 0.5f;
#ifndef D5_GATE_XMIX
#define D5_GATE_XMIX 0.16f
#endif
    static constexpr float kGateXmix = D5_GATE_XMIX;
    static constexpr int kPool = 21000;  // floats: 3x1950 allpass, 1050 entrance, 3x4600 combs (up to 20700), or 16.2k tap line
#ifndef D5_REV_EARLY
#define D5_REV_EARLY 2.2f
#endif
#ifndef D5_REV_TAIL
#define D5_REV_TAIL 0.6f
#endif
    static constexpr float kEarlyMix = D5_REV_EARLY;
    static constexpr float kTailMix = D5_REV_TAIL;

    // The comb's damping coefficient: the chip's value (/256) times the type's damp, and so that the loop's DC gain fb / (1 - filter) stays
    // under 0.97 (the loop is stable under 1; a damp above 1 raises the coefficient, and with a long decay it would ring on).
    D5_INL static float comb_filter(int chip, float damp, float fb) {
        float f = chip / 256.0f * damp;
        const float cap = 1.0f - fb / 0.97f;
        if (f > cap) f = cap;
        return f < 0.0f ? 0.0f : f;
    }
    D5_INL static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    D5_INL static int clamp_index(int v, int n) { return v < 0 ? 0 : (v >= n ? n - 1 : v); }

    ReverbSpec spec_{};
    float sr_ = 32000.0f;
    float sr_scale_ = 1.0f;
    int mode_ = 1;
    float wet_ = 1.0f;
    int gate_ = 0;
    int reverse_ = 0;
    int age_ = 0;
    // Gate follower state: rectified send with a 3 ms decay and its 1 s peak, the hold
    // countdown, and the ramped gain.
    static constexpr float kGateThreshold = 1e-5f;     // -100 dBFS on x: the VST's Long Gate cuts Intruder FX only at -106 dB, i.e. when the input is gone
    static constexpr float kFollowDecay = 0.98964f;    // exp(-1/(0.003*32000))
    static constexpr float kPeakDecay = 0.99997f;      // exp(-1/(1.0*32000))
    float peak_ = 0.0f, fade_k_ = 0.0f, rise_k_ = 1.0f, rev_g_ = 0.0f;
    static constexpr int kRvBins = 128;   // fm1-d50: the reverse gates' send energy, 4 ms bins (512 ms)
    float rv_ring_[kRvBins] = {};
    float rv_w_[kRvBins] = {};
    int rv_bin_ = 128, rv_nb_ = 0, rv_i_ = 0, rv_n_ = 0;
    float rv_hm_ = 0.0f, rv_ex_ = 0.0f, rv_eh_ = 0.0f, rv_f_ = 0.0f, rv_h_ = 0.0f, rv_gt_ = 0.0f, rv_gs_ = 0.01f, rv_fall_ = 0.0f;
    float follow_ = 0.0f;
    int hold_ = 0;
    float gain_ = 0.0f;

#ifdef D5_REVERB_EXTERNAL_POOL
    // fm1-d50: the pool's word offsets below 11 500 lie in the first segment, the rest (the second and third comb) in the second
    ReverbSample* slot(int offset, int) const { return offset < 11500 ? seg_[0] + offset : seg_[1] + (offset - 11500); }
    ReverbSample* seg_[2] = {nullptr, nullptr};
    int seg_n_[2] = {0, 0};
#else
    ReverbSample* slot(int offset, int) { return pool_ + offset; }
    ReverbSample pool_[kPool] = {};
#endif
    ReverbAllpass ap_[3];
    ReverbLine pre_;                      // fm1-d50 (#9): the pre-delay's line
    ReverbLine rdel_;                     // fm1-d50: the right early part's delay
    int rdel_n_ = 0;
    float early_ = 1.0f;
    int pre_n_ = 0;                       // its delay in samples, 0: none
    float damp_ = 1.0f;
    ReverbEntrance entr_;
    ReverbComb comb_[3];
    const BossMode* boss_ = &boss_mode(1);
    ReverbLine tap_line_;
    ReverbLine tap_line2_;                // fm1-d50: the right line of a ping-pong (cross_)
    bool cross_ = false;
    bool cluster_ = false;              // fm1-d50: the slap backs' cluster (ReverbType::cluster)
    int er_l_ = 0, er_r_ = 0, cl_n_ = 0;
    ReverbAllpass cl_ap_[2];
    ReverbLine cl_line_;
    static constexpr float kClusterGain = 1.0f;
    float cross_r_ = 0.0f;              // the left line's last echo, fed back to the right
    int tap_entr_ = 0, tap_ol_[3] = {0, 0, 0}, tap_or_[3] = {0, 0, 0};
    int tap_l_ = 0, tap_r_ = 0;
    float sync_ms_ = 0.0f;              // fm1-d50: set_sync's echo, 0 the type's own
    float tap_fb_ = 0.0f;
    int tap_l_own_ = 0, tap_r_own_ = 0; // fm1-d50: the type's own taps (sync_taps keeps a plain delay's right tap at its distance)
    float echo_ = 1.0f;
    float pol_r_ = 1.0f;
    static constexpr int kIdleSamples = 16000;   // fm1-d50: see process
    int idle_ = 0;
#ifdef D5_REVERB_ALT
    bool alt_ok_ = false;                 // fm1-d50: the type is kReverbAltType, which reverb_alt plays
#endif
};
#endif  // D5_NO_REVERB

}  // namespace d5
