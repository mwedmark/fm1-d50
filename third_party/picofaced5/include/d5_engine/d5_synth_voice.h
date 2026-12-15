// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Michi71
//
// Synth partial of the LA engine: the half that is generated rather than
// sampled, and the half responsible for the D-50's sustains.
//
// The LA32 has no filter. It builds the *already filtered* waveform directly:
// a square is assembled from a rising cosine segment, a high plateau, a
// falling cosine segment and a low plateau, and the cutoff sets how wide the
// cosine segments are -- a low cutoff means long, soft slopes and few
// harmonics. Resonance is a decaying sine at the cutoff frequency, restarted
// every cycle and windowed so it does not click. A sawtooth is that square
// multiplied by a cosine at the fundamental -- which doubles the comb. The
// MT-32 compensates in its control ROM (munt TVP: saw basePitch 4096 units
// below square), but the D-50 does not: its pitch constant is built from
// coarse and fine only (ic25 0x0357, neutral constant 0x2480 = 36*256+128),
// no waveform byte is read anywhere on the pitch path. So the doubling
// survives to the outputs and the D-50's saw genuinely plays one octave
// above its square at equal settings -- the WaveSQU/WaveSAW captures show
// exactly that (262 Hz vs 524 Hz, same key), and the factory bank is
// written around it (square partials sit one coarse octave above the saw
// they double). This follows the model munt documents for the chip
// (mt32emu, LA32WaveGenerator); no code is taken from it -- LGPL-2.1
// upstream, and the description is what matters here.
//
// Doing it this way is also what makes the partial cheap enough for the
// RP2350: no filter state, no oversampling, one cosine table.
#pragma once

#include <cmath>
#include <cstdint>

#include "d5_engine/d5_env.h"
#include "d5_engine/d5_fastmath.h"
#include "d5_engine/d5_hot.h"
#include "d5_engine/d5_mod.h"
#include "d5_engine/d5_mod.h"

// fm1-d50: the chip's partial output is an integer, truncated toward zero (munt's unlog: a 13-bit value shifted right). Roland's
// D-50 VST plays a saw at cutoff 0 (chip 55, -55 dB) as a three-level wave, 0 and +-1 step, and resonance, which takes half its
// value off the TVA level, pushes it under the step: cutoff 0 at resonance 20 is a train of single steps, at 30 silence. The
// step in partial output units (fitted on the suite's cutoff 0..20 cases: 5e-5 .. 1.4e-4 tried, 6e-5 best) applies below chip
// D5_PARTIAL_QUANT_CV only, where the partial is quiet enough for it to show; above it it is under the output's own LSB.
#ifndef D5_PARTIAL_QUANT
#define D5_PARTIAL_QUANT 6e-5f
#endif
#ifndef D5_PARTIAL_QUANT_CV
#define D5_PARTIAL_QUANT_CV 96.0f
#endif

