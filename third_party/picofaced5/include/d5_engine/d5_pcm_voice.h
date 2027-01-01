// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Michi71
//
// PCM partial of the LA engine: plays one of the 100 ROM samples at a pitch,
// through the TVA envelope. This is the half of LA synthesis that comes out
// of the sample ROMs; the synth partials (sawtooth/square with TVF, and the
// ring modulation that pairs them) are separate.
//
// There is no root pitch per sample anywhere in the machine. The firmware
// sends a PCM partial the pitch word a square would get, four octaves lower
// (IC25 0x0F49), and the chip turns that into a playback step by one rule
// for every sample -- see kPcmPitchRefHz below. Roland tuned the material to
// that rule, not the other way round: the sustained loops are 2^k-word
// cycles so they land on C octaves, and the attacks sit wherever the patch
// programmer's coarse puts them. Noise follows the key like everything else.
#pragma once

#include <cmath>
#include <cstdint>

#include "d5_engine/d5_env.h"
#include "d5_engine/d5_hot.h"
#include "d5_engine/d5_mod.h"

namespace d5 {

// The TVA envelope is the shared five-segment shape; the synth partial uses
// the same one for its TVF.
using TvaEnvSpec = Env5Spec;
using TvaEnv = Env5;

struct PcmSampleRef {
    const int16_t* data = nullptr;   // whole PCM space
    uint32_t start = 0;
    uint32_t length = 0;
    bool looped = false;
};

// The D-50 transposes every PCM sample by one rule, whatever the material.
// Firmware IC25 0x0F44-0x0F4E (and again at 0x0F9A, the negative-keyfollow
// branch of the same composer) shifts the partial's type byte and, when the
// carry -- bit 7, the PCM flag -- is set, subtracts 0x4000 from the pitch
// word: exactly four octaves in the chip's 4096-per-octave scale. The chip
// itself (munt LA32WaveGenerator: synth step 2^(p/4096+4) over a 2^20
// period, PCM step 2^(p/4096+3) in 1/256 word) advances a PCM by
// f*2048/32000 words per output sample for the pitch word that makes a
// square wave sound at f. Together: words per sample = f / (32000/128) =
// f / 250 Hz. At coarse 36 on C4 that is 1.046, the stored rate -- which is
// also why every sustained loop is a 2^k-word cycle: 32000/2^k Hz times
// 261.6/250 lands them on the C octaves by construction. Nothing in the
// firmware carries a root pitch per sample; the PCM number only selects the
// start page and the length class (IC25 0x04B0-0x04CF). So the natural
// pitch of the material must not enter the playback rate. It did, until
// issue #142: FluteH and Breath (~1 kHz material) were transposed onto the
// square's pitch and came out two octaves low, the Spect loops four octaves
// high, the bass and piano loops one to two octaves high.
inline constexpr float kPcmPitchRefHz = 32000.0f / 128.0f;

// fm1-d50: PCM partials sit 2.4 dB under full-scale words against the synth partials. Roland's D-50 VST, one PCM partial in
// structure 3 against a square at note 48 (both through the same tone path): waves 1..100 at note 60 read 1.3..2.6 dB louder
// here, median 2.35 (one-shots and loops alike, notes 36 and 84 within 0.8 dB of it).
#ifndef D5_PCM_GAIN
#define D5_PCM_GAIN 0.759f
#endif
inline constexpr float kPcmScale = D5_PCM_GAIN / 32768.0f;

// fm1-d50: Roland's D-50 VST plays its PCM waves brighter at the top than this engine through the FM-1's 32 -> 44.1 kHz
// resampler: every wave and note the same, B - A -0.4 / -1.4 / -2.4 / -1.6 dB at 11 / 12 / 13.5 / 14.5 kHz (waves 76, 87, 92,
// 94, 96; notes 36..84 and coarse -2..+2 octaves alike, so not the interpolation, which would follow the rate). The synth
// partials do not show it (saw, square note 36: within 0.8 dB to 14 kHz). A peak at 13.6 kHz, Q 0.95, +2.57 dB fits the
// difference within 0.3 dB from 0 to 15 kHz.
#ifndef D5_PCM_HF
#define D5_PCM_HF 1
#endif
#ifndef D5_PCM_HF_HZ
#define D5_PCM_HF_HZ 13600.0f
#endif
#ifndef D5_PCM_HF_Q
#define D5_PCM_HF_Q 0.95f
#endif
#ifndef D5_PCM_HF_DB
#define D5_PCM_HF_DB 2.57f
#endif

class PcmVoice {
public:
    void note_on(const PcmSampleRef& s, float note, float velocity,
                 const TvaEnvSpec& env, float sample_rate,
                 float detune = 1.0f) {
        s_ = s;
        index_ = 0;
        frac_ = 0.0f;
        active_ = s.data != nullptr && s.length > 0;
        gain_ = velocity;
        const float f = 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
        rate_ = f / kPcmPitchRefHz;
        rate_ *= sample_rate > 0.0f ? (32000.0f / sample_rate) : 1.0f;
        rate_ *= detune;
        // fm1-d50: the chip's address step has 8 fractional bits and comes out of its pitch table 4.5 cents under the exact
        // rate. Roland's D-50 VST, PCM wave 61 at notes 24..96 against this engine: +4..6 cents at the top, +12 at note 48 and
        // up to +27 at notes 24..38 in a pattern that repeats by octave below note 48; the truncation of rate x 2^-4.5/1200 to
        // 1/256 predicts every note within 0.55 cents on average.
        {
            // F# and A sit a little higher in its table (notes 54 / 66 / 78 one step over, 81 one step): 3.8 and 4.0 cents
            static constexpr float kTrim[12] = {0.997404f, 0.997404f, 0.997404f, 0.997404f, 0.997404f, 0.997404f,
                                                0.997808f, 0.997404f, 0.997404f, 0.997692f, 0.997404f, 0.997404f};
            int k = static_cast<int>(note + 0.5f) % 12;
            rate_ *= kTrim[k < 0 ? k + 12 : k];
        }
        {
            const int q = static_cast<int>(rate_ * 256.0f);
            rate_ = static_cast<float>(q < 1 ? 1 : q) * (1.0f / 256.0f);
        }
        sr_ = sample_rate;
        env_.start(env, sample_rate);
#if D5_PCM_HF
        hf_set(sample_rate);
        hz1_ = hz2_ = 0.0f;
#endif
    }

