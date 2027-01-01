// The D-50 librarian (tools/librarian): a static page, no server. The banks in a folder the user picks (File System Access API, or a
// folder's files from <input webkitdirectory>; read in this browser), a preview in the FM-1 emulator (the firmware built for the
// browser, emu/) or on the FM-1, the FM-1's banks read and written over Web MIDI (Roland DT1 / RQ1, d50/d50.cpp), backups into the
// folder (or a .zip), and the data region (banks 2..9 with the samples) written by fm1-base's resource protocol (fm1res.js).
import { writeRegion, ERRORS as RES_ERRORS } from './fm1res.js';
import * as S from './store.js';

const B = D50B;                                   // (d50banks.js: a global of the classic script before this one)
const $ = (id) => document.getElementById(id);
const PATCH = 448, BANK = B.BANK, INTERNAL = 0x8000;
const BACKUPS = 'FM-1 backups';
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const num = (p) => `${((p >> 3) + 1)}${(p & 7) + 1}`;                 // the D-50's 11..88
const nameOf = (raw, p) => B.patchName(raw, p) || '(no name)';
const esc = (s) => s.replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

function say(msg, kind = '') {
  const s = $('status'); s.textContent = msg; s.className = kind;
  const l = $('log'); l.textContent = `${new Date().toLocaleTimeString()} ${msg}\n` + l.textContent.slice(0, 4000);
}
function progress(pct) {                                       // the header's bar: a number shows it, null hides it
  const p = $('prog');
  p.hidden = pct == null;
  if (pct != null) p.value = pct;
}
async function sha1(u8) {
  const h = new Uint8Array(await crypto.subtle.digest('SHA-1', u8));
  return [...h].map((x) => x.toString(16).padStart(2, '0')).join('');
}
function toSyx(raw, devId = 0) {                               // a bulk dump: DT1s of 256 bytes from 02-00-00 (as collect.py writes)
  const out = [];
  for (let o = 0; o < raw.length; o += 256) {
    const a = INTERNAL + o, body = [(a >> 14) & 0x7F, (a >> 7) & 0x7F, a & 0x7F, ...raw.subarray(o, o + 256)];
    out.push(0xF0, 0x41, devId, 0x14, 0x12, ...body, (128 - (body.reduce((s, x) => s + x, 0) & 0x7F)) & 0x7F, 0xF7);
  }
  return Uint8Array.from(out);
}

// ------------------------------------------------------------------ the library: the user's bank folder
// entries: { key, group, label, names }; a key is the bank file's path in the folder, or PATH#k for the k-th bank of an .fmd5.
// backups: { dir, name, at, banks: [{ file, label, names }], raws (a backup only downloaded, kept for this session) }
const lib = { folder: null, entries: [], cache: new Map(), cur: null, backups: [], session: [], fmd5: [], skipped: 0 };
const EXT = /\.(syx|bin|bak|fmd5)$/i;
const MAXSIZE = { syx: 1 << 20, bin: 65536, bak: 65536, fmd5: 600000 };

async function readFile(path) {
  const f = lib.folder && lib.folder.files.get(path);
  if (!f) throw new Error(`${path} is not in the bank folder`);
  return new Uint8Array(await (await f.get()).arrayBuffer());
}
async function bankBytes(key) {
  if (!lib.cache.has(key)) lib.cache.set(key, B.readBank(await readFile(key)).raw);
  return lib.cache.get(key);
}

