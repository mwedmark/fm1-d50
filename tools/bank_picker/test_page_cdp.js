// Drives the picker page in headless Chrome (DevTools protocol, no MIDI): picks the data file, adds banks, reads the room line,
// downloads the built .fmd5 and checks it.   node tools/bank_picker/test_page_cdp.js <page dir> <data.fmd5> <bank files...>
// Serves <page dir> on 127.0.0.1:8651 itself. Prints PASS/FAIL lines.
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), http = require('http'), zlib = require('zlib');
const { spawn } = require('child_process');
const B = require('./d50banks.js');
const [dir, fmd5, ...bankFiles] = process.argv.slice(2);
const CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const dl = fs.mkdtempSync(path.join(os.tmpdir(), 'd50dl-')), prof = fs.mkdtempSync(path.join(os.tmpdir(), 'd50prof-'));
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} ${what}`); if (!ok) failed++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

const srv = http.createServer((q, s) => {
  const p = path.resolve(dir, "." + decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html'));
  if (!p.startsWith(path.resolve(dir)) || !fs.existsSync(p)) { s.writeHead(404); return s.end(); }
  s.writeHead(200, { 'Content-Type': p.endsWith('.html') ? 'text/html' : 'application/octet-stream' });
  s.end(fs.readFileSync(p));
}).listen(8651, '127.0.0.1');

(async () => {
  const chrome = spawn(CHROME, ['--headless=new', '--remote-debugging-port=9333', `--user-data-dir=${prof}`, '--no-first-run', 'about:blank'], { stdio: 'ignore' });
  let ws;
  for (let i = 0; i < 50 && !ws; i++) {
    await sleep(200);
    try { const t = await (await fetch('http://127.0.0.1:9333/json')).json(); const pg = t.find((x) => x.type === 'page'); if (pg) ws = pg.webSocketDebuggerUrl; } catch (_) {}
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
  const ev = async (expr) => (await cmd('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true })).result?.result?.value;
  const until = async (expr, ms = 20000) => { const end = Date.now() + ms; while (Date.now() < end) { if (await ev(expr)) return true; await sleep(150); } return false; };
  const setFiles = async (sel, files) => {
    const doc = await cmd('DOM.getDocument');
    const n = await cmd('DOM.querySelector', { nodeId: doc.result.root.nodeId, selector: sel });
    await cmd('DOM.setFileInputFiles', { nodeId: n.result.nodeId, files: files.map((f) => path.resolve(f)) });
  };
  const download = async (name) => {
    for (const f of fs.readdirSync(dl)) fs.unlinkSync(path.join(dl, f));
    await ev('document.getElementById("dlgo").click()');
    for (let i = 0; i < 100; i++) { await sleep(100); const p = path.join(dl, name); if (fs.existsSync(p) && fs.statSync(p).size) { await sleep(200); return new Uint8Array(fs.readFileSync(p)); } }
    return null;
  };
  await cmd('Runtime.enable'); await cmd('Page.enable');
  await cmd('Browser.setDownloadBehavior', { behavior: 'allow', downloadPath: dl });
  await cmd('Page.navigate', { url: 'http://127.0.0.1:8651/' });
  await until('!!document.getElementById("banklist")');
  console.log("info page: " + JSON.stringify(await cmd("Runtime.evaluate", { expression: "location.href + \" \" + document.title", returnByValue: true })).slice(0, 300));
  await sleep(500);

  const orig = new Uint8Array(fs.readFileSync(fmd5));
  await setFiles('#resfile', [fmd5]);
  check(await until('document.getElementById("room").textContent.startsWith("Ready")'), 'data file picked: ' + await ev('document.getElementById("resname").textContent'));
  const rows = await ev('document.getElementById("banklist").children.length');
  const got = await download('d50_picked.fmd5');
  check(got && Buffer.from(got).equals(Buffer.from(orig)), `its ${rows} banks as they are: the built .fmd5 = the file, byte for byte`);

  await setFiles('#bankfiles', bankFiles);
  await until(`document.getElementById("banklist").children.length >= ${rows + 1}`);
  const rows2 = await ev('document.getElementById("banklist").children.length');
  console.log('info added: ' + (await ev('document.getElementById("bankmsg").textContent') || 'no errors') + `; ${rows2} banks listed`);
  console.log('info room: ' + await ev('document.getElementById("room").textContent'));
  const over = await ev('document.getElementById("room").textContent.startsWith("Too big") || document.getElementById("room").textContent.includes("up to 9")');
  check(over && await ev('document.getElementById("dlgo").disabled && document.getElementById("resgo").disabled'), 'over the room or 9 banks: blocked (no download, no data write)');
  // untick the file's banks 2.. until it fits, keeping bank 1 and every added bank; move the last added bank to the top
  for (let k = 1; k < rows && !(await ev('document.getElementById("room").textContent.startsWith("Ready")')); k++)
    await ev(`document.getElementById("bk${k}").click()`);
  await ev(`(() => { const li = document.getElementById("banklist").children; for (let i = li.length - 1; i > 0; i--) li[i].querySelector("button").click(); })()`);
  const ready = await until('document.getElementById("room").textContent.startsWith("Ready")', 3000);
  console.log('info room: ' + await ev('document.getElementById("room").textContent'));
  const order = await ev('[...document.querySelectorAll("#banklist li")].map((li) => (li.className === "off" ? "-" : "+") + li.querySelector("label").textContent.trim()).join("\\n")');
  console.log(order.split('\n').map((l) => 'info  ' + l.slice(0, 110)).join('\n'));
  const built = ready ? await download('d50_picked.fmd5') : null;
  let ok = !!built;
  if (built) {
    const f = B.parseFmd5(built);
    ok = Buffer.from(f.pcm).equals(Buffer.from(B.parseFmd5(orig).pcm)) && f.version === 3;
    const nOn = (order.match(/^\+/gm) || []).length;
    ok = ok && f.banks.length === nOn && f.banks.every((b) => zlib.inflateRawSync(b.deflated).length === b.rawLen) && built.length <= B.ROOM;
    console.log(`info built ${built.length} B, ${f.banks.length} banks; first patch names: ` + f.banks.map((b) => B.patchName(zlib.inflateRawSync(b.deflated), 0)).join(' | '));
  }
  check(ok, 'after unticking: ready, download parses (same samples, ticked banks in order, each inflates)');
  check(errors.length === 0, 'no page exceptions' + (errors.length ? ': ' + errors.join(' / ') : ''));
  sock.close(); chrome.kill(); srv.close();
  fs.rmSync(dl, { recursive: true, force: true }); try { fs.rmSync(prof, { recursive: true, force: true }); } catch (_) {}
  console.log(failed ? `FAIL ${failed}` : 'ALL PASS');
  process.exit(failed ? 1 : 0);
})().catch((e) => { console.log('FAIL', e.stack); process.exit(1); });
