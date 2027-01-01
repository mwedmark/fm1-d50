/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The banks kept in the flash (issues #22, #112): fm1base/bankstore.h over a flash in RAM that erases and programs as the FM-1's does, and
 * whose power goes at any erase or write, that one half done.
 *   cc -O2 -Wall -o test_bankstore tools/d50_host/test_bankstore.c
 *   ./test_bankstore [-N] roms/out/d50_fm1base.fmd5 [BULK_DUMP.syx ..]      (your own data; the dumps for their reverb data)
 * -N: the power goes at every Nth erase or write only (with -fsanitize=address,undefined: slow).
 * Without files it uses made-up banks only. Exit code 1 when a check fails. */
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../d50/d50.h"
#include "../../d50/d50_inflate.c"
#define PLAT_XDATA1_LO 0xE5000u
#define PLAT_XDATA1_HI 0xFC000u

static uint8_t flash[PLAT_XDATA1_HI - PLAT_XDATA1_LO];
static long ops, cut_at = -1;                    /* erases and writes done; the one at which the power goes */
static long stride = 1;
static int fail_now;                             /* the flash refuses */
static jmp_buf power;
static const uint8_t *plat_data(uint32_t off) { return off >= PLAT_XDATA1_LO && off < PLAT_XDATA1_HI ? flash + (off - PLAT_XDATA1_LO) : 0; }
static int plat_data_erase(uint32_t off)
{
    const int cut = ops++ == cut_at;
    if (fail_now || (off & 0xFFFu) || !plat_data(off))
        return -1;
    memset(flash + (off - PLAT_XDATA1_LO), 0xFF, cut ? 0x700u : 0x1000u);
    if (cut)
        longjmp(power, 1);
    return 0;
}
static int plat_data_write(uint32_t off, const void *src, uint32_t n)
{
    const int cut = ops++ == cut_at;
    const uint8_t *s = src;
    uint32_t i;
    if (fail_now || !plat_data(off) || !plat_data(off + n - 1u))
        return -1;
    for (i = 0; i < (cut ? n / 2u : n); i++)
        flash[off - PLAT_XDATA1_LO + i] &= s[i];
    if (cut)
        longjmp(power, 1);
    return 0;
}
static uint32_t crc32_add(uint32_t c, const void *p, uint32_t n)
{
    static uint32_t t[256];
    const uint8_t *b = p;
    uint32_t i, k;
    if (!t[1])
        for (i = 0; i < 256u; i++) {
            uint32_t v = i;
            for (k = 0; k < 8u; k++)
                v = v >> 1 ^ (0xEDB88320u & (0u - (v & 1u)));
            t[i] = v;
        }
    while (n--)
        c = c >> 8 ^ t[(c ^ *b++) & 255u];
    return c;
}
#include "../../fm1base/bankstore.h"

static int fails;
static void check(int ok, const char *what)
{
    if (!ok)
        fails++;
    printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
}

typedef struct {
    uint8_t pat[BST_PATCHES], rev[D50_REVERB_BYTES];
    int have, reverb;                            /* have 0: the data file's */
} bank_t;
static bank_t src[16], held[BST_BANKS], was[BST_BANKS];
static uint32_t seed = 1;
static uint32_t rnd(void) { return seed = seed * 1664525u + 1013904223u, seed >> 8; }

static int save(uint32_t b, const bank_t *s)
{
    int r = BST_MORE;
    bst_start(b, s->pat, s->reverb ? s->rev : 0);
    while (bst.on)
        r = bst_step();
    if (r == BST_SAVED) {
        held[b] = *s;
        held[b].have = 1;
    }
    return r;
}
static int same(uint32_t b, const bank_t *s)     /* the bank reads back as s */
{
    static bank_t g;
    unsigned got;
    memset(&g, 0xA5, sizeof g);
    got = bst_reader(b, g.pat, g.rev);
    if (!s->have)
        return got == 0 && g.pat[0] == 0xA5 && g.pat[BST_PATCHES - 1u] == 0xA5 && g.rev[0] == 0xA5;   /* (nothing touched) */
    if (got != (s->reverb ? D50_INT_PATCHES | D50_INT_REVERB : D50_INT_PATCHES) || memcmp(g.pat, s->pat, sizeof g.pat))
        return 0;
    return s->reverb ? !memcmp(g.rev, s->rev, sizeof g.rev) : g.rev[0] == 0xA5;
}
static int all_same(void)
{
    uint32_t b;
    for (b = 0; b < BST_BANKS; b++)
        if (!same(b, &held[b]))
            return 0;
    return 1;
}
static int rule(void)                            /* bytes 0xF00 .. of every sector erased (plat.h: no update record there) */
{
    uint32_t s, k;
    for (s = 0; s < BST_SECTORS; s++)
        for (k = BST_SPAN; k < 0x1000u; k++)
            if (flash[s * 0x1000u + k] != 0xFF)
                return 0;
    return 1;
}
static uint32_t used(void)
{
    uint32_t u = bst_used(), n = 0;
    for (; u; u &= u - 1u)
        n++;
    return n;
}
static void blank(void)
{
    memset(flash, 0xFF, sizeof flash);
    memset(held, 0, sizeof held);
    bst_boot();
}
/* an older firmware's save of bank 0 (app.c before #112): the other copy of the two, nine sectors from the first or the tenth */
static void old_save(const bank_t *s)
{
    old_head_t h[2], n;
    const int a = old_head_at(0, &h[0]) && old_whole(0, &h[0]), b = old_head_at(1, &h[1]) && old_whole(1, &h[1]);
    const int now = a && b ? (int32_t)(h[1].seq - h[0].seq) > 0 : a ? 0 : b ? 1 : -1;
    const uint32_t to = now == 0 ? 1u : 0u, raw = s->reverb ? BST_RAW : BST_PATCHES;
    uint32_t i, c = 0xFFFFFFFFu;
    for (i = 0; i < OLD_SECTORS; i++)
        memset(flash + (to * OLD_SECTORS + i) * 0x1000u, 0xFF, 0x1000u);
    for (i = 0; i < raw; i++) {
        const uint8_t v = i < BST_PATCHES ? s->pat[i] : s->rev[i - BST_PATCHES];
        flash[old_addr(to, OLD_HEAD + i) - PLAT_XDATA1_LO] = v;
        c = crc32_add(c, &v, 1);
    }
    memset(&n, 0, sizeof n);
    n.magic = OLD_MAGIC;
    n.seq = now < 0 ? 1u : h[now].seq + 1u;
    n.bytes = OLD_HEAD + raw;
    n.crc = ~c;
    n.head_crc = ~crc32_add(0xFFFFFFFFu, &n, OLD_HEAD - 4u);
    memcpy(flash + to * OLD_SECTORS * 0x1000u, &n, sizeof n);
    held[0] = *s;
    held[0].have = 1;
}

/* What is done at a bank (a save of s, or a reset) with the power cut at each erase and write in turn: after the start every bank is as it was,
 * but b may be as it is after; then the same once more, whole. */
static void cuts(const char *what, uint32_t b, const bank_t *s)
{
    static uint8_t before[sizeof flash];
    static bank_t after;
    volatile long k;
    volatile int bad = 0, kept = 0, done = 0;
    char t[160];
    uint32_t i;
    memcpy(before, flash, sizeof flash);
    memcpy(was, held, sizeof held);
    memset(&after, 0, sizeof after);
    if (s) {
        after = *s;
        after.have = 1;
    }
    for (k = 0;; k += stride) {
        memcpy(flash, before, sizeof flash);
        memcpy(held, was, sizeof held);
        bst_boot();
        ops = 0;
        cut_at = k;
        if (!setjmp(power)) {
            if (s ? save(b, s) != BST_SAVED : !bst_reset(b))
                bad++;
            cut_at = -1;
            break;                               /* (past its last erase or write: whole) */
        }
        cut_at = -1;
        bst_boot();
        for (i = 0; i < BST_BANKS; i++)
            if (i != b && !same(i, &was[i]))
                bad++;
        if (same(b, &after))
            done++;
        else if (same(b, &was[b]))
            kept++;
        else
            bad++;
        memcpy(held, was, sizeof held);
        for (i = 1; i < 6u; i++)                 /* other banks saved after the cut: bank b still one or the other */
            if (i != b && was[i].have) {
                const int a = same(b, &after);
                bad += save(i, &src[(i + 1u) % 6u]) != BST_SAVED;
                bst_boot();
                bad += !same(b, a ? &after : &was[b]) || !same(i, &held[i]);
            }
        memcpy(held, was, sizeof held);
        if (s ? save(b, s) != BST_SAVED : !bst_reset(b))
            bad++;
        bst_boot();
        bad += !same(b, &after) || !rule();
    }
    if (!s)
        memset(&held[b], 0, sizeof held[b]);
    bst_boot();
    sprintf(t, "%s: the power cut at %ld places (the bank as before %d times, as after %d)", what, (long)kept + done, kept, done);
    check(!bad && all_same() && (kept > 0 || !s), t);   /* (a reset is one write: cut, the magic is half gone) */
}

static void made_up(bank_t *b, uint32_t kind)    /* 0 like patches (a few values a parameter), 1 noise, 2 zeros, 3 the greatest bytes */
{
    uint32_t i, k;
    memset(b, 0, sizeof *b);
    for (i = 0; i < BST_PATCHES; i++) {
        k = i % D50_PATCH_BYTES;
        b->pat[i] = (uint8_t)(kind == 0 ? (k * 37u % 101u + (rnd() % 6u ? 0u : rnd() % 20u)) & 127u : kind == 1 ? rnd() & 127u : kind == 2 ? 0u : 255u);
    }
    for (i = 0; i < D50_REVERB_BYTES; i++)
        b->rev[i] = (uint8_t)(kind == 0 ? (i & 1u ? rnd() % 4u : rnd() % 200u) : kind == 1 ? rnd() : kind == 2 ? 0u : 255u);
    b->reverb = 1;
    b->have = 1;
}
static uint8_t *load(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    uint8_t *b;
    if (!f) {
        printf("cannot read %s\n", p);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    rewind(f);
    b = malloc((size_t)*n);
    if (fread(b, 1, (size_t)*n, f) != (size_t)*n)
        exit(2);
    fclose(f);
    return b;
}
static uint32_t u32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

int main(int argc, char **argv)
{
    uint32_t i, k, yours = 0, dumps = 0;
    static bank_t rev_of[8], t;
    char line[200];
    setvbuf(stdout, 0, _IONBF, 0);
    for (i = 0; i < 6u; i++)
        made_up(&src[i], 0);
    for (k = 1; k < (uint32_t)argc; k++) {
        long n, a, e;
        uint8_t *d;
        if (argv[k][0] == '-') {
            stride = atol(argv[k] + 1) > 0 ? atol(argv[k] + 1) : 1;
            continue;
        }
        d = load(argv[k], &n);
        if (n > 524304 && !memcmp(d, "FMD5", 4) && d[4] == 3) {
            const uint8_t *p = d + D50_HEADER_BYTES + D50_PCM_BYTES;
            yours = u32(p) < 6u ? u32(p) : 6u;
            for (p += 4, i = 0; i < yours; i++) {
                if (u32(p) != BST_PATCHES || d50_inflate(src[i].pat, BST_PATCHES, p + 8, u32(p + 4)) != (int)BST_PATCHES)
                    exit(2);
                p += 8 + u32(p + 4);
            }
        } else if (dumps < 8u) {                 /* a bulk dump: its reverb data, 03 60 00 on, a nibble a byte */
            for (a = 0; a < n; a = e + 1) {
                for (e = a; e < n && d[e] != 0xF7; e++) {
                }
                if (e - a > 10 && d[a] == 0xF0 && d[a + 1] == 0x41 && d[a + 3] == 0x14)
                    for (i = 0; (long)i < e - a - 9; i++) {
                        const long at = ((long)d[a + 5] << 14 | d[a + 6] << 7 | d[a + 7]) + (long)i - (3L << 14 | 0x60L << 7);
                        if (at >= 0 && at < 2 * (long)D50_REVERB_BYTES)
                            rev_of[dumps].rev[at / 2] |= (uint8_t)((d[a + 8 + (long)i] & 15u) << (at & 1 ? 4 : 0));
                    }
            }
            dumps++;
        }
        free(d);
    }
    for (i = 0; dumps && i < 6u; i++)
        memcpy(src[i].rev, rev_of[i % dumps].rev, D50_REVERB_BYTES);
    made_up(&src[6], 1);
    made_up(&src[7], 2);
    made_up(&src[8], 3);
    printf("%u banks of yours, the reverb data of %u dumps\n", (unsigned)yours, (unsigned)dumps);

    printf("A bank packed and read back\n");
    for (i = 0; i < 9u; i++)
        for (k = 0; k < 2u; k++) {
            blank();
            t = src[i];
            t.reverb = (int)k;
            const int ok = save(0, &t) == BST_SAVED && (bst_boot(), all_same()) && rule();
            sprintf(line, "%s%s: %u bytes, %u sectors", i < 6u ? "a bank" : i == 6u ? "noise" : i == 7u ? "zeros" : "bytes of 255",
                    k ? " with reverb data" : "", (unsigned)bst.cur[0].bytes, (unsigned)bst.cur[0].sectors);
            check(ok, line);
        }

    printf("Six banks with reverb data\n");
    blank();
    check(all_same() && !bst_kept(0), "an empty flash: every bank the data file's");
    for (i = 0; i < 6u; i++) {
        const int ok = save(i, &src[i]) == BST_SAVED;
        sprintf(line, "bank %u saved, %u of %u sectors in use", (unsigned)i + 1u, (unsigned)used(), (unsigned)BST_SECTORS);
        check(ok, line);
    }
    bst_boot();
    check(all_same() && rule(), "after a start: all six as saved");
    for (k = 1; k < 60u; k++) {
        const uint32_t b = rnd() % 6u;
        if (save(b, &src[rnd() % 6u]) != BST_SAVED)
            break;
        bst_boot();
        if (!all_same() || !rule())
            break;
    }
    check(k == 60u, "59 more saves, any bank over any: each there after a start, the others untouched");
    cuts("bank 4 saved over", 3, &src[1]);
    cuts("bank 1 saved over", 0, &src[2]);
    cuts("bank 6 reset", 5, 0);
    cuts("bank 1 reset", 0, 0);
    check(save(5, &src[3]) == BST_SAVED && (bst_boot(), all_same()), "a bank saved again after its reset");

    printf("A flash that fails\n");
    fail_now = 1;
    check(save(2, &src[4]) == BST_FAILED, "a save: failed");
    fail_now = 0;
    bst_boot();
    check(all_same(), "every bank as before");
    {
        uint8_t *p = flash + (bst_addr(&bst.cur[2], 2000) - PLAT_XDATA1_LO);
        *p ^= 4;
        held[2].have = 0;
        check(same(2, &held[2]), "a byte of an image gone bad: that bank is the data file's");
        bst_boot();
        *p ^= 4;
    }

    printf("No room\n");
    blank();
    for (i = 0; i < 6u; i++)
        if (save(i, &src[6]) != BST_SAVED)
            break;
    check(i >= 2u && i < 6u && !bst.on, (sprintf(line, "banks of noise: %u fit, then a save says so", (unsigned)i), line));
    check((bst_boot(), all_same()) && rule(), "those that fit are there");
    check(bst_reset(0) && (held[0].have = 0, save(i, &src[0]) == BST_SAVED) && (bst_boot(), all_same()), "a bank reset makes room");
    blank();
    check(save(8, &src[0]) == BST_SAVED && save(BST_BANKS - 1u, &src[1]) == BST_SAVED && (bst_boot(), all_same()), "bank 9 (the librarian's most) and the last one there is");
    check(save(BST_BANKS, &src[2]) == BST_FULL && !bst.on && !bst_kept(BST_BANKS) && !bst_reset(BST_BANKS) && (bst_boot(), all_same()),
          "a bank past the last: no room, and nothing touched");

    printf("Bank 1 as a firmware before #112 kept it\n");
    blank();
    old_save(&src[3]);
    old_save(&src[0]);
    bst_boot();
    check(all_same() && bst_kept(0) && bst.old == 1, "read as it is");
    t = src[2];
    t.reverb = 0;
    old_save(&t);
    bst_boot();
    check(all_same() && bst.old == 0, "the newer of two copies, one without reverb data");
    cuts("its first save", 0, &src[1]);
    blank();
    old_save(&src[3]);
    old_save(&src[0]);
    bst_boot();
    cuts("another bank's first save, which packs bank 1", 4, &src[5]);
    check(bst.old < 0 && bst.cur[0].sectors, "bank 1 is packed now");
    for (i = 1; i < 6u; i++)
        if (save(i, &src[i]) != BST_SAVED)
            break;
    bst_boot();
    check(i == 6u && all_same(), "then all six fit");
    blank();
    old_save(&src[3]);
    old_save(&src[0]);
    bst_boot();
    cuts("its reset", 0, 0);
    blank();
    save(0, &src[1]);
    save(1, &src[2]);
    old_save(&src[4]);                           /* (takes sectors 0..8, as an older firmware that sees no copy of its own) */
    bst_boot();
    check(same(0, &held[0]) && bst.old == 0, "an older firmware saved bank 1 since: that is the newer");
    check(save(0, &src[5]) == BST_SAVED && (bst_boot(), same(0, &held[0])) && bst.old < 0, "and a save here is newer again");

    printf("%s\n", fails ? "FAILED" : "all passed");
    return fails ? 1 : 0;
}
