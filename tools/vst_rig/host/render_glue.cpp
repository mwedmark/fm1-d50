// render_glue <data.fmd5> <name-substring|program#> <note> <seconds> <out.wav> [mixed 0/1] [tone: 0 both,1 upper only,2 lower only]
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
int main(int argc, char **argv)
{
    FILE *fh = fopen(argv[1], "rb"); data_len = fread(data, 1, sizeof data, fh); fclose(fh);
    if (!d50_bind_flash()) { fprintf(stderr, "bind fail\n"); return 2; }
    unsigned p = 0; bool found = false;
    if (argv[2][0] >= '0' && argv[2][0] <= '9') { p = atoi(argv[2]); found = true; d50_program(p); for (int i=0;i<4;i++) d50_render(out,96);} 
    else for (; p < d50_programs(); ++p) {
        d50_program(p); memset(out,0,sizeof out); d50_render(out, 96);
        if (strstr(d50_program_name(p), argv[2])) { found = true; break; }
    }
    if (!found) { fprintf(stderr, "not found\n"); return 2; }
    fprintf(stderr, "program %u '%s' of %u\n", p, d50_program_name(p), d50_programs());
    if (argc > 6) d50_output_mixed(atoi(argv[6]));
    if (getenv("MASK")) { int mu, ml; sscanf(getenv("MASK"), "%d,%d", &mu, &ml); d5::PatchSpec &sp = const_cast<d5::PatchSpec &>(spec_at(spec_done & 1U)); sp.upper.voice.partials_on = mu; sp.lower.voice.partials_on = ml; patch->configure(sp, (float)D50_RATE); }
    if (getenv("PSCALE") || getenv("RSHIFT") || getenv("CDEPTH") || getenv("CRATE")) { d5::PatchSpec &sp = const_cast<d5::PatchSpec &>(spec_at(spec_done & 1U)); float k = getenv("PSCALE") ? atof(getenv("PSCALE")) : 1.0f; float rs = getenv("RSHIFT") ? atof(getenv("RSHIFT")) : 0.0f;
        d5::ToneSpec *ts[2] = {&sp.upper, &sp.lower}; for (d5::ToneSpec *t : ts) { t->voice.pitch_lfo[0].depth *= k; t->voice.pitch_lfo[1].depth *= k; for (int i = 0; i < 3; ++i) t->voice.lfo[i].rate += rs; if (getenv("CDEPTH")) t->chorus.depth *= atof(getenv("CDEPTH")); if (getenv("CRATE")) t->chorus.rate += atof(getenv("CRATE")); } patch->configure(sp, (float)D50_RATE); }
    d50_pressure(0);
    for (int i=0;i<4;i++){ memset(out,0,sizeof out); d50_render(out,96);} 
    char *nl = argv[3]; const float secs = atof(argv[4]);
    for (char *t = strtok(nl, ","); t; t = strtok(nullptr, ",")) d50_note(atoi(t), 100);
    FILE *w = fopen(argv[5], "wb"); uint8_t h[44] = {0}; fwrite(h, 1, 44, w);
    const unsigned total = (unsigned)(secs * D50_RATE); unsigned frames = 0;
    while (frames < total) {
        memset(out, 0, sizeof out); d50_render(out, 96);
        for (int i = 0; i < 192; ++i) { int v = out[i] >> 8; int16_t s = v > 32767 ? 32767 : v < -32768 ? -32768 : v; fwrite(&s, 2, 1, w); }
        frames += 96;
    }
    uint32_t dl = frames * 4, sr = D50_RATE;
    auto u32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; ++i) h[at + i] = (uint8_t)(v >> (8 * i)); };
    memcpy(h, "RIFF", 4); u32(4, 36 + dl); memcpy(h + 8, "WAVEfmt ", 8); u32(16, 16); h[20] = 1; h[22] = 2; u32(24, sr); u32(28, sr * 4); h[32] = 4; h[34] = 16;
    memcpy(h + 36, "data", 4); u32(40, dl); fseek(w, 0, SEEK_SET); fwrite(h, 1, 44, w); fclose(w);
    return 0;
}
