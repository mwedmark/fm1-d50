"""D-50 bank formats for the librarian (the Python side of tools/bank_picker/d50banks.js).

A bank is 64 patches of 448 bytes in the D-50's own order (upper partial 1, partial 2, common, lower partial 1, partial 2,
common, patch), names in the D-50's character set. Read from:
  - a SysEx bulk dump (Roland DT1, model 0x14) of the internal memory from 02 00 00,
  - a raw bank of 28 672 bytes,
  - a Roland D-50 plugin bank file ("KoaBankFile00003PG-D50", 64 records of 468 bytes),
  - an .fmd5 (tools/d50_pack.js), each of its banks.
Written as a SysEx bulk dump in 256-byte DT1s, as the D-50 sends one.
"""
import zlib

PATCH, PATCHES = 448, 64
BANK = PATCH * PATCHES
CHARS = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890-"
KOA, KOA_REC = b"KoaBankFile00003PG-D50", 468
INTERNAL = 0x8000                      # 02 00 00


class NotABank(Exception):
    pass


def patch_name(raw, p):
    return "".join(CHARS[c] if c < 64 else "?" for c in raw[p * PATCH + 384:p * PATCH + 402]).rstrip()


def names(raw):
    return [patch_name(raw, p) for p in range(len(raw) // PATCH)]


def from_syx(d):
    mem = {}
    i = 0
    while True:
        i = d.find(b"\xF0", i)
        if i < 0:
            break
        j = d.find(b"\xF7", i)
        if j < 0:
            break
        m = d[i:j + 1]
        i = j + 1
        if len(m) < 11 or m[1] != 0x41 or m[3] != 0x14 or m[4] != 0x12:
            continue
        if sum(m[5:-1]) & 0x7F:
            continue
        a = (m[5] << 14) | (m[6] << 7) | m[7]
        for k, x in enumerate(m[8:-2]):
            mem[a + k] = x
    if not all(INTERNAL + k in mem for k in range(BANK)):
        raise NotABank("not a whole D-50 bank dump")
    return bytes(mem[INTERNAL + k] for k in range(BANK))


def _unascii(b):
    return bytes(max(CHARS.find(chr(c)), 0) for c in b)


def from_koa(d):
    if len(d) < len(KOA) + PATCHES * KOA_REC:
        raise NotABank("a plugin bank file cut short")
    out = bytearray()
    for p in range(PATCHES):
        r = d[len(KOA) + p * KOA_REC + 20:len(KOA) + (p + 1) * KOA_REC]
        blk = [bytearray(r[k * 64:(k + 1) * 64]) for k in range(7)]
        up1, up2, lp1, lp2, uc, lc, pb = blk
        uc[0:10] = _unascii(uc[0:10])
        lc[0:10] = _unascii(lc[0:10])
        pb[0:18] = _unascii(pb[0:18])
        if pb[44:47] == b"\x03\x0f\x0d":
            pb[44:47] = b"\0\0\0"
        for b in (up1, up2, uc, lp1, lp2, lc, pb):
            out += b
    return bytes(out)


def from_fmd5(d):
    if d[:4] != b"FMD5":
        raise NotABank("no FMD5 header")
    ver = d[4]
    pcm = int.from_bytes(d[8:12], "little")
    sec = int.from_bytes(d[12:16], "little")
    at = 16 + pcm
    s = d[at:at + sec]
    banks = []
    if ver == 2 and sec:
        banks.append(zlib.decompress(s[4:], -15))
    elif ver == 3 and sec:
        n, o = int.from_bytes(s[0:4], "little"), 4
        for _ in range(n):
            ln = int.from_bytes(s[o + 4:o + 8], "little")
            banks.append(zlib.decompress(s[o + 8:o + 8 + ln], -15))
            o += 8 + ln
    return banks


def read_banks(d):
    """every bank in a file's bytes, or NotABank"""
    if d[:1] == b"\xF0":
        return [from_syx(d)]
    if d[:len(KOA)] == KOA:
        return [from_koa(d)]
    if d[:4] == b"FMD5":
        return from_fmd5(d)
    if len(d) == BANK:
        return [bytes(d)]
    raise NotABank(f"{len(d)} bytes")


def plausible(raw):
    """a real D-50 bank, not some other 28 672-byte file: every name and tone name in the D-50's character set"""
    for p in range(PATCHES):
        s = raw[p * PATCH:(p + 1) * PATCH]
        if any(c >= 64 for c in s[384:402]) or any(c >= 64 for c in s[128:138]) or any(c >= 64 for c in s[320:330]):
            return False
        if any(c > 0x7F for c in s):
            return False
    return True


def to_syx(raw, dev=0):
    out = bytearray()
    for o in range(0, len(raw), 256):
        a = INTERNAL + o
        body = bytes([(a >> 14) & 0x7F, (a >> 7) & 0x7F, a & 0x7F]) + raw[o:o + 256]
        out += bytes([0xF0, 0x41, dev, 0x14, 0x12]) + body + bytes([(-sum(body)) & 0x7F, 0xF7])
    return bytes(out)
