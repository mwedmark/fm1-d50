/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The banks kept in the flash (issues #22, #112): what SysEx and WRITE put into a bank, its 64 patches and the reverb data of a dump, for
 * every bank. app.c includes it after crc32_add; tools/d50_host/test_bankstore.c runs it over a flash in RAM. Main loop only.
 *
 * The room is PLAT_XDATA1, 23 sectors that an update and new D-50 data leave alone, of which 0xF00 bytes each may be used (bytes
 * 0xF00..0xF07 of a sector there stay erased, plat.h): 88 KB, where six banks are 190 KB. So a bank is packed (below), to about 10 KB: three
 * sectors. A save writes a new image into sectors no bank uses, one a step (an erase stops the sound a moment), reads it back against
 * the RAM, and writes its head last. The image before is whole until then, so a save cut short (the power, a new edit) loses nothing, and
 * the next save takes its sectors. The start reads the heads and takes each bank's newest whole image; a bank without one is the data file's.
 *
 * A bank that packs badly takes more sectors, and one may not fit (BST_FULL): then the image before stays.
 *
 * Before #112 only bank 0 was kept, unpacked, in two copies of nine sectors (magic D50I). Such a copy is read as bank 0 until the first save
 * of any bank, which packs it first. An older firmware knows only those: it finds its own copy, or none, and one it writes later is newer
 * than bank 0's image here (bst_head_t over). */
#pragma once

#define BST_SECTORS ((PLAT_XDATA1_HI - PLAT_XDATA1_LO) / 0x1000u)
#define BST_SPAN 0xF00u                          /* a sector's bytes in use */
#define BST_BANKS 16u                            /* (the data file's: six with d50_pack.js's usual six, nine with tools/bank_picker) */
#define BST_IMAGE_MAX 12u                        /* an image's sectors at most: more than any bank takes, also one of noise */
#define BST_PATCHES (D50_BANK_PATCHES * D50_PATCH_BYTES)
#define BST_RAW (BST_PATCHES + D50_REVERB_BYTES)
#define BST_MAGIC 0x42303544u                    /* "D50B" */
#define BST_CODEC 1u
typedef struct {
    uint32_t magic;                              /* 0: a bank set back to the data file's (cleared in place) */
    uint32_t seq;                                /* the newer of a bank's images has the greater (as a wrapping count) */
    uint32_t bytes, crc;                         /* the packed stream after the head, and its CRC-32 */
    uint32_t over;                               /* bank 0: the head_crc of the old copy (D50I) this image took over from; 0 none */
    uint8_t bank, reverb, sectors, codec;        /* reverb: 1 with the reverb data */
    uint8_t sec[BST_IMAGE_MAX];                  /* the image's sectors in order, the head's first */
    uint32_t head_crc;                           /* CRC-32 of what is before it */
} bst_head_t;
#define BST_HEAD ((uint32_t)sizeof(bst_head_t))
_Static_assert(sizeof(bst_head_t) == 40u, "no padding");
_Static_assert(BST_SECTORS <= 32u, "a bit a sector");

/* the copies of bank 0 before #112 */
#define OLD_MAGIC 0x49303544u                    /* "D50I" */
#define OLD_SECTORS 9u
#define OLD_HEAD 32u
typedef struct {
    uint32_t magic, seq, bytes, crc, rsv[3], head_crc;
} old_head_t;
_Static_assert(sizeof(old_head_t) == OLD_HEAD, "the old head");

enum { BST_MORE = 0, BST_SAVED = 1, BST_FAILED = -1, BST_FULL = -3 };

/* The packing: an adaptive binary range coder, the values of one parameter after each other (over the 64 patches, and the four partials or
 * the two tones with it), each coded bit by bit with the chance that what came before gives it: from the parameter's own values so far, and
 * from those that came with the same value of the parameter next to it. It learns a parameter from nothing, so an image needs no table, and
 * neither the data file nor the other banks. Whole numbers only: an image must read the same with every build. */
#define BST_NEAR 2048u
typedef struct {
    uint16_t p;                                  /* the chance of a 1, 16 bits */
    uint8_t n;                                   /* how often seen, up to 30: the first times move it most */
} bst_chance_t;
typedef struct {
    bst_chance_t own[2][256];                    /* by the value's bits before this one */
    bst_chance_t near[BST_NEAR];                 /* and by the value next to it (places shared, by a hash) */
    uint32_t lo, hi, x;                          /* the coder's range; x: the decoder's place in it */
} bst_model_t;

static struct {
    bst_head_t cur[BST_BANKS];                   /* each bank's image; sectors 0: none */
    uint32_t seq;                                /* the greatest seen */
    int8_t old;                                  /* bank 0 is an old copy: 0 (A), 1 (B); -1 no */
    uint32_t old_crc;                            /* the newest old copy's head_crc (bank 0 or not), 0 none */
    /* a save under way */
    uint8_t on, conv;                            /* conv: bank 0's old copy is packed first, then the bank asked for */
    uint8_t bank;                                /* the bank asked for */
    const uint8_t *pat, *rev;                    /* its bytes */
    bst_head_t h;                                /* the image being written */
    uint32_t at, out;                            /* the next raw byte to pack; the bytes in buf */
    uint8_t ended;                               /* the stream's last byte is in buf */
    bst_model_t m;
    uint8_t buf[BST_SPAN + 64u];                 /* a sector, and what the value that filled it went over by */
} bst;                                           /* (bst_boot before all else) */

static uint32_t bst_addr(const bst_head_t *h, uint32_t at)   /* where a byte of an image is, the head's from 0 */
{
    return PLAT_XDATA1_LO + h->sec[at / BST_SPAN] * 0x1000u + at % BST_SPAN;
}
static uint32_t old_addr(uint32_t copy, uint32_t at)
{
    return PLAT_XDATA1_LO + (copy * OLD_SECTORS + at / BST_SPAN) * 0x1000u + at % BST_SPAN;
}
/* src into the flash, through a buffer on the stack (plat_data_write: the source in RAM) */
static int bst_write(uint32_t off, const uint8_t *src, uint32_t n)
{
    uint8_t b[256];
    while (n) {
        const uint32_t run = n < sizeof b ? n : (uint32_t)sizeof b;
        memcpy(b, src, run);
        if (plat_data_write(off, b, run) != 0)
            return 0;
        off += run;
        src += run;
        n -= run;
    }
    return 1;
}

/* ---- the packing ---- */
static void bst_learn(bst_chance_t *c, uint32_t n)   /* n chances that know nothing */
{
    while (n--) {
        c->p = 0x8000u;
        c++->n = 0;
    }
}
/* The raw byte that comes i'th: a partial's 64 parameters over the four partials, a tone common's over the two, the patch block's, each
 * over the 64 patches; then the reverb data as they are. fresh: another parameter begins. */
static uint32_t bst_order(uint32_t i, int *fresh)
{
    static const uint16_t partial[4] = {0, 64, 192, 256}, common[2] = {128, 320};
    *fresh = 0;
    if (i < 64u * 256u) {
        *fresh = !(i & 255u);
        return (i & 63u) * D50_PATCH_BYTES + partial[i >> 6 & 3u] + (i >> 8);
    }
    i -= 64u * 256u;
    if (i < 64u * 128u) {
        *fresh = !(i & 127u);
        return (i & 63u) * D50_PATCH_BYTES + common[i >> 6 & 1u] + (i >> 7);
    }
    i -= 64u * 128u;
    if (i < 64u * 64u) {
        *fresh = !(i & 63u);
        return (i & 63u) * D50_PATCH_BYTES + 384u + (i >> 6);
    }
    return BST_PATCHES + i - 64u * 64u;
}
_Static_assert(D50_PATCH_BYTES == 448u && D50_BANK_PATCHES == 64u, "bst_order's");
static void bst_model_start(bst_model_t *m)
{
    bst_learn(m->own[0], 512u);
    bst_learn(m->near, BST_NEAR);
    m->lo = 0;
    m->hi = 0xFFFFFFFFu;
    m->x = 0;
}
static void bst_seen(bst_chance_t *c, uint32_t bit)
{
    static const uint16_t rate[31] = {2731, 1638, 1170, 910, 745, 630, 546, 482, 431, 390, 356, 328, 303, 282, 264, 248,
                                      234, 221, 210, 200, 191, 182, 174, 167, 161, 155, 149, 144, 139, 134, 130};   /* 4096 / (n + 1.5) */
    const int32_t p = c->p + ((bit ? 65535 : 0) - c->p) * (int32_t)rate[c->n] / 4096;
    c->p = (uint16_t)(p < 24 ? 24 : p > 65511 ? 65511 : p);
    if (c->n < 30u)
        c->n++;
}
/* One bit: packed (bit 0 or 1), or unpacked (bit -1); returns it. c: own's half; node: the value's bits before it, from 1; near: the value
 * next to it */
static uint32_t bst_bit(bst_model_t *m, uint32_t c, uint32_t node, uint32_t near, int32_t bit)
{
    static const uint16_t trust[31] = {0, 2048, 2731, 3072, 3277, 3413, 3511, 3584, 3641, 3686, 3724, 3755, 3781, 3803, 3823, 3840,
                                       3855, 3868, 3880, 3891, 3901, 3910, 3918, 3925, 3932, 3938, 3944, 3950, 3955, 3959, 3964};   /* 4096 n / (n + 1) */
    bst_chance_t *own = &m->own[c][node], *by = &m->near[(near * 0x9E5u + c * 0x3B1u + node) % BST_NEAR];
    const uint32_t p = (uint32_t)(own->p + ((int32_t)by->p - own->p) * (int32_t)trust[by->n] / 4096);   /* (24 .. 65511, as both are) */
    const uint32_t r = m->hi - m->lo, mid = m->lo + (r >> 16) * p + ((r & 0xFFFFu) * p >> 16);   /* lo .. mid: a 1; lo <= mid < hi */
    const uint32_t b = bit < 0 ? m->x <= mid : (uint32_t)bit;
    if (b)
        m->hi = mid;
    else
        m->lo = mid + 1u;
    bst_seen(own, b);
    bst_seen(by, b);
    return b;
}
static uint32_t bst_put(bst_model_t *m, uint32_t c, uint32_t near, uint32_t v, uint8_t *out)   /* a value packed; returns the bytes out */
{
    uint32_t node = 1, k, n = 0;
    for (k = 8; k-- > 0;) {
        node = node * 2u + bst_bit(m, c, node, near, (int32_t)(v >> k & 1u));
        while (!((m->lo ^ m->hi) >> 24)) {
            out[n++] = (uint8_t)(m->hi >> 24);
            m->lo <<= 8;
            m->hi = m->hi << 8 | 255u;
        }
    }
    return n;
}
typedef struct {
    const bst_head_t *h;
    uint32_t at, end;
} bst_in_t;
static uint32_t bst_get(bst_in_t *in)            /* the packed stream's next byte; 0 past its end */
{
    const uint8_t *p = in->at < in->end ? plat_data(bst_addr(in->h, in->at)) : 0;
    in->at++;
    return p ? *p : 0u;
}
static uint32_t bst_take(bst_model_t *m, uint32_t c, uint32_t near, bst_in_t *in)   /* a value unpacked */
{
    uint32_t node = 1, k;
    for (k = 8; k-- > 0;) {
        node = node * 2u + bst_bit(m, c, node, near, -1);
        while (!((m->lo ^ m->hi) >> 24)) {
            m->lo <<= 8;
            m->hi = m->hi << 8 | 255u;
            m->x = m->x << 8 | bst_get(in);
        }
    }
    return node & 255u;
}
/* own's half for raw byte i, made ready: 0 a patch's (node 1, the top bit, is not learnt anew with each parameter: no patch byte is above
 * 127); the reverb data's 0 and 1 in turn */
static uint32_t bst_context(bst_model_t *m, uint32_t i, int fresh)
{
    if (fresh || i == BST_PATCHES) {
        bst_learn(&m->own[0][i == BST_PATCHES ? 0u : 2u], i == BST_PATCHES ? 512u : 254u);
        bst_learn(m->near, BST_NEAR);
    }
    return i < BST_PATCHES ? 0u : i & 1u;
}
/* where the value next to raw byte at is, which came before it: the parameter before it in its block of 64, the reverb data's byte before it;
 * BST_RAW none */
static uint32_t bst_next_to(uint32_t at) { return at == BST_PATCHES || (at < BST_PATCHES && at % 64u == 0u) ? BST_RAW : at - 1u; }

/* ---- the images ---- */
static uint32_t bst_raw_bytes(const bst_head_t *h) { return h->reverb ? BST_RAW : BST_PATCHES; }
static uint32_t bst_head_crc(const bst_head_t *h) { return ~crc32_add(0xFFFFFFFFu, h, BST_HEAD - 4u); }
static int bst_head_at(uint32_t s, bst_head_t *h)   /* sector s begins an image: its head */
{
    const uint8_t *p = plat_data(PLAT_XDATA1_LO + s * 0x1000u);
    uint32_t k, seen = 0;
    if (!p)
        return 0;
    memcpy(h, p, BST_HEAD);
    if (h->magic != BST_MAGIC || h->head_crc != bst_head_crc(h) || h->codec != BST_CODEC || h->bank >= BST_BANKS || h->reverb > 1u ||
        !h->sectors || h->sectors > BST_IMAGE_MAX || h->sec[0] != s || h->bytes > h->sectors * BST_SPAN - BST_HEAD)
        return 0;
    for (k = 0; k < h->sectors; k++) {
        if (h->sec[k] >= BST_SECTORS || (seen >> h->sec[k] & 1u))
            return 0;
        seen |= 1u << h->sec[k];
    }
    return 1;
}
static int bst_whole(const bst_head_t *h)        /* the packed stream is as it was written */
{
    uint32_t c = 0xFFFFFFFFu, at = BST_HEAD, n = h->bytes;
    while (n) {
        uint32_t run = BST_SPAN - at % BST_SPAN;
        const uint8_t *p = plat_data(bst_addr(h, at));
        if (!p)
            return 0;
        if (run > n)
            run = n;
        c = crc32_add(c, p, run);
        at += run;
        n -= run;
    }
    return ~c == h->crc;
}
static int old_head_at(uint32_t copy, old_head_t *h)
{
    const uint8_t *p = plat_data(old_addr(copy, 0));
    if (!p)
        return 0;
    memcpy(h, p, OLD_HEAD);
    return h->magic == OLD_MAGIC && h->head_crc == ~crc32_add(0xFFFFFFFFu, h, OLD_HEAD - 4u) &&
           (h->bytes == OLD_HEAD + BST_RAW || h->bytes == OLD_HEAD + BST_PATCHES);
}
static int old_whole(uint32_t copy, const old_head_t *h)
{
    uint32_t c = 0xFFFFFFFFu, at = OLD_HEAD;
    while (at < h->bytes) {
        uint32_t run = BST_SPAN - at % BST_SPAN;
        if (run > h->bytes - at)
            run = h->bytes - at;
        c = crc32_add(c, plat_data(old_addr(copy, at)), run);
        at += run;
    }
    return ~c == h->crc;
}
static void bst_boot(void)                       /* at the start: each bank's newest whole image */
{
    uint32_t s, k, seq = 0;
    int first = 1, old = -1;
    bst_head_t h;
    old_head_t o;
    memset(bst.cur, 0, sizeof bst.cur);
    bst.seq = 0;
    bst.on = 0;
    bst.old = -1;
    bst.old_crc = 0;
    for (s = 0; s < BST_SECTORS; s++) {
        if (!bst_head_at(s, &h))
            continue;
        if (first || (int32_t)(h.seq - bst.seq) > 0)
            bst.seq = h.seq;                     /* (also of one not whole: the next is newer than all) */
        first = 0;
        if ((!bst.cur[h.bank].sectors || (int32_t)(h.seq - bst.cur[h.bank].seq) > 0) && bst_whole(&h))
            bst.cur[h.bank] = h;
    }
    for (k = 0; k < 2u; k++)
        if (old_head_at(k, &o) && old_whole(k, &o) && (old < 0 || (int32_t)(o.seq - seq) > 0)) {
            old = (int)k;
            seq = o.seq;
            bst.old_crc = o.head_crc;
        }
    /* an old copy that bank 0's image did not take over from was written since, by an older firmware: it is the newer */
    if (old >= 0 && !(bst.cur[0].sectors && bst.cur[0].over == bst.old_crc)) {
        bst.old = (int8_t)old;
        bst.cur[0].sectors = 0;
    }
}
static int bst_kept(uint32_t bank)               /* the bank is not the data file's */
{
    return bank < BST_BANKS && (bst.cur[bank].sectors || (!bank && bst.old >= 0));
}
static uint32_t bst_used(void)                   /* the sectors not free, a bit each: every bank's image, the old copy, what is being written */
{
    uint32_t u = bst.old >= 0 ? ((1u << OLD_SECTORS) - 1u) << ((uint32_t)bst.old * OLD_SECTORS) : 0u, b, k;
    for (b = 0; b < BST_BANKS; b++)
        for (k = 0; k < bst.cur[b].sectors; k++)
            u |= 1u << bst.cur[b].sec[k];
    for (k = 0; bst.on && k < bst.h.sectors; k++)
        u |= 1u << bst.h.sec[k];
    return u;
}
static uint8_t old_byte(uint32_t i)              /* raw byte i of bank 0's old copy */
{
    const uint8_t *p = plat_data(old_addr((uint32_t)bst.old, OLD_HEAD + i));
    return p ? *p : 0u;
}
/* An image unpacked: into pat and rev, or (pat 0) against the bytes it was packed from. 0: not the same */
static uint8_t bst_source(uint32_t i) { return bst.conv ? old_byte(i) : i < BST_PATCHES ? bst.pat[i] : bst.rev[i - BST_PATCHES]; }
static int bst_unpack(const bst_head_t *h, uint8_t *pat, uint8_t *rev)
{
    bst_in_t in = {h, BST_HEAD, BST_HEAD + h->bytes};
    const uint32_t n = bst_raw_bytes(h);
    uint32_t i;
    bst_model_start(&bst.m);
    for (i = 0; i < 4u; i++)
        bst.m.x = bst.m.x << 8 | bst_get(&in);
    for (i = 0; i < n; i++) {
        int fresh;
        const uint32_t to = bst_order(i, &fresh), by = bst_next_to(to), c = bst_context(&bst.m, i, fresh);
        const uint32_t near = by == BST_RAW ? 0u : !pat ? bst_source(by) : by < BST_PATCHES ? pat[by] : rev[by - BST_PATCHES];
        const uint32_t v = bst_take(&bst.m, c, near, &in);
        if (!pat) {
            if (v != bst_source(to))
                return 0;
        } else if (to < BST_PATCHES) {
            pat[to] = (uint8_t)v;
        } else {
            rev[to - BST_PATCHES] = (uint8_t)v;
        }
    }
    return 1;
}
/* d50.h d50_internal_from: a bank from its image; 0, and nothing touched, when it has none (the data file's) */
static unsigned bst_reader(unsigned bank, uint8_t *patches, uint8_t *reverb)
{
    if (bank >= BST_BANKS || bst.on)             /* (a save under way has the model: app.c ends it before a bank is left) */
        return 0;
    if (!bank && bst.old >= 0) {
        old_head_t o;
        uint32_t i;
        if (!old_head_at((uint32_t)bst.old, &o))
            return 0;
        for (i = 0; i < o.bytes - OLD_HEAD; i++)
            *(i < BST_PATCHES ? &patches[i] : &reverb[i - BST_PATCHES]) = old_byte(i);
        return o.bytes == OLD_HEAD + BST_RAW ? D50_INT_PATCHES | D50_INT_REVERB : D50_INT_PATCHES;
    }
    if (!bst.cur[bank].sectors || !bst_whole(&bst.cur[bank]) || !bst_unpack(&bst.cur[bank], patches, reverb))
        return 0;
    return bst.cur[bank].reverb ? D50_INT_PATCHES | D50_INT_REVERB : D50_INT_PATCHES;
}

/* ---- a save ---- */
static void bst_image_start(void)
{
    old_head_t o;
    memset(&bst.h, 0, sizeof bst.h);
    bst.h.magic = BST_MAGIC;
    bst.h.codec = BST_CODEC;
    bst.h.bank = bst.conv ? 0u : bst.bank;
    bst.h.reverb = (uint8_t)(bst.conv ? old_head_at((uint32_t)bst.old, &o) && o.bytes == OLD_HEAD + BST_RAW : bst.rev != 0);
    bst.h.over = bst.h.bank ? 0u : bst.old_crc;
    bst.h.crc = 0xFFFFFFFFu;
    bst_model_start(&bst.m);
    bst.at = 0;
    bst.out = BST_HEAD;                          /* (the head's place: written last) */
    bst.ended = 0;
}
/* A save of a bank from RAM (pat; rev its reverb data, or 0) begins: bst_step until it returns something else than BST_MORE. The bytes must
 * stay as they are meanwhile; bst_stop when they did not. */
static void bst_start(uint32_t bank, const uint8_t *pat, const uint8_t *rev)
{
    bst.bank = (uint8_t)bank;
    bst.pat = pat;
    bst.rev = rev;
    bst.conv = (uint8_t)(bank != 0u && bst.old >= 0);
    bst.on = 1;
    bst_image_start();
}
static void bst_stop(void) { bst.on = 0; }       /* (what was written has no head: its sectors are free) */
static int bst_end(int r)
{
    bst.on = 0;
    return r;
}
/* a head no longer one: its magic cleared in place (no erase) */
static int bst_clear(uint32_t off)
{
    const uint32_t none = 0;
    return plat_data_write(off, &none, sizeof none) == 0;
}
/* The old copies no longer there. The older one first, and before bank 0's image takes over (both 0): so at any moment the only one a start
 * can find is the newer, which the image's over tells of. */
static int old_clear(int both)
{
    old_head_t h;
    uint32_t k;
    for (k = 0; k < 2u; k++)
        if (old_head_at(k, &h) && h.head_crc != bst.old_crc && !bst_clear(old_addr(k, 0)))
            return 0;
    for (k = 0; both && k < 2u; k++)
        if (old_head_at(k, &h) && !bst_clear(old_addr(k, 0)))
            return 0;
    return 1;
}
/* A save's next step: a sector packed, erased and written, or the whole read back and its head written. */
static int bst_step(void)
{
    const uint32_t n = bst_raw_bytes(&bst.h);
    uint32_t s, k, from, used;
    if (!bst.on)
        return BST_FAILED;
    if (bst.bank >= BST_BANKS)                   /* (no place for its head: the bank is not kept) */
        return bst_end(BST_FULL);
    if (bst.ended && !bst.out) {
        bst_head_t back;
        bst.h.crc = ~bst.h.crc;
        bst.h.seq = bst.seq + 1u;
        bst.h.head_crc = bst_head_crc(&bst.h);
        if (!bst_whole(&bst.h) || !bst_unpack(&bst.h, 0, 0) || (!bst.h.bank && !old_clear(0)) ||
            !bst_write(bst_addr(&bst.h, 0), (const uint8_t *)&bst.h, BST_HEAD) || !bst_head_at(bst.h.sec[0], &back) || memcmp(&back, &bst.h, BST_HEAD))
            return bst_end(BST_FAILED);
        bst.seq = bst.h.seq;
        bst.cur[bst.h.bank] = bst.h;
        if (!bst.h.bank) {                       /* (bank 0's old copies go: should that fail, over still tells) */
            bst.old = -1;
            if (old_clear(1))
                bst.old_crc = 0;
        }
        if (bst.conv) {                          /* now the bank asked for */
            bst.conv = 0;
            bst_image_start();
            return BST_MORE;
        }
        return bst_end(BST_SAVED);
    }
    while (!bst.ended && bst.out < BST_SPAN) {
        if (bst.at < n) {
            int fresh;
            const uint32_t to = bst_order(bst.at, &fresh), by = bst_next_to(to), c = bst_context(&bst.m, bst.at, fresh);
            bst.out += bst_put(&bst.m, c, by == BST_RAW ? 0u : bst_source(by), bst_source(to), bst.buf + bst.out);
            bst.at++;
        } else {                                 /* the coder's last bytes: any place in its range */
            for (k = 0; k < 4u; k++)
                bst.buf[bst.out++] = (uint8_t)(bst.m.hi >> (24u - 8u * k));
            bst.ended = 1;
        }
    }
    used = bst_used();
    from = bst.h.sectors ? bst.h.sec[bst.h.sectors - 1u] : bst.cur[bst.h.bank].sectors ? bst.cur[bst.h.bank].sec[0] : 0u;
    for (k = 0; k < BST_SECTORS; k++) {          /* the next free sector on: they take turns */
        s = (from + k) % BST_SECTORS;
        if (!(used >> s & 1u))
            break;
    }
    if (k == BST_SECTORS || bst.h.sectors == BST_IMAGE_MAX)
        return bst_end(BST_FULL);
    k = bst.h.sectors ? 0u : BST_HEAD;
    {
        const uint32_t run = bst.out < BST_SPAN ? bst.out : BST_SPAN;
        bst.h.sec[bst.h.sectors++] = (uint8_t)s;
        bst.h.crc = crc32_add(bst.h.crc, bst.buf + k, run - k);
        bst.h.bytes += run - k;
        if (plat_data_erase(PLAT_XDATA1_LO + s * 0x1000u) != 0 || !bst_write(PLAT_XDATA1_LO + s * 0x1000u + k, bst.buf + k, run - k))
            return bst_end(BST_FAILED);
        bst.out -= run;
        memcpy(bst.buf, bst.buf + run, bst.out);   /* (at most a value's bytes, far from where they go) */
    }
    return BST_MORE;
}

/* A bank back to the data file's: every image of it, and bank 0's old copies, the one in use last. 0: the flash failed */
static int bst_reset(uint32_t bank)
{
    bst_head_t h;
    uint32_t s, in_use;
    int ok = 1;
    if (bank >= BST_BANKS || bst.on)
        return 0;
    in_use = bst.cur[bank].sectors ? bst.cur[bank].sec[0] : BST_SECTORS;
    for (s = 0; s < BST_SECTORS; s++)
        if (s != in_use && bst_head_at(s, &h) && h.bank == bank)
            ok = bst_clear(PLAT_XDATA1_LO + s * 0x1000u) && ok;
    if (ok && !bank)
        ok = old_clear(1);
    if (ok && in_use < BST_SECTORS)
        ok = bst_clear(PLAT_XDATA1_LO + in_use * 0x1000u);
    if (!ok)
        return 0;
    bst.cur[bank].sectors = 0;
    if (!bank) {
        bst.old = -1;
        bst.old_crc = 0;
    }
    return 1;
}
