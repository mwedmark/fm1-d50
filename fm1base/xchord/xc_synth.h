/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1-xchord's preview sound, left out of the D-50 build: the D-50 engine plays xchord's notes (app.c, the XCHORD
 * mode), so this header keeps only the names xc_app.c uses, as no-ops. Replaces FM1-xchord's core/xc_synth.h here. */
#ifndef XC_SYNTH_H
#define XC_SYNTH_H
#include <stdint.h>

typedef struct {
    uint8_t unused;
} xc_synth_t;

static inline void xc_syn_init(xc_synth_t *s) { (void)s; }
static inline void xc_syn_post(xc_synth_t *s, uint32_t st, uint32_t d1, uint32_t d2) { (void)s; (void)st; (void)d1; (void)d2; }
static inline void xc_syn_sound(xc_synth_t *s, uint32_t sound) { (void)s; (void)sound; }
static inline void xc_syn_render(xc_synth_t *s, int32_t *out, uint32_t n) { (void)s; (void)out; (void)n; }
static inline uint32_t xc_syn_active(const xc_synth_t *s) { (void)s; return 0; }

#endif
