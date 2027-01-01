// SPDX-License-Identifier: GPL-3.0-or-later
// Checks that every sound ends (issue #117): a chord on each factory program, and on one program with each of the 32 reverb types, must fall
// to exact silence once its voices are over. With the reverb's 16-bit delay lines rounded, its combs held a faint tone at about -74 dBFS for
// ever, on 59 of the 64 programs, and the reverb never went idle (Reverb::process). The real glue is compiled in, on your own data.
//
//   test_tail <file.fmd5>            (tools/d50_host/test_sysex.ps1 -Test test_tail builds and runs it)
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
constexpr unsigned kBlock32 = 96, kSecond = D50_RATE / kBlock32;
int32_t out[2 * kBlock32];
int32_t run(unsigned blocks = 1)                  // the largest sample of them
{
    int32_t most = 0;
    for (unsigned i = 0; i < blocks; ++i) {
        memset(out, 0, sizeof out);
        d50_render(out, kBlock32);
        for (const int32_t v : out) {
            const int32_t a = v < 0 ? -v : v;
            if (a > most) most = a;
        }
    }
    return most;
}
// a chord for half a second, its voices over; then the seconds until half a second is exactly silent, or -1 after limit seconds
int silent_after(int limit)
{
    for (int n = 48; n <= 64; n += 8) d50_note(static_cast<unsigned>(n), 110);
    run(kSecond / 2);
    for (int n = 48; n <= 64; n += 8) d50_note(static_cast<unsigned>(n), 0);
    for (unsigned i = 0; i < 40 * kSecond && (run(), d50_voices_sounding()); ++i) {}
    for (int s = 0; s < limit; ++s) {
        run(kSecond / 2);
        if (run(kSecond / 2) == 0) return s + 1;
    }
    return -1;
}
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: test_tail <file.fmd5>\n"); return 2; }
    FILE *fh = fopen(argv[1], "rb");
    if (!fh) { perror(argv[1]); return 2; }
    data_len = static_cast<uint32_t>(fread(data, 1, sizeof data, fh));
    fclose(fh);
    if (!d50_bind_flash()) { fprintf(stderr, "%s: not D-50 data\n", argv[1]); return 2; }
    run(4);

    unsigned stuck = 0;
    int longest = 0;
    for (unsigned p = 0; p < 64; ++p) {
        d50_program(p);
        run(2);
        const int s = silent_after(30);
        if (s < 0) { ++stuck; printf("    %s does not end\n", d50_program_name(p)); }
        if (s > longest) longest = s;
    }
    printf("    the longest tail after the voices: %d s\n", longest);
    check(stuck == 0, "every factory program ends in silence");

    stuck = 0;
    longest = 0;
    d50_program(0);
    run(2);
    for (int t = 0; t < 32; ++t) {
        patch->set_reverb_type(t);
        patch->set_reverb_balance(1.0f);
        const int s = silent_after(60);
        if (s < 0) { ++stuck; printf("    reverb type %d does not end\n", t + 1); }
        if (s > longest) longest = s;
    }
    printf("    the longest tail after the voices: %d s\n", longest);
    check(stuck == 0, "every reverb type ends in silence");

    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