namespace d5 {

enum class Waveform : uint8_t { kSquare = 0, kSawtooth = 1 };

struct SynthSpec {
    Waveform waveform = Waveform::kSawtooth;
    float pulse_width = 0.5f;      // 0..1, panel "WG Pulse Width"
    float cutoff = 0.7f;           // 0..1, panel "TVF Cutoff Frequency"
    float resonance = 0.3f;        // 0..1, panel "TVF Resonance"
    float tvf_env_depth = 0.4f;    // 0..1 of the panel byte; linear in chip units
    float cutoff_keyfollow = 0.0f; // ratio; the cutoff tracks the keyboard
    float tvf_velo = 0.0f;         // 0..1 of the sensitivity byte
    float pitch_keyfollow = 1.0f;  // the WG ratio; the TVF tracks the difference
    float pw_velo = 0.0f;          // -7..+7, PW Velocity Range (offset 9)
    // TVF ENV Depth Keyfollow (offset 20): the key subtracts from the
    // depth's velocity term (>> 4-value), hard zero at 0 (IC25
    // 0x1986-0x19A4; Roland patched this term's sign from ADD to SUB in
    // the mask ROM -- the dead original still sits at 0x08FE).
    uint8_t tvf_depth_kf = 0;      // 0..4
    // The raw envelope bytes; when env_from_bytes is set, Voice::note_on
    // resolves them through the firmware's own segment arithmetic
    // (build_tvf_env / build_tva_env) and the Env5Specs below are only
    // the hand-built preset path's fallback.
    EnvBytes tvf_bytes{};
    EnvBytes tva_bytes{};
    bool env_from_bytes = false;
    // Preset-path fallback level; the byte path below displaces it.
    float tva_level = 1.0f;
    // The raw bytes of the TVA level basis (tva_chip_level in d5_env.h):
    // level p35, velocity range p36, resonance p14 (its half compensates
    // the resonance recipe's loudness on synth partials), bias point and
    // level p37/p38.
    uint8_t tva_level_byte = 100;
    uint8_t tva_velo_byte = 50;
    uint8_t reso_byte = 0;
    uint8_t tva_bias_point = 0;
    uint8_t tva_bias_level = 12;
    // TVF Bias (offsets 16/17): beyond the bias point the cutoff tilts by
    // bias_slope chip units per semitone -- the ROM multiplies a 15-entry
    // magnitude table (0x08EC, symmetric around index 7) by the key
    // distance in the direction the point's bit 6 selects
    // (IC25 0x080C-0x0834). Slope carries the level's sign.
    int8_t bias_note_rel = -27;    // bias point, semitones from C4
    uint8_t bias_above = 0;        // 1: applies above the point, 0: below
    float bias_slope = 0.0f;       // chip cutoff units per semitone
    Env5Spec tvf_env{};
    Env5Spec tva_env{};
};

// fm1-d50: the synth pitch's second error, cents, notes 24..96 (SynthPartial::note_on, D5_SYNTH_PITCH_FIX)
inline constexpr float kSynthPitchFix[73] = {
    -0.78f, -1.42f, 1.24f, -2.98f, -3.43f, -1.95f, -0.34f, 0.00f, 0.94f, -1.92f, -0.64f, 0.21f, -0.76f, -1.42f, 1.22f, -0.94f, -1.48f, -0.12f, -0.33f, 0.00f, 0.93f, -0.47f, -0.65f, 0.21f, -0.76f, -0.27f, 1.23f, -0.95f, -0.53f, 0.79f, -0.33f, 0.00f, 0.93f, -0.47f, 0.00f, 0.85f, -0.15f, -0.27f, -0.39f, -0.44f, 0.00f, -0.12f, -0.33f, 0.00f, -0.21f, -0.11f, 0.00f, -0.11f, -0.15f, 0.00f, -0.12f, -0.19f, 0.00f, -0.12f, -0.11f, 0.00f, 0.00f, -0.11f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, -0.06f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f};

class SynthPartial {
public:
    void note_on(const SynthSpec& spec, float note, float velocity,
                 float sample_rate, float detune = 1.0f, int key_rel60 = 0) {
        spec_ = spec;
        sr_ = sample_rate;
        // On the byte path the strike's loudness lives inside the chip
        // level (velocity term of tva_chip_level); scaling the gain again
        // would count it twice.
        gain_ = spec.env_from_bytes ? 1.0f : velocity;
        phase_ = 0.0f;
        active_ = true;
        freq_ = 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f) * detune;
#ifndef D5_SYNTH_PITCH_QUANT
#define D5_SYNTH_PITCH_QUANT 1
#endif
#ifndef D5_SYNTH_PITCH_FIX
#define D5_SYNTH_PITCH_FIX 1
#endif
#if D5_SYNTH_PITCH_QUANT
        // fm1-d50: the chip's pitch is a whole 1/1024 octave, truncated, and 0.24 cents under the exact. Roland's D-50 VST, a square
        // at every note 24..96: from note 60 up its error against the exact pitch repeats every three semitones (+0.24 / +0.61 /
        // +1.00 cents, 85 1/3 units a semitone), which this predicts within 0.45 cents (mean 0.1); below note 60 a second,
        // octave-periodic error of up to 3 cents is left (not modelled).
        {
            const float oct = note * (1.0f / 12.0f) + (detune > 0.0f && detune != 1.0f ? fast_log2(detune) : 0.0f);
            const float pu = static_cast<float>(static_cast<int>(oct * 1024.0f + 1e-3f));
            freq_ = 440.0f * std::pow(2.0f, pu * (1.0f / 1024.0f) - 69.0f / 12.0f) * 0.99986137f;
#if D5_SYNTH_PITCH_FIX
            // fm1-d50: the second error, from the table: Roland's D-50 VST, saw at notes 24..96 (and the same pitch reached
            // through coarse 24..48), its error against this engine in cents per final note. It depends on the note only, not on
            // how coarse and key reach it; it is 0 from note 84 up, up to 3.4 cents at note 28, and runs in steps that hold over
            // octaves (C: -0.76 at notes 24..48, -0.15 at 60..72). Octave-stacked partials beat in the VST because of it.
            // Only on whole notes (no fine or master tune): measured there; a Lower tuned +8 cents read 0.15 cents further off.
            if (detune == 1.0f) {
                int k = static_cast<int>(note + 0.5f);
                while (k < 24) k += 12;
                if (k <= 96) freq_ *= fast_exp2(kSynthPitchFix[k - 24] * (1.0f / 1200.0f));
            }
#endif
        }
#endif
        // No per-waveform pitch offset here: the D-50 firmware is
        // waveform-blind on the pitch path (proven: the only coarse/fine
        // ingestion is ic25 0x0357-0x03E3, and 0x2480 pins the neutral
        // coarse at 36), so the ring-mod doubling reaches the listener --
        // the saw plays an octave above the square. The factory bank
        // depends on it; halving here dropped every saw stack an octave
        // below the original (Michael: 37/44/45/46 too deep).
        // The whole cutoff path now runs in the LA32's own unit, ported
        // from munt (LA32FloatWaveGenerator.cpp, TVF.cpp): one unit per
        // panel cutoff step, neutral offset +78, chip middle at 128 (panel
        // byte 50), ceiling 240.
        //
        // Keyfollow is differential against the pitch keyfollow at
        // 21/16 units per semitone of ratio difference (TVF.cpp:65-68);
        // the envelope adds its own units through a velocity term the
        // chip computes as ((vel*sens)>>6)+109-sens, neutral near vel 64
        // (TVF.cpp:130ff).
        const float vel127 = velocity * 127.0f;
        const float sens = spec.tvf_velo * 100.0f;
        // The D-50's own ROM computes this exact term -- 109 + vel*sens/64
        // - sens stands verbatim at IC25 0x1974-0x1984, which is the
        // pleasant proof that munt read the chip right. The depth keyfollow
        // subtracts from it in the same units before the depth multiply
        // (0x1986-0x19A4): the key, arithmetic-shifted right by 4 minus the
        // panel value, zero-gated at panel 0.
        float velUnits = 109.0f + vel127 * sens * (1.0f / 64.0f) - sens;
        if (spec.tvf_depth_kf != 0) {
            const int kf = spec.tvf_depth_kf > 4 ? 4 : spec.tvf_depth_kf;
            velUnits -= static_cast<float>(key_rel60 >> (4 - kf));
        }
        float velTerm = velUnits * (1.0f / 109.0f);
        if (velTerm < 0.0f) velTerm = 0.0f;
        // The firmware's target byte is L * CC80 / 256 with CC80 = depth *
        // velTerm / 64 (IC25 0x0938-0x0951), which this product reproduces
        // -- and the chip applies that byte at two cutoff units per unit.
        // Roland's D-50 VST, dry, on Arco Strings: the sustain sits 44
        // units above the base at velocity 127 and 30 at 64; the byte says
        // 22 and 15. The base register itself is one unit per unit
        // (2 * panel + 54 lands where the VST's cutoff sweep lands), so the
        // factor belongs to the envelope path alone.
        // fm1-d50: one cutoff unit per unit after all, as the byte says. Read on the VST with each side's own static map (the
        // static cutoff whose harmonic profile matches the sustained envelope, saw, note 48, KF 0): depth 20 / 40 / 70 / 100 at
        // velocity range 0 move the cutoff 6 / 12 / 24 / 32 panel steps there (vel 20 and 127 alike), 0.33 a step per depth unit,
        // and range 25 / 75 / 100 at vel 127 and 100 at vel 40 / 64 / 100 follow the 109 + vel*sens/64 - sens term above within
        // 2 steps. The doubled byte (Arco Strings, 2 units) swung 14 / 26 / 48 there.
#ifndef D5_TVF_ENV_SCALE
#define D5_TVF_ENV_SCALE 1.0f
#endif
        env_units_ = D5_TVF_ENV_SCALE * spec.tvf_env_depth * 100.0f * (109.0f / 64.0f)
                     * velTerm * (100.0f / 256.0f) * 0.01f;
        // env_units_ is "chip units per unit of envelope level" -- the
        // Env5 output 0..1 scales it below.
#ifndef D5_TVF_ENV_QUANT
#define D5_TVF_ENV_QUANT 1
#endif
#if D5_TVF_ENV_QUANT
        // fm1-d50: each envelope level lands on a whole chip unit, (L * D) >> 8 as the firmware writes it: the fractional part the
        // float law kept made every sustained envelope about a unit bright of Roland's D-50 VST, which the static base hid.
        if (env_units_ > 0.0f) {
            const float u = env_units_ * 100.0f;
            auto q = [u](float lv) { return lv <= 0.0f ? lv : static_cast<float>(static_cast<int>(lv * u + 1e-3f)) / u; };
            for (int k = 0; k < 3; ++k) spec_.tvf_env.l[k] = q(spec_.tvf_env.l[k]);
            spec_.tvf_env.sustain = q(spec_.tvf_env.sustain);
            spec_.tvf_env.end = q(spec_.tvf_env.end);
        }
#endif
        // The D-50's own base cutoff, byte-exact from IC25 0x0809-0x08EB:
        // a 16-bit accumulator takes (cutoff + 27) * 128, plus or minus
        // the bias (table 0x08EC magnitude times the distance past the
        // bias point) and the keyfollow ((kfTVF - kfWG) times the KEY
        // relative to C4, each keyfollow as the high byte of table 0x01F1,
        // i.e. 85 * ratio), then shifts left twice and keeps the high byte
        // -- everything lands divided by 64. So the chip register is
        // 2 * cutoff + 54 for the panel value, two chip units per panel
        // step, 154 at panel 50. The MT-32's CPU writes cutoff + 78 into
        // the same register (munt TVF.cpp), which is what stood here until
        // 02.09.2026 and left every D-50 partial 26 units -- more than an
        // octave and a half -- duller than the machine at panel 50, and
        // drifting further shut above it. Roland's D-50 VST, dry, puts
        // Arco Strings' tenth harmonic at -25 dB on three octaves; the old
        // base gave -57.
        // fm1-d50: 55, not the EPROM's 54 (plugin and EPROM disagree; the sound follows the plugin). Roland's D-50 VST, saw at
        // note 60, cutoff 30..60: every static cutoff reads a chip unit brighter than 2 * cutoff + 54 (brightness 0.3..1.7 dB,
        // the attenuated region 0.9 dB louder), and with the envelope levels on whole units (D5_TVF_ENV_QUANT) the enveloped
        // cases agree with 55 too (54: 1 / 36 of them, 55: 36 / 36).
#ifndef D5_TVF_BASE_CV
#define D5_TVF_BASE_CV 55.0f
#endif
        base_cv_ = spec.cutoff * 200.0f + D5_TVF_BASE_CV
                   + (spec.cutoff_keyfollow - spec.pitch_keyfollow)
                     * (85.0f / 64.0f) * static_cast<float>(key_rel60);
        // TVF bias: past the bias point, in its direction, the cutoff
        // tilts by magnitude/64 chip units per semitone (0x081B-0x0830,
        // same /64 as everything else in that accumulator).
        if (spec.bias_slope != 0.0f) {
            const int rel = key_rel60 - spec.bias_note_rel;
            const int dist = spec.bias_above ? (rel > 0 ? rel : 0)
                                             : (rel < 0 ? -rel : 0);
            base_cv_ += spec.bias_slope * static_cast<float>(dist);
        }
        // The pitch cap (IC25 0x08CF-0x08DE): the note-on routine adds the
        // high byte of the composed pitch word -- 128 on C4, 16 per octave,
        // the word being relative to C4 -- to the base and, when the sum
        // carries past 256 by 0x58 or more, takes the excess off the base.
        // So the base cannot exceed 344 minus that byte: 216 on C4, 200 on
        // C5, 184 on C6. Panel 100 (254) is capped from the lowest keys
        // up, panel 70 (194) above C5, Arco Strings' 154 never below C8.
        // munt's TVF.cpp has the MT-32's form of the same guard.
        {
            const float cap = 216.0f - (16.0f / 12.0f) * (note - 60.0f);
            if (base_cv_ > cap) base_cv_ = cap;
        }
        // fm1-d50: the register's floor. Roland's D-50 VST is silent below about chip 46 (a saw at note 84, keyfollow -1, panel 25
        // and under: nothing; panel 30, chip 50: -93 dB, as here), and an envelope rising from a base under it starts at the floor
        // and still lands on base + envelope: at note 84, keyfollow -1, cutoff 20, depth 100, T1 60 the VST reaches 20 / 6 / 2 dB
        // under the open level at 95 / 174 / 197 ms where the plain ramp from chip 30 took 173 / 254 / 277. So the swing is
        // envelope's attack starts at the level that puts the cutoff on the floor, at the ramp's own rate.
        lift_ = 0.0f;
        if (base_cv_ < kCutoffFloor && env_units_ > 0.0f) {
            lift_ = (kCutoffFloor - base_cv_) / (env_units_ * 100.0f);
            if (lift_ > 1.0f) lift_ = 0.0f;   // the envelope never reaches the floor: silent anyway
        }
        // Pulse width: panel byte to the chip's 0..255, velocity-shifted
        // (Partial.cpp:222-227); at or below 128 the wave is symmetric.
        // fm1-d50: the panel byte lands on a whole register value, T[k] = round(2.55 k) (IC25 0x02EC). Roland's D-50 VST, square
        // at note 48: panel 10 / 30 / 70 (25.5 / 76.5 / 178.5 unrounded) null h8 / h14 3..5 dB deeper than the unrounded duty did;
        // the register rounds half up (+0.5 everywhere broke panel 0 / 20 / 40, plain truncation 10 / 30 / 70).
        // (pulse_width is byte / 100 in float: 0.1f * 255 reads 25.499998, hence the 1e-3 before the cut)
// fm1-d50: the panel's pulse width reaches the register as round(2.56 x panel), not the EPROM table's round(2.55 x panel):
// Roland's D-50 VST puts the pulse's spectral nulls of panel 60 / 80 one register unit narrower (sqr n48: h32 -70 dB at 60,
// h18 at 80), which only 60, 80 and 100 (clamped at 255) tell apart from 2.55.
// fm1-d50: the resonance's 0.63 (-4 dB) under munt's law holds only low in the filter's range. The suite's resonance-20 saws
// at higher cutoffs (cutoff 60..100 note 60, cutoff 50..60 note 72 with key follow) ring at munt's full level; applied
// everywhere, the 0.63 left their peak harmonics 2..2.6 dB low. The factor now opens from 0.63 to 1 over chip cutoff 130..155
// (after the fade-in at 128..144). Suite 464 / 787.3 -> 467 / 768.8; 1.0 everywhere gave 465 / 768.0.
#ifndef D5_RES_CVLAW
#define D5_RES_CVLAW 1
#endif
#ifndef D5_RES_CVA
#define D5_RES_CVA 130.0f
#endif
#ifndef D5_RES_CVB
#define D5_RES_CVB 155.0f
#endif
#ifndef D5_PW_SCALE
#define D5_PW_SCALE 256.0f
#endif
        float pw255 = static_cast<float>(static_cast<int>(spec.pulse_width * D5_PW_SCALE + 0.501f))
                      + (vel127 - 64.0f) * spec.pw_velo;
        pw255_ = pw255 < 0.0f ? 0.0f : (pw255 > 255.0f ? 255.0f : pw255);
        res_ = spec.resonance * 30.0f + 1.0f;              // chip range 1..31
        res_amp_ = fast_exp2(1.0f - (32.0f - res_) * 0.25f);
        // fm1-d50: Roland's D-50 VST rings 3.7-4.6 dB under munt's law up to resonance 26 and meets it at 30, where both
        // self-oscillate (saw, cutoff 50, note 36: peak +7.1 / +19.8 / +25.4 / +28.0 / +36.0 dB at 10 / 20 / 24 / 26 / 30).
        {
            const float up = res_ > 27.0f ? (res_ - 27.0f) * 0.25f : 0.0f;
#ifndef D5_RES_LOW
#define D5_RES_LOW 0.63f
#endif
            res_low_ = D5_RES_LOW + (1.0f - D5_RES_LOW) * (up > 1.0f ? 1.0f : up);
#if !D5_RES_CVLAW
            res_amp_ *= res_low_;
#endif
        }
#ifdef D5_DBG_RES_AMP_MUL
        res_amp_ *= D5_DBG_RES_AMP_MUL;
#endif
        static constexpr float kDecayFactors[8] = {31, 16, 12, 8, 5, 3, 2, 1};
        res_decay_f_ = kDecayFactors[static_cast<int>(res_) >> 2 > 7
                                         ? 7 : static_cast<int>(res_) >> 2];
        mod_primed_ = false;
        edge_frac_ = 0.5f;              // neutral until the first block_mod
        inv_edge_ = 2.0f;
        atten_ = 1.0f;
        res_on_ = false;
        res_half_ = -1;
        res_sin_ = 0.0f;
        res_cos_ = 0.0f;
        h_frac_ = 0.0f;
        dc_shape_ = 0.0f;
        dc_out_ = 0.0f;

