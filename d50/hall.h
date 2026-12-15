// SPDX-License-Identifier: GPL-3.0-or-later
// HALL: a hall reverb in place of the D-50's reverb types (the FM-1's FX page HALL, kept with SAVE), a port of Dragonfly Hall Reverb's
// algorithm to the FM-1's budget. Its late part is freeverb3's zrev2 (an eight-line feedback delay network after zita-rev1), its early
// part freeverb3's earlyref with Dragonfly Hall's reflection set.
//
//   Dragonfly Reverb: Copyright (c) 2018 Michael Willis, Rob van den Berg (GPL-3.0-or-later)
//   freeverb3 zrev / zrev2: Copyright (C) 2003-2010 Fons Adriaensen, (C) 2006-2018 Teru Kamogashira (GPL-2.0-or-later)
//   freeverb3 earlyref: Copyright (C) 2006-2018 Teru Kamogashira (GPL-2.0-or-later)
//   This port: fm1-d50 (GPL-3.0-or-later). third_party/dragonfly-hall/README.md says where each part comes from.
//
// What is kept from zrev2: the eight delay lines and their lengths (zrev's delayLengthReal/Diff, scaled by Size / 80 as Dragonfly Hall
// does), the Hadamard mix with sqrt(1/8) in the loop, the modulated allpass in each line (alternating feedback, two LFOs at 0.9 and
// 1.3 Hz), the decay set per line from RT60 with a low and a high band of their own (zrev2's rt60 factors and crossovers), the input
// allpasses (their lengths), the output taps and the "spin" comb. From earlyref: the six reflections of Dragonfly Hall's preset, scaled by
// Size / 10, at width 0.8, and the 20 % of the early output that Dragonfly sends into the late part.
//
// What is simpler (the FM-1 has some 5 % of a core and the D-50 reverb's 48 KB of 16-bit words for it):
//  - it runs at 16 kHz, half the engine's rate: the input through a [1/4 1/2 1/4] filter, the output interpolated. The wet part ends
//    near 7 kHz, which a hall's tail does anyway (Dragonfly's hall presets cut at 5.5..11 kHz).
//  - the delay lines are 16-bit words (Q13), as the D-50 reverb's; the input is mono (the D-50 folds its send to mono).
//  - zrev2's RBJ shelving biquads in the loop are first-order shelves; the input allpasses are not modulated, and as the input is mono the
//    first seven are one chain, the last three one a side (zrev2: ten a side); the LFOs are plain sines
//    without their low-pass; the early part has no cross-feed allpasses; one 10 Hz high-pass in place of the DC cut and the low cut.
//  - the pre-delay is a tap of the early part's line, and delays the late part only (as Dragonfly's), not the early send into it.
#ifndef FM1_D50_HALL_H
#define FM1_D50_HALL_H
#include <math.h>
#include <stdint.h>