async function openFolder(folder) {
  lib.folder = folder; lib.cache.clear(); lib.cur = null;
  $('rescan').disabled = false;
  $('foldername').textContent = folder.name;
  say(`Reading the bank folder ${folder.name}…`);
  await scan();
  showData();
  say(`${lib.entries.length} banks in ${folder.name}` + (lib.backups.length ? `, ${lib.backups.length} FM-1 backups` : '')
    + (lib.skipped ? ` (${lib.skipped} files that are no D-50 bank left out)` : '') + '. Connect the FM-1 to see its banks.', 'ok');
}
async function scan() {
  const files = lib.folder.files, seen = new Set(), entries = [];
  lib.backups = []; lib.fmd5 = []; lib.skipped = 0;
  let index = null;
  if (files.has('index.json')) {                               // collect.py's list: the names without reading every bank
    try { index = JSON.parse(new TextDecoder().decode(await readFile('index.json'))).banks; } catch { index = null; }
  }
  const top = (p) => (p.includes('/') ? p.split('/')[0] : '');
  for (const b of index || []) {
    if (!files.has(b.file) || b.file.startsWith(BACKUPS + '/') || !Array.isArray(b.names) || seen.has(b.sha1)) continue;
    seen.add(b.sha1);
    const g = b.group ? b.group.split('/')[0] : top(b.file);
    entries.push({ key: b.file, group: g, label: label0(b.file, g), names: b.names });
  }
  const listed = new Set(entries.map((e) => e.key));
  let n = 0;
  for (const [path, f] of files) {
    if (path.startsWith(BACKUPS + '/')) {
      const m = /^FM-1 backups\/([^/]+)\/manifest\.json$/.exec(path);
      if (m) {
        try {
          const j = JSON.parse(new TextDecoder().decode(await readFile(path)));
          if (Array.isArray(j.banks)) lib.backups.push({ ...j, dir: `${BACKUPS}/${m[1]}` });
        } catch { /* (a manifest that does not read: left out) */ }
      }
      continue;
    }
    if (!EXT.test(path) || listed.has(path)) continue;
    const ext = path.split('.').pop().toLowerCase();
    if (++n % 25 === 0) say(`Reading the bank folder: ${n} files…`);
    try {
      const file = await f.get();
      if (file.size > MAXSIZE[ext]) { lib.skipped++; continue; }
      const d = new Uint8Array(await file.arrayBuffer());
      const g = top(path);
      if (ext === 'fmd5') {
        const fm = B.parseFmd5(d);
        lib.fmd5.push({ path, at: file.lastModified || 0 });
        for (let k = 0; k < fm.banks.length; k++) {
          const raw = await B.inflateRaw(fm.banks[k].deflated);
          if (raw.length !== BANK) continue;
          const h = await sha1(raw);
          if (seen.has(h)) continue;
          seen.add(h);
          const key = `${path}#${k}`;
          lib.cache.set(key, raw);
          entries.push({ key, group: g, label: `${label0(path, g)} bank ${k + 1}`, names: B.names(raw) });
        }
        continue;
      }
      const raw = B.readBank(d).raw, h = await sha1(raw);
      if (seen.has(h)) continue;
      seen.add(h);
      lib.cache.set(path, raw);
      entries.push({ key: path, group: g, label: label0(path, g), names: B.names(raw) });
    } catch { lib.skipped++; }
  }
  lib.entries = entries.sort((a, b) => (a.group || '~').localeCompare(b.group || '~') || a.key.localeCompare(b.key));
  lib.backups.sort((a, b) => String(b.at).localeCompare(String(a.at)));
  lib.fmd5.sort((a, b) => b.at - a.at);
  renderLib();
}
const label0 = (path, g) => (g ? path.slice(g.length + 1) : path).replace(/\.(syx|bin|bak|fmd5)$/i, '');

async function pickFolder() {
  if (!S.canPickFolder()) return $('dirinput').click();
  let h;
  try { h = await window.showDirectoryPicker({ id: 'd50-banks', mode: 'read' }); } catch (e) { if (e.name !== 'AbortError') say('The folder could not be opened: ' + e.message, 'bad'); return; }
  await S.kvSet('dir', h).catch(() => {});
  try { await openFolder(await S.walkHandle(h)); } catch (e) { say('Reading the folder failed: ' + e.message, 'bad'); }
}
async function rescan() {
  if (!lib.folder) return;
  $('rescan').disabled = true;
  try {
    if (lib.folder.handle) lib.folder = await S.walkHandle(lib.folder.handle);
    lib.cache.clear();
    await openFolder(lib.folder);
  } catch (e) { say('Rescan failed: ' + e.message, 'bad'); } finally { $('rescan').disabled = false; }
}
function welcome(kept) {                                        // no folder yet, or a kept one that needs a click to read again
  const el = $('lib');
  el.innerHTML = '';
  const d = document.createElement('div');
  d.className = 'info';
  if (kept) {
    d.innerHTML = `<p>The bank folder <b>${esc(kept.name)}</b> from last time: the browser asks once more before the page reads it.</p>`;
    const b = document.createElement('button');
    b.textContent = `Open ${kept.name} again`; b.id = 'reopen';
    b.onclick = async () => {
      if (await S.permission(kept, false, true) !== 'granted') return say('Reading the folder was not allowed.', 'bad');
      try { await openFolder(await S.walkHandle(kept)); } catch (e) { say('Reading the folder failed: ' + e.message, 'bad'); }
    };
    d.append(b);
  } else {
    d.innerHTML = '<p>Pick the folder that holds your D-50 banks (.syx dumps, raw banks, D-50 plugin bank files, .fmd5 data; in '
      + 'subfolders too). They are read in this browser only; nothing is uploaded.</p>';
  }
  el.append(d);
}

