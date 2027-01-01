// Drives the built librarian (tools/librarian/dist/, build_web.py) in headless Chrome, served by a small static server of its own on
// 127.0.0.1:8652, against a simulated FM-1: a fake Web MIDI port that answers D-50 RQ1s, takes DT1s, bank select and program change,
// keeps every bank written by SysEx as the firmware does (before the region's: #112), and plays the device's side of fm1-base's
// resource-region write (handshake, RES_REQ, read requests, the OK / FAIL report; device/res.c), applying the region's banks. The bank folder is roms/banks copied into the browser's private file system (a real
// directory handle, returned by a stand-in showDirectoryPicker), then a few banks through <input webkitdirectory>.
// Checks: the folder read (index.json) and reopened after a reload, the D-50 data picked, connect, read, drag and drop, the write
// (bank I by DT1, banks 2..9 by the region protocol, read back matching), the FM-1 playing (refused), backup into the folder and
// restore, the emulator preview, the fallback folder (parsed, deduplicated), backup as a .zip download, offline after a reload.
// Prints PASS/FAIL lines.     python3 tools/librarian/build_web.py && node tools/librarian/test_librarian_cdp.js
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), http = require('http');
const { spawn, execFileSync } = require('child_process');
const B = require('../bank_picker/d50banks.js');
const CHROME = process.env.CHROME || '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const PORT = 8652, CDP = 9336;
const URL0 = `http://127.0.0.1:${PORT}/`;
const DIST = path.resolve(__dirname, 'dist');
const BANKS = path.resolve(__dirname, '../../roms/banks');
const OUT = path.resolve(__dirname, '../../roms/out');
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} ${what}`); if (!ok) failed++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// the static server: dist/ as a host would serve it, and (for this test only) the bank folder's files under /__t/
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.json': 'application/json', '.wasm': 'application/wasm', '.png': 'image/png' };
function listBanks() {
  const out = [];
  const walk = (d, pre) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
    if (e.name.startsWith('.') || e.name === 'FM-1 backups') continue;
    if (e.isDirectory()) walk(path.join(d, e.name), pre + e.name + '/');
    else if (/\.syx$/.test(e.name) || (pre === '' && e.name === 'index.json')) out.push(pre + e.name);
  } };
  walk(BANKS, '');
  return out;
}
const server = http.createServer((req, res) => {
  const u = decodeURIComponent(req.url.split('?')[0]);
  let p;
  if (u === '/__t/list') { res.writeHead(200, { 'Content-Type': 'application/json' }); return res.end(JSON.stringify(listBanks())); }
  if (u.startsWith('/__t/banks/')) p = path.join(BANKS, u.slice(11));
  else p = path.join(DIST, u.endsWith('/') ? u + 'index.html' : u);
  if (!p.startsWith(BANKS) && !p.startsWith(DIST)) { res.writeHead(403); return res.end(); }
  fs.readFile(p, (err, d) => {
    if (err) { res.writeHead(404); return res.end(); }
    res.writeHead(200, { 'Content-Type': TYPES[path.extname(p)] || 'application/octet-stream', 'Cache-Control': 'no-cache' });
    res.end(d);
  });
});

// the fake FM-1, run in the page before its scripts
const FAKE = `(() => {
  const BANK = 28672;
  const st = window.__fm1 = { banks: [], cur: 0, asked: 0, dev: 3, dt1: 0, region: null, reads: 0, playing: false, resCode: null, hs: 0, kept: new Set() };
  const listeners = [];
  const reply = (bytes) => setTimeout(() => listeners.forEach((f) => f({ data: Uint8Array.from(bytes) })), 1);
  const sum7 = (a) => (128 - (a.reduce((s, x) => s + x, 0) & 127)) & 127;
  const a3 = (a) => [(a >> 14) & 127, (a >> 7) & 127, a & 127];
  const temp = new Uint8Array(448);
  // the update framing (fm1-base ota.c): F0, 7-bit packed bytes, F7
  const pack7 = (d) => { const o = []; let acc = 0, nb = 0; for (const b of d) { acc |= b << nb; nb += 8; while (nb >= 7) { o.push(acc & 127); acc >>>= 7; nb -= 7; } } if (nb) o.push(acc & 127); return o; };
  const unpack7 = (s) => { const o = []; let acc = 0, nb = 0; for (const b of s) { acc |= (b & 127) << nb; nb += 7; while (nb >= 8) { o.push(acc & 255); acc >>>= 8; nb -= 8; } } return o; };
  const rd32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
  const HS = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7];
  const ident = (txt) => { const d = [0, 0x59, 0x11, 27, 0, 0]; for (let i = 0; i < 27; i++) d.push(i < txt.length ? txt.charCodeAt(i) : 0); d.push(0); return [0xF0, ...pack7(d), 0xF7]; };
  const request = (addr, n) => { const u = [0, 0x59, 0x30, 8, 0, 0, 0, addr & 255, (addr >>> 8) & 255, (addr >>> 16) & 255, (addr >>> 24) & 255, n & 255, (n >> 8) & 255, 0];
    let s = 0; for (let i = 6; i < 14; i++) s += u[i]; u.push(~s & 255); reply([0xF0, ...pack7(u), 0xF7]); };
  let res = null;
  async function apply(buf) {                  // the region's banks become banks 2..N (bank I is the internal memory)
    const p = D50B.parseFmd5(buf), banks = [st.banks[0]];
    for (let k = 1; k < p.banks.length; k++) banks.push(st.kept.has(k) && st.banks[k] ? st.banks[k] : await D50B.inflateRaw(p.banks[k].deflated));
    st.banks = banks;
  }
  function frameIn(m) {
    const u = unpack7(m.slice(1, -1));
    if (u[0] !== 0 || u[1] !== 0x59) return;
    if (u[2] === 0x44) {                       // RES_REQ: length, CRC-32
      const len = rd32(u, 6), crc = rd32(u, 10);
      if (st.playing) { res = { done: true }; return request(0xCF00000A, 8); }
      res = { len, crc, buf: new Uint8Array(len), off: 0 };
      setTimeout(() => request(0, Math.min(512, len)), 30);   // (the erase first)
    } else if (u[2] === 0x30 && res) {         // the host's answer to a read
      const addr = rd32(u, 7), n = u[11] | (u[12] << 8);
      let s = 0; for (let i = 6; i < u.length - 1; i++) s += u[i];
      if ((~s & 255) !== u[u.length - 1]) { st.resCode = 'bad checksum'; return; }
      if ((addr & 0xFF000000) >>> 0 >= 0xC0000000) { st.resCode = addr === 0xC0000000 ? 0 : addr & 0xFFFF; res = null; return; }
      res.buf.set(u.slice(14, 14 + n), addr); res.off = addr + n; st.reads++;
      if (res.off < res.len) return request(res.off, Math.min(512, res.len - res.off));
      if (D50B.crc32(res.buf) !== res.crc) return request(0xCF000016, 8);
      st.region = res.buf;
      apply(res.buf).then(() => request(0xC0000000, 8), () => request(0xCF000016, 8));
    }
  }
  const out = { name: 'D-50 FM-1', state: 'connected', send(m) {
    m = Array.from(m);
    if (m.length === HS.length && m.every((x, i) => x === HS[i])) { st.hs++; return reply(ident('D50_7000001')); }
    if ((m[0] & 0xF0) === 0xB0 && m[1] === 0) st.asked = m[2];
    else if ((m[0] & 0xF0) === 0xC0) { if (st.asked < st.banks.length) st.cur = st.asked; }
    else if (m[0] === 0xF0 && m[1] === 0x00) frameIn(m);
    else if (m[0] === 0xF0 && m[1] === 0x41 && m[3] === 0x14 && m[2] === st.dev) {
      const at = (m[5] << 14) | (m[6] << 7) | m[7];
      if (m[4] === 0x11) {
        const size = (m[8] << 14) | (m[9] << 7) | m[10];
        const mem = at >= 0x8000 ? st.banks[st.cur] : temp, off = at >= 0x8000 ? at - 0x8000 : at;
        for (let o = 0; o < size; o += 256) {
          const n = Math.min(256, size - o), b = [...a3(at + o), ...mem.subarray(off + o, off + o + n)];
          reply([0xF0, 0x41, st.dev, 0x14, 0x12, ...b, sum7(b), 0xF7]);
        }
      } else if (m[4] === 0x12) {
        const data = m.slice(8, -2);
        if (at >= 0x8000) { st.banks[st.cur].set(data, at - 0x8000); st.kept.add(st.cur); } else temp.set(data, at);
        st.dt1++;
      }
    }
  } };
  const inp = { name: 'D-50 FM-1', set onmidimessage(f) { listeners.push(f); } };
  navigator.requestMIDIAccess = async () => ({ outputs: new Map([['o', out]]), inputs: new Map([['i', inp]]), set onstatechange(f) {} });
  // the folder picker: a real directory handle, in the browser's private file system
  window.showDirectoryPicker = async () => (await navigator.storage.getDirectory()).getDirectoryHandle('banks', { create: true });
})();`;

(async () => {
  if (!fs.existsSync(path.join(DIST, 'index.html'))) { console.log('FAIL no dist/: run python3 tools/librarian/build_web.py'); process.exit(1); }
  await new Promise((r) => server.listen(PORT, '127.0.0.1', r));
  const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'd50lib-'));
  const dl = fs.mkdtempSync(path.join(os.tmpdir(), 'd50lib-dl-'));
  const small = fs.mkdtempSync(path.join(os.tmpdir(), 'd50lib-folder-'));
  const chrome = spawn(CHROME, ['--headless=new', `--remote-debugging-port=${CDP}`, `--user-data-dir=${prof}`, '--no-first-run',
    '--autoplay-policy=no-user-gesture-required', 'about:blank'], { stdio: 'ignore' });
  let ws;
  for (let i = 0; i < 50 && !ws; i++) {
    await sleep(200);
    try { const t = await (await fetch(`http://127.0.0.1:${CDP}/json`)).json(); const pg = t.find((x) => x.type === 'page'); if (pg) ws = pg.webSocketDebuggerUrl; } catch {}
  }
  const sock = new WebSocket(ws);
  await new Promise((r) => sock.addEventListener('open', r));
  let id = 0; const waits = new Map(); const errors = [];
  sock.addEventListener('message', (m) => {
    const d = JSON.parse(m.data);
    if (d.id && waits.has(d.id)) { waits.get(d.id)(d); waits.delete(d.id); }
    if (d.method === 'Runtime.exceptionThrown') errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text);
    if (d.method === 'Page.javascriptDialogOpening') cmd('Page.handleJavaScriptDialog', { accept: true });
  });
  const cmd = (method, params = {}) => new Promise((r) => { const i = ++id; waits.set(i, r); sock.send(JSON.stringify({ id: i, method, params })); });
  const ev = async (expr) => { const r = await cmd('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); if (r.result?.exceptionDetails) errors.push(expr.slice(0, 80) + ': ' + (r.result.exceptionDetails.exception?.description || r.result.exceptionDetails.text).slice(0, 200)); return r.result?.result?.value; };
  const until = async (expr, ms = 20000) => { const end = Date.now() + ms; while (Date.now() < end) { if (await ev(`(() => { try { return ${expr}; } catch { return false; } })()`)) return true; await sleep(150); } return false; };
  const status = () => ev(`document.getElementById('status').textContent`);
  const setFiles = async (sel, files) => {
    const r = await cmd('Runtime.evaluate', { expression: `document.querySelector(${JSON.stringify(sel)})` });
    return cmd('DOM.setFileInputFiles', { objectId: r.result.result.objectId, files });
  };
  const click = (sel) => ev(`document.querySelector(${JSON.stringify(sel)}).click()`);
  const drag = (from, to) => ev(`(() => { const dt = new DataTransfer(); ${from}.dispatchEvent(new DragEvent('dragstart', { dataTransfer: dt, bubbles: true }));
    const t = ${to}; t.dispatchEvent(new DragEvent('dragover', { dataTransfer: dt, bubbles: true, cancelable: true })); t.dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true, cancelable: true })); return true; })()`);
  const writeTwice = async () => { await click('#write'); await sleep(200); await click('#write'); };
  try {
    await cmd('Runtime.enable'); await cmd('Page.enable'); await cmd('DOM.enable');
    await cmd('Browser.setDownloadBehavior', { behavior: 'allow', downloadPath: dl });
    await cmd('Page.addScriptToEvaluateOnNewDocument', { source: FAKE });
    await cmd('Page.navigate', { url: URL0 });
    check(await until(`document.getElementById('status').textContent.startsWith('Pick your bank folder')`), 'first visit: asks for the bank folder');

    // the bank folder: roms/banks copied into the private file system, then picked
    const idx = JSON.parse(fs.readFileSync(path.join(BANKS, 'index.json'), 'utf8')).banks;
    const copied = await ev(`(async () => { const root = await (await navigator.storage.getDirectory()).getDirectoryHandle('banks', { create: true });
      const list = await (await fetch('/__t/list')).json(); let n = 0;
      await Promise.all(list.map(async (p) => { const parts = p.split('/'); let d = root;
        for (const x of parts.slice(0, -1)) d = await d.getDirectoryHandle(x, { create: true });
        const w = await (await d.getFileHandle(parts[parts.length - 1], { create: true })).createWritable();
        await w.write(await (await fetch('/__t/banks/' + p.split('/').map(encodeURIComponent).join('/'))).arrayBuffer()); await w.close(); n++; }));
      return n; })()`);
    check(copied === idx.length + 1, `the test folder: ${copied} files (index.json and ${idx.length} banks)`);
    await click('#pickdir');
    check(await until(`/^\\d+ banks in banks/.test(document.getElementById('status').textContent)`, 60000), 'the picked folder is read: ' + await status());
    const listed = await ev(`[...document.querySelectorAll('#lib summary small')].reduce((s, x) => s + +x.textContent.replace(/\\D/g, ''), 0)`);
    check(listed === new Set(idx.map((b) => b.sha1)).size, `the library lists every bank (${listed})`);

    // a reload: the folder is opened again from IndexedDB, and the service worker takes the page
    await cmd('Page.reload');
    check(await until(`/^\\d+ banks in banks/.test(document.getElementById('status').textContent)`, 60000), 'reload: the kept folder opens again');
    check(await until(`!!navigator.serviceWorker.controller`, 15000), 'the service worker controls the page');

    // the D-50 data, picked once
    const fmd5 = fs.readdirSync(OUT).filter((f) => f.endsWith('.fmd5')).map((f) => path.join(OUT, f)).sort((a, b) => fs.statSync(b).mtimeMs - fs.statSync(a).mtimeMs)[0];
    const sf = await setFiles('#datafile', [fmd5]);
    check(await until(`document.getElementById('dataname').textContent === ${JSON.stringify(path.basename(fmd5))}`), `D-50 data picked: ${path.basename(fmd5)}`
      + (sf.error ? ' ' + JSON.stringify(sf.error) : '') + ' / ' + await status());

    // the fake FM-1's banks: three of the library
    const files = idx.slice(0, 4).map((b) => b.file);
    await ev(`(async () => { for (const f of ${JSON.stringify(files.slice(0, 3))}) { const d = new Uint8Array(await (await fetch('/__t/banks/' + f.split('/').map(encodeURIComponent).join('/'))).arrayBuffer()); __fm1.banks.push(D50B.readBank(d).raw.slice()); } return __fm1.banks.length; })()`);
    await click('#connect');
    check(await until(`document.querySelectorAll('#tabs .tab').length === 3`, 30000), 'connect finds device 4 (ch 4) and reads 3 banks');
    check(await ev(`document.getElementById('log').textContent.includes('channel 4')`), 'the device number found');
    await ev(`document.querySelectorAll('#lib details').forEach(d => d.open = true); [...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[3])}).click()`);
    check(await until(`document.querySelectorAll('#libgrid .slot').length === 64`), 'a library bank opens with 64 patches');
    await ev(`document.getElementById('live').checked = false`);   // (the batch write first; Send at once below)
    await drag(`document.querySelectorAll('#libgrid .slot')[4]`, `document.querySelectorAll('#devgrid .slot')[0]`);
    const want = await ev(`document.querySelectorAll('#libgrid .slot')[4].querySelector('.t').textContent`);
    check(await until(`document.querySelectorAll('#devgrid .slot')[0].querySelector('.t').textContent === ${JSON.stringify(want)} && document.querySelectorAll('#devgrid .slot.chg').length === 1`), `drop a patch into bank I slot 11 (${want})`);
    await drag(`[...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[3])})`, `document.querySelectorAll('#tabs .tab')[1]`);
    check(await until(`document.querySelectorAll('#tabs .tab')[1].classList.contains('chg')`), 'drop a whole bank onto card bank 2');
    await until(`document.getElementById('devinfo').textContent.includes('% full')`);

    // the write: the region by the resource protocol, bank I by DT1, then read back
    await writeTwice();
    check(await until(`document.getElementById('status').textContent.startsWith('Written and read back')`, 120000), 'write: ' + await status());
    check(await ev(`__fm1.hs >= 1 && __fm1.resCode === 0 && __fm1.reads > 100`), `the region protocol: handshake, ${await ev('__fm1.reads')} reads answered, OK reported`);
    check(await ev(`(async () => { const p = D50B.parseFmd5(__fm1.region); const b2 = await D50B.inflateRaw(p.banks[1].deflated);
      const lib = D50B.readBank(new Uint8Array(await (await fetch('/__t/banks/' + ${JSON.stringify(files[3])}.split('/').map(encodeURIComponent).join('/'))).arrayBuffer())).raw;
      return p.banks.length === 3 && b2.length === lib.length && b2.every((x, i) => x === lib[i]); })()`), 'the region holds 3 banks, bank 2 = the dropped bank');
    check(await ev(`__fm1.dt1 === 112 && D50B.patchName(__fm1.banks[0], 0)`) === want, 'bank I by 112 DT1s, no other bank: slot 11 holds the dropped patch');
    check((await status()).endsWith('everything matches.'), 'read back: everything matches');

    // Send at once: one patch into bank I (stored and read back), one into card bank 2 (on the FM-1 until Write)
    await ev(`document.getElementById('live').checked = true`);
    const dt0 = await ev('__fm1.dt1');
    await drag(`document.querySelectorAll('#libgrid .slot')[5]`, `document.querySelectorAll('#devgrid .slot')[1]`);
    const want5 = await ev(`document.querySelectorAll('#libgrid .slot')[5].querySelector('.t').textContent`);
    check(await until(`document.getElementById('status').textContent.includes('stored in bank I')`, 20000), 'send at once, bank I: ' + await status());
    check(await ev(`__fm1.dt1 - ${dt0} === 2 && D50B.patchName(__fm1.banks[0], 1) === ${JSON.stringify(want5)} && !document.querySelector('#devgrid .slot.chg')`),
      `bank I slot 12 = ${want5} by 2 DT1s, not amber`);
    await ev(`document.querySelectorAll('#tabs .tab')[1].click()`);
    await drag(`document.querySelectorAll('#libgrid .slot')[6]`, `document.querySelectorAll('#devgrid .slot')[2]`);
    const want6 = await ev(`document.querySelectorAll('#libgrid .slot')[6].querySelector('.t').textContent`);
    check(await until(`document.getElementById('status').textContent.includes('playing on the FM-1, which keeps it')`, 20000), 'send at once, card bank 2: ' + await status());
    check(await ev(`__fm1.cur === 1 && D50B.patchName(__fm1.banks[1], 2) === ${JSON.stringify(want6)} && document.querySelectorAll('#devgrid .slot.chg').length === 1`),
      `card bank 2 slot 13 = ${want6} on the FM-1, amber until Write`);
    await ev(`document.getElementById('revert').click(); document.querySelectorAll('#tabs .tab')[0].click()`);

    // the FM-1 playing: it refuses the region
    await ev(`__fm1.playing = true`);
    await drag(`[...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[3])})`, `document.querySelectorAll('#tabs .tab')[2]`);
    await until(`!document.getElementById('write').disabled`);
    await writeTwice();
    check(await until(`document.getElementById('status').textContent.includes('STOP FIRST')`, 30000), 'the FM-1 playing: ' + await status());
    await ev(`__fm1.playing = false`);
    await click('#revert');

    // a card bank the FM-1 has kept itself (the patch sent at once above) goes before the region's: Write puts the new one there by DT1
    const dt1 = await ev('__fm1.dt1');
    await drag(`[...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[1])})`, `document.querySelectorAll('#tabs .tab')[1]`);
    await until(`!document.getElementById('write').disabled && document.getElementById('devinfo').textContent.includes('% full')`);
    await writeTwice();
    check(await until(`document.getElementById('status').textContent.startsWith('Written and read back')`, 120000) && (await status()).endsWith('everything matches.'), 'write over a card bank the FM-1 keeps: ' + await status());
    check(await ev(`(async () => { const lib = D50B.readBank(new Uint8Array(await (await fetch('/__t/banks/' + ${JSON.stringify(files[1])}.split('/').map(encodeURIComponent).join('/'))).arrayBuffer())).raw;
      return __fm1.kept.has(1) && __fm1.dt1 - ${dt1} === 112 && __fm1.banks[1].every((x, i) => x === lib[i]); })()`), 'that bank by 112 DT1s, no other');

    // backup into the folder, listed, restored (staged)
    await until(`!document.getElementById('backup').disabled`, 10000);
    await click('#backup');
    check(await until(`document.getElementById('status').textContent.startsWith('Backed up 3 banks to banks/FM-1 backups/')`, 30000), 'backup into the folder: ' + await status());
    check(await ev(`(async () => { const r = await (await (await navigator.storage.getDirectory()).getDirectoryHandle('banks')).getDirectoryHandle('FM-1 backups');
      let n = 0; for await (const [, d] of r.entries()) { for await (const [f] of d.entries()) if (/\\.syx$|manifest\\.json$/.test(f)) n++; } return n; })()`) === 4, 'the backup folder holds 3 .syx and manifest.json');
    check(await until(`[...document.querySelectorAll('#lib summary')].some(s => s.textContent.startsWith('FM-1 backups'))`), 'the backup is listed in the library');
    await ev(`document.querySelectorAll('#lib details').forEach(d => d.open = true); [...document.querySelectorAll('#lib .bank button')][0].click()`);
    check(await until(`document.getElementById('status').textContent.includes('is staged (3 banks)')`), 'restore: the backup staged');
    await click('#revert');

    // the emulator: the data goes in once, then a patch
    await click('#emutoggle');
    check(await until(`document.getElementById('emu').contentDocument && document.getElementById('emu').contentDocument.readyState === 'complete' && document.getElementById('emu').contentDocument.querySelector('.bar') !== null`, 20000), 'the emulator loads in its frame');
    await ev(`document.querySelectorAll('#libgrid .slot')[0].click()`);
    check(await until(`document.getElementById('status').textContent.startsWith('Preview 11')`, 40000), 'preview on the emulator: ' + await status());
    check(await ev(`!!document.getElementById('emu').contentDocument.getElementById('d50-load')`), 'the emulator runs the D-50 part (bridge)');
    await sleep(1500);
    const scr = await ev(`(document.getElementById('emu').contentDocument.body.innerText.match(/NO D-50 DATA|could not/) || ['ok'])[0]`);
    check(scr === 'ok', 'the emulator holds the D-50 data (' + scr + ')');
    if (process.env.SHOT) { await cmd('Emulation.setDeviceMetricsOverride', { width: 1500, height: 950, deviceScaleFactor: 1, mobile: false }); await sleep(800);
      fs.writeFileSync(process.env.SHOT, Buffer.from((await cmd('Page.captureScreenshot', { format: 'png' })).result.data, 'base64')); }

    // the fallback: a folder's files through <input webkitdirectory> (parsed: no index.json; a copy and a non-bank file left out)
    const pick = idx.slice(4, 9);
    pick.forEach((b, k) => fs.copyFileSync(path.join(BANKS, b.file), path.join(small, `${k} ${path.basename(b.file)}`)));
    fs.copyFileSync(path.join(BANKS, pick[0].file), path.join(small, 'copy.syx'));
    fs.writeFileSync(path.join(small, 'notes.bin'), Buffer.alloc(1000, 7));
    await setFiles('#dirinput', [small]);
    check(await until(`/^5 banks in /.test(document.getElementById('status').textContent)`, 20000), 'the fallback folder: ' + await status());
    check((await status()).includes('1 files that are no D-50 bank'), 'the non-bank file left out, the copy counted once');
    await click('#backup');
    check(await until(`document.getElementById('status').textContent.startsWith('Backed up 3 banks: FM-1 backup')`, 30000), 'backup without a writable folder: ' + await status());
    let zipf = null;
    for (let i = 0; i < 50 && !zipf; i++) { await sleep(200); zipf = fs.readdirSync(dl).find((f) => f.endsWith('.zip')); }
    const entries = zipf ? execFileSync('unzip', ['-Z1', path.join(dl, zipf)]).toString().trim().split('\n') : [];
    check(entries.length === 4 && entries.some((e) => e.endsWith('/manifest.json')), `the .zip download: ${zipf} (${entries.length} entries)`);
    if (zipf) {
      execFileSync('unzip', ['-q', '-o', path.join(dl, zipf), '-d', dl]);
      const dir = path.join(dl, path.dirname(entries[0]));
      const man = JSON.parse(fs.readFileSync(path.join(dir, 'manifest.json'), 'utf8'));
      const bank1 = B.readBank(fs.readFileSync(path.join(dir, man.banks[0].file))).raw;
      check(B.patchName(bank1, 0) === want, 'the zipped bank I reads as a SysEx dump');
    }

    // offline: the page and the emulator from the service worker's cache
    check(await ev(`(async () => !!(await caches.match(new URL('emu/app.wasm', location.href))) && !!(await caches.match(new URL('lib/d50banks.js', location.href))))()`), 'the cache holds the emulator and d50banks.js');
    await cmd('Network.enable');
    await cmd('Network.emulateNetworkConditions', { offline: true, latency: 0, downloadThroughput: -1, uploadThroughput: -1 });
    await cmd('Page.reload');
    await sleep(1500);
    check(await until(`typeof D50B === 'object' && !!document.getElementById('pickdir') && document.getElementById('status').textContent.length > 0`, 15000), 'offline: the page loads from the cache');
    check(await ev(`(async () => (await fetch('emu/app.wasm')).ok)()`), 'offline: the emulator\'s app.wasm is served');
    await cmd('Network.emulateNetworkConditions', { offline: false, latency: 0, downloadThroughput: -1, uploadThroughput: -1 });
    check(errors.length === 0, 'no exceptions' + (errors.length ? ': ' + errors.join(' | ').slice(0, 400) : ''));
  } catch (e) { check(false, 'run: ' + e.message); }
  chrome.kill();
  server.close();
  for (const d of [dl, small]) fs.rmSync(d, { recursive: true, force: true });
  console.log(failed ? `${failed} FAILED` : 'ALL PASS');
  process.exit(failed ? 1 : 0);
})();
