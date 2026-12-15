// The D-50 librarian (tools/librarian): the banks on this computer (roms/banks, collect.py), a preview in the FM-1 emulator or on the
// FM-1, the FM-1's banks read and written over Web MIDI (Roland DT1 / RQ1, d50/d50.cpp), backups, and the data region (banks 2..9) written
// by the local server through fm1-base's tools/fm1_resources.py.
const B = D50B;                                   // (d50banks.js: a global of the classic script before this one)
const $ = (id) => document.getElementById(id);
const PATCH = 448, BANK = B.BANK, INTERNAL = 0x8000;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const num = (p) => `${((p >> 3) + 1)}${(p & 7) + 1}`;                 // the D-50's 11..88
const nameOf = (raw, p) => B.patchName(raw, p) || '(no name)';

function say(msg, kind = '') {
  const s = $('status'); s.textContent = msg; s.className = kind;
  const l = $('log'); l.textContent = `${new Date().toLocaleTimeString()} ${msg}\n` + l.textContent.slice(0, 4000);
}
async function api(path, opt) {
  const r = await fetch(path, opt);
  if (!r.ok) { let e = r.statusText; try { const j = await r.json(); e = j.error || j.log || e; } catch {} throw new Error(e); }
  return r;
}

// ------------------------------------------------------------------ the library
const lib = { index: [], cache: new Map(), cur: null, backups: [] };
async function loadIndex() {
  lib.index = (await (await api('/api/banks')).json()).banks;
  lib.backups = await (await api('/api/backups')).json();
  renderLib();
}
async function bankBytes(file) {
  if (!lib.cache.has(file)) {
    const d = new Uint8Array(await (await api('/api/file?f=' + encodeURIComponent(file))).arrayBuffer());
    lib.cache.set(file, B.readBank(d).raw);
  }
  return lib.cache.get(file);
}
function renderLib() {
  const q = $('q').value.trim().toLowerCase(), el = $('lib');
  el.textContent = '';
  if (q.length >= 2) {                                         // patch names across every bank
    let n = 0;
    for (const b of lib.index) {
      const bankHit = b.file.toLowerCase().includes(q);
      b.names.forEach((nm, p) => {
        if (n > 400 || !(bankHit || nm.toLowerCase().includes(q))) return;
        n++;
        const d = document.createElement('div');
        d.className = 'hit'; d.innerHTML = `${esc(nm)} <small>${esc(b.file.replace(/\.syx$/, ''))} ${num(p)}</small>`;
        d.onclick = () => openBank(b.file, p);
        d.draggable = true; d.ondragstart = (e) => dragPatch(e, { file: b.file, p });
        el.append(d);
      });
    }
    if (!n) el.innerHTML = '<div class="info">Nothing found.</div>';
    return;
  }
  const groups = new Map();
  for (const b of lib.index) { const g = b.group.split('/')[0]; if (!groups.has(g)) groups.set(g, []); groups.get(g).push(b); }
  if (lib.backups.length) groups.set('FM-1 backups', null);
  for (const [g, list] of groups) {
    const det = document.createElement('details');
    det.innerHTML = `<summary>${esc(g)} <small>(${list ? list.length : lib.backups.length})</small></summary>`;
    if (list) for (const b of list) det.append(bankRow(b.file, b.file.slice(g.length + 1).replace(/\.syx$/, '')));
    else for (const bk of lib.backups) {
      const row = document.createElement('div');
      row.className = 'bank'; row.style.paddingLeft = '14px';
      row.innerHTML = `<b>${esc(bk.at.replace('T', ' '))}</b> ${esc(bk.name)} <button>Restore…</button>`;
      row.querySelector('button').onclick = (e) => { e.stopPropagation(); stageRestore(bk); };
      det.append(row);
      bk.banks.forEach((f, k) => det.append(bankRow(`${bk.dir}/${f.file}`, `  ${k ? k + 1 : 'I'}: ${f.names[0]}…`)));
    }
    el.append(det);
  }
}
function bankRow(file, label) {
  const d = document.createElement('div');
  d.className = 'bank' + (lib.cur === file ? ' sel' : ''); d.textContent = label; d.title = file;
  d.onclick = () => openBank(file);
  d.draggable = true; d.ondragstart = (e) => { drag = { kind: 'bank', file }; e.dataTransfer.setData('text/plain', file); };
  return d;
}
async function openBank(file, flash) {
  lib.cur = file;
  const raw = await bankBytes(file);
  $('libtitle').textContent = file.replace(/\.syx$/, '').split('/').slice(-2).join(' / ');
  $('libinfo').textContent = 'Click a patch to hear it, drag it onto an FM-1 slot (or the bank onto an FM-1 tab).';
  $('sendbank').disabled = !dev.banks.length;
  grid($('libgrid'), raw, {
    click: (p) => preview(raw, p),
    drag: (e, p) => dragPatch(e, { file, p }),
  });
  document.querySelectorAll('#lib .bank').forEach((b) => b.classList.toggle('sel', b.title === file));
  if (flash !== undefined) { const s = $('libgrid').children[flash]; s.scrollIntoView({ block: 'center' }); preview(raw, flash, s); }
}
const esc = (s) => s.replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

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
  } catch (e) { say('Reading failed: ' + e.message, 'bad'); } finally { dev.busy = false; }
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
      if (src.length === PATCH) b.raw.set(src, p * PATCH);
      else putBank(dev.tab, src);
      renderDev();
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
let armed = 0;
async function write() {
  if (!changed()) return;
  const regionChg = dev.banks.length !== dev.orig.length || dev.banks.some((b, i) => i && (!dev.orig[i] || !eq(b.raw, dev.orig[i])));
  const intChg = !dev.orig[0] || !eq(dev.banks[0].raw, dev.orig[0]);
  if (regionChg && !dev.fits) return say('The banks do not fit in the data region: take one out.', 'bad');
  if (Date.now() - armed > 6000) {
    armed = Date.now();
    $('write').textContent = 'Click again to write' + (regionChg ? ' (banks 2..9: ~2 min, stop playing)' : '');
    $('write').classList.add('danger');
    setTimeout(() => { $('write').textContent = 'Write changes to FM-1'; $('write').classList.remove('danger'); }, 6000);
    return;
  }
  armed = 0; $('write').textContent = 'Write changes to FM-1'; $('write').classList.remove('danger');
  dev.busy = true; ['write', 'read', 'backup'].forEach((id) => ($(id).disabled = true));
  try {
    if (regionChg) {
      say('Building the data region from the samples and the banks…');
      const pcm = new Uint8Array(await (await api('/api/pcm')).arrayBuffer());
      const banks = [];
      for (const b of dev.banks) banks.push({ rawLen: BANK, deflated: await B.deflateRaw(b.raw) });
      const reg = B.region(B.buildFmd5(pcm, banks));
      say(`Writing the data region (${dev.banks.length} banks, ${(reg.length / 1024) | 0} KB) into the FM-1: about two minutes…`);
      const r = await api('/api/region', { method: 'POST', body: reg });
      const j = await r.json();
      say('Data region written. ' + (j.log || '').split('\n').pop(), 'ok');
      await sleep(3000);
    }
    if (intChg) {
      await selectBank(0);
      await sendDt1(INTERNAL, dev.banks[0].raw, 40, (k, n) => say(`Writing bank I: ${k}/${n}`));
      say('Bank I written (the FM-1 keeps it in its flash).', 'ok');
      await sleep(1500);
    }
    dev.busy = false;
    await readFm1();
    say('Written and read back from the FM-1: ' + (changed() ? 'it differs — check the amber slots.' : 'everything matches.'), changed() ? 'bad' : 'ok');
  } catch (e) {
    say('Writing failed: ' + e.message, 'bad');
  } finally { dev.busy = false; renderDev(); ['read', 'backup'].forEach((id) => ($(id).disabled = !midi.out)); }
}
async function backup() {
  if (dev.busy) return;
  dev.busy = true;
  try {
    say('Backing up: reading every bank from the FM-1…');
    const banks = await readAllBanks((n) => say(`Backing up: bank ${n}…`));
    const body = { banks: banks.map((raw, i) => ({ label: label(i), raw: btoa(String.fromCharCode(...raw)) })) };
    const j = await (await api('/api/backup?name=FM-1', { method: 'POST', body: JSON.stringify(body) })).json();
    say(`Backed up ${j.banks} banks to roms/banks/${j.dir}`, 'ok');
    await loadIndex();
  } catch (e) { say('Backup failed: ' + e.message, 'bad'); } finally { dev.busy = false; }
}
async function stageRestore(bk) {
  if (!dev.banks.length) return say('Connect and read the FM-1 first, then restore.', 'bad');
  const raws = [];
  for (const f of bk.banks) raws.push(await bankBytes(`${bk.dir}/${f.file}`));
  dev.banks = raws.map((raw) => ({ raw: raw.slice(), chg: new Set() }));
  dev.tab = 0;
  renderDev();
  say(`The backup of ${bk.at.replace('T', ' ')} is staged (${raws.length} banks): Write puts it into the FM-1.`, 'ok');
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
async function putEmuData() {
  const d = new Uint8Array(await (await api('/api/data')).arrayBuffer());
  const reloaded = new Promise((r) => emu.addEventListener('load', () => r(), { once: true }));
  emu.contentWindow.postMessage({ d50: 'data', bytes: d, name: 'roms/out' }, location.origin);
  await reloaded;
  localStorage.setItem('d50lib-emu-data', '1');
}
function emuReady() {                                          // the emulator running with the D-50 data, once
  if (!emuUp) emuUp = (async () => {
    openEmu();
    say('Starting the emulator…');
    if (!(await startEmu())) throw new Error('the emulator did not start: press its Start button');
    if (!localStorage.getItem('d50lib-emu-data')) {
      say('Putting the D-50 data into the emulator (once)…');
      await putEmuData();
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
  if (!emuLoaded) { emu.src = '/emu/index.html'; emuLoaded = true; }
  $('emuwrap').classList.add('open'); $('emutoggle').textContent = 'Hide emulator';
}
$('emutoggle').onclick = () => {
  if ($('emuwrap').classList.contains('open')) { $('emuwrap').classList.remove('open'); $('emutoggle').textContent = 'Show emulator'; }
  else openEmu();
};
$('emudata').onclick = async () => {
  try {
    openEmu();
    if (!(await startEmu())) throw new Error('the emulator did not start: press its Start button');
    await putEmuData();
    emuUp = null;
    await emuReady();
    say('The emulator runs with the D-50 data (roms/out).', 'ok');
  } catch (e) { say('Emulator: ' + e.message, 'bad'); }
};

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
$('rescan').onclick = async () => {
  $('rescan').disabled = true; say('Looking for D-50 banks on this Mac (a minute)…');
  try { const j = await (await api('/api/collect', { method: 'POST' })).json(); say(j.log.split('\n').pop(), 'ok'); await loadIndex(); }
  catch (e) { say('Rescan failed: ' + e.message, 'bad'); } finally { $('rescan').disabled = false; }
};
addEventListener('beforeunload', (e) => { if (changed()) { e.preventDefault(); e.returnValue = ''; } });
loadIndex().then(() => say(`${lib.index.length} banks in the library. Connect the FM-1 to see its banks.`)).catch((e) => say(e.message, 'bad'));