        inc_ = freq_ / sr_;
        tvf_.start(spec_.tvf_env, sr_, lift_);
        tva_.start(spec_.tva_env, sr_);
    }

    // CPU governor: fade this partial out and let it finish.
    void quick_release() { tva_.quick_release(sr_); }

    void note_off() {
        tvf_.release();
        tva_.release();
    }

    bool active() const { return active_; }

    // The block-rate half, in the chip's own cutoff unit (munt port).
    // cutoffVal = base + envelope + LFO; above the middle (128) the cosine
    // edge halves every 16 units, below it the whole wave attenuates by
    // -0.75 dB per unit and the resonance is silent. All constants the
    // per-sample code needs are refreshed here.
    void D5_HOT_TAG(d5_synth_block_mod, block_mod)(const Modulation& mod) {
        if (!active_) return;
        const float env = tvf_.next_n(kModPeriod);
        // mod.cutoff arrives on the old 0..1 scale from the LFO routes;
        // 100 units span that scale, same as the panel byte.
        // The ceiling clamps the composed static cutoff (base + envelope,
        // the register the firmware writes); the LFO and aftertouch travel
        // through the chip's own modulation registers (E500..) and add on
        // top of it: Roland's VST lifts a cutoff-50 sawtooth's centroid to
        // 1018 Hz under full pressure at range 14, past the 961 Hz the
        // ceiling alone allows. The final clamp is the register's range.
        float cv = base_cv_ + env_units_ * 100.0f * env;
        // fm1-d50 (issues #98, #101): the brightness above the middle D5_TVF_BASE_OFFSET chip units off, never under the middle, so a
        // cutoff under it keeps its level. 0 by default: a real D-50's steady square (Synthmania's "SQUARE waveform", C3..C6 at cutoff
        // 60 and 100) matches the base as it stands within 0.3-0.6 dB on its odd harmonics, where -24 (#98, fitted on one Pizzagogo
        // recording of unknown source) put cutoff 60 22 dB too dark. Kept for later references.
#ifndef D5_TVF_BASE_OFFSET
#define D5_TVF_BASE_OFFSET 0
#endif
        if (cv > 128.0f) {
            cv += static_cast<float>(D5_TVF_BASE_OFFSET);
            if (cv < 128.0f) cv = 128.0f;
        }
        // fm1-d50: the ceiling holds the envelope's excursions, not the static base, which the ROM's key-following cap (note_on)
        // already bounds: Roland's D-50 VST plays a cutoff-100 saw at note 24 bright to 8 kHz (4-8 kHz 13-24 dB above the flat
        // 218 here), and at note 72 darker than 218 (-1.6 / -3.6 dB at 6 / 8 kHz), as the cap (264 .. 200) puts it.
        const float ceiling = base_cv_ > kCutoffCeiling ? base_cv_ : kCutoffCeiling;
        if (cv > ceiling) cv = ceiling;                     // the chip's clamp
        cv += mod.cutoff * 100.0f;
        if (cv > kCutoffMax) cv = kCutoffMax;
        // fm1-d50: a held note with nothing moving (sustain, no LFO on pitch, cutoff or pulse width) asks for the same constants every
        // block; then only the resonance's re-seed is repeated, as the full path does, and everything else stands.
        {
            float pwq = pw255_ + mod.pw * 255.0f;
            if (pwq < 0.0f) pwq = 0.0f;
            if (pwq > 448.0f) pwq = 448.0f;
            if (mod_primed_ && cv == last_cv_ && pwq == last_pw_ && mod.pitch == last_pitch_) {
                if (res_on_) res_half_ = -1;
                return;
            }
            mod_primed_ = true;
            last_cv_ = cv;
            last_pw_ = pwq;
            last_pitch_ = mod.pitch;
        }
        edge_frac_ = 0.5f;
        inv_edge_ = 2.0f;
        atten_ = 1.0f;
        res_on_ = false;
#ifndef D5_NO_PARTIAL_QUANT
        quant_ = false;
#endif
        if (cv > 128.0f) {
            edge_frac_ = 0.5f * fast_exp2(-(cv - 128.0f) * (1.0f / 16.0f));
            // fm1-d50: the edge is never shorter than 2.5 output samples. Roland's D-50 VST rolls a cutoff-100 saw or square off at
            // the same frequencies whatever the note (-1 dB at 6 kHz, -3 at 8, -6 at 11, -10 at 13.5 against an ideal edge, notes
            // 24..60), which a half-cosine edge of 2.5 samples at 32 kHz gives; the edge measured in periods alone (cap 240..264)
            // left the top octave 4..25 dB too bright and aliasing at high notes. Block rate, no per-sample cost.
            // 2.57 since the suite (s35; scan 2.4 .. 2.8: suite errsum 825.3 at 2.5, 807.7 at 2.57 with 8 more cases passing,
            // within tolerance, 2.65 and up much worse): the top harmonics of the open saw and square sit on the VST's within 1-2 dB.
#ifndef D5_EDGE_MIN_SAMPLES
#define D5_EDGE_MIN_SAMPLES 2.57f
#endif
            {
                float emin = D5_EDGE_MIN_SAMPLES * inc_ * mod.pitch;
                if (emin > 0.5f) emin = 0.5f;
                if (edge_frac_ < emin) edge_frac_ = emin;
            }
            inv_edge_ = 1.0f / edge_frac_;
            if (spec_.resonance > 0.0f) {
                res_on_ = true;
                // fm1-d50: the resonance's own edge has a floor of its own, 2.9 samples: the VST's resonance at cutoff 80..100 sits at
                // 5.2..5.5 kHz on notes 48..84 (2 x 2.9-3 samples at 32 kHz), where the 2.5-sample edge put it at 6.4..8.4 kHz.
                // 2.83, not 2.9: the suite's resonance-30 saws at the cap (cutoff 80..100 note 60, 60..100 note 84, kf14 note 72)
                // meet the VST's peak harmonics within 1.6 dB where 2.9 left them 2.8..4.1 dB low (2.7 / 3.1: worse again).
#ifndef D5_RES_EDGE_MIN_SAMPLES
#define D5_RES_EDGE_MIN_SAMPLES 2.83f
#endif
                {
                    float rmin = D5_RES_EDGE_MIN_SAMPLES * inc_ * mod.pitch;
                    if (rmin > 0.5f) rmin = 0.5f;
// fm1-d50: the resonance sits a chip unit under the edge, on the EPROM's 2 * cutoff + 54. Roland's D-50 VST, saw, resonance
// 30, note 24, cutoff 60..92: the resonance peak runs 15.7 units an octave on both sides, the engine's 76 cents (1 unit) high
// with the plugin's +1 base. Offsets 0 / -0.5 / -0.75 / -1 / -1.25 / -1.5 tried on the resonant suite cases (r20, r30):
// sum 320 / 298 / 284 / 270 / 264 / 269; the whole unit kept.
// fm1-d50: 1.2 units under, not 1. A damped sine fitted to the VST's resonance on the low shelf (square, note 48, resonance 30,
// chip 155..203) runs at 0.946-0.948 of the edge's half-period on every cutoff, 2^(-1.25/16).
#ifndef D5_RES_CV_OFFSET
#define D5_RES_CV_OFFSET -1.2f
#endif
                    const float ef = edge_frac_ * fast_exp2(-D5_RES_CV_OFFSET * (1.0f / 16.0f));
                    inv_res_ = 1.0f / (ef > rmin ? ef : rmin);
                }
                // One sample's worth of decay, for each half of the pulse.
                // The step in `over` is the phase step scaled by the edge;
                // pitch modulation moves it by well under a percent inside
                // a block, which the envelope cannot show.
                const float dover = inc_ * mod.pitch * inv_res_;
                const float kp = fast_exp2(-0.125f * res_decay_f_ * dover);
                const float kn = fast_exp2(-0.125f * (res_decay_f_ + 0.25f) * dover);
                const float dc = fast_cos(0.5f * dover);   // one sample of turn
                const float ds = fast_sin(0.5f * dover);
                res_a_pos_ = dc * kp;  res_b_pos_ = ds * kp;
                res_a_neg_ = dc * kn;  res_b_neg_ = ds * kn;
                res_half_ = -1;          // re-seed exactly on the next sample
                // fade the resonance in over cutoff 128..144 (quarter sine)
                res_amp_eff_ = res_amp_;
                // fm1-d50: the fade is a straight ramp over cutoff 128..144, not munt's quarter sine. Roland's D-50 VST, square,
                // resonance 30, note 48 and saw note 72: its resonance (fitted against this engine's own, base and resonance apart)
                // stands at 0.14 / 0.38 / 0.62 / 0.83 (note 48) and 0.18 / 0.48 / 0.76 / 1.0 (note 72) of full at chip 131 / 135 /
                // 139 / 143, where the quarter sine gave 0.29 / 0.63 / 0.88 / 0.99.
#ifndef D5_RES_FADE_SPAN
#define D5_RES_FADE_SPAN 16.0f
#endif
                if (cv < 128.0f + D5_RES_FADE_SPAN) res_amp_eff_ *= (cv - 128.0f) * (1.0f / D5_RES_FADE_SPAN);
#if D5_RES_CVLAW
                {
                    const float u = (cv - D5_RES_CVA) * (1.0f / (D5_RES_CVB - D5_RES_CVA));
                    res_amp_eff_ *= u <= 0.0f ? res_low_ : (u >= 1.0f ? 1.0f : res_low_ + (1.0f - res_low_) * u);
                }
#endif
            }
        } else if (cv < 128.0f) {
            atten_ = cv < kCutoffFloor ? 0.0f : fast_exp2(-0.125f * (128.0f - cv));
#ifndef D5_NO_PARTIAL_QUANT
            quant_ = cv < D5_PARTIAL_QUANT_CV;
#endif
        }
        // Pulse width follows the chip's own law (LA32FloatWaveGenerator
        // LA32Partial pair): the ROM maps the panel byte through the plain
        // 0..100 -> 0..255 scaler (IC25 0x02EC: T[k] = round(2.55k)), and
        // the chip answers with a positive-segment fraction of one half
        // (an honest square) at or below 128, contracting exponentially
        // above. The panel's lower dozen bytes therefore all render as the
        // same hollow square -- which is exactly what the Pipe Solo
        // reference shows (its held octave rank is odd-harmonic; a narrow
        // pulse would put even harmonics within a dB of the fundamental).
        float pw = pw255_ + mod.pw * 255.0f;
        if (pw < 0.0f) pw = 0.0f;
        if (pw > 448.0f) pw = 448.0f;
        // The chip's pulse law, calibrated on Roland's D-50 VST with one
        // square partial, dry: panel 0/25/50/75 give duties of 50/25/12.5/
        // 6.25 % -- the spectral nulls sit at h4, h8 and h16 -- and panel
        // 100 stays at 1/16. Halving every 25 panel steps is munt's
        // exponent (64 register units) but it runs from register 0, not
        // from 128: munt's "at or below 128 the wave is symmetric" gate
        // (LA32WaveGenerator.cpp:84) does not hold on this machine, and
        // the Owner's Manual (p. 35) draws panel 50 asymmetric. The
        // firmware writes T[panel] + velocity straight into the register
        // (IC25 0x07E6-0x0805, 0x072A), so the register IS the panel scale.
        // Until 03.09.2026 panel 1..50 were all squares here.
        // fm1-d50: and on past panel 75. The VST's square has its first spectral null at h18 / h24 / h31 for panel 80 / 90 / 100
        // (duty 1/18, 1/24, 1/31: the same halving every 64 register units), not at h16 as the 1/16 floor said; and the PW LFO
        // carries the register past 255 -- from panel 80 at depth 100 the VST's pulse narrows to 1/52 (register 300), so the
        // modulated sum is clamped at 448, not at the panel's top.
        pulse_frac_ = fast_exp2(-1.0f - pw * (1.0f / 64.0f));
        h_frac_ = pulse_frac_ - edge_frac_;
        if (h_frac_ < 0.0f) h_frac_ = 0.0f;
        // The shape's DC: the half-cosine edges average to zero, so the
        // mean is the duty imbalance of the shelves -- 2*pulse-1, or
        // 2*edge-1 when a pulse narrower than the edge pair clamps its
        // high shelf away. Only the contracted pulses (panel bytes above
        // 50) carry one; a square's mean is zero.
        dc_shape_ = h_frac_ > 0.0f ? 2.0f * pulse_frac_ - 1.0f
                                   : 2.0f * edge_frac_ - 1.0f;
        // A narrow pulse keeps its level: Roland's D-50 VST holds a square
        // within 0.5 dB from duty 0.5 down to 1/32 at panel 100 (a fixed-
        // amplitude pulse would lose 6.4 dB at 1/16, and ours did).
        // The sawtooth, a square ring-modulated with its cosine, is flat
        // against the pulse width on both sides and needs nothing.
        // fm1-d50: that holds for the panel width only. What the PW LFO adds on top is compensated a quarter as much: the VST's
        // square swings h1..h4 by 10.2-10.5 dB peak to peak at base 40 / 60 / 80, depth 100, which the duty swing (read from the
        // spectral nulls, the same on both sides) gives with 0.24 of the static law, and its sawtooth swings h2..h4 1.3 dB less
        // than an uncompensated one, the same quarter. The duty is the one the chip plays, never narrower than its edge pair.
        {
            const float ps = fast_exp2(-1.0f - pw255_ * (1.0f / 64.0f));
            const float ds = ps > edge_frac_ ? ps : edge_frac_;
            const float dm = pulse_frac_ > edge_frac_ ? pulse_frac_ : edge_frac_;
            const float ls = fast_log2(0.25f / (ds * (1.0f - ds)));
            const float lm = dm == ds ? ls : fast_log2(0.25f / (dm * (1.0f - dm)));
// fm1-d50: no static compensation. The VST's pulse keeps its height, not its level: its AC level is 4d(1-d) of the square's
            // (panel 50 -3.6 dB, panel 100 -9.1 dB, DC left out); the earlier "level stays flat" read the full band with the pulse's DC
            // in it. What the PW LFO adds still gets its 0.1128 (a quarter of the old static law), which the swing measurements keep.
            const float g = 0.1128f * (lm - ls);
            pw_gain_ = g == 0.0f ? 1.0f : fast_exp2(g);   // fm1-d50: no libm pow per block
        }
    }

