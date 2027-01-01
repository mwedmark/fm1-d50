// SPDX-License-Identifier: GPL-3.0-or-later
// Checks note stealing (third_party/picofaced5 Tone::steal_slot; issue #118): with every voice held, by keys or by the pedal, a new note
// takes the oldest held note's voice; a released voice goes before a held one, and a stolen note's key-up does not end the new note. Then
// that taking a loud voice leaves no step in the output (Voice::join). The real glue is compiled in, on your own data.
//
//   test_steal <file.fmd5>            (tools/d50_host/test_sysex.ps1 -Test test_steal builds and runs it)
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
int32_t out[2 * 512];
void run(unsigned blocks = 1)
{
    for (unsigned i = 0; i < blocks; ++i) {
        memset(out, 0, sizeof out);
        d50_render(out, 96);
    }
}
void note(int n, int vel) { d50_note(n, vel); run(3); }   // (3 blocks: the Lower starts 128 samples later)
bool held(int tone, int n) { return patch->tone_voices_held(tone, n) == 1; }
bool gone(int tone, int n) { return patch->tone_voices_held(tone, n) == 0; }
void fresh(unsigned program)                      // the program, silent, no key down
{
    d50_program(program);
    run(2);
    d50_panic();
    run(4);
}
// the first factory program of the key mode whose voices (pool a tone) all go on sounding while held, or -1
int sustaining(d5::KeyMode mode, unsigned pool)
{
    for (unsigned p = 0; p < 64; ++p) {
        fresh(p);
        const d5::PatchSpec &s = spec_at(spec_done & 1U);
        if (patch->key_mode() != mode || s.solo || s.separate) continue;
        for (unsigned i = 0; i < pool; ++i) note(40 + static_cast<int>(i), 100);
        run(700);                                // (2 s)
        if (d50_voices_sounding() == (mode == d5::KeyMode::kWhole ? pool : 2 * pool)) return static_cast<int>(p);
    }
    return -1;
}

void steal(unsigned program, unsigned pool, unsigned tones)
{
    fresh(program);
    printf("%s, %u voices a tone\n", d50_program_name(program), pool);
    const int first = 40, last = first + static_cast<int>(pool) - 1, more = last + 1;
    for (int n = first; n <= last; ++n) note(n, 100);
    bool all = true, next = true, rest = true, off = true;
    for (unsigned t = 0; t < tones; ++t)
        for (int n = first; n <= last; ++n) all = all && held(static_cast<int>(t), n);
    check(all, "every voice held");
    note(more, 100);
    for (unsigned t = 0; t < tones; ++t) {
        next = next && held(static_cast<int>(t), more) && gone(static_cast<int>(t), first);
        for (int n = first + 1; n <= last; ++n) rest = rest && held(static_cast<int>(t), n);
    }
    check(next, "one more note: it sounds, the oldest gave way");
    check(rest, "the others go on");
    note(first, 0);
    for (unsigned t = 0; t < tones; ++t) off = off && held(static_cast<int>(t), more);
    check(off, "the stolen note's key-up leaves the new one");
    note(first + 4, 0);                           // a key up: its voice first, no held note gives way
    note(more + 1, 100);
    bool tail = true;
    for (unsigned t = 0; t < tones; ++t)
        tail = tail && held(static_cast<int>(t), more + 1) && held(static_cast<int>(t), first + 1);
    check(tail, "after a key-up the new note takes the released voice");
    note(more + 2, 100);
    bool second = true;
    for (unsigned t = 0; t < tones; ++t)
        second = second && held(static_cast<int>(t), more + 2) && gone(static_cast<int>(t), first + 1) && held(static_cast<int>(t), first + 2);
    check(second, "and the next one the second oldest's");
    for (int n = first; n <= more + 2; ++n) note(n, 0);
    check(patch->keys_down() == 0, "all keys up: no voice left held");
}

