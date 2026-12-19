// SPDX-License-Identifier: GPL-3.0-or-later
// Checks HALL (d50/hall.h), Dragonfly Hall as reverb type 33 (d5_effects.h kReverbAltType), through the real glue (d50/d50.cpp, d50_hall).
//
//   test_hall [file.fmd5] [out_dir]
//
// Without data: the reverb alone, as Reverb::process runs it. Its RT60 after a burst of noise (Schroeder's backward integral, -5..-35 dB) against the Decay set,
// the L/R correlation of the tail, the level of a burst against the D-50's Medium Hall, the largest word in the lines, the words the
// lines take at each Size, and the time a sample takes against the D-50 reverb's (host, the same compiler flags). With data: a pad of the
// bank played through the glue with its own reverb type and with type 33 (a DT1 of the patch block's byte 30, as the FX page sends it), its
// tail level, the dump's type 3 for 33 (RQ1), and with out_dir WAVs of both and of the impulse.
// Exit code 1 on a failure.
//
// Build (as tools/d50_host/test_sysex.ps1 builds the glue's tests; emscripten or the host's compiler):
//   em++ -std=c++17 -O1 -fno-exceptions -fno-rtti -nostdinc++ -DD5_REVERB_INT16 -DD5_REVERB_EXTERNAL_POOL -DFM1_BASE=1 -sALLOW_MEMORY_GROWTH=1
//        -sNODERAWFS=1 -Id50 -Id50/cxx -Ithird_party/picofaced5/include -Iroms/gen tools/d50_host/test_hall.cpp -o test_hall.js
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>

#define FM1_D50_PROF 0
namespace {
uint8_t data[700000];
uint32_t data_len;
}
extern "C" {
const uint8_t *app_d50_data(uint32_t *len)
{
    if (len) *len = data_len;
    return data_len ? data : nullptr;
}
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_run(void (*)(uint32_t), uint32_t) { return -1; }
int plat_cpu2_wait(void) { return 0; }
uint32_t plat_ticks24(void) { return 0; }
}
extern "C" {
#include "../../d50/d50_inflate.c"
}
#include "../../d50/d50.cpp"

