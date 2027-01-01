// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Charles Vestal (fm1-base web/fm1ota.js, tools/fm1_resources.py)
//
// The FM-1's resource region written from the browser (fm1-base device/res.c, built with resources_var = true): the D-50 data region,
// banks 2..9 and the samples. A port of fm1-base's Updater.installRes (web/fm1ota.js) and tools/fm1_resources.py, which follow
// Melodee's web/fm1res.js and tools/fm1_resources.py (Kerem Kilic, Ellic Studio; used in fm1-base under MPL-2.0 with permission).
//
// The protocol is the restore's (device/backup.c), in the update's framing (ota.c: F0, 7-bit packed bytes, F7):
//   1. the handshake: HS_QUERY, the FM-1 answers its identity (cmd 0x11)
//   2. the host's RES_REQ (cmd 0x44) with the payload's length and CRC-32 (u32 LE each)
//   3. the FM-1 checks it, erases the region and pulls the payload with read requests (cmd 0x30: flags, address = the payload's
//      offset, length <= 512); the host answers each (cmd 0x30 response with the bytes)
//   4. it reports by reading RES_OK (0xC0000000) or RES_FAIL | code (0xCF000000 | code); the host answers "success".
// It works over any port object: io = { send(bytes), read(ms) -> a SysEx message (array) or null, drain(), lost() }.

export const HS_QUERY = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7];
export const RES_REQ = 0x44, RES_MAGIC = 0x31534552, RES_HEAD = 32, RES_OK = 0xC0000000, RES_FAIL = 0xCF000000;
export const MAXDATA = 512;
export const ERRORS = {
  2: 'the transfer (a read request went unanswered)', 7: 'a flash erase', 8: 'a flash write',
  10: 'the FM-1 is playing: STOP FIRST, then write again', 20: 'the data is bigger than the region (or not this firmware\'s)',
  21: 'the FM-1 is still moving its projects: switch it off and on, then write again', 22: 'the check of what was written',
};

function fail(code, msg) { const e = new Error(msg); e.code = code; return e; }

export function pack7(data) {
  const out = []; let acc = 0, nb = 0;
  for (const b of data) {
    acc |= b << nb; nb += 8;
    while (nb >= 7) { out.push(acc & 0x7F); acc >>>= 7; nb -= 7; }
  }
  if (nb) out.push(acc & 0x7F);
  return out;
}
export function unpack7(s) {
  const out = []; let acc = 0, nb = 0;
  for (const b of s) {
    acc |= (b & 0x7F) << nb; nb += 7;
    while (nb >= 8) { out.push(acc & 0xFF); acc >>>= 8; nb -= 8; }
  }
  return out;
}

const CRC_T = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; }
  return t;
})();
export function crc32(d) {
  let c = 0xFFFFFFFF;
  for (let i = 0; i < d.length; i++) c = CRC_T[(c ^ d[i]) & 0xFF] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}
const rd32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
const le32 = (v) => [v & 0xFF, (v >>> 8) & 0xFF, (v >>> 16) & 0xFF, (v >>> 24) & 0xFF];