    float next(const Modulation& mod = Modulation{}) {
        float pitch = mod.pitch, amp = mod.amp, out, dc;
        run(1, pitch, 0.0f, amp, 0.0f, &out, &dc);
        return out;
    }

    // fm1-d50: m samples at once (m <= kModPeriod: the block-rate constants stand still for them). pitch and amp are the voice's ramped
    // modulation: each sample first adds dpitch / damp, as Voice::next does, and the values are handed back for the next chunk. Every
    // sample's output goes to out and its DC (see dc()) to dcs. The per-sample arithmetic is next()'s; what changed is that the state
    // lives in locals for the whole chunk.
    void D5_HOT_TAG(d5_synth_run, run)(int m, float& pitch_io, float dpitch, float& amp_io, float damp,
                                       float* __restrict out, float* __restrict dcs) {
        float pitch = pitch_io, amp_m = amp_io;
        if (!active_) {
            for (int k = 0; k < m; ++k) { pitch += dpitch; amp_m += damp; out[k] = 0.0f; dcs[k] = 0.0f; }
            dc_out_ = 0.0f;
            pitch_io = pitch; amp_io = amp_m;
            return;
        }
        const float e = edge_frac_;
        const float inv_e = inv_edge_;
        const float inv_r = inv_res_;
        const float h_frac = h_frac_;
        const float atten = atten_;
        const float inc = inc_;
        const float half_e = 0.5f * e;
        const float e_h = e + h_frac;
        const float two_e_h = 2.0f * e + h_frac;
        const float res_amp_eff = res_amp_eff_;
        const bool res_on = res_on_;
        const bool saw = spec_.waveform == Waveform::kSawtooth;
        const float gain = gain_, pw_gain = pw_gain_;
        const float dc_k = (spec_.waveform == Waveform::kSquare) ? dc_shape_ * atten : 0.0f;
        const float res_decay_f = res_decay_f_;
        float phase = phase_;
        int res_half = res_half_;
        float res_sin = res_sin_, res_cos = res_cos_;
        bool active = true;
        float dc_last = 0.0f;
        for (int k = 0; k < m; ++k) {
            pitch += dpitch;
            amp_m += damp;
            if (!active) { out[k] = 0.0f; dcs[k] = 0.0f; dc_last = 0.0f; continue; }

            // The chip's square: a rising cosine edge, a high shelf, a falling
            // edge, a low shelf -- with playback starting in the centre of the
            // first edge (munt shifts relWavePos by half the cosine). All
            // lengths are fractions of the fundamental period here; the chip
            // divides by waveLen in samples, which cancels out.
            float rel = phase + half_e;
            if (rel > 1.0f) rel -= 1.0f;

            float o;
            if (rel < e) {
                o = -fast_cos(0.5f * rel * inv_e);
            } else if (rel < e_h) {
                o = 1.0f;
            } else if (rel < two_e_h) {
                o = fast_cos(0.5f * (rel - e_h) * inv_e);
            } else {
                o = -1.0f;
            }
            o *= atten;                     // sub-middle cutoff closes by fading

            if (res_on) {
                // The resonance sine: period two edges, restarted each half of
                // the pulse, decaying exponentially per edge-length travelled,
                // the negative half slightly faster; a squared-sine window
                // before each edge centre keeps the restarts click-free
                // (munt LA32FloatWaveGenerator.cpp:202-253). A decaying sine
                // is a damped rotation, so (sin, cos) is rotated forward with
                // four multiplies and the tables are touched only where a run
                // starts: at each half boundary and after a block changes the
                // cutoff.
                float rr = phase;
                float sgn = 1.0f;
                float df = res_decay_f;
                int hi = 0;
                if (rr >= e_h) { sgn = -1.0f; rr -= e_h; df += 0.25f; hi = 1; }
                const float over = rr * inv_r;
                if (hi != res_half) {
                    res_half = hi;
                    const float d0 = fast_exp2(-0.125f * df * over);
                    res_sin = fast_sin(0.5f * over) * d0;
                    res_cos = fast_cos(0.5f * over) * d0;
                } else {
                    const float ra = hi ? res_a_neg_ : res_a_pos_;
                    const float rb = hi ? res_b_neg_ : res_b_pos_;
                    const float sn = res_sin * ra + res_cos * rb;
                    res_cos = res_cos * ra - res_sin * rb;
                    res_sin = sn;
                }
                float res = sgn * res_sin;
                // sync window around the nearest edge centre
                float r2 = phase;
                if (r2 >= 1.0f - half_e) r2 -= 1.0f;
                else if (r2 >= e_h - half_e && r2 >= half_e) r2 -= e_h;
// fm1-d50: the window after the edge centre is 0.8 of munt's (D5_RES_WIN 3): with it the VST's filtered saws at resonance 30 keep
// more of their upper harmonics (cutoff 40, note 60: h5..h10 were 11..23 dB low). The suite over the post-window's length:
// 1.0 (munt) 481 / 751.3, 0.85 484 / 739.8, 0.8 485 / 729.5, 0.75 484 / 730.3, 0.68 482 / 731.7, 0.5 478 / 746.4, none 471 / 788.1.
#ifndef D5_RES_WIN
#define D5_RES_WIN 3
#endif
#ifndef D5_RES_WPOST
#define D5_RES_WPOST 0.8f
#endif
                if (r2 < half_e) {
                    const float w = fast_sin(0.5f * r2 * inv_e);
#if D5_RES_WIN == 1
                    if (r2 < 0.0f) res *= w * w;        // the window only before the edge centre
#elif D5_RES_WIN == 3
                    if (r2 < 0.0f) res *= w * w;
                    else if (r2 < D5_RES_WPOST * half_e) {
                        const float wp = fast_sin(0.5f * r2 * inv_e * (1.0f / D5_RES_WPOST));
                        res *= wp < 0.0f ? -wp : wp;
                    }
#elif D5_RES_WIN == 2
                    (void)w;                            // no window
#else
                    res *= (r2 < 0.0f) ? w * w : (w < 0.0f ? -w : w);
#endif
                }
                o += res * res_amp_eff;
            }

            if (saw) {
                // the chip's sawtooth: the finished square (resonance included)
                // ring-modulated by a phase-locked cosine of the fundamental,
                // on the UNSHIFTED phase (munt cpp:256-259)
                // fm1-d50: inverted against the square, as Roland's D-50 VST has it. A saw with a square an octave above it
                // (where the saw's octave-up fundamental meets the square's) sums 8.4 dB under the two powers there and summed
                // 2.7 dB over here; and in ring structure 2 the VST's P1 + ring of two saws, which reads the same sign, sat 1.6 dB
                // under ours at unison.
                o *= -fast_cos(phase);
            }

            phase += inc * pitch;
            if (phase >= 1.0f) phase -= 1.0f;

            const float tva = tva_.next();
            if (tva_.finished()) active = false;
            // The partial's output DC with every scaling applied, for the
            // voice's mix point: the chip's ring modulation reads the raw
            // partial -- DC included -- but the D-50's line out is AC-coupled
            // and never passes it. A saw keeps its shape mean on the cosine
            // carrier (mean zero), so only the square reports one.
            const float scale = tva * gain * amp_m * 0.5f * pw_gain;
            dc_last = dc_k * scale;
            dcs[k] = dc_last;
            out[k] = o * scale;
#ifndef D5_NO_PARTIAL_QUANT
            if (quant_) out[k] = static_cast<float>(static_cast<int>(out[k] * (1.0f / D5_PARTIAL_QUANT))) * D5_PARTIAL_QUANT;
#endif
        }
        phase_ = phase;
        res_half_ = res_half; res_sin_ = res_sin; res_cos_ = res_cos;
        active_ = active;
        dc_out_ = dc_last;
        pitch_io = pitch; amp_io = amp_m;
    }

