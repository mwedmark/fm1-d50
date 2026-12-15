// The D-50 data region built from the user's own files, in the browser (the bank picker of the install page, make_picker.py) and under Node
// (tools/bank_picker/test_d50banks.js). Holds no Roland data: it only reads and writes the formats.
//   FMD5 (tools/d50_pack.js, d50/d50.h): 16-byte header "FMD5", version, 3 zero bytes, sample bytes (u32 LE), bank section bytes
//   (u32 LE); the 524 288 sample bytes; version 2: one bank (raw bytes u32, raw deflate stream); version 3: the banks' count (u32),
//   then each bank's raw bytes (u32), deflated bytes (u32) and raw deflate stream.
//   RES1 (device/res.c): the 32-byte head (magic, payload length, payload CRC-32, 16 zero bytes, CRC-32 of the first 28 bytes),
//   then the payload. The region is 144 sectors from 0x4E000 (fm1base/app.h): 589 824 bytes, 589 792 of payload.
'use strict';
const D50B = (() => {
  const PCM_BYTES = 524288, PATCH = 448, PATCHES = 64, BANK = PATCH * PATCHES, HEAD = 16;
  const ROOM = 144 * 4096 - 32;          // the payload's room (fm1base/app.h APP_RES_SECTORS; the page's resPick.max)
  const MAX_BANKS = 9;                   // the screen shows the bank as one digit, '1' + bank (fm1base/app.c patch_number)
  const RES_MAGIC = 0x31534552;
  const CHARS = ' ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890-';
  const KOA = 'KoaBankFile00003PG-D50', KOA_REC = 468;

  const CRC = new Uint32Array(256);
  for (let i = 0; i < 256; i++) { let c = i; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; CRC[i] = c >>> 0; }
  const crc32 = (d) => { let c = 0xFFFFFFFF; for (let i = 0; i < d.length; i++) c = CRC[(c ^ d[i]) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; };
  const rd = (b, o) => (b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)) >>> 0;
  const wr = (b, o, v) => { b[o] = v & 0xFF; b[o + 1] = (v >>> 8) & 0xFF; b[o + 2] = (v >>> 16) & 0xFF; b[o + 3] = (v >>> 24) & 0xFF; };
  const ascii = (b, n) => String.fromCharCode(...b.subarray(0, n));
  const fail = (msg) => { throw new Error(msg); };

  /* a patch's name (18 characters at 384 in the D-50's own character set) */
  const patchName = (raw, p) => [...raw.subarray(p * PATCH + 384, p * PATCH + 402)].map((c) => CHARS[c] || '?').join('').trimEnd();
  const names = (raw) => Array.from({ length: raw.length / PATCH }, (_, p) => patchName(raw, p));

  /* a D-50 bulk dump: Roland DT1 (F0 41 dev 14 12 a b c data sum F7), the patches from 02-00-00 (0x8000); as tools/d50_pack.js */
  function fromSyx(d) {
    const mem = new Map();
    let messages = 0;
    for (let i = 0; i < d.length; i++) {
      if (d[i] !== 0xF0) continue;
      const end = d.indexOf(0xF7, i);
      if (end < 0) break;
      const m = d.subarray(i, end + 1);
      const at0 = i;
      i = end;
      if (m.length < 11 || m[1] !== 0x41 || m[3] !== 0x14 || m[4] !== 0x12) continue;
      let sum = 0;
      for (let k = 5; k < m.length - 1; k++) sum += m[k];
      const at = (m[5] << 14) | (m[6] << 7) | m[7];
      if (sum & 0x7F) {      // (a bad message outside the patches, as the reverb data of some dumps, is left out; one in them is an error)
        if (at < 0x8000 + BANK && at + m.length - 10 > 0x8000) fail(`a DT1 message with a bad checksum at byte ${at0}`);
        continue;
      }
      for (let k = 8; k < m.length - 2; k++) mem.set(at + k - 8, m[k]);
      messages++;
    }
    const bank = new Uint8Array(BANK);
    for (let k = 0; k < BANK; k++) {
      if (!mem.has(0x8000 + k)) fail(`not a whole D-50 bank dump: no byte for patch ${((k / PATCH) | 0) + 1} (${messages} DT1 messages)`);
      bank[k] = mem.get(0x8000 + k);
    }
    return bank;
  }

  /* the Roland D-50 plugin's bank file: "KoaBankFile00003PG-D50", 64 records of 468 bytes (the name in ASCII, 18, then 00 00, then
     the patch with its blocks as UP1 UP2 LP1 LP2 Ucommon Lcommon Patch and its names in ASCII): the inverse of tools/to_koa.py.
     The plugin writes 03 0F 0D at the patch block's bytes 44..46; a D-50 dump has 00 00 00 there, so those go back to zeros */
  const unascii = (b) => b.map((c) => { const k = CHARS.indexOf(String.fromCharCode(c)); return k < 0 ? 0 : k; });
  function fromKoa(d) {
    if (d.length < KOA.length + PATCHES * KOA_REC) fail('a D-50 plugin bank file cut short');
    const out = new Uint8Array(BANK);
    for (let p = 0; p < PATCHES; p++) {
      const r = d.subarray(KOA.length + p * KOA_REC + 20, KOA.length + (p + 1) * KOA_REC);
      const blk = (k) => r.slice(k * 64, (k + 1) * 64);
      const up1 = blk(0), up2 = blk(1), lp1 = blk(2), lp2 = blk(3), uc = blk(4), lc = blk(5), pb = blk(6);
      uc.set(unascii(uc.subarray(0, 10)));
      lc.set(unascii(lc.subarray(0, 10)));
      pb.set(unascii(pb.subarray(0, 18)));
      if (pb[44] === 0x03 && pb[45] === 0x0F && pb[46] === 0x0D) pb.fill(0, 44, 47);
      [up1, up2, uc, lp1, lp2, lc, pb].forEach((b, k) => out.set(b, p * PATCH + k * 64));
    }
    return out;
  }

  /* a bank file the user picked: a SysEx bulk dump, a raw 64 x 448 bank or a plugin bank file; the 28 672 raw bytes */
  function readBank(d) {
    if (d[0] === 0xF0) return { raw: fromSyx(d), kind: 'SysEx dump' };
    if (d.length >= KOA.length && ascii(d, KOA.length) === KOA) return { raw: fromKoa(d), kind: 'D-50 plugin bank' };
    if (d.length === BANK) return { raw: d.slice(), kind: 'raw bank' };
    return fail(`not a D-50 bank (${d.length} bytes: a .syx bulk dump, a raw ${BANK}-byte bank or a D-50 plugin .bin expected)`);
  }

  /* an FMD5 file (or the region as the FM-1 holds it, RES1 head and all): its samples and its banks' streams */
  function parseFmd5(d) {
    if (d.length >= 32 && rd(d, 0) === RES_MAGIC) {
      const n = rd(d, 4);
      if (crc32(d.subarray(0, 28)) !== rd(d, 28) || 32 + n > d.length || crc32(d.subarray(32, 32 + n)) !== rd(d, 8)) fail('a damaged RES1 region');
      d = d.subarray(32, 32 + n);
    }
    if (d.length < HEAD || ascii(d, 4) !== 'FMD5') fail('not D-50 data (no FMD5 header)');
    const version = d[4], pcmBytes = rd(d, 8), sec = rd(d, 12), at = HEAD + PCM_BYTES;
    if (pcmBytes !== PCM_BYTES || d.length < at) fail(`samples of ${pcmBytes} bytes, ${PCM_BYTES} expected`);
    const banks = [];
    if (version === 2 && sec) {
      if (at + 4 + sec > d.length) fail('the bank is cut short');
      banks.push({ rawLen: rd(d, at), deflated: d.slice(at + 4, at + 4 + sec) });
    } else if (version === 3 && sec) {
      if (at + sec > d.length || sec < 4) fail('the bank section is cut short');
      const s = d.subarray(at, at + sec), n = rd(s, 0);
      let o = 4;
      for (let k = 0; k < n; k++) {
        if (o + 8 > sec) fail(`bank ${k + 1} is cut short`);
        const rawLen = rd(s, o), len = rd(s, o + 4);
        if (len > sec - o - 8) fail(`bank ${k + 1} is cut short`);
        banks.push({ rawLen, deflated: s.slice(o + 8, o + 8 + len) });
        o += 8 + len;
      }
    } else if (version !== 1 && version !== 2 && version !== 3) fail(`FMD5 version ${version} is not known`);
    return { version, pcm: d.slice(HEAD, at), banks };
  }

  /* the bytes a set of banks ({rawLen, deflated}) takes after the samples, and the FMD5 as tools/d50_pack.js writes it: version 1
     without banks, 2 with one, 3 with several */
  const sectionBytes = (banks) => banks.length === 0 ? 0 : banks.length === 1 ? 4 + banks[0].deflated.length
    : 4 + banks.reduce((s, b) => s + 8 + b.deflated.length, 0);
  const payloadBytes = (banks) => HEAD + PCM_BYTES + sectionBytes(banks);
  function buildFmd5(pcm, banks) {
    if (pcm.length !== PCM_BYTES) fail('no samples');
    const out = new Uint8Array(payloadBytes(banks));
    out.set([0x46, 0x4D, 0x44, 0x35]);
    out[4] = banks.length === 0 ? 1 : banks.length === 1 ? 2 : 3;
    wr(out, 8, PCM_BYTES);
    out.set(pcm, HEAD);
    let o = HEAD + PCM_BYTES;
    if (banks.length === 1) {
      wr(out, 12, banks[0].deflated.length);
      wr(out, o, banks[0].rawLen); out.set(banks[0].deflated, o + 4);
    } else if (banks.length > 1) {
      wr(out, 12, sectionBytes(banks));
      wr(out, o, banks.length); o += 4;
      for (const b of banks) { wr(out, o, b.rawLen); wr(out, o + 4, b.deflated.length); out.set(b.deflated, o + 8); o += 8 + b.deflated.length; }
    }
    return out;
  }

  /* the region as the FM-1 holds it (device/res.c) */
  function region(payload) {
    const r = new Uint8Array(32 + payload.length);
    wr(r, 0, RES_MAGIC); wr(r, 4, payload.length); wr(r, 8, crc32(payload));
    wr(r, 28, crc32(r.subarray(0, 28)));
    r.set(payload, 32);
    return r;
  }

  /* raw deflate (the firmware's d50/d50_inflate.c, after puff, takes any: stored, fixed and dynamic blocks) */
  async function stream(u8, ts) {
    const out = new Response(new Blob([u8]).stream().pipeThrough(ts));
    return new Uint8Array(await out.arrayBuffer());
  }
  const deflateRaw = (u8) => stream(u8, new CompressionStream('deflate-raw'));
  const inflateRaw = (u8) => stream(u8, new DecompressionStream('deflate-raw'));

  return { PCM_BYTES, PATCH, PATCHES, BANK, ROOM, MAX_BANKS, crc32, patchName, names, fromSyx, fromKoa, readBank, parseFmd5,
           sectionBytes, payloadBytes, buildFmd5, region, deflateRaw, inflateRaw };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = D50B;
