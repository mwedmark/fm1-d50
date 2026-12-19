// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Michi71
//
// The D-50's envelope shape, shared by TVA and TVF: three timed levels, a
// sustain the note holds at, and a release to an end level. The panel calls
// them T1..T5 and L1..L3; the parameter ranges are in the MIDI implementation
// chart under "Each partial block".
#pragma once

#include <cmath>
#include <cstdint>

#include "d5_engine/d5_fastmath.h"
#include "d5_engine/d5_hot.h"

namespace d5 {

struct Env5Spec {
    float t[5] = {0.004f, 0.10f, 0.20f, 0.30f, 0.40f};   // seconds
    float l[3] = {1.0f, 0.85f, 0.7f};
    float sustain = 0.6f;
    float end = 0.0f;
    // The LA envelopes run linear in decibels, not in amplitude: a single
    // note of the reference recording decays at a constant -34 dB/s, which
    // an amplitude-linear segment cannot do -- it holds energy up and then
    // dives. TVA envelopes set this; TVF keeps linear segments because its
    // output feeds a cutoff that is already exponential.
    bool log_segments = false;
    // Amplitude of chip level 0 (100 units under full, -37.6 dB) for the
    // TVA: a segment to level 0 ramps there in its own time and then keeps
    // falling at that rate to silence -- the VST's fall from 48 to 0 at
    // T4 68 runs at 25 dB/s where the fall from 100 runs at 52, the rate
    // scaling with the start level, and both continue straight past -40
    // to -80 dB. Zero (the default) keeps the plain floor.
    float zero = 0.0f;
    // Per-segment decay RATES in dB/s, used for falling log segments when
    // non-zero. The LA chip's time bytes set rates, not durations -- the
    // proof is Horn Section, whose measured release of -37.8 dB/s equals
    // its byte through the fitted map, while duration semantics predicted
    // -108 -- and munt implements the MT-32 sibling the same way. Rising
    // segments keep durations.
    float r[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    // fm1-d50: per-segment fall in dB/s for a segment into a sustain of 0 that starts at chip zero already (no distance to
    // travel): Roland's D-50 VST falls from there at the release law's rate of the segment's own time byte (T4 50 / 60 / 80 /
    // 100: 110 / 35 / 4.5 / 0.3 dB/s, the law's 112 / 36 / 4.2 / 0.5), where the empty segment ended the note at once.
    float zr[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
};

// ---------------------------------------------------------------------------
// The firmware's own envelope arithmetic (IC25 disassembly, workflows
// wgt50aax0 and wni28ji2j). The chip runs each segment as a hardware ramp:
// the CPU computes ONE rate index per segment, the ramp doubles speed per
// +8 on it, and the CPU's time-law table compensates the level distance so
// inner segments come out time-constant. The release skips the law -- its
// lookup is computed and then overwritten, dead code in the ROM -- so it
// is rate-constant: release time grows with the level it starts from.
//
// The raw panel bytes of one envelope, as the conversion engine reads them.
struct EnvBytes {
    uint8_t t[5] = {0, 0, 0, 0, 0};    // T1..T5, panel 0..100
    uint8_t l[4] = {0, 0, 0, 0};       // L1..L3 + sustain, panel 0..100
    uint8_t end = 0;                   // 0: release to silence, else to full
    uint8_t time_kf = 0;               // TVF p21 / TVA p50, 0..4
    uint8_t vel_kf = 0;                // TVA p49 only, 0..4
};

// The time law at IC25 0x008C, byte-verified: law[0]=1, then
// floor(8*log2(103/d)). Adding it to a rate index makes the ramp finish a
// distance-d segment in (nearly) the same time as a distance-103 one.
inline constexpr uint8_t kEnvLaw[102] = {
    1, 53, 45, 40, 37, 34, 32, 31, 29, 28, 26, 25, 24, 23, 23, 22, 21,
    20, 20, 19, 18, 18, 17, 17, 16, 16, 15, 15, 15, 14, 14, 13, 13, 13,
    12, 12, 12, 11, 11, 11, 10, 10, 10, 10, 9, 9, 9, 9, 8, 8, 8,
    8, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 4,
    4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2,
    2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};

// The chip ramp's absolute clock: kRampClock * 2^(-idx/8) units per second.
// 64000 at 32 kHz, which is munt's derivation for the same chip in the MT-32.
//
// This carried 64000 * sqrt(2) = 90509.7 for months, on four measurements that
// were all taken on played phrases with the patch's reverb in them (Soundtrack's
// swell, Staccato's release, Pizzagogo's body). Two of those four were later
// retracted for measuring something else entirely -- Horn Section's "release"
// was a type-8 reverb tail, Stereo Polysynth's was its filter closing -- and
// the sqrt(2) rested on the remainder.
//
// A dry single note settles it. The release is rate-constant by construction
// (no law term, see below), so it is the one segment that measures this clock
// directly, and with reverb and chorus at zero it is a straight line in dB:
//
//   Soundtrack, C5, dry:  -18.25 dB/s, and the fit moves by 0.1 % whether it
//                         is taken over 10, 20 or 50 ms windows
//   this engine at 64000: -18.16 dB/s   (0.6 % out)
//   at 90509.7:           -25.65 dB/s   (40 % out)
//
// A second dry note, Choir at C5, agrees: -206 dB/s measured, -240 at 64000
// (16 % out, inside that recording's own +/-18 % spread -- 0.2 s of stepped,
// vibrato-ridden fall is a far weaker measurement) and -337 at 90509.7, which
// is 64 % out and outside any reading of it.
//
// So the factor that fell out is exactly the one we put in. What remains open
// is the last digit: Soundtrack says 64000, Choir on its own would say 56000,
// and only a slow-release patch recorded dry on real hardware would separate
// them. The source here is Roland's own software model, not the machine.
//
// Overridable so a calibration run can sweep it without editing the source.
#ifndef D5_RAMP_CLOCK
#define D5_RAMP_CLOCK 64000.0f
#endif
inline constexpr float kRampClock = D5_RAMP_CLOCK;

inline float env_ramp_seconds(int dist_units, int idx) {
    if (dist_units <= 0) return 0.0f;
    return static_cast<float>(dist_units)
           * fast_exp2(static_cast<float>(idx) * 0.125f) * (1.0f / kRampClock);
}

inline int env_law(int dist) {
    return kEnvLaw[dist < 0 ? 0 : (dist > 101 ? 101 : dist)];
}

inline int env_clamp_idx(int idx) {
    return idx < 1 ? 1 : (idx > 127 ? 127 : idx);
}

// Arithmetic shift by a keyfollow byte's complement, zero-gated where the
// ROM gates it. C++'s >> on a negative int is the arithmetic shift the
// 78K/III performs (MOV1 CY,X.7; SUBC chains).
inline int env_kf_shift(int value, int kf, int base) {
    if (kf <= 0) return 0;
    if (kf > 4) kf = 4;
    return value >> (base - kf);
}

// The TVA bias magnitude curve at IC25 0x0AB2, indexed by the bias level
// byte p38 (0..12 = panel -12..0): level steps lost per semitone past the
// bias point are (curve * distance) >> 5, with a hard mute once the
// product reaches 0x1000 (workflow ws3rfxpjr, 0x09C4-0x09DB).
inline constexpr uint8_t kTvaBiasCurve[13] = {
    255, 187, 137, 100, 74, 54, 40, 29, 21, 15, 10, 5, 0};

// The complete TVA level basis, byte-exact from the note-on chain
// (0x040C tone-compile loop + 0x09E8 velocity term + 0x09C4 bias):
// everything is additive in the chip's 16-per-octave log unit. p35+31
// minus a velocity headroom of 1.5*|p36-50| minus half the resonance
// (synth partials only -- the resonance term compensates the resonance
// recipe's loudness), plus the velocity term, minus the keyboard bias.
// Nominal full level (p35=100, neutral velocity range) is 131; a hot
// strike on a full positive range reaches 155, which is the design
// ceiling -- 155 + envelope 100 = 255, the chip's full scale.
inline constexpr int kTvaChipFloor = -13;

inline int tva_chip_level(int p35, int p36, int p14, bool is_pcm,
                          int p37, int p38, int key, int vel127) {
    // fm1-d50: the Velocity Range counts in full, as the ROM has it (v1.06 0x09C4-0x0A17). Issue #95 had scaled it to 6/16 from one
    // recording; Roland's D-50 VST agrees with the ROM instead: a saw at velocity range 100 / 75 / 25 / 0 moves -23.7 / -12.1 / +12.1 /
    // +23.7 dB from velocity 100 to 20 there and here (6/16 gave -8.7 / -4.5 / +4.5 / +8.6), and the static level steps between the
    // ranges within 0.8 dB of the VST's. D5_TVA_VELO_Q16 6 restores #95.
#ifndef D5_TVA_VELO_Q16
#define D5_TVA_VELO_Q16 16
#endif
    const int d50 = (p36 - 50) * D5_TVA_VELO_Q16 / 16;
    const int mag = d50 < 0 ? -d50 : d50;
    // fm1-d50: the velocity headroom is the velocity term at velocity 100, (4 x 100 x |range - 50|) >> 8 = (25 x |d|) >> 4, so a
    // strike at 100 is neutral whatever the range. Roland's D-50 VST: range 100 / 75 / 25 / 0 at velocity 100 all play at the
    // neutral level (the ROM's 1.5 x |d| left them +1.1 / +0.75 / +0.6 / +0.6 dB hot), and the whole velocity curve then lands
    // within 0.4 dB of the VST's at velocities 1..127.
    int base = p35 + 31 - ((25 * mag) >> 4) - (is_pcm ? 0 : p14 >> 1);
    if (base < 0) base = 0;
    const int velT = d50 >= 0 ? (4 * d50 * vel127) >> 8
                              : (4 * (-d50) * (128 - vel127)) >> 8;
    int bias = 0;
    const int pt = (p37 & 0x3F) - 27;
    const int dist = (p37 & 0x40) ? (key - pt) : (pt - key);
    if (dist > 0) {
        // fm1-d50: no mute past the curve. Roland's D-50 VST goes on down to a floor (see the return below): bias level 0 at 12 / 18 /
        // 24 keys from the point gives -36.0 / -54.3 / -54.2 dB, here -35.8 and then silence.
        const int prod = kTvaBiasCurve[p38 > 12 ? 12 : p38] * (dist > 64 ? 64 : dist);
        bias = prod >> 5;
    }
    int chip = base + velT - bias;
    // The chip level tops out at 142 -- Roland's D-50 VST: level 100 and
    // level 90 with velocity sensitivity 100 both land at the same +4.2 dB
    // over level 100's neutral at velocity 127, level 80 stays 3.8 dB
    // under it, and a bias point below the key comes off before the cap.
    if (chip > 142) chip = 142;
    // fm1-d50: the floor is 144 units (54.2 dB) under level 100's 131, not 0 and silence: the VST holds -54.3 dB there whatever took
    // the level down (level 100, 60, 30 with bias level 0 at 12..24 keys all land on it).
    return chip < kTvaChipFloor ? kTvaChipFloor : chip;
}

// TVF envelope from bytes. D is the effective depth 0..255 the firmware
// computes at note-on -- min(255, (p18 * velocity-bias) >> 6) -- and every
// level distance is scaled by it before the law: the TVF ramp thinks in
// chip cutoff units, (L * D) >> 8. All five phases share the time
// keyfollow; the attack byte has NO 1.25 factor, the inner segments and
// the release do. Levels stay the engine's 0..1 of full depth -- the
// distances here only shape the times.
inline void build_tvf_env(const EnvBytes& b, int D, int key, Env5Spec& out) {
    const int kf = env_kf_shift(key, b.time_kf, 5);
    out.log_segments = false;
    const int lp[5] = {0, b.l[0], b.l[1], b.l[2], b.l[3]};
    for (int k = 0; k < 4; ++k) {
        const int dist = ((lp[k + 1] > lp[k] ? lp[k + 1] - lp[k]
                                             : lp[k] - lp[k + 1]) * D) >> 8;
        int idx;
        if (k == 0) {
            // Byte 0 is the fastest RAMP, not an instant jump: the chip's
            // rate table has a floor (idx 1 tops out near 3 ms for a
            // full-scale swing). Snapping here made every percussive
            // attack a single-sample step -- the dust-grain pop in fast
            // sequences.
            if (dist == 0) { out.t[0] = 0.0f; continue; }
            idx = env_clamp_idx(env_law(dist) + b.t[0] - kf);
        } else {
            int u = b.t[k] - kf;
            if (u < 1) u = 1;
            int u125 = u + (u >> 2);
            if (u125 > 127) u125 = 127;
            idx = env_clamp_idx(env_law(dist) + u125);
        }
        out.t[k] = env_ramp_seconds(dist, idx);
        out.r[k] = 0.0f;
    }
    // Release: no law term -- rate-constant, 1.25 on the byte. r[4] is in
    // env-level units (0..1 of full depth) per second.
    int u = b.t[4] - kf;
    if (u < 0) u = 0;
    const int idx5 = env_clamp_idx(u + (u >> 2));
    const float rate_units = kRampClock * fast_exp2(-idx5 * 0.125f);
    const int full = (100 * (D < 1 ? 1 : D)) >> 8;
    out.r[4] = rate_units / static_cast<float>(full < 1 ? 1 : full);
    out.t[4] = ((b.end ? 100 - b.l[3] : b.l[3]) * D >> 8) / rate_units;
}

// TVA envelope from bytes. The ramp thinks in raw panel level units --
// they ARE the chip's log-amp units, 16 per octave (0.376 dB each; the
// ROM writes target = base + L with no conversion, and munt's LA32 pins
// the exponent at 2^(value/16)). So the levels come out exponential, the
// falling segments run at constant dB/s over the firmware's duration, and
// a sustain of 0 is the one absolute silence the ROM special-cases.
// Velocity shifts only the attack; the key keyfollow shifts every phase.
inline void build_tva_env(const EnvBytes& b, int key, int vel127,
                          float level, Env5Spec& out) {
    const int kf = env_kf_shift(key, b.time_kf, 4);
    // fm1-d50: zero-gated like the key's shift: with velocity keyfollow 0 the VST's attack is the same at velocity 20, 40, 63 and
    // 127 (0.127 s, T1 50), where the arithmetic shift of a soft velocity still took one rate step (0.140 s under 64).
    const int voff = b.vel_kf == 0 ? 0 : (vel127 - 64) >> (6 - (b.vel_kf > 4 ? 4 : b.vel_kf));
    out.log_segments = true;
    out.zero = level * fast_exp2(-6.25f);
    for (int k = 0; k < 3; ++k)
        out.l[k] = fast_exp2((static_cast<int>(b.l[k]) - 100) * 0.0625f) * level;
    out.sustain = b.l[3] == 0
        ? 0.0f : fast_exp2((static_cast<int>(b.l[3]) - 100) * 0.0625f) * level;
    out.end = b.end ? level : 0.0f;

    // Attack: the law on the target level either way. Byte 0 is the
    // fastest ramp the chip has (idx clamps to 1, a full-scale swing in
    // ~3 ms), NOT an instant jump -- a snapped attack steps the sample by
    // a quarter of full scale and crackles in sequences. Only a zero
    // target has no distance to travel.
    // Duration against Roland's D-50 VST (one partial, L1 100, time to
    // -1 dB): T1 40/50/60/70 take 0.07/0.16/0.38/0.89 s there, 0.53 of the
    // firmware-index reading; a lower target lengthens the VST's attack
    // only mildly (L1 50: x1.2, L1 25: x1.6), half the law's effect. And
    // the chip climbs in the log domain here as well -- -20 dB at two
    // thirds of the way, -6 dB at 0.9 -- so Env5 ramps the attack like
    // the other segments (kFloor up).
    if (b.l[0] == 0) {
        out.t[0] = 0.0f;
    } else {
        // fm1-d50: time keyfollow 4 leaves the attack off the key: Roland's D-50 VST, TVA T1 50, keyfollow 4, at notes 36 / 48 / 60
        // / 72 / 84 and velocities 40 / 100 / 127 (velocity keyfollow 0): the attack takes 0.65 of keyfollow 0's time every time,
        // five rate steps, where key >> 0 gave the decays' 24 steps either way (0.53 s at note 36, 17 ms at 84). Keyfollow 0..3 and
        // the velocity term (keyfollow 2, 4) agree as they were; the decays at 4 follow the key.
        const int kfa = b.time_kf >= 4 ? 5 : kf;
#ifndef D5_ATK_LAW
#define D5_ATK_LAW 0.62f   // fm1-d50: 0.62 of the law, not half (see below)
#endif
        // fm1-d50: 0.62 of the law, in fractional rate steps. Roland's D-50 VST, T1 76 to L1 25 / 36 / 60 / 100 (held there): the
        // -3 dB point at 2.34 / 2.03 / 1.69 / 1.50 s; this engine with half the law 1.78 s at L1 36 and 1.57 at 60, now 2.30 /
        // 2.00 / 1.69 / 1.48.
        const float fidx = static_cast<float>(b.t[0] - voff - kfa) + D5_ATK_LAW * static_cast<float>(env_law(b.l[0]));
        const float cidx = fidx < 1.0f ? 1.0f : (fidx > 127.0f ? 127.0f : fidx);
        out.t[0] = static_cast<float>(160 + b.l[0]) * fast_exp2(cidx * 0.125f) * (1.0f / kRampClock) * 0.53f;
    }
    out.r[0] = 0.0f;
    for (int k = 1; k < 4; ++k) {
        const int dist = b.l[k] > b.l[k - 1] ? b.l[k] - b.l[k - 1]
                                             : b.l[k - 1] - b.l[k];
        int u = b.t[k] - kf;
        if (u < 1) u = 1;
        int u125 = u + (u >> 2);
        if (u125 > 127) u125 = 127;
        const int idx = env_clamp_idx(env_law(dist) + u125);
        out.t[k] = env_ramp_seconds(dist, idx);
        out.r[k] = 0.0f;
        out.zr[k] = kRampClock * fast_exp2(-env_clamp_idx(u125) * 0.125f) * (6.0206f / 16.0f);
    }
    // Release: rate-constant, 1.25 on the byte, no law. In dB/s through
    // the 0.376 dB chip unit; Env5's rate semantics resolve the duration
    // from wherever the level actually is at note-off.
    int u = b.t[4] - kf;
    if (u < 0) u = 0;
    const int idx5 = env_clamp_idx(u + (u >> 2));
    out.r[4] = kRampClock * fast_exp2(-idx5 * 0.125f) * (6.0206f / 16.0f);
    out.t[4] = (b.end ? (100 - b.l[3]) : b.l[3]) * 0.376f / out.r[4];
}

class Env5 {
public:
    void start(const Env5Spec& spec, float sample_rate, float from = 0.0f) {
        spec_ = spec;
        sr_ = sample_rate;
        // No level reset here: a retriggered voice keeps what the ramp
        // currently holds and glides into its new attack from there. That
        // is the chip's behaviour -- munt's LA32Ramp: "the starting point
        // of the ramp is whatever internal value the LA-32 had when the
        // registers were set". Zeroing levels on a stolen voice cut a
        // sounding note in one sample. Only construction starts at 0.
        held_ = true;
        arm(0, spec_.l[0]);
        // fm1-d50: a linear attack that starts no lower than `from` (the TVF's register floor, see SynthVoice) keeps its rate, so
        // it arrives that much earlier.
        if (from > 0.0f && !seg_log_ && remaining_ > 0 && level_ < from && spec_.l[0] > from) {
            remaining_ = static_cast<int32_t>(remaining_ * (spec_.l[0] - from) / (spec_.l[0] - level_));
            level_ = from;
            step_ = remaining_ > 0 ? (spec_.l[0] - level_) / remaining_ : 0.0f;
        }
    }

    void release() {
        if (held_) {
            held_ = false;
            arm(4, spec_.end);
        }
    }

    // The CPU governor's exit: fade what is left to nothing over a few
    // milliseconds and be done. Not a D-50 behaviour -- the chip had the
    // silicon to let every tail run -- but a tail already on its way down,
    // faded over 20 ms, is inaudible, and an underrun is not.
    void quick_release(float sample_rate, float ms = 20.0f) {
        held_ = false;
        seg_ = 4;
        remaining_ = static_cast<int32_t>(sample_rate * ms * 0.001f);
        if (remaining_ < 1) remaining_ = 1;
        const float kFloor = 1.0e-3f;
        const float from = level_ < kFloor ? kFloor : level_;
        seg_log_ = true;
        factor_ = std::pow(kFloor / from, 1.0f / static_cast<float>(remaining_));
        step_ = -level_ / static_cast<float>(remaining_);
        if (level_ < kFloor) level_ = kFloor;
    }

    D5_INL bool finished() const { return !held_ && seg_ >= 5; }
    // Past chip zero the ramp keeps its rate down to the floor, then silence. fm1-d50: -80 dB, not -90 (D5_TAIL_FLOOR): the last
    // 10 dB of every tail are under the 16-bit output's noise and held voices the CPU needs for new notes.
#ifndef D5_TAIL_FLOOR
#define D5_TAIL_FLOOR 1.0e-4f
#endif
    D5_INL void coast_step() {
        level_ *= factor_;
        if (level_ <= D5_TAIL_FLOOR) {
            level_ = 0.0f;
            coast_ = false;
            if (!held_ && seg_ == 4) seg_ = 5;
        }
    }
    D5_INL float level() const {
        if (spec_.log_segments && remaining_ <= 0 && !coast_ && level_ <= 1.05e-3f && to_zero_) return 0.0f;
        return level_ < 0.0f ? 0.0f : level_;
    }

    // Advance n samples at once -- the control-rate path. Segment changes
    // land on block edges; the shortest documented segment (4 ms) still
    // spans eight blocks, so nothing audible is lost.
    float D5_HOT_TAG(d5_env_next_n, next_n)(int32_t n) {
        while (n > 0) {
            if (remaining_ > 0) {
                const int32_t k = remaining_ < n ? remaining_ : n;
                if (seg_log_) {
                    for (int32_t j = 0; j < k; ++j) level_ *= factor_;
                } else {
                    level_ += step_ * k;
                }
                remaining_ -= k;
                n -= k;
            } else if (held_ && seg_ < 3) {
                arm(seg_ + 1, seg_ + 1 < 3 ? spec_.l[seg_ + 1] : spec_.sustain);
            } else if (coast_) {
                for (int32_t j = 0; j < n && coast_; ++j) coast_step();
                break;
            } else if (held_) {
                level_ = spec_.sustain;
                break;
            } else if (seg_ == 4) {
                seg_ = 5;
                level_ = spec_.end;
                break;
            } else {
                break;
            }
        }
        return level();
    }

    D5_INL float D5_HOT_TAG(d5_env_next, next)() {   // fm1-d50: inline in the partials' sample loops
        if (remaining_ > 1) {            // fm1-d50: stays in the segment; level() then is the plain clamp
            if (seg_log_) level_ *= factor_;
            else level_ += step_;
            --remaining_;
            return level_ < 0.0f ? 0.0f : level_;
        }
        if (remaining_ > 0) {
            if (seg_log_) level_ *= factor_;
            else level_ += step_;
            --remaining_;
        } else if (held_ && seg_ < 3) {
            arm(seg_ + 1, seg_ + 1 < 3 ? spec_.l[seg_ + 1] : spec_.sustain);
        } else if (coast_) {
            coast_step();
        } else if (held_ && seg_ == 3) {
            level_ = spec_.sustain;          // hold until release
        } else if (!held_ && seg_ == 4) {
            seg_ = 5;
            level_ = spec_.end;
        }
        return level();
    }

private:
    void D5_HOT_SHARED(arm)(int seg, float target) {
        seg_ = seg;
        remaining_ = static_cast<int32_t>(spec_.t[seg] * sr_);
        // Rate semantics OUTRANK the stored duration: a rate-constant
        // release runs from wherever the level is now, and its duration
        // cannot be precomputed. The instant-jump shortcut used to be
        // checked first, so a sustain of 0 -- whose release duration
        // precomputes to zero -- cut held notes to silence in one sample.
        // That was the light pop on every pluck released early.
        //
        // Log-linear glide for every segment, the attack included: the chip
        // ramps its log-domain level at a constant rate in both directions,
        // and Roland's D-50 VST shows it -- a T3 of 70 rising from 0 to 100
        // climbs at 12.5 dB/s, straight in dB, from -35 to -3 dB in 2.6 s;
        // the linear-amplitude rise we had reached -10 dB by 1.8 s where the
        // VST was still at -23. The attack reaches -20 dB at two thirds of
        // its time and -6 dB at 0.9 (T1 60: 0.235/0.34/0.38 s), the mark
        // of a rise from the floor at constant dB/s.
        seg_log_ = spec_.log_segments;
        // -60 dB, not -96: the last segment glides to "zero" through this
        // floor, and the deeper it lies the steeper that dive reads in
        // dB/s against what a recording shows.
        const float kFloor = 1.0e-3f;
        coast_ = false;
        if (seg_log_) {
            // A level already under the floor (a coasting tail) starts a
            // FALLING segment from where it is -- raising it to the floor
            // first put a -60 dB bump under every key-up of a percussive
            // note, a faint ghost tone. Rises still start at the floor.
            const float kBelow = 3.2e-5f;
            const bool rising = target > level_;
            // fm1-d50: a rise starts at the floor under the envelope's own level (spec_.zero is level x 2^-6.25), not at an
            // absolute -60 dB. Roland's D-50 VST, T1 55 / 76, TVA level 100 / 68 / 40: the attack's -30 .. -1 dB marks do not move
            // with the level (T1 76: -3 dB at 1.14 / 1.13 / 1.09 s); from the absolute floor a quieter partial climbed a shorter
            // dB distance at the same duration and reached -3 dB late (1.14 / 1.45 / 1.41 s).
#ifndef D5_RISE_REL
#define D5_RISE_REL 1
#endif
            const float lo = rising ? ((D5_RISE_REL && spec_.zero > 0.0f) ? kFloor * 215.27f * spec_.zero : kFloor) : kBelow;   // 215.27 = 2^6.25 / 2^-1.5: unchanged at the nominal level (chip 131)
            const float from = level_ < lo ? lo : level_;
            const float z = spec_.zero > kFloor ? spec_.zero : kFloor;
            const bool to_zero = target <= z && (seg >= 3 || (seg == 4));
            const float to = to_zero ? z : (target < kFloor ? kFloor : target);
            coast_ = to_zero && spec_.zero > 0.0f;
            to_zero_ = to_zero || target < kFloor * 0.5f;   // fm1-d50: a low level held on purpose (the TVA floor) is no silence
            // At chip zero already, heading for silence: fall at the byte's rate (a release by its own rate law -- the VST
            // releases a note held at chip zero at T5 45 in 0.4 s, the same slope as from sustain 20, where the empty distance
            // cut it in one sample).
            const float zrate = spec_.r[seg] > 0.0f ? spec_.r[seg] : spec_.zr[seg];
            if (coast_ && target <= 0.0f && zrate > 0.0f && from <= to * 1.001f) {
                level_ = from; remaining_ = 0; step_ = 0.0f;
                factor_ = fast_exp2(-zrate * (0.16609640f / sr_));   // 10^(-rate / 20 / sr)
                return;
            }
            if (spec_.r[seg] > 0.0f) {
                // Rate semantics: duration follows from the dB distance.
                const float dist_db = 20.0f * std::log10(from / to);
                remaining_ = static_cast<int32_t>(dist_db / spec_.r[seg] * sr_);
            }
            if (remaining_ <= 0) {
                level_ = target; step_ = 0.0f; factor_ = 1.0f;
                remaining_ = 0; seg_log_ = false;
                return;
            }
            step_ = 0.0f;
            factor_ = std::pow(to / from, 1.0f / static_cast<float>(remaining_));
            if (level_ < from) level_ = from;
            return;
        }
        if (spec_.r[seg] > 0.0f && target < level_) {
            // Linear falling with a rate (the TVF release).
            remaining_ = static_cast<int32_t>((level_ - target) / spec_.r[seg] * sr_);
            if (remaining_ < 1) remaining_ = 1;
        }
        if (remaining_ <= 0) { level_ = target; step_ = 0.0f; factor_ = 1.0f; return; }
        step_ = (target - level_) / remaining_;
        factor_ = 1.0f;
    }

    Env5Spec spec_{};
    float sr_ = 32000.0f;
    float level_ = 0.0f;
    float step_ = 0.0f;
    float factor_ = 1.0f;
    bool seg_log_ = false;
    bool coast_ = false;          // ramping past chip zero at the segment's rate
    bool to_zero_ = true;         // the segment heads for silence (not a low sustain)
    int32_t remaining_ = 0;
    int seg_ = 0;
    bool held_ = false;
};

}  // namespace d5