function renderLib() {
  const q = $('q').value.trim().toLowerCase(), el = $('lib');
  if (!lib.folder) return;
  el.textContent = '';
  if (q.length >= 2) {                                         // patch names across every bank
    let n = 0;
    for (const b of lib.entries) {
      const bankHit = b.key.toLowerCase().includes(q);
      b.names.forEach((nm, p) => {
        if (n > 400 || !(bankHit || nm.toLowerCase().includes(q))) return;
        n++;
        const d = document.createElement('div');
        d.className = 'hit'; d.innerHTML = `${esc(nm)} <small>${esc(b.label)} ${num(p)}</small>`;
        d.onclick = () => openBank(b.key, p);
        d.draggable = true; d.ondragstart = (e) => dragPatch(e, { file: b.key, p });
        el.append(d);
      });
    }
    if (!n) el.innerHTML = '<div class="info">Nothing found.</div>';
    return;
  }
  const groups = new Map();
  for (const b of lib.entries) { const g = b.group || lib.folder.name; if (!groups.has(g)) groups.set(g, []); groups.get(g).push(b); }
  const backups = [...lib.session, ...lib.backups];
  if (backups.length) groups.set(BACKUPS, null);
  if (!groups.size) el.innerHTML = '<div class="info">No D-50 banks in this folder.</div>';
  for (const [g, list] of groups) {
    const det = document.createElement('details');
    det.innerHTML = `<summary>${esc(g)} <small>(${list ? list.length : backups.length})</small></summary>`;
    if (list) for (const b of list) det.append(bankRow(b.key, b.label));
    else for (const bk of backups) {
      const row = document.createElement('div');
      row.className = 'bank'; row.style.paddingLeft = '14px';
      row.innerHTML = `<b>${esc(String(bk.at).replace('T', ' '))}</b> ${esc(bk.name || '')}${bk.raws ? ' <small>(downloaded)</small>' : ''} <button>Restore…</button>`;
      row.querySelector('button').onclick = (e) => { e.stopPropagation(); stageRestore(bk); };
      det.append(row);
      bk.banks.forEach((f, k) => {
        const key = `${bk.dir}/${f.file}`;
        if (bk.raws) lib.cache.set(key, bk.raws[k]);
        det.append(bankRow(key, `  ${k ? k + 1 : 'I'}: ${(f.names && f.names[0]) || ''}…`));
      });
    }
    el.append(det);
  }
}
function bankRow(key, label) {
  const d = document.createElement('div');
  d.className = 'bank' + (lib.cur === key ? ' sel' : ''); d.textContent = label; d.title = key;
  d.onclick = () => openBank(key);
  d.draggable = true; d.ondragstart = (e) => { drag = { kind: 'bank', file: key }; e.dataTransfer.setData('text/plain', key); };
  return d;
}
async function openBank(key, flash) {
  let raw;
  try { raw = await bankBytes(key); } catch (e) { return say(`${key}: ${e.message}`, 'bad'); }
  lib.cur = key;
  $('libtitle').textContent = key.replace(/\.(syx|bin|bak)$/i, '').split('/').slice(-2).join(' / ');
  $('libinfo').textContent = 'Click a patch to hear it, drag it onto an FM-1 slot (or the bank onto an FM-1 tab).';
  $('sendbank').disabled = !dev.banks.length;
  grid($('libgrid'), raw, {
    click: (p, s) => preview(raw, p, s),
    drag: (e, p) => dragPatch(e, { file: key, p }),
  });
  document.querySelectorAll('#lib .bank').forEach((b) => b.classList.toggle('sel', b.title === key));
  if (flash !== undefined) { const s = $('libgrid').children[flash]; s.scrollIntoView({ block: 'center' }); preview(raw, flash, s); }
}

function grid(el, raw, h) {
  el.textContent = '';
  for (let p = 0; p < 64; p++) {
    const s = document.createElement('div');
    s.className = 'slot' + (h.cls ? h.cls(p) : '');
    s.innerHTML = `<span class="n">${num(p)}</span><span class="t">${esc(nameOf(raw, p))}</span>`;
    s.onclick = () => { h.click(p, s); };
    if (h.drag) { s.draggable = true; s.ondragstart = (e) => h.drag(e, p); }
    if (h.drop) {
      s.ondragover = (e) => { e.preventDefault(); s.classList.add('over'); };
      s.ondragleave = () => s.classList.remove('over');
      s.ondrop = (e) => { e.preventDefault(); s.classList.remove('over'); h.drop(p); };
    }
    el.append(s);
  }
}

// ------------------------------------------------------------------ the D-50 data (.fmd5): the emulator's, and the samples for a new region
// kept in IndexedDB as { name, bytes (the FMD5 payload), id }; without one picked, the newest .fmd5 in the bank folder
let data = null;
async function setData(bytes, name) {
  const fm = B.parseFmd5(bytes);                               // (checks it; takes a region backup with its RES1 head too)
  const payload = B.buildFmd5(fm.pcm, fm.banks);
  data = { name, bytes: payload, id: `${B.crc32(payload).toString(16)}-${payload.length}` };
  await S.kvSet('data', data).catch(() => {});
  showData();
  return data;
}
async function getData() {
  if (data) return data;
  if (lib.fmd5.length) return setData(await readFile(lib.fmd5[0].path), lib.fmd5[0].path.split('/').pop());
  throw new Error('no D-50 data: pick your .fmd5 (the samples) with "D-50 data…"');
}
function showData() {
  $('dataname').textContent = data ? data.name : (lib.fmd5.length ? `${lib.fmd5[0].path.split('/').pop()} (from the folder)` : 'none');
}
$('datafile').onchange = async (e) => {
  const f = e.target.files && e.target.files[0];
  if (!f) return;
  try {
    await setData(new Uint8Array(await f.arrayBuffer()), f.name);
    say(`D-50 data ${f.name} kept in this browser.`, 'ok');
    if (emuLoaded) { emuUp = null; await emuReady(); say('The emulator runs with ' + f.name + '.', 'ok'); }
  } catch (err) { say(`${f.name}: ${err.message}`, 'bad'); }
  e.target.value = '';
};

// ------------------------------------------------------------------ drag and drop
let drag = null;
function dragPatch(e, src) { drag = { kind: 'patch', ...src }; e.dataTransfer.setData('text/plain', 'patch'); e.dataTransfer.effectAllowed = 'copy'; }
async function dragRaw() {
  if (drag.kind === 'patch' && drag.dev !== undefined) return dev.banks[drag.dev].raw.slice(drag.p * PATCH, drag.p * PATCH + PATCH);
  const raw = await bankBytes(drag.file);
  return drag.kind === 'patch' ? raw.slice(drag.p * PATCH, drag.p * PATCH + PATCH) : raw.slice();
}