/* a host message (ota.c ota_take) */
export function frame(cmd, payload = []) {
  let s = 0;
  for (const b of payload) s += b;
  return [0xF0, ...pack7([0x00, 0x59, cmd, payload.length & 0xFF, (payload.length >> 8) & 0xFF, 0, ...payload, ~s & 0xFF]), 0xF7];
}
/* the answer to a read request */
export function response(addr, data, fl = 0) {
  const len = data.length;
  const body = [0x00, 0x59, 0x30, (len + 8) & 0xFF, ((len + 8) >> 8) & 0xFF, 0, fl,
    addr & 0xFF, (addr >>> 8) & 0xFF, (addr >>> 16) & 0xFF, (addr >>> 24) & 0xFF, len & 0xFF, (len >> 8) & 0xFF, 0, ...data];
  let s = 0;
  for (let i = 6; i < body.length; i++) s += body[i];
  body.push(~s & 0xFF);
  return [0xF0, ...pack7(body), 0xF7];
}
/* a read request -> {fl, addr, len}, or null */
export function parseRequest(pkt) {
  if (pkt[0] !== 0xF0 || pkt[pkt.length - 1] !== 0xF7) return null;
  const u = unpack7(pkt.slice(1, -1));
  if (u.length !== 15 || u[0] !== 0 || u[1] !== 0x59 || u[2] !== 0x30) return null;
  let s = 0;
  for (let i = 6; i < 14; i++) s += u[i];
  if ((~s & 0xFF) !== u[14]) return null;
  return { fl: u[6], addr: (u[7] | (u[8] << 8) | (u[9] << 16) | (u[10] << 24)) >>> 0, len: u[11] | (u[12] << 8) | (u[13] << 16) };
}
/* the handshake's answer -> {text, model}, or null */
export function parseIdentity(pkt) {
  if (pkt[0] !== 0xF0 || pkt[pkt.length - 1] !== 0xF7) return null;
  const d = unpack7(pkt.slice(1, -1));
  if (d.length !== 34 || d[0] !== 0 || d[1] !== 0x59 || d[2] !== 0x11) return null;
  const z = d.indexOf(0, 6);
  const text = String.fromCharCode(...d.slice(6, z < 0 || z > 33 ? 33 : z));
  const m = /^([^_]+)_/.exec(text);
  return { text, model: m ? m[1] : text };
}
/* the region as the FM-1 holds it (RES1 head, then the payload) -> {payload, crc}; throws on a damaged one */
export function payloadOf(region) {
  if (region.length < RES_HEAD || rd32(region, 0) !== RES_MAGIC || rd32(region, 28) !== crc32(region.subarray(0, 28))) {
    throw fail('resbad', 'not a resource region');
  }
  const len = rd32(region, 4), crc = rd32(region, 8), payload = region.subarray(RES_HEAD, RES_HEAD + len);
  if (payload.length !== len || crc32(payload) !== crc) throw fail('resbad', 'a damaged resource region');
  return { payload, crc };
}

/* who answers on io: the identity, or null */
export async function handshake(io, tries = 2, ms = 1000) {
  io.drain();
  for (let t = 0; t < tries; t++) {
    io.send(HS_QUERY);
    const end = Date.now() + ms;
    while (Date.now() < end) {
      const p = await io.read(end - Date.now());
      if (!p) break;
      const id = parseIdentity(p);
      if (id) return id;
    }
  }
  return null;
}

/* the region into the FM-1 -> 0 (written, or there already) or the FM-1's code (ERRORS). Throws (e.code): notfound, loader, resbad,
   lost, stopped, badreq. onProgress(percent) as the FM-1 reads; opt.idleMs: the longest silence (the erase comes first) */
export async function writeRegion(io, region, onProgress, opt = {}) {
  const { payload, crc } = payloadOf(region);
  const id = await handshake(io);
  if (!id) throw fail('notfound', 'the FM-1 does not answer the handshake (is it running the D-50 firmware?)');
  if (/^ota-/i.test(id.model)) throw fail('loader', `the FM-1 is in its update loader (${id.text}): finish the update first`);
  if (opt.log) opt.log(`resource write to ${id.text}: ${payload.length} bytes, CRC-32 ${crc.toString(16)}`);
  io.drain();
  io.send(frame(RES_REQ, [...le32(payload.length), ...le32(crc)]));
  const idleMs = opt.idleMs || 10000;
  let last = Date.now();
  for (;;) {
    const pkt = await io.read(500);
    if (!pkt) {
      if (io.lost()) throw fail('lost', 'the FM-1 was disconnected');
      if (Date.now() - last > idleMs) throw fail('stopped', 'the FM-1 stopped asking for the data');
      continue;
    }
    const r = parseRequest(pkt);
    if (!r) continue;
    last = Date.now();
    const top = (r.addr & 0xFF000000) >>> 0;
    if (top === RES_OK || top === RES_FAIL) {
      io.send(response(r.addr, [...new TextEncoder().encode('success'), 0], r.fl));
      return top === RES_OK ? 0 : (r.addr & 0xFFFF) || 99;
    }
    if (r.len > MAXDATA || r.addr + r.len > payload.length) throw fail('badreq', `the FM-1 asked for ${r.addr.toString(16)}+${r.len}`);
    io.send(response(r.addr, Array.from(payload.subarray(r.addr, r.addr + r.len)), r.fl));
    if (onProgress) onProgress(Math.min(100, ((r.addr + r.len) * 100) / payload.length));
  }
}