// Every tone of the bank on one voice: a second note takes it from a held one, at a few places in the waveform. The output's step there
// against the largest the sound itself makes; over it, the cut is a click (Voice::join; without it up to 15 times as large).
d5::Tone<8> tone;
void steps()
{
    constexpr int kAt = 8000, kBefore = 800, kAfter = 400, kPlaces = 6;
    static float y[kAt + kPlaces * 37 + kAfter];
    unsigned tones = 0, jumps = 0;
    float worst = 0.0f;
    for (unsigned p = 0; p < 64; ++p) {
        const d5::PatchSpec s = d5::patch_from_bytes(bank + p * D50_PATCH_BYTES, pcm);
        for (int t = 0; t < (s.key_mode == d5::KeyMode::kWhole ? 1 : 2); ++t) {
            float most = 0.0f;
            for (int place = 0; place < kPlaces; ++place) {
                const int at = kAt + place * 37, end = at + kAfter;
                new (&tone) d5::Tone<8>();
                tone.configure(t ? s.lower : s.upper, static_cast<float>(D50_RATE));
                tone.set_voice_limit(1);
                tone.note_on(52, 0.8f);
                for (int i = 0; i < end; ++i) {
                    if (i == at) tone.note_on(67, 0.8f);
                    float r;
                    tone.next_stereo(y[i], r);
                }
                float own = 0.0f, loud = 0.0f;
                const auto step = [](int i) { const float d = y[i] - y[i - 1]; return d < 0.0f ? -d : d; };
                for (int i = at - kBefore; i < end; ++i) {
                    if (i != at && step(i) > own) own = step(i);
                    if (i < at && y[i] > loud) loud = y[i];
                }
                if (loud > 0.003f && step(at) / own > most) most = step(at) / own;
            }
            ++tones;
            if (most > 1.0f) ++jumps;
            if (most > worst) worst = most;
        }
    }
    printf("    %u tones, %u jump where the voice is taken, at most %.2f times the sound's own largest step\n", tones, jumps, static_cast<double>(worst));
    check(jumps == 0, "a loud voice is taken without a click");
}
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: test_steal <file.fmd5>\n"); return 2; }
    FILE *fh = fopen(argv[1], "rb");
    if (!fh) { perror(argv[1]); return 2; }
    data_len = static_cast<uint32_t>(fread(data, 1, sizeof data, fh));
    fclose(fh);
    if (!d50_bind_flash()) { fprintf(stderr, "%s: not D-50 data\n", argv[1]); return 2; }
    run(4);

    const int whole = sustaining(d5::KeyMode::kWhole, 16), dual = sustaining(d5::KeyMode::kDual, 8);
    check(dual >= 0, "a sustaining dual program in the bank");
    if (whole >= 0) steal(static_cast<unsigned>(whole), 16, 1);
    else printf("  --   no sustaining whole program in the bank\n");
    if (dual >= 0) {
        const unsigned p = static_cast<unsigned>(dual);
        steal(p, 8, 2);

        printf("The hold pedal\n");
        fresh(p);
        d50_cc(64, 127);
        for (int n = 40; n < 48; ++n) { note(n, 100); note(n, 0); }
        note(60, 100);
        check(held(0, 60) && held(1, 60) && gone(0, 40) && gone(1, 40), "eight notes under the pedal: the ninth sounds, the oldest gave way");
        note(60, 0);
        d50_cc(64, 0);
        run(3);
        check(patch->keys_down() == 0, "pedal up: no voice left held");

        printf("The caps\n");
        d50_voices(4);
        fresh(p);
        for (int n = 40; n < 46; ++n) note(n, 100);
        check(patch->tone_keys_down(0) == 4 && patch->tone_keys_down(1) == 4 && held(0, 45) && gone(0, 41) && held(0, 42),
              "Voices 4: six keys, the newest four sound");
        d50_voices(16);
        fresh(p);
        for (int n = 40; n < 48; ++n) note(n, 100);
        const unsigned before = d50_voices_sounding();
        d50_guard(100);                          // a voice shed, the cap one lower
        run(20);
        const unsigned shed = d50_voices_sounding();
        note(60, 100);
        run(20);
        printf("    %u voices, %u after the CPU guard, %u after one more note\n", before, shed, d50_voices_sounding());
        check(shed < before && held(0, 60) && held(1, 60) && d50_voices_sounding() <= shed, "after the CPU guard the new note sounds, and no more voices than it left");
    }
    printf("The cut\n");
    steps();
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