// ------------------------------------------------------------------ the FM-1 over Web MIDI
const midi = { access: null, out: null, in: null, dev: 0, waiters: [] };
function onMessage(e) {
  const d = e.data;
  if (d[0] !== 0xF0) return;
  for (const w of [...midi.waiters]) w(d);
}
async function connect() {
  try {
    midi.access = midi.access || await navigator.requestMIDIAccess({ sysex: true });
  } catch (e) { return say('Web MIDI with SysEx was refused: allow it for this page (Chrome or Edge).', 'bad'); }
  const pick = (ports) => [...ports.values()].find((p) => /FM-1/.test(p.name));
  midi.out = pick(midi.access.outputs); midi.in = pick(midi.access.inputs);
  if (!midi.out || !midi.in) return say('No FM-1 among the MIDI ports: plug it in over USB.', 'bad');
  midi.in.onmidimessage = onMessage;
  say(`Found ${midi.out.name}; asking for its device number…`);
  const dev = await findDevice();
  if (dev < 0) return say('The FM-1 does not answer D-50 SysEx: is it running the D-50 firmware?', 'bad');
  midi.dev = dev;
  say(`Connected: ${midi.out.name}, MIDI channel ${dev + 1}.`, 'ok');
  ['read', 'backup'].forEach((id) => ($(id).disabled = false));
  midi.access.onstatechange = () => { if (midi.out && midi.out.state === 'disconnected') say('The FM-1 went away.', 'bad'); };
  await readFm1();
}
const sum7 = (a) => (128 - (a.reduce((s, x) => s + x, 0) & 0x7F)) & 0x7F;
const a3 = (a) => [(a >> 14) & 0x7F, (a >> 7) & 0x7F, a & 0x7F];
function rq1Msg(dev, at, size) { const b = [...a3(at), ...a3(size)]; return [0xF0, 0x41, dev, 0x14, 0x11, ...b, sum7(b), 0xF7]; }
function dt1Msgs(dev, at, bytes, chunk = 256) {
  const out = [];
  for (let o = 0; o < bytes.length; o += chunk) {
    const b = [...a3(at + o), ...bytes.subarray(o, o + chunk)];
    out.push([0xF0, 0x41, dev, 0x14, 0x12, ...b, sum7(b), 0xF7]);
  }
  return out;
}
function rq1(at, size, dev = midi.dev, idleMs = 1500) {        // the DT1s an RQ1 brings back, as one block
  return new Promise((resolve) => {
    const got = new Uint8Array(size); let have = 0, timer;
    const done = () => { midi.waiters = midi.waiters.filter((w) => w !== f); clearTimeout(timer); resolve(have >= size ? got : null); };
    const f = (d) => {
      if (d[1] !== 0x41 || d[2] !== dev || d[3] !== 0x14 || d[4] !== 0x12) return;
      const a = (d[5] << 14) | (d[6] << 7) | d[7], n = d.length - 10;
      if (a < at || a + n > at + size) return;
      got.set(d.subarray(8, 8 + n), a - at); have += n;
      clearTimeout(timer); timer = setTimeout(done, idleMs);
      if (have >= size) done();
    };
    midi.waiters.push(f);
    timer = setTimeout(done, idleMs);
    midi.out.send(rq1Msg(dev, at, size));
  });
}
async function findDevice() {
  for (let d = 0; d < 16; d++) if (await rq1(0, 1, d, 250)) return d;
  return -1;
}
async function selectBank(b) {
  const ch = midi.dev & 15;
  midi.out.send([0xB0 | ch, 0, b]); midi.out.send([0xC0 | ch, 0]);
  midi.bank = b;
  await sleep(400);
}
async function sendDt1(at, bytes, gap = 40, onStep) {
  const msgs = dt1Msgs(midi.dev, at, bytes);
  for (let k = 0; k < msgs.length; k++) { midi.out.send(msgs[k]); if (onStep) onStep(k + 1, msgs.length); await sleep(gap); }
}