namespace d5hall {

// The settings, as app.c keeps them (d50.h d50_hall): each a byte
struct Params {
    uint8_t size = 30;          // m, 10..50 (Dragonfly: 10..60)
    uint8_t decay = 17;         // RT60 in tenths of a second, 2..100
    uint8_t pre = 8;            // pre-delay, ms, 0..100
    uint8_t tone = 50;          // 0 dark .. 100 bright (the high band's decay, its crossover, the high cut; the low band's decay)
    uint8_t early = 50;         // the early reflections against the late part, 0..100 (50: Dragonfly's 10 % early, 20 % late)
    uint8_t diffuse = 90;       // %, the allpasses' feedback (/ 140, as Dragonfly)
    uint8_t mod = 15;           // %, the LFOs' depth and the spin
};

// The wet's level against the D-50 reverb's (test_hall). 1.30 (+2.3 dB), not 1.0, since 9435030 refitted Medium Hall's wet to
// Roland's D-50 VST (+2.4 dB): the hall keeps the place it had beside the D-50's reverb (a burst -0.7 dB against Medium Hall,
// a pad's tail 0.0 dB against the factory patch's reverb), where 1.0 left it -3.1 / -2.9 dB (now -0.8 / -1.8).
#ifndef D5_HALL_GAIN
#define D5_HALL_GAIN 1.30f
#endif
constexpr float kFs = 16000.0f;                 // the internal rate
constexpr float kQ = 16384.0f;                  // the lines' scale, Q14 (+-2.0): full-level noise into 50 m and 10 s peaks at 1.6 (test_hall)

D5_INL inline int16_t hst(float v) {
    const float x = v * kQ;                     // toward zero: a rounded loop rings on at the last bit (limit cycles)
    return static_cast<int16_t>(x > 32767.0f ? 32767 : (x < -32767.0f ? -32767 : static_cast<int>(x)));
}
D5_INL inline float hld(int16_t s) { return static_cast<float>(s) * (1.0f / kQ); }

// A line of n words; at(d) is the word written d ticks ago (at(1) the last), at(n) the oldest, about to be overwritten
struct Line {
    int16_t *b = nullptr;
    int n = 0, w = 0;
    D5_INL float at(int d) const { int i = w - d; if (i < 0) i += n; return hld(b[i]); }
    D5_INL void put(float v) { b[w] = hst(v); if (++w >= n) w = 0; }
};

// An allpass of n words (freeverb3 allpass::_process)
struct Allpass {
    Line l;
    float fb = 0.0f;
    D5_INL float process(float x) {
        const float y = hld(l.b[l.w]);
        x += fb * y;
        l.put(x);
        return y - fb * x;
    }
};

// A modulated delay or allpass (freeverb3 delaym, allpassm): base words, +-exc words of modulation, allpass interpolation
struct ModLine {
    Line l;
    int base = 1, exc = 0;
    float z = 0.0f;
    D5_INL float read(float m) {                // m in -1..1
        const float pos = static_cast<float>(base) + (m + 1.0f) * static_cast<float>(exc);
        const int i = static_cast<int>(pos);
        const float f = pos - static_cast<float>(i);
        z = l.at(i + 1) + (1.0f - f) * (l.at(i) - z);
        return z;
    }
};

// A one-pole low-pass
struct Lp1 {
    float a = 1.0f, s = 0.0f;
    D5_INL float process(float x) { s += a * (x - s); return s; }
};

// A sine by rotation
struct Osc {
    float c = 1.0f, s = 0.0f, cw = 1.0f, sw = 0.0f;
    D5_INL float next() {
        const float c2 = c * cw - s * sw, s2 = s * cw + c * sw;
        const float k = 1.5f - 0.5f * (c2 * c2 + s2 * s2);
        c = c2 * k;
        s = s2 * k;
        return s;
    }
};

class Hall {
public:
    static constexpr int kLines = 8, kIapC = 7, kIapS = 3, kTaps = 6;

    void attach(int16_t *pool, int words) { pool_ = pool; words_ = words; }
    bool attached() const { return pool_ != nullptr; }

    // The settings: a new Size lays the lines out again (reset empties them, Reverb::configure calls it); the rest only changes coefficients
    // and can come while it sounds. Returns 1 when the layout changed (the caller resets).
    bool set(const Params &p);
    void reset();                               // the layout for size_, the lines empty
    int words_used() const { return used_; }
    float size_m() const { return size_; }

