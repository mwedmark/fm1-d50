// render <data.fmd5> <patch.bin 448 bytes> <note> <vel> <secs> <hold> <out.wav>
// Host render of the D-50 engine (B offline): the patch goes in as DT1 to the temporary area, as abrig.py sends it to the FM-1.
// Output MIXED (the FM-1 default). WAV at D50_RATE (32 kHz), 16-bit stereo.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FM1_D50_PROF 0
namespace { uint8_t data[2000000]; uint32_t data_len; }
extern "C" {
const uint8_t *app_d50_data(uint32_t *len) { if (len) *len = data_len; return data_len ? data : nullptr; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_run(void (*)(uint32_t), uint32_t) { return -1; }
int plat_cpu2_wait(void) { return 0; }
uint32_t plat_ticks24(void) { return 0; }
}
extern "C" {
#include "d50_inflate.c"
}
#include "d50.cpp"
static int32_t out[2 * 96];
static void blk() { memset(out, 0, sizeof out); d50_render(out, 96); }
int main(int argc, char **argv)
{
    if (argc < 8) { fprintf(stderr, "usage\n"); return 2; }
    FILE *fh = fopen(argv[1], "rb"); data_len = fread(data, 1, sizeof data, fh); fclose(fh);
    if (!d50_bind_flash()) { fprintf(stderr, "bind fail\n"); return 2; }
    uint8_t patch[448]; fh = fopen(argv[2], "rb"); if (fread(patch, 1, 448, fh) != 448) return 2; fclose(fh);
#ifdef RVT_TUNE
    if (const char* e = getenv("RVT")) {   // "t:wet,fb_ov,early,damp,onset_ms,size" (t 1-based)
        int t; float v[6];
        if (sscanf(e, "%d:%f,%f,%f,%f,%f,%f", &t, v, v + 1, v + 2, v + 3, v + 4, v + 5) == 7 && t >= 1 && t <= 32) {
            auto& r = d5::kReverbTypes[t - 1];
            r.wet = v[0]; r.fb_ov = v[1]; r.early = v[2]; r.damp = v[3]; r.onset_ms = v[4]; r.size = v[5];
        }
    }
#endif
    d50_program(0); for (int i = 0; i < 4; ++i) blk();
    for (unsigned o = 0; o < 448; o += 64) {
        uint8_t m[80]; unsigned n = 0; m[n++] = 0x41; m[n++] = 0; m[n++] = 0x14; m[n++] = 0x12;
        uint8_t a[3] = {(uint8_t)(o >> 14 & 127), (uint8_t)(o >> 7 & 127), (uint8_t)(o & 127)};
        unsigned s = a[0] + a[1] + a[2];
        for (int i = 0; i < 3; ++i) m[n++] = a[i];
        for (unsigned k = 0; k < 64 && o + k < 448; ++k) { m[n++] = patch[o + k]; s += patch[o + k]; }
        m[n++] = (128 - (s & 127)) & 127;
        d50_sysex(m, n);
    }
    for (int i = 0; i < 20; ++i) { d50_edit_poll(); blk(); }
    if (getenv("SEPARATE")) d50_output_mixed(0);
    d50_pressure(0);
    for (int i = 0; i < 4; ++i) blk();
    const unsigned note = atoi(argv[3]), vel = atoi(argv[4]);
    const float secs = atof(argv[5]), hold = atof(argv[6]);
    d50_note(note, vel);
    FILE *w = fopen(argv[7], "wb"); uint8_t h[44] = {0}; fwrite(h, 1, 44, w);
    const unsigned total = (unsigned)(secs * D50_RATE), off = (unsigned)(hold * D50_RATE); unsigned frames = 0; bool on = true;
    while (frames < total) {
        if (on && frames >= off) { d50_note(note, 0); on = false; }
        blk();
        for (int i = 0; i < 192; ++i) { int v = out[i] >> 8; int16_t s = v > 32767 ? 32767 : v < -32768 ? -32768 : v; fwrite(&s, 2, 1, w); }
        frames += 96;
    }
    uint32_t dl = frames * 4, sr = D50_RATE;
    auto u32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; ++i) h[at + i] = (uint8_t)(v >> (8 * i)); };
    memcpy(h, "RIFF", 4); u32(4, 36 + dl); memcpy(h + 8, "WAVEfmt ", 8); u32(16, 16); h[20] = 1; h[22] = 2; u32(24, sr); u32(28, sr * 4); h[32] = 4; h[34] = 16;
    memcpy(h + 36, "data", 4); u32(40, dl); fseek(w, 0, SEEK_SET); fwrite(h, 1, 44, w); fclose(w);
    return 0;
}
