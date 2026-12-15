// Drives the librarian (tools/librarian/server.py running on :8651) in headless Chrome against a simulated FM-1: a fake Web MIDI port
// that answers D-50 RQ1s and takes DT1s, bank select and program change, with three banks from the library. Checks: the library,
// connect (device number), read, drag and drop of a patch into bank I and of a bank onto card bank 2, the write (DT1s into the fake
// bank I; the data region built and posted, caught before the server), backup (a folder under roms/banks/FM-1 backups, removed again)
// and the emulator frame. Prints PASS/FAIL lines.     node tools/librarian/test_librarian_cdp.js
'use strict';
const fs = require('fs'), path = require('path'), os = require('os');
const { spawn } = require('child_process');
const B = require('../bank_picker/d50banks.js');
const CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const URL = 'http://127.0.0.1:8651/';
const BANKS = path.resolve(__dirname, '../../roms/banks');
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} ${what}`); if (!ok) failed++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// the fake FM-1, run in the page before its scripts
const FAKE = `(() => {
  const BANK = 28672;
  const st = window.__fm1 = { banks: [], cur: 0, asked: 0, dev: 3, dt1: 0, region: null };
  const listeners = [];
  const reply = (bytes) => setTimeout(() => listeners.forEach((f) => f({ data: Uint8Array.from(bytes) })), 1);
  const sum7 = (a) => (128 - (a.reduce((s, x) => s + x, 0) & 127)) & 127;
  const a3 = (a) => [(a >> 14) & 127, (a >> 7) & 127, a & 127];
  const temp = new Uint8Array(448);
  const out = { name: 'D-50 FM-1', state: 'connected', send(m) {
    m = Array.from(m);
    if ((m[0] & 0xF0) === 0xB0 && m[1] === 0) st.asked = m[2];
    else if ((m[0] & 0xF0) === 0xC0) { if (st.asked < st.banks.length) st.cur = st.asked; }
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
        if (at >= 0x8000) st.banks[st.cur].set(data, at - 0x8000); else temp.set(data, at);
        st.dt1++;
      }
    }
  } };
  const inp = { name: 'D-50 FM-1', set onmidimessage(f) { listeners.push(f); } };
  navigator.requestMIDIAccess = async () => ({ outputs: new Map([['o', out]]), inputs: new Map([['i', inp]]), set onstatechange(f) {} });
  const f0 = window.fetch;
  window.fetch = async (u, opt) => {
    if (String(u).startsWith('/api/region')) { st.region = new Uint8Array(opt.body); return new Response(JSON.stringify({ rc: 0, log: 'faked' })); }
    return f0(u, opt);
  };
})();`;

(async () => {
  const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'd50lib-'));
  const chrome = spawn(CHROME, ['--headless=new', '--remote-debugging-port=9334', `--user-data-dir=${prof}`, '--no-first-run',
    '--autoplay-policy=no-user-gesture-required', 'about:blank'], { stdio: 'ignore' });
  let ws;
  for (let i = 0; i < 50 && !ws; i++) {
    await sleep(200);
    try { const t = await (await fetch('http://127.0.0.1:9334/json')).json(); const pg = t.find((x) => x.type === 'page'); if (pg) ws = pg.webSocketDebuggerUrl; } catch {}
  }
  const sock = new WebSocket(ws);
  await new Promise((r) => sock.addEventListener('open', r));
  let id = 0; const waits = new Map(); const errors = [];
  sock.addEventListener('message', (m) => {
    const d = JSON.parse(m.data);
    if (d.id && waits.has(d.id)) { waits.get(d.id)(d); waits.delete(d.id); }
    if (d.method === 'Runtime.exceptionThrown') errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text);
  });
  const cmd = (method, params = {}) => new Promise((r) => { const i = ++id; waits.set(i, r); sock.send(JSON.stringify({ id: i, method, params })); });
  const ev = async (expr) => { const r = await cmd('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); if (r.result?.exceptionDetails) errors.push(JSON.stringify(r.result.exceptionDetails).slice(0, 300)); return r.result?.result?.value; };
  const until = async (expr, ms = 20000) => { const end = Date.now() + ms; while (Date.now() < end) { if (await ev(expr)) return true; await sleep(150); } return false; };
  try {
    await cmd('Runtime.enable'); await cmd('Page.enable');
    await cmd('Page.addScriptToEvaluateOnNewDocument', { source: FAKE });
    await cmd('Page.navigate', { url: URL });
    check(await until(`document.querySelectorAll('#lib details').length > 2`), 'the library lists its groups');
    const idx = JSON.parse(fs.readFileSync(path.join(BANKS, 'index.json'), 'utf8')).banks;
    const files = idx.slice(0, 4).map((b) => b.file);
    // the fake FM-1's banks: three library banks
    await ev(`(async () => { for (const f of ${JSON.stringify(files.slice(0, 3))}) { const d = new Uint8Array(await (await fetch('/api/file?f=' + encodeURIComponent(f))).arrayBuffer()); __fm1.banks.push(D50B.readBank(d).raw.slice()); } return __fm1.banks.length; })()`);
    await ev(`document.getElementById('connect').click()`);
    check(await until(`document.querySelectorAll('#tabs .tab').length === 3`, 30000), 'connect finds device 4 (ch 4) and reads 3 banks');
    check(await ev(`document.getElementById('status').textContent.includes('channel 4') || document.getElementById('log').textContent.includes('channel 4')`), 'the device number found');
    // search and open a library bank (the 4th)
    await ev(`document.getElementById('q').value = ''; document.querySelectorAll('#lib details').forEach(d => d.open = true); [...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[3])}).click()`);
    check(await until(`document.querySelectorAll('#libgrid .slot').length === 64`), 'a library bank opens with 64 patches');
    // drag patch 5 of it onto bank I slot 1
    const drag = (from, to) => ev(`(() => { const dt = new DataTransfer(); ${from}.dispatchEvent(new DragEvent('dragstart', { dataTransfer: dt, bubbles: true }));
      const t = ${to}; t.dispatchEvent(new DragEvent('dragover', { dataTransfer: dt, bubbles: true, cancelable: true })); t.dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true, cancelable: true })); return true; })()`);
    await drag(`document.querySelectorAll('#libgrid .slot')[4]`, `document.querySelectorAll('#devgrid .slot')[0]`);
    const want = await ev(`document.querySelectorAll('#libgrid .slot')[4].querySelector('.t').textContent`);
    check(await until(`document.querySelectorAll('#devgrid .slot')[0].querySelector('.t').textContent === ${JSON.stringify(want)} && document.querySelectorAll('#devgrid .slot.chg').length === 1`), `drop a patch into bank I slot 11 (${want})`);
    // the whole library bank onto card tab 2
    await drag(`[...document.querySelectorAll('#lib .bank')].find(b => b.title === ${JSON.stringify(files[3])})`, `document.querySelectorAll('#tabs .tab')[1]`);
    check(await until(`document.querySelectorAll('#tabs .tab')[1].classList.contains('chg')`), 'drop a whole bank onto card bank 2');
    await until(`document.getElementById('devinfo').textContent.includes('% full')`);
    // write: twice (armed), then the fake gets bank I's DT1s and the region
    await ev(`document.getElementById('write').click()`); await sleep(200); await ev(`document.getElementById('write').click()`);
    check(await until(`__fm1.region !== null && __fm1.dt1 >= 112`, 60000), 'write: the data region posted and bank I sent as 112 DT1s');
    check(await ev(`(async () => { const p = D50B.parseFmd5(__fm1.region); const b2 = await D50B.inflateRaw(p.banks[1].deflated);
      const lib = D50B.readBank(new Uint8Array(await (await fetch('/api/file?f=' + encodeURIComponent(${JSON.stringify(files[3])}))).arrayBuffer())).raw;
      return p.banks.length === 3 && b2.length === lib.length && b2.every((x, i) => x === lib[i]); })()`), 'the region holds 3 banks, bank 2 = the dropped bank');
    check(await ev(`D50B.patchName(__fm1.banks[0], 0)`) === want, 'the fake FM-1\'s bank I slot 11 holds the dropped patch');
    // (the fake does not apply the region: bank 2 reads back as before, so the page says it differs; that is the fake's)
    // backup
    await until(`!document.getElementById('backup').disabled`, 10000);
    await ev(`document.getElementById('backup').click()`);
    check(await until(`document.getElementById('status').textContent.startsWith('Backed up 3 banks')`, 30000), 'backup: 3 banks saved');
    const dir = (await ev(`document.getElementById('status').textContent`)).replace(/^Backed up 3 banks to roms\/banks\//, '');
    const full = path.join(BANKS, dir);
    check(fs.existsSync(path.join(full, 'manifest.json')) && fs.readdirSync(full).filter((f) => f.endsWith('.syx')).length === 3, `backup folder ${dir}`);
    check(await until(`[...document.querySelectorAll('#lib summary')].some(s => s.textContent.startsWith('FM-1 backups'))`), 'the backup is listed in the library');
    fs.rmSync(full, { recursive: true });
    // the emulator frame
    await ev(`document.getElementById('emutoggle').click()`);
    check(await until(`document.getElementById('emu').contentDocument && document.getElementById('emu').contentDocument.readyState === 'complete' && document.getElementById('emu').contentDocument.querySelector('.bar') !== null`, 20000), 'the emulator loads in its frame');
    await ev(`document.querySelectorAll('#libgrid .slot')[0].click()`);
    check(await until(`document.getElementById('status').textContent.startsWith('Preview 11')`, 40000), 'preview on the emulator: started, data in, patch sent ('
      + await ev(`document.getElementById('status').textContent`) + ')');
    check(await ev(`!!document.getElementById('emu').contentDocument.getElementById('d50-load')`), 'the emulator runs the D-50 part (bridge)');
    await sleep(1500);
    const scr = await ev(`(document.getElementById('emu').contentDocument.body.innerText.match(/NO D-50 DATA|could not/) || ['ok'])[0]`);
    check(scr === 'ok', 'the emulator holds the D-50 data (' + scr + ')');
    if (process.env.SHOT) { await cmd('Emulation.setDeviceMetricsOverride', { width: 1500, height: 950, deviceScaleFactor: 1, mobile: false }); await sleep(800);
      fs.writeFileSync(process.env.SHOT, Buffer.from((await cmd('Page.captureScreenshot', { format: 'png' })).result.data, 'base64')); }
    check(errors.length === 0, 'no exceptions' + (errors.length ? ': ' + errors.join(' | ').slice(0, 400) : ''));
  } catch (e) { check(false, 'run: ' + e.message); }
  chrome.kill();
  console.log(failed ? `${failed} FAILED` : 'ALL PASS');
  process.exit(failed ? 1 : 0);
})();