    // DC of this partial's contribution next() just returned (see above).
    float dc() const { return dc_out_; }

private:
    static constexpr float kPi = 3.14159265358979323846f;
    static constexpr float kLog2Range = 8.6438561897747246f;   // log2(400)

    static float clampf(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }


    SynthSpec spec_{};
    Env5 tvf_{};
    Env5 tva_{};
    float sr_ = 32000.0f;
    float freq_ = 440.0f;
    float inc_ = 0.0f;
    float phase_ = 0.0f;
    float base_cv_ = 128.0f;       // cutoffVal at env 0, chip units
    float env_units_ = 0.0f;       // chip units per unit of envelope level
    float lift_ = 0.0f;            // envelope level the attack starts from (a base under kCutoffFloor)
    // Ceiling of the composed cutoff (base + envelope + modulation). munt
    // reads 240 for the MT-32; Roland's D-50 VST says about 218: Intruder
    // FX releases its TVF to full depth (target byte 66 on base 156, twice
    // that in chip units) with resonance 30, and the peak settles at
    // 3255 Hz -- 216 puts it at 3016, 220 at 3541. The ceiling is flat,
    // not key-following like the base cap: at note 48 the VST's peak
    // sits in the 1.6 kHz band and at note 72 near 5 kHz, which is what
    // 218 gives at both (a key-following 234/202 would put them at 3.2
    // and 2.5-3.2 kHz).
    // fm1-d50: 240 after all, munt's value. The 218 above was read while the envelope ran at twice its byte (Intruder FX's
    // target reached 288 then); with the byte as it is, a saw at note 24 (keyfollow 1, read through each side's static map) gets
    // base 60 / 70 / 80 + depth 100 to panel 92.5 on the VST, chip 239, where 218 held it at 82, and the VST's static map itself
    // tops out near panel 93-95 there. Swings that stay under it (+8 / +16 / +25 / +33 for depth 25 / 50 / 75 / 100) match at
    // notes 24, 36, 48 and 60 within 0.4 of a step.
#ifndef D5_CUTOFF_CEILING
#define D5_CUTOFF_CEILING 240.0f
#endif
    static constexpr float kCutoffCeiling = D5_CUTOFF_CEILING;
    static constexpr float kCutoffFloor = 46.0f;   // fm1-d50: below it the VST's partial is silent
#ifndef D5_CUTOFF_MAX
// fm1-d50: the chip's cutoff register stops at 240 (munt's LA32 range), whatever the key-following cap above allows (264 at C1).
// Roland's D-50 VST, saw at note 24, resonance 30: the resonance peak climbs 2691 / 3201 / 3807 Hz at panel 88 / 90 / 92 and
// stays at 3975 Hz from 94 to 100 (chip 243..255 all read as 240); 272 here let it run on to the 5.5 kHz sample floor.
#define D5_CUTOFF_MAX 240.0f
#endif
    static constexpr float kCutoffMax = D5_CUTOFF_MAX;
    float edge_frac_ = 0.5f;       // cosine edge as fraction of the period
    float inv_edge_ = 2.0f;        // 1/edge_frac_, a block constant
    float inv_res_ = 2.0f;         // the resonance's: 1/max(edge_frac_, its floor)
    float pulse_frac_ = 0.5f;
    float h_frac_ = 0.0f;
    float dc_shape_ = 0.0f;        // mean of the bare shape (duty imbalance)
    float pw_gain_ = 1.0f;         // narrow-pulse level compensation (VST)
    float dc_out_ = 0.0f;          // dc_shape_ with all output scaling on
    float atten_ = 1.0f;           // sub-middle broadband attenuation
    bool quant_ = false;           // fm1-d50: the chip's integer output step applies (see run)
    bool res_on_ = false;
    int res_half_ = -1;            // which half of the pulse the run is in
    float res_sin_ = 0.0f;         // damped sine and its quadrature partner,
    float res_cos_ = 0.0f;         // rotated forward one sample at a time
    float res_a_pos_ = 1.0f;       // cos(step) * decay, positive half
    float res_b_pos_ = 0.0f;       // sin(step) * decay, positive half
    float res_a_neg_ = 1.0f;       // ... and the negative half, which the
    float res_b_neg_ = 0.0f;       //     chip decays a quarter faster
    float res_ = 1.0f;
    float res_amp_ = 0.0f;
    float res_low_ = 1.0f;
    float res_amp_eff_ = 0.0f;
    float res_decay_f_ = 8.0f;
    bool mod_primed_ = false;      // fm1-d50: block_mod's memo
    float last_cv_ = 0.0f, last_pw_ = 0.0f, last_pitch_ = 0.0f;
    float pw255_ = 128.0f;
    float gain_ = 1.0f;
    bool active_ = false;
};

}  // namespace d5