    void note_off() { env_.release(); }
    void quick_release() { env_.quick_release(sr_); }
    bool active() const { return active_; }

    float next(const Modulation& mod = Modulation{}) {
        float pitch = mod.pitch, amp = mod.amp, out;
        run(1, pitch, 0.0f, amp, 0.0f, &out);
        return out;
    }

    // fm1-d50: m samples at once, as SynthPartial::run: the voice's ramped pitch and amp advance by dpitch / damp before each sample.
    void D5_HOT_TAG(d5_pcm_run, run)(int m, float& pitch_io, float dpitch, float& amp_io, float damp, float* __restrict out) {
        float pitch = pitch_io, amp_m = amp_io;
        const int16_t* const data = s_.data + s_.start;
        const uint32_t length = s_.length;
        const bool looped = s_.looped;
        const float rate = rate_, gain = gain_;
        uint32_t index = index_;
        float frac = frac_;
        bool active = active_;
        for (int k = 0; k < m; ++k) {
            pitch += dpitch;
            amp_m += damp;
            if (!active) { out[k] = 0.0f; continue; }
            // The partner for interpolation is the next word, and at the end of a
            // loop that word is the first one again -- not the one past the
            // sample. Wrapping the position instead of the partner drops the last
            // word of every revolution and plays the first one twice, which on a
            // 128-word cycle is 250 corrupted words a second. It cost up to 2.4%
            // of the signal on VIOLlp, and exactly nothing on Noise, whose last
            // word happens to equal its first.
            const uint32_t j = (index + 1 < length) ? index + 1 : (looped ? 0u : index);
            const float a = data[index] * kPcmScale;
            const float b = data[j] * kPcmScale;
            const float sample = a + (b - a) * frac;

            // Position is an exact word index plus a float fraction, not a double (the Cortex-M33 has no double unit): the integer
            // part cannot lose bits to the mantissa however long the note is held. The whole-word step is f/250 words, past the
            // length of a 128-word cycle only for a square pitch above 32 kHz; one conditional subtract wraps, the modulo is the
            // guard for the absurd case.
            frac += rate * pitch;
            const uint32_t whole = static_cast<uint32_t>(frac);
            if (whole) {
                frac -= static_cast<float>(whole);
                index += whole;
                if (index >= length) {
                    if (!looped) active = false;
                    else {
                        index -= length;
                        if (index >= length) index %= length;   // paranoia
                    }
                }
            }
            const float amp = env_.next();
            if (env_.finished()) active = false;
            out[k] = sample * amp * gain * amp_m;
        }
#if D5_PCM_HF
        if (active || hz1_ != 0.0f || hz2_ != 0.0f) {
            const float b0 = hb0_, b1 = hb1_, b2 = hb2_, a1 = ha1_, a2 = ha2_;
            float z1 = hz1_, z2 = hz2_;
            for (int k = 0; k < m; ++k) {
                const float x = out[k], y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                out[k] = y;
            }
            // a finished partial's filter rings down to exact zero (denormals cost cycles on some cores), then is skipped
            if (!active && (z1 < 0.0f ? -z1 : z1) + (z2 < 0.0f ? -z2 : z2) < 1.0e-9f) z1 = z2 = 0.0f;
            hz1_ = z1; hz2_ = z2;
        }
#endif
        index_ = index; frac_ = frac; active_ = active;
        pitch_io = pitch; amp_io = amp_m;
    }

private:
#if D5_PCM_HF
    // A peak over the top octave, after the interpolation and the envelope: the RBJ peaking biquad at the output rate.
    void hf_set(float sr) {
        const float A = std::pow(10.0f, D5_PCM_HF_DB / 40.0f);
        const float w = 2.0f * 3.14159265f * D5_PCM_HF_HZ / sr;
        const float cs = std::cos(w), al = std::sin(w) / (2.0f * D5_PCM_HF_Q);
        const float a0 = 1.0f + al / A;
        hb0_ = (1.0f + al * A) / a0; hb1_ = -2.0f * cs / a0; hb2_ = (1.0f - al * A) / a0;
        ha1_ = hb1_; ha2_ = (1.0f - al / A) / a0;
    }
    float hb0_ = 1.0f, hb1_ = 0.0f, hb2_ = 0.0f, ha1_ = 0.0f, ha2_ = 0.0f, hz1_ = 0.0f, hz2_ = 0.0f;
#endif
    PcmSampleRef s_{};
    TvaEnv env_{};
    uint32_t index_ = 0;
    float frac_ = 0.0f;
    float sr_ = 32000.0f;
    float rate_ = 1.0f;
    float gain_ = 1.0f;
    bool active_ = false;
};

}  // namespace d5