// ------------------------------------------------------------------ the FM-1's banks in the page
const dev = { banks: [], orig: [], tab: 0, busy: false };
async function readAllBanks(progress) {
  const out = [];
  for (let b = 0; b < B.MAX_BANKS; b++) {
    await selectBank(b);
    const raw = await rq1(INTERNAL, BANK);
    if (!raw) throw new Error(`bank ${b + 1} did not come back`);
    if (b && eq(raw, out[b - 1])) break;                     // a bank select past the last bank is ignored: the same bank again
    out.push(raw);
    if (progress) progress(b + 1);
  }
  await selectBank(0);
  return out;
}
const eq = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
async function readFm1() {
  if (dev.busy) return;
  dev.busy = true;
  try {
    say('Reading the FM-1\'s banks…');
    const banks = await readAllBanks((n) => say(`Reading the FM-1: bank ${n}…`));
    dev.banks = banks.map((raw) => ({ raw, chg: new Set() }));
    dev.orig = banks.map((r) => r.slice());
    dev.tab = Math.min(dev.tab, dev.banks.length - 1);
    say(`Read ${banks.length} bank${banks.length > 1 ? 's' : ''} from the FM-1.`, 'ok');
    renderDev();
    return true;
  } catch (e) { say('Reading failed: ' + e.message, 'bad'); } finally { dev.busy = false; }
  return false;
}
function label(i) { return i ? String(i + 1) : 'I'; }
function changed() { return dev.banks.length !== dev.orig.length || dev.banks.some((b, i) => !dev.orig[i] || !eq(b.raw, dev.orig[i])); }
function renderDev() {
  const t = $('tabs'); t.textContent = '';
  dev.banks.forEach((b, i) => {
    const d = document.createElement('div');
    const isChg = !dev.orig[i] || !eq(b.raw, dev.orig[i]);
    d.className = 'tab' + (i === dev.tab ? ' sel' : '') + (isChg ? ' chg' : '');
    d.textContent = label(i) + (isChg ? ' •' : '');
    d.title = i ? `card bank ${i + 1} (the data region)` : 'bank I: the internal memory';
    d.onclick = () => { dev.tab = i; renderDev(); };
    d.ondragover = (e) => { if (drag && drag.kind === 'bank') { e.preventDefault(); d.classList.add('over'); } };
    d.ondragleave = () => d.classList.remove('over');
    d.ondrop = async (e) => { e.preventDefault(); d.classList.remove('over'); putBank(i, await dragRaw()); };
    t.append(d);
  });
  const b = dev.banks[dev.tab];
  if (b) grid($('devgrid'), b.raw, {
    cls: (p) => (dev.orig[dev.tab] && eq(b.raw.subarray(p * PATCH, p * PATCH + PATCH), dev.orig[dev.tab].subarray(p * PATCH, p * PATCH + PATCH)) ? '' : ' chg'),
    click: (p, s) => preview(b.raw, p, s),
    drag: (e, p) => { drag = { kind: 'patch', dev: dev.tab, p }; e.dataTransfer.setData('text/plain', 'patch'); },
    drop: async (p) => {
      if (!drag) return;
      const src = await dragRaw();
      if (src.length === PATCH) {
        b.raw.set(src, p * PATCH);
        renderDev();
        if ($('live').checked) await sendSlot(dev.tab, p);
      } else putBank(dev.tab, src);
    },
  });
  else $('devgrid').textContent = '';
  const ch = changed();
  $('write').disabled = !ch || !dev.banks.length; $('revert').disabled = !ch;
  $('addbank').disabled = !dev.banks.length || dev.banks.length >= B.MAX_BANKS;
  $('delbank').disabled = dev.tab === 0 || !dev.banks.length;
  $('sendbank').disabled = !dev.banks.length || !lib.cur;
  room();
}
function putBank(i, raw) { dev.banks[i].raw = raw.slice(); renderDev(); }

// one patch at a time (the "Send at once" box): a DT1 of its 448 bytes into the bank's slot, the bank chosen first, then a program
// change to it so it plays. Bank I keeps it (the FM-1 saves its internal memory): read back, the slot is no longer amber. A card bank
// (2..9) is kept the same way by a firmware since #112; an older one holds it only until another bank is chosen, so the slot stays
// amber: Write stores it in the data region, with any firmware.
const sendQ = [];
let sending = false;
async function sendSlot(i, p) {
  if (!midi.out || !dev.banks[i]) return;
  sendQ.push([i, p]);
  if (sending) return;
  sending = true;
  try {
    while (sendQ.length) {
      const [bi, sp] = sendQ.shift();
      const raw = dev.banks[bi].raw, patch = raw.slice(sp * PATCH, sp * PATCH + PATCH), name = `${label(bi)}-${num(sp)} ${nameOf(raw, sp)}`;
      await selectBank(bi);                                    // (always: the FM-1's own bank may have changed)
      await sendDt1(INTERNAL + sp * PATCH, patch, 40);
      midi.out.send([0xC0 | (midi.dev & 15), sp]);
      if (bi === 0) {
        await sleep(300);
        const back = await rq1(INTERNAL + sp * PATCH, PATCH);
        if (back && eq(back, patch)) {
          if (dev.orig[0]) dev.orig[0].set(patch, sp * PATCH);
          say(`Sent ${name}: stored in bank I.`, 'ok');
        } else say(`Sent ${name}, but it did not read back the same: try again or Write.`, 'bad');
      } else say(`Sent ${name}: playing on the FM-1, which keeps it (firmware since January 2027). With an older one, Write stores card banks (~2 min).`);
      renderDev();
    }
  } catch (e) { say('Sending failed: ' + e.message, 'bad'); } finally { sending = false; }
}
let roomSeq = 0;
async function room() {
  const seq = ++roomSeq, m = $('meter');
  if (!dev.banks.length) { m.firstChild.style.width = '0'; return; }
  let bytes = B.PCM_BYTES + 16 + 4;
  for (const b of dev.banks) bytes += 8 + (await B.deflateRaw(b.raw)).length;
  if (seq !== roomSeq) return;
  const pct = bytes / B.ROOM;
  m.firstChild.style.width = Math.min(100, pct * 100) + '%';
  m.classList.toggle('bad', pct > 1);
  m.title = `the data region: ${bytes} of ${B.ROOM} bytes (${(pct * 100).toFixed(1)} %)`;
  dev.fits = pct <= 1;
  $('devinfo').textContent = `${dev.banks.length} bank${dev.banks.length > 1 ? 's' : ''}; the data region ${(pct * 100).toFixed(1)} % full`
    + (pct > 1 ? ': too full, take a bank out.' : '. Changed slots are amber; Write sends them.');
}