namespace {
int fails = 0;
void check(bool ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++fails;
}
constexpr int kSr = 32000;
constexpr int kLen = 8 * kSr;
float bl[kLen], br[kLen];
int16_t pool[24396];
uint32_t rng = 12345;
float noise() { rng = rng * 1664525u + 1013904223u; return static_cast<int32_t>(rng) * (1.0f / 2147483648.0f); }

void wav(const char *dir, const char *name, const float *l, const float *r, int n, float gain)
{
    if (!dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *w = fopen(path, "wb");
    if (!w) return;
    uint8_t h[44] = {};
    const uint32_t bytes = static_cast<uint32_t>(n) * 4U;
    auto p32 = [&](int o, uint32_t v) { for (int i = 0; i < 4; ++i) h[o + i] = static_cast<uint8_t>(v >> 8 * i); };
    memcpy(h, "RIFF", 4); p32(4, 36 + bytes); memcpy(h + 8, "WAVEfmt ", 8); p32(16, 16);
    h[20] = 1; h[22] = 2; p32(24, kSr); p32(28, kSr * 4); h[32] = 4; h[34] = 16; memcpy(h + 36, "data", 4); p32(40, bytes);
    fwrite(h, 1, 44, w);
    for (int i = 0; i < n; ++i) {
        const float lr[2] = {l[i] * gain, r[i] * gain};
        for (float x : lr) {
            int s = static_cast<int>(x * 32767.0f);
            s = s > 32767 ? 32767 : (s < -32767 ? -32767 : s);
            const int16_t v = static_cast<int16_t>(s);
            fwrite(&v, 2, 1, w);
        }
    }
    fclose(w);
}

// T30 from the energy decay of l, r (from start): Schroeder's backward integral, the -5 .. -35 dB slope
float rt60(const float *l, const float *r, int start, int n)
{
    static double e[kLen];
    double acc = 0.0;
    for (int i = n - 1; i >= start; --i) { acc += static_cast<double>(l[i]) * l[i] + static_cast<double>(r[i]) * r[i]; e[i] = acc; }
    const double top = e[start];
    int a = -1, b = -1;
    for (int i = start; i < n; ++i) {
        const double db = 10.0 * log10(e[i] / top + 1e-30);
        if (a < 0 && db <= -5.0) a = i;
        if (b < 0 && db <= -35.0) { b = i; break; }
    }
    if (a < 0 || b < 0) return -1.0f;
    return static_cast<float>(2.0 * (b - a) / kSr);
}
float corr(const float *l, const float *r, int a, int b)
{
    double sl = 0, sr = 0, slr = 0;
    for (int i = a; i < b; ++i) { sl += l[i] * l[i]; sr += r[i] * r[i]; slr += l[i] * r[i]; }
    return static_cast<float>(slr / sqrt(sl * sr + 1e-30));
}
double energy(const float *l, const float *r, int a, int b)
{
    double s = 0;
    for (int i = a; i < b; ++i) s += l[i] * l[i] + r[i] * r[i];
    return s;
}

// The wet part of one type (balance 0.5: wet x1, and the dry input is 0), or of type 33, HALL
void render(d5::Reverb &rv, int type, bool hall, bool burst, int n)
{
    d5::reverb_alt = true;                       // (the hall has its lines)
    d5::ReverbSpec s;
    s.type = hall ? d5::kReverbAltType : type;
    s.balance = 0.5f;
    rv.configure(s, static_cast<float>(kSr));
    rng = 12345;
    for (int i = 0; i < n; ++i) {
        float send = 0.0f;
        if (!burst) send = i == 0 ? 1.0f : 0.0f;
        else if (i < 4000) send = 0.5f * noise();
        rv.process(send, 0.0f, 0.0f, bl[i], br[i]);
    }
}
d5hall::Params params(int size, int decay)
{
    d5hall::Params p;
    p.size = static_cast<uint8_t>(size);
    p.decay = static_cast<uint8_t>(decay);
    return p;
}
}  // namespace

// A DT1 of the temporary patch block's reverb type (byte 30: 00 03 1E), as the FX page's TYPE knob sends it, then the main loop's poll
void type_dt1(int type)
{
    uint8_t f[9] = {0x41, 0, 0x14, 0x12, 0, 3, 30, static_cast<uint8_t>(type), 0};
    f[8] = static_cast<uint8_t>((128 - ((f[4] + f[5] + f[6] + f[7]) & 127)) & 127);
    d50_sysex(f, sizeof f);
    d50_edit_poll();
}

int main(int argc, char **argv)
{
    const char *dir = argc > 2 ? argv[2] : nullptr;
    static d5::Reverb rv;
    rv.attach(pool, 12190, pool + 12190, 12206);
    d5hall::hall.attach(pool, 24396);

    printf("HALL alone (d50/hall.h)\n");
    static const int sizes[3] = {10, 30, 50};
    for (int size : sizes) {
        d5hall::hall.set(params(size, 17));
        d5hall::hall.reset();
        printf("    size %d m: %d words of 24396 (%.1f KB)\n", size, d5hall::hall.words_used(), d5hall::hall.words_used() * 2 / 1024.0);
        check(d5hall::hall.words_used() <= 24396 && d5hall::hall.size_m() == static_cast<float>(size), "the lines fit the D-50 reverb's pool");
    }
    static const int decays[4] = {8, 17, 30, 60};
    for (int decay : decays) {
        d5hall::hall.set(params(30, decay));
        render(rv, 1, true, true, kLen);
        const float t = rt60(bl, br, 4000, kLen);
        if (getenv("HALL_ENV")) { for (int f = 0; f < kLen; f += kSr / 4) printf(" %.0f", 10.0 * log10(energy(bl, br, f, f + kSr / 4) + 1e-30)); printf("\n"); }
        const float c = corr(bl, br, kSr / 5, kSr);
        printf("    decay %.1f s: RT60 %.2f s (T30), tail L/R correlation %.2f\n", decay / 10.0, t, c);
        check(t > 0.75f * decay / 10.0f && t < 1.3f * decay / 10.0f, "RT60 within -25 % .. +30 % of Decay");
        check(c > -0.3f && c < 0.3f, "the tail decorrelated (|corr| < 0.3)");
        if (decay == 17) {
            static float il[kLen], ir[kLen];
            memcpy(il, bl, sizeof il);
            memcpy(ir, br, sizeof ir);
            wav(dir, "hall_burst.wav", il, ir, 3 * kSr, 1.0f);
        }
    }
    // the level: a burst's wet energy against the D-50's types 1..3 (Small, Medium, Large Hall)
    d5hall::hall.set(params(30, 17));
    render(rv, 1, true, true, 3 * kSr);
    const double eh = energy(bl, br, 0, 3 * kSr);
    static const int types[3] = {0, 1, 2};
    for (int type : types) {
        render(rv, type, false, true, 3 * kSr);
        const double ed = energy(bl, br, 0, 3 * kSr);
        printf("    a burst's wet energy: HALL %+.1f dB against the D-50's type %d\n", 10.0 * log10(eh / ed), type + 1);
        if (type == 1) check(fabs(10.0 * log10(eh / ed)) < 3.0, "within 3 dB of the D-50's Medium Hall");
    }
    // the largest word: a long burst of full-level noise into the longest decay
    d5hall::hall.set(params(50, 100));
    d5hall::hall.reset();
    {
        d5::reverb_alt = true;
        d5::ReverbSpec s;
        s.type = d5::kReverbAltType;
        s.balance = 0.5f;
        rv.configure(s, static_cast<float>(kSr));
        int peak = 0;
        for (int i = 0; i < 3 * kSr; ++i) {
            float l, r;
            rv.process(i < 2 * kSr ? noise() : 0.0f, 0.0f, 0.0f, l, r);
            if ((i & 1023) == 0)
                for (int k = 0; k < d5hall::hall.words_used(); ++k) { const int a = pool[k] < 0 ? -pool[k] : pool[k]; if (a > peak) peak = a; }
        }
        printf("    largest word, full-level noise for 2 s into 50 m / 10 s: %.3f of the lines' %.1f\n", peak / d5hall::kQ, 32767 / d5hall::kQ);
        check(peak < 32767, "no word clips");
    }
    // the time a sample takes, the hall against the D-50's Medium Hall (a held burst so neither is idle)
    {
        double t[2];
        for (int h = 0; h < 2; ++h) {
            d5hall::hall.set(params(30, 17));
            d5::reverb_alt = true;
            d5::ReverbSpec s;
            s.type = h ? d5::kReverbAltType : 1;
            s.balance = 0.5f;
            rv.configure(s, static_cast<float>(kSr));
            const clock_t c0 = clock();
            float acc = 0.0f;
            for (int k = 0; k < 40; ++k)
                for (int i = 0; i < kSr; ++i) { float l, r; rv.process(0.1f * noise(), 0.0f, 0.0f, l, r); acc += l + r; }
            t[h] = static_cast<double>(clock() - c0) / CLOCKS_PER_SEC / (40.0 * kSr) * 1e9;
            if (acc == 12345.0f) printf(" ");
        }
        printf("    time a sample (host, noise generator included): D-50 Medium Hall %.1f ns, HALL %.1f ns (x%.2f)\n", t[0], t[1], t[1] / t[0]);
    }
    d5::reverb_alt = false;
    {   // without the hall's lines, type 33 plays as Large Hall
        render(rv, 2, false, true, 3 * kSr);
        const double el = energy(bl, br, 0, 3 * kSr);
        d5::ReverbSpec s;
        s.type = d5::kReverbAltType;
        s.balance = 0.5f;
        d5::reverb_alt = false;
        rv.configure(s, static_cast<float>(kSr));
        rng = 12345;
        for (int i = 0; i < 3 * kSr; ++i) rv.process(i < 4000 ? 0.5f * noise() : 0.0f, 0.0f, 0.0f, bl[i], br[i]);
        check(fabs(energy(bl, br, 0, 3 * kSr) - el) <= 1e-6 * el, "type 33 without the hall's lines: Large Hall");
    }

    if (argc > 1) {
        FILE *fh = fopen(argv[1], "rb");
        if (!fh) { perror(argv[1]); return 2; }
        data_len = static_cast<uint32_t>(fread(data, 1, sizeof data, fh));
        fclose(fh);
        if (!d50_bind_flash()) { fprintf(stderr, "%s: not D-50 data\n", argv[1]); return 2; }
        printf("HALL through the glue (d50_hall), %s\n", argv[1]);
        const unsigned prog = argc > 3 ? static_cast<unsigned>(atoi(argv[3])) : 0U;
        d50_program(prog);
        static int32_t out[2 * 96];
        for (int i = 0; i < 20; ++i) { memset(out, 0, sizeof out); d50_render(out, 96); }
        printf("    patch %u: %s, reverb type %d\n", prog, d50_program_name(prog), patch->reverb_type() + 1);
        const int own = patch->reverb_type();
        double tail[2];
        for (int h = 0; h < 2; ++h) {
            const uint8_t v[8] = {static_cast<uint8_t>(1 - h), 30, 17, 8, 50, 50, 90, 15};   // (byte 0, the old switch, is ignored)
            d50_hall(v);
            type_dt1(h ? d5::kReverbAltType : own);
            for (int i = 0; i < 20; ++i) { memset(out, 0, sizeof out); d50_render(out, 96); }
            check(d5::reverb_alt && patch->reverb_type() == (h ? d5::kReverbAltType : own),
                  h ? "a DT1 of type 33: the patch plays the hall" : "the patch's own type, whatever d50_hall's byte 0");
            const int n = 6 * kSr / 96;
            for (int b = 0; b < n; ++b) {
                if (b == 0) { d50_note(48, 100); d50_note(55, 100); d50_note(64, 100); }
                if (b == 3 * kSr / 96) { d50_note(48, 0); d50_note(55, 0); d50_note(64, 0); }
                memset(out, 0, sizeof out);
                d50_render(out, 96);
                for (int i = 0; i < 96; ++i) { bl[b * 96 + i] = out[2 * i] / 8388608.0f; br[b * 96 + i] = out[2 * i + 1] / 8388608.0f; }
            }
            tail[h] = energy(bl, br, 4 * kSr, 6 * kSr);
            printf("    %s: held %.1f dB, tail %.1f dB\n", h ? "HALL" : "D-50", 10.0 * log10(energy(bl, br, kSr, 3 * kSr) + 1e-30), 10.0 * log10(tail[h] + 1e-30));
            wav(dir, h ? "pad_hall.wav" : "pad_d50.wav", bl, br, 6 * kSr, 1.0f);
            if (h) {
                printf("    pad tail 1..3 s after release: L/R correlation %.2f, RT60 of the release %.2f s\n", corr(bl, br, 4 * kSr, 6 * kSr),
                       rt60(bl, br, 3 * kSr + kSr / 2, 6 * kSr));
            }
        }
        printf("    pad tail energy 1..3 s after release: HALL %+.1f dB against the D-50's reverb\n", 10.0 * log10(tail[1] / (tail[0] + 1e-30)));
        check(tail[1] > 0.0, "the hall sounds through the glue");
        check(d50_patch_bytes()[6 * 64 + 30] == d5::kReverbAltType, "the patch keeps 33 (byte 30 = 32)");
        const uint8_t rq1[11] = {0x41, 0, 0x14, 0x11, 0, 3, 30, 0, 0, 1, static_cast<uint8_t>((128 - ((3 + 30 + 1) & 127)) & 127)};
        d50_sysex(rq1, sizeof rq1);
        uint8_t fr[D50_SYSEX_REPLY_MAX];
        unsigned n = 0;
        for (int i = 0; i < 4 && (n = d50_sysex_reply(fr)) != 0U && !(n > 9 && fr[4] == 0x12); ++i) {}
        check(n == 11U && fr[4] == 0x12 && fr[8] == d5::kReverbAltRow, "an RQ1 of it answers type 3, Large Hall (a D-50's value)");
        type_dt1(33);
        check(d50_patch_bytes()[6 * 64 + 30] == d5::kReverbAltType, "a DT1 above 33 is skipped");
        type_dt1(own);
        for (int i = 0; i < 4; ++i) { memset(out, 0, sizeof out); d50_render(out, 96); }
        check(patch->reverb_type() == own, "the patch's own type again");
    }
    printf(fails ? "FAIL (%d)\n" : "PASS\n", fails);
    return fails ? 1 : 0;
}