    // One sample at 32 kHz: the room's input, the wet pair
    D5_INL void process(float x, float &l, float &r) {
        if (odd_) {
            odd_ = false;
            l = 0.5f * (ya_[0] + yb_[0]);
            r = 0.5f * (ya_[1] + yb_[1]);
            x1_ = x;
            return;
        }
        odd_ = true;
        const float u = 0.25f * (x + x2_) + 0.5f * x1_;
        x2_ = x;
        ya_[0] = yb_[0];
        ya_[1] = yb_[1];
        tick(u, yb_[0], yb_[1]);
        l = ya_[0];
        r = ya_[1];
    }

private:
    void D5_HOT(tick)(float u, float &ol, float &or_) {
        const float m1 = lfo_depth_ * lfo1_.next(), m2 = lfo_depth_ * lfo2_.next();
        const float spin = spin_depth_ * spin_.next();
        // the early part and the pre-delay, from one line
        in_.put(u);
        float el = 0.0f, er = 0.0f;
        for (int k = 0; k < kTaps; ++k) {
            el += gl_[k] * in_.at(dl_[k]);
            er += gr_[k] * in_.at(dr_[k]);
        }
        const float e_l = elp_[0].process(0.9f * el + 0.1f * er);
        const float e_r = elp_[1].process(0.9f * er + 0.1f * el);
        const float pre = in_.at(pre_n_);
        // the input diffusion: the input is mono, so the first allpasses are one chain (zrev2's left lengths), then two a side
        float c = pre;
        for (int i = 0; i < kIapC; ++i) c = iapc_[i].process(c);
        float il = c + 0.2f * e_l, ir = c + 0.2f * e_r;
        for (int i = 0; i < kIapS; ++i) {
            il = iap_[0][i].process(il);
            ir = iap_[1][i].process(ir);
        }
        // the network (zrev2::processreplace)
        float x[kLines];
        const float s[kLines] = {il, il, -il, -il, ir, ir, -ir, -ir};
        const float md[kLines] = {m1, -m1, m1, -m1, -m2, m2, -m2, m2};
        for (int i = 0; i < kLines; ++i) {
            float v = last_[i] + s[i];
            // zrev2's two shelves: the high band decays by hg_, the low band by lg_ (first order)
            const float h = hlp_[i].process(v);
            v = h + hg_[i] * (v - h);
            v += (lg_[i] - 1.0f) * llp_[i].process(v);
            // the line's modulated allpass (feedback +-apfb)
            const float y = diff_[i].read(md[i]);
            const float in = v + dfb_[i] * y;
            diff_[i].l.put(in);
            x[i] = y - dfb_[i] * in;
        }
        float t;
        t = x[0] - x[1]; x[0] += x[1]; x[1] = t;
        t = x[2] - x[3]; x[2] += x[3]; x[3] = t;
        t = x[4] - x[5]; x[4] += x[5]; x[5] = t;
        t = x[6] - x[7]; x[6] += x[7]; x[7] = t;
        t = x[0] - x[2]; x[0] += x[2]; x[2] = t;
        t = x[1] - x[3]; x[1] += x[3]; x[3] = t;
        t = x[4] - x[6]; x[4] += x[6]; x[6] = t;
        t = x[5] - x[7]; x[5] += x[7]; x[7] = t;
        t = x[0] - x[4]; x[0] += x[4]; x[4] = t;
        t = x[1] - x[5]; x[1] += x[5]; x[5] = t;
        t = x[2] - x[6]; x[2] += x[6]; x[6] = t;
        t = x[3] - x[7]; x[3] += x[7]; x[7] = t;
        const float dmv[kLines] = {m2, m1, -m2, -m1, -m1, m2, -m1, m2};   // each line's LFO (zrev2: lfo2q, lfo1q, lfo2p, ..)
        for (int i = 0; i < kLines; ++i) {
            last_[i] = dly_[i].read(dmv[i]);
            dly_[i].l.put(fb_[i] * x[i]);
        }
        float ll = 0.2f * (x[0] - x[1] + x[2] - x[3]);
        float lr = 0.2f * (x[4] + x[5] - x[6] - x[7]);
        // the spin comb (feed-forward, its gain the spin LFO)
        const float sl = spinl_.at(spinl_.n), sr = spinr_.at(spinr_.n);
        spinl_.put(ll);
        spinr_.put(lr);
        ll += spin * sl;
        lr -= spin * sr;
        ll = olp_[0].process(ll);
        lr = olp_[1].process(lr);
        float wl = ll + early_ * e_l, wr = lr + early_ * e_r;
        // the 10 Hz high-pass
        hp_[0] += hpa_ * (wl - hp_[0]);
        hp_[1] += hpa_ * (wr - hp_[1]);
        ol = gain_ * (wl - hp_[0]);
        or_ = gain_ * (wr - hp_[1]);
    }

    void coefficients();
    int layout(float size, bool bind);