// ------------------------------------------------------------------ write, back up, restore
function midiIo() {                                            // the FM-1's port for fm1res.js: its SysEx that is not D-50's
  const q = []; let wake = null;
  const f = (d) => { if (d[1] === 0x41) return; q.push(Array.from(d)); if (wake) { const w = wake; wake = null; w(); } };
  midi.waiters.push(f);
  return {
    send: (b) => midi.out.send(b),
    drain: () => { q.length = 0; },
    lost: () => midi.out.state === 'disconnected' || (midi.in && midi.in.state === 'disconnected'),
    async read(ms) {
      if (!q.length) {
        let t;
        await Promise.race([new Promise((r) => { wake = r; }), new Promise((r) => { t = setTimeout(r, ms); })]);
        clearTimeout(t); wake = null;
      }
      return q.shift() || null;
    },
    close: () => { midi.waiters = midi.waiters.filter((w) => w !== f); },
  };
}
async function writeDataRegion() {
  const d = await getData();
  say('Building the data region from the samples and the banks…');
  const pcm = B.parseFmd5(d.bytes).pcm;
  const banks = [];
  for (const b of dev.banks) banks.push({ rawLen: BANK, deflated: await B.deflateRaw(b.raw) });
  const reg = B.region(B.buildFmd5(pcm, banks));
  say(`Writing the data region (${dev.banks.length} banks, ${(reg.length / 1024) | 0} KB) into the FM-1: about two minutes…`);
  const io = midiIo();
  let code;
  progress(0);
  try {
    code = await writeRegion(io, reg, (pct) => {
      progress(pct);
      $('status').textContent = `Writing the data region: ${pct | 0} %`;
    }, { log: (t) => say(t) });
  } catch (e) {
    throw new Error(`the data region: ${e.message}`);
  } finally { io.close(); progress(null); }
  if (code) throw new Error(`the FM-1 did not take the data region: ${RES_ERRORS[code] || 'code ' + code}`);
  say('Data region written.', 'ok');
}
let armed = 0;
async function write() {
  if (!changed()) return;
  const regionChg = dev.banks.length !== dev.orig.length || dev.banks.some((b, i) => i && (!dev.orig[i] || !eq(b.raw, dev.orig[i])));
  if (regionChg && !dev.fits) return say('The banks do not fit in the data region: take one out.', 'bad');
  if (regionChg) { try { await getData(); } catch (e) { return say('Banks 2..9 need the samples: ' + e.message, 'bad'); } }
  if (Date.now() - armed > 6000) {
    armed = Date.now();
    $('write').textContent = 'Click again to write' + (regionChg ? ' (banks 2..9: ~2 min, stop playing)' : '');
    $('write').classList.add('danger');
    setTimeout(() => { $('write').textContent = 'Write changes to FM-1'; $('write').classList.remove('danger'); }, 6000);
    return;
  }
  armed = 0; $('write').textContent = 'Write changes to FM-1'; $('write').classList.remove('danger');
  dev.busy = true; ['write', 'read', 'backup'].forEach((id) => ($(id).disabled = true));
  let has = dev.orig;                                          // the banks as the FM-1 has them
  try {
    if (regionChg) {
      await writeDataRegion();
      await sleep(3000);
      has = await readAllBanks((n) => say(`Reading back: bank ${n}…`));
    }
    // bank I, and each card bank the FM-1 has kept itself (a firmware since #112: what SysEx or WRITE put there goes before the data
    // region's): by DT1, which it keeps
    for (let i = 0; i < dev.banks.length; i++) {
      if (has[i] && eq(has[i], dev.banks[i].raw)) continue;
      await selectBank(i);
      await sendDt1(INTERNAL, dev.banks[i].raw, 40, (k, n) => { say(`Writing bank ${label(i)}: ${k}/${n}`); progress((k * 100) / n); });
      progress(null);
      say(`Bank ${label(i)} written (the FM-1 keeps it in its flash).`, 'ok');
      await sleep(2500);                                       // (it saves once SysEx has been quiet for 1.5 s)
    }
    const want = dev.banks.map((b) => b.raw);                  // (reading puts what the FM-1 has in their place)
    dev.busy = false;
    if (!(await readFm1())) return;                            // (it has said why)
    const bad = want.map((raw, i) => (dev.banks[i] && eq(dev.banks[i].raw, raw) ? '' : label(i))).filter(Boolean);
    const ok = !bad.length && dev.banks.length === want.length;
    say('Written and read back from the FM-1: ' + (ok ? 'everything matches.' : bad.length ? `bank ${bad.join(', ')} differs.` : `it has ${dev.banks.length} banks, not ${want.length}.`), ok ? 'ok' : 'bad');
  } catch (e) {
    progress(null);
    say('Writing failed: ' + e.message, 'bad');
  } finally { dev.busy = false; renderDev(); ['read', 'backup'].forEach((id) => ($(id).disabled = !midi.out)); }
}
const pad = (n) => String(n).padStart(2, '0');
async function backup() {
  if (dev.busy) return;
  dev.busy = true;
  try {
    say('Backing up: reading every bank from the FM-1…');
    const raws = await readAllBanks((n) => say(`Backing up: bank ${n}…`));
    const t = new Date();
    const stamp = `${t.getFullYear()}-${pad(t.getMonth() + 1)}-${pad(t.getDate())} ${pad(t.getHours())}${pad(t.getMinutes())}${pad(t.getSeconds())}`;
    const at = `${t.getFullYear()}-${pad(t.getMonth() + 1)}-${pad(t.getDate())}T${pad(t.getHours())}:${pad(t.getMinutes())}:${pad(t.getSeconds())}`;
    const sub = `${stamp} FM-1`, man = { name: 'FM-1', at, banks: [] }, files = [];
    raws.forEach((raw, k) => {
      const lb = label(k), file = `${pad(k + 1)} ${lb}.syx`;
      files.push({ path: `${sub}/${file}`, bytes: toSyx(raw) });
      man.banks.push({ file, label: lb, names: B.names(raw) });
    });
    files.push({ path: `${sub}/manifest.json`, bytes: new TextEncoder().encode(JSON.stringify(man, null, 1)) });
    const h = lib.folder && lib.folder.handle;
    if (h && await S.permission(h, true, true) === 'granted') {
      for (const f of files) await S.writeFile(h, `${BACKUPS}/${f.path}`, f.bytes);
      say(`Backed up ${raws.length} banks to ${lib.folder.name}/${BACKUPS}/${sub}`, 'ok');
      const msg = $('status').textContent;
      lib.folder = await S.walkHandle(h);
      await scan();
      say(msg, 'ok');
    } else {
      S.download(S.zip(files), `FM-1 backup ${stamp}.zip`);
      lib.session.unshift({ ...man, dir: `${BACKUPS}/${sub}`, raws });
      renderLib();
      say(`Backed up ${raws.length} banks: FM-1 backup ${stamp}.zip downloaded (unzip it into "${BACKUPS}" in your bank folder to keep it listed).`, 'ok');
    }
  } catch (e) { say('Backup failed: ' + e.message, 'bad'); } finally { dev.busy = false; }
}
async function stageRestore(bk) {
  if (!dev.banks.length) return say('Connect and read the FM-1 first, then restore.', 'bad');
  const raws = [];
  try { for (const f of bk.banks) raws.push(await bankBytes(`${bk.dir}/${f.file}`)); } catch (e) { return say('The backup does not read: ' + e.message, 'bad'); }
  dev.banks = raws.map((raw) => ({ raw: raw.slice(), chg: new Set() }));
  dev.tab = 0;
  renderDev();
  say(`The backup of ${String(bk.at).replace('T', ' ')} is staged (${raws.length} banks): Write puts it into the FM-1.`, 'ok');
}

