"""Convert D-50 patch banks (SysEx DT1 dump or raw 64x448 bytes) to the Roland D-50 plugin's bank file (.bin).
Layout: 'KoaBankFile00003' 'PG-D50', then 64 records of 468 bytes: patch name ASCII (18) + 00 00, then the 448-byte
patch with partial order UP1 UP2 LP1 LP2 Ucommon Lcommon Patch and all names in ASCII."""
import sys, os
T = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890-"
def asc(bs): return bytes(ord(T[x]) if x < 64 else 32 for x in bs)
def syx_patches(b):
    out = {}; i = 0
    while i < len(b):
        if b[i] != 0xF0: i += 1; continue
        j = b.index(0xF7, i); m = b[i:j+1]
        if len(m) > 10 and m[1] == 0x41 and m[3] == 0x14 and m[4] == 0x12:
            a = (m[5] << 14) | (m[6] << 7) | m[7]
            for k, x in enumerate(m[8:-2]): out[a+k] = x
        i = j + 1
    return bytes(out.get(0x8000+k, 0) for k in range(64*448))
def load(path):
    b = open(path, 'rb').read()
    if b[:1] == b'\xF0': return syx_patches(b)
    if b[:7] == b'D-05PCH': raise SystemExit('single D-05 patch file')
    if len(b) == 64*448: return b
    raise SystemExit(f'{path}: unknown format ({len(b)} B)')
def koa(p):
    o = bytearray(b'KoaBankFile00003PG-D50')
    for i in range(64):
        s = p[i*448:(i+1)*448]
        up1, up2, uc, lp1, lp2, lc, pb = (s[0:64], s[64:128], s[128:192], s[192:256], s[256:320], s[320:384], s[384:448])
        uc = asc(uc[:10]) + uc[10:]; lc = asc(lc[:10]) + lc[10:]; name = asc(pb[:18]); pb = name + pb[18:]
        pb = pb[:44] + b'\x03\x0f\x0d' + pb[47:]
        o += name + b'\0\0' + up1 + up2 + lp1 + lp2 + uc + lc + pb
    assert len(o) == 29974
    return bytes(o)
if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    open(dst, 'wb').write(koa(load(src)))