    int16_t *pool_ = nullptr;
    int words_ = 0, used_ = 0;
    float size_ = 0.0f;                         // the size laid out, m
    Params p_{};
    Line in_;                                   // the early part's and the pre-delay's
    int dl_[kTaps] = {}, dr_[kTaps] = {};
    float gl_[kTaps] = {}, gr_[kTaps] = {};
    int pre_n_ = 1;
    Lp1 elp_[2], olp_[2], hlp_[kLines], llp_[kLines];
    Allpass iapc_[kIapC], iap_[2][kIapS];
    ModLine diff_[kLines], dly_[kLines];
    float dfb_[kLines] = {}, fb_[kLines] = {}, hg_[kLines] = {}, lg_[kLines] = {};
    float last_[kLines] = {};
    Line spinl_, spinr_;
    Osc lfo1_, lfo2_, spin_;
    float lfo_depth_ = 0.15f, spin_depth_ = 0.15f;
    float early_ = 0.5f, gain_ = 1.0f, hpa_ = 0.0f, hp_[2] = {};
    bool odd_ = false;
    float x1_ = 0.0f, x2_ = 0.0f, ya_[2] = {}, yb_[2] = {};
};

// zrev's line lengths in seconds at Size factor 1 (the whole loop, and its allpass part); zrev2's input allpasses at 34 125 Hz
static const float kReal[8] = {.153129f, .210389f, .127837f, .256891f, .174713f, .192303f, .125000f, .219991f};
static const float kDiff[8] = {.020346f, .024421f, .031604f, .027333f, .022904f, .029291f, .013458f, .019123f};
static const short kIapL[10] = {617, 535, 434, 347, 218, 162, 144, 122, 109, 74};
static const short kIapR[10] = {603, 547, 416, 364, 236, 162, 140, 131, 111, 79};
// earlyref's preset 1 (Dragonfly Hall's): seconds at factor 1, gains
static const float kEdL[6] = {0.0199f, 0.0354f, 0.0389f, 0.0414f, 0.0699f, 0.0796f};
static const float kEdR[6] = {0.0209f, 0.0364f, 0.0399f, 0.0424f, 0.0709f, 0.0806f};
static const float kEgL[6] = {1.020f, 0.818f, 0.635f, 0.719f, 0.267f, 0.242f};
static const float kEgR[6] = {1.021f, 0.820f, 0.633f, 0.722f, 0.187f, 0.243f};
constexpr int kPreMax = 1600 + 2;               // 100 ms at 16 kHz
constexpr int kExc = 16;                        // zrev's 1 ms of modulation at 16 kHz
constexpr int kSpin = 240;                      // the wander: 15 ms (Dragonfly's halls: 13..22)

inline int next_prime(int n) {
    if (n < 2) return 2;
    for (;; ++n) {
        bool p = true;
        for (int d = 2; d * d <= n; ++d)
            if (n % d == 0) { p = false; break; }
        if (p) return n;
    }
}

// The words the lines take at this size; with bind, the lines get them
inline int Hall::layout(float size, bool bind) {
    const float late = size / 80.0f * kFs, early = size / 10.0f * kFs;
    int at = 0;
    auto take = [&](Line &l, int n) { if (bind) { l.b = pool_ + at; l.n = n; l.w = 0; } at += n; };
    int far = kPreMax;
    for (int k = 0; k < kTaps; ++k) {
        const int a = static_cast<int>(kEdL[k] * early) + 1, b = static_cast<int>(kEdR[k] * early) + 1;
        if (bind) { dl_[k] = a; dr_[k] = b; }
        if (a + 1 > far) far = a + 1;
        if (b + 1 > far) far = b + 1;
    }
    take(in_, far);
    for (int i = 0; i < kIapC; ++i) take(iapc_[i].l, next_prime(static_cast<int>(kIapL[i] * late * (1.0f / 34125.0f))));
    for (int i = 0; i < kIapS; ++i) {
        take(iap_[0][i].l, next_prime(static_cast<int>(kIapL[kIapC + i] * late * (1.0f / 34125.0f))));
        take(iap_[1][i].l, next_prime(static_cast<int>(kIapR[kIapC + i] * late * (1.0f / 34125.0f))));
    }
    for (int i = 0; i < kLines; ++i) {
        const int nd = next_prime(static_cast<int>(kDiff[i] * size / 80.0f * kFs));
        const int nl = next_prime(static_cast<int>((kReal[i] - kDiff[i]) * size / 80.0f * kFs));
        if (bind) { diff_[i].base = nd - kExc > 1 ? nd - kExc : 1; diff_[i].exc = kExc; dly_[i].base = nl - kExc; dly_[i].exc = kExc; }
        take(diff_[i].l, nd + kExc + 2);
        take(dly_[i].l, nl + kExc + 2);
    }
    take(spinl_, kSpin);
    take(spinr_, kSpin);
    return at;
}

inline bool Hall::set(const Params &p) {
    p_ = p;
    float s = p.size < 10 ? 10.0f : (p.size > 50 ? 50.0f : static_cast<float>(p.size));
    while (s > 10.0f && layout(s, false) > words_) s -= 1.0f;   // (50 m fits the D-50 reverb's 24 396 words)
    const bool moved = s != size_;
    size_ = s;
    if (moved) used_ = layout(size_, true);
    coefficients();
    return moved;
}

inline void Hall::reset() {
    if (!pool_) return;
    if (size_ == 0.0f) set(p_);
    used_ = layout(size_, true);
    for (int i = 0; i < used_; ++i) pool_[i] = 0;
    for (int i = 0; i < kLines; ++i) { last_[i] = 0.0f; diff_[i].z = dly_[i].z = 0.0f; hlp_[i].s = llp_[i].s = 0.0f; }
    elp_[0].s = elp_[1].s = olp_[0].s = olp_[1].s = 0.0f;
    hp_[0] = hp_[1] = 0.0f;
    x1_ = x2_ = 0.0f;
    ya_[0] = ya_[1] = yb_[0] = yb_[1] = 0.0f;
    odd_ = false;
}

inline void Hall::coefficients() {
    const float pi2 = 6.2831853f;
    auto onepole = [&](float fc) { const float a = 1.0f - exp2f(-1.4426950f * pi2 * fc / kFs); return a > 1.0f ? 1.0f : a; };   // (exp2f: the FM-1 has no expf)
    auto osc = [&](Osc &o, float hz) { o.cw = cosf(pi2 * hz / kFs); o.sw = sinf(pi2 * hz / kFs); };
    const float t = (p_.tone > 100 ? 100 : p_.tone) / 100.0f;
    // Tone, between Dragonfly's Large Dark Hall (high mult 0.2, crossover 2.8 kHz, cut 6.25 kHz, low mult 2.5) and its Medium Bright
    // Hall (0.6, 6.4 kHz, 10 kHz, 1.25), the cut and the crossover within the 16 kHz rate's band
    const float hmult = 0.2f + 0.55f * t, lmult = 2.0f - 0.75f * t;
    const float hxo = 2500.0f + 4000.0f * t, lxo = 500.0f;
    const float cut = 4000.0f + 3900.0f * t;
    const float rt = (p_.decay < 2 ? 2 : (p_.decay > 100 ? 100 : p_.decay)) / 10.0f;
    const float apfb = (p_.diffuse > 100 ? 100 : p_.diffuse) / 140.0f;
    const float g = 0.35355339f;                // sqrt(1/8)
    for (int i = 0; i < kLines; ++i) {
        // the loop's length in ticks (the line and its allpass) and the gain a pass takes for RT60 (zrev2::setrt60)
        const float len = static_cast<float>(dly_[i].base + dly_[i].exc + diff_[i].base + diff_[i].exc);
        const float e = -3.0f * len / (rt * kFs);           // log10 of a pass's gain
        fb_[i] = g * exp2f(3.3219281f * e);       // 10^e
        hg_[i] = exp2f(3.3219281f * e * (1.0f / hmult - 1.0f));
        lg_[i] = exp2f(3.3219281f * e * (1.0f / lmult - 1.0f));
        hlp_[i].a = onepole(hxo);
        llp_[i].a = onepole(lxo);
        dfb_[i] = (i & 1) ? -apfb : apfb;
    }
    for (int i = 0; i < kIapC; ++i) iapc_[i].fb = -apfb;
    for (int i = 0; i < kIapS; ++i) iap_[0][i].fb = iap_[1][i].fb = -apfb;
    // the early part: Dragonfly Hall's width 0.8 (wet1 0.9, wet2 0.1, in tick), its gains
    for (int k = 0; k < kTaps; ++k) { gl_[k] = kEgL[k]; gr_[k] = kEgR[k]; }
    elp_[0].a = elp_[1].a = olp_[0].a = olp_[1].a = onepole(cut);
    early_ = (p_.early > 100 ? 100 : p_.early) / 100.0f;
    const int pre = static_cast<int>(static_cast<float>(p_.pre > 100 ? 100 : p_.pre) * 0.001f * kFs + 0.5f) + 1;
    pre_n_ = pre < in_.n ? pre : (in_.n > 1 ? in_.n : 1);
    const float mod = (p_.mod > 100 ? 100 : p_.mod) / 100.0f;
    lfo_depth_ = spin_depth_ = mod < 0.001f ? 0.001f : mod;
    osc(lfo1_, 0.9f);
    osc(lfo2_, 1.3f);
    osc(spin_, 2.5f);
    hpa_ = onepole(10.0f);
    gain_ = D5_HALL_GAIN;
}

}  // namespace d5hall

#ifdef D5_REVERB_ALT
// The engine's hook (d5_effects.h D5_REVERB_ALT): one hall, the platform attaches the D-50 reverb's pool to it and sets it
namespace d5hall { inline Hall hall; }
namespace d5 {
bool reverb_alt = false;
void reverb_alt_reset() { d5hall::hall.reset(); }
void D5_HOT(reverb_alt_process)(float x, float &l, float &r) { d5hall::hall.process(x, l, r); }
}  // namespace d5
#endif
#endif