// ------------------------------------------------------------------ preview: the emulator or the FM-1
const emu = $('emu');
let emuLoaded = false, emuUp = null;
function emuSend(bytes) { emu.contentWindow && emu.contentWindow.postMessage({ d50: 'midi', bytes: [...bytes] }, location.origin); }
function toTarget(bytes) {
  if ($('target').value === 'dev') { if (midi.out) midi.out.send(bytes); }
  else emuSend(bytes);
}
const frameLoaded = () => new Promise((r) => {
  if (emu.contentDocument && emu.contentDocument.readyState === 'complete' && emu.contentDocument.getElementById('start')) return r();
  emu.addEventListener('load', () => r(), { once: true });
});
function ping(ms = 600) {                                     // the bridge answers once the emulator runs (app.js attach)
  return new Promise((r) => {
    const f = (e) => { if (e.source === emu.contentWindow && e.data && e.data.d50 === 'state') { removeEventListener('message', f); r(true); } };
    addEventListener('message', f);
    emu.contentWindow.postMessage({ d50: 'ping' }, location.origin);
    setTimeout(() => { removeEventListener('message', f); r(false); }, ms);
  });
}
async function startEmu() {                                    // its Start button, then until the bridge answers
  await frameLoaded();
  const st = emu.contentDocument.getElementById('start'), go = emu.contentDocument.getElementById('go');
  if (st && !st.hidden && go) go.click();               // its "Switch on"
  for (let i = 0; i < 30; i++) if (await ping()) return true;
  return false;
}
async function putEmuData(d) {
  const reloaded = new Promise((r) => emu.addEventListener('load', () => r(), { once: true }));
  emu.contentWindow.postMessage({ d50: 'data', bytes: d.bytes.slice(), name: d.name }, location.origin);
  await reloaded;
  localStorage.setItem('d50lib-emu-data', d.id);
}
function emuReady() {                                          // the emulator running with the D-50 data, once
  if (!emuUp) emuUp = (async () => {
    openEmu();
    say('Starting the emulator…');
    if (!(await startEmu())) throw new Error('the emulator did not start: press its Start button');
    const d = await getData();
    if (localStorage.getItem('d50lib-emu-data') !== d.id) {
      say(`Putting the D-50 data (${d.name}) into the emulator (once)…`);
      await putEmuData(d);
      if (!(await startEmu())) throw new Error('the emulator did not start again: press its Start button');
    }
    return true;
  })().catch((e) => { emuUp = null; throw e; });
  return emuUp;
}
let lastSlot = null;
async function preview(raw, p, slotEl) {
  const patch = raw.subarray(p * PATCH, p * PATCH + PATCH);
  const toDev = $('target').value === 'dev';
  if (toDev && !midi.out) return say('Connect the FM-1 first, or preview on the emulator.', 'bad');
  if (!toDev) { try { await emuReady(); } catch (e) { return say(e.message, 'bad'); } }
  const devId = toDev ? midi.dev : 0;
  for (const m of dt1Msgs(devId, 0, patch)) toTarget(m);
  if (lastSlot) lastSlot.classList.remove('playing');
  if (slotEl) { slotEl.classList.add('playing'); lastSlot = slotEl; }
  say(`Preview ${num(p)} ${nameOf(raw, p)} on the ${toDev ? 'FM-1' : 'emulator'}.`);
  if ($('autoplay').checked) {
    await sleep(80);
    const ch = toDev ? midi.dev & 15 : 0, notes = [60, 64, 67];
    notes.forEach((n) => toTarget([0x90 | ch, n, 100]));
    await sleep(1200);
    notes.forEach((n) => toTarget([0x80 | ch, n, 0]));
  }
}
function openEmu() {
  if (!emuLoaded) { emu.src = 'emu/index.html'; emuLoaded = true; }
  $('emuwrap').classList.add('open'); $('emutoggle').textContent = 'Hide emulator';
}
$('emutoggle').onclick = () => {
  if ($('emuwrap').classList.contains('open')) { $('emuwrap').classList.remove('open'); $('emutoggle').textContent = 'Show emulator'; }
  else openEmu();
};
$('emudata').onclick = () => $('datafile').click();

// the keyboard: on screen and the computer's keys
const KEYS = 'awsedftgyhujk';
const keysEl = $('keys'), down = new Set();
function note(n, on) {
  const ch = $('target').value === 'dev' ? midi.dev & 15 : 0;
  toTarget(on ? [0x90 | ch, n, 100] : [0x80 | ch, n, 0]);
  const k = keysEl.querySelector(`[data-n="${n}"]`); if (k) k.classList.toggle('on', on);
}
const base = () => 12 * (+$('oct').value + 1);
function drawKeys() {
  keysEl.textContent = ''; let x = 0;
  for (let i = 0; i < 25; i++) {
    const n = base() + i, black = [1, 3, 6, 8, 10].includes(i % 12), k = document.createElement('div');
    k.dataset.n = n;
    if (black) { k.className = 'b'; k.style.left = x * 22 - 8 + 'px'; } else x++;
    k.onpointerdown = (e) => { k.setPointerCapture(e.pointerId); note(n, true); };
    k.onpointerup = k.onpointercancel = () => note(n, false);
    keysEl.append(k);
  }
}
$('oct').onchange = drawKeys; drawKeys();
addEventListener('keydown', (e) => {
  if (e.repeat || e.target.tagName === 'INPUT' || e.metaKey || e.ctrlKey) return;
  const i = KEYS.indexOf(e.key.toLowerCase()); if (i < 0 || down.has(i)) return;
  down.add(i); note(base() + i, true);
});
addEventListener('keyup', (e) => { const i = KEYS.indexOf(e.key.toLowerCase()); if (down.delete(i)) note(base() + i, false); });

// ------------------------------------------------------------------ the buttons
$('connect').onclick = connect;
$('read').onclick = readFm1;
$('backup').onclick = backup;
$('write').onclick = write;
$('revert').onclick = () => { dev.banks = dev.orig.map((raw) => ({ raw: raw.slice(), chg: new Set() })); dev.tab = 0; renderDev(); say('Changes undone.'); };
$('addbank').onclick = () => { dev.banks.push({ raw: dev.banks[dev.tab].raw.slice(), chg: new Set() }); dev.tab = dev.banks.length - 1; renderDev(); };
$('delbank').onclick = () => { if (dev.tab) { dev.banks.splice(dev.tab, 1); dev.tab = Math.min(dev.tab, dev.banks.length - 1); renderDev(); } };
$('sendbank').onclick = async () => { if (lib.cur && dev.banks.length) putBank(dev.tab, await bankBytes(lib.cur)); };
$('q').oninput = renderLib;
$('rescan').onclick = rescan;
$('pickdir').onclick = pickFolder;
$('dirinput').onchange = async (e) => {
  if (!e.target.files || !e.target.files.length) return;
  await S.kvDel('dir').catch(() => {});
  try { await openFolder(S.fromFileList(e.target.files)); } catch (err) { say('Reading the folder failed: ' + err.message, 'bad'); }
  e.target.value = '';
};
addEventListener('beforeunload', (e) => { if (changed()) { e.preventDefault(); e.returnValue = ''; } });

// ------------------------------------------------------------------ start: the kept folder and data; offline (sw.js)
async function init() {
  if ('serviceWorker' in navigator && window.isSecureContext) navigator.serviceWorker.register('sw.js').catch(() => {});
  data = await S.kvGet('data').catch(() => null) || null;
  showData();
  const h = await S.kvGet('dir').catch(() => null);
  if (!h) { welcome(null); say('Pick your bank folder to start.'); return; }
  if (await S.permission(h).catch(() => 'denied') === 'granted') {
    try { await openFolder(await S.walkHandle(h)); return; } catch (e) { say('Reading the folder failed: ' + e.message, 'bad'); }
  }
  welcome(h);
  say(`Open ${h.name} again to see its banks.`);
}
init();
