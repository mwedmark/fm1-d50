// Tests d50banks.js (the install page's bank picker code) under Node against tools/d50_pack.js and tools/to_koa.py.
//   node tools/bank_picker/test_d50banks.js [roms/out/d50_d05.fmd5] [a cultofd50 folder with .syx/.bin pairs]
// Reads only local files; prints PASS/FAIL lines.
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib'), os = require('os'), { execFileSync } = require('child_process');
const B = require('./d50banks.js');
const ROOT = path.resolve(__dirname, '../..');
const fmd5Path = process.argv[2] || path.join(ROOT, 'roms/out/d50_d05.fmd5');
const pairs = process.argv[3] || path.join(os.homedir(), 'Downloads/ROMS/ROLAND/cultofd50_for_plugin');
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} ${what}`); if (!ok) failed++; };
const eq = (a, b) => a.length === b.length && Buffer.from(a).equals(Buffer.from(b));
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'd50b-'));

(async () => {
  const orig = new Uint8Array(fs.readFileSync(fmd5Path));
  const f = B.parseFmd5(orig);
  check(f.version === 3 && f.banks.length >= 2, `parse ${path.basename(fmd5Path)}: version ${f.version}, ${f.banks.length} banks`);
  for (const b of f.banks) b.raw = await B.inflateRaw(b.deflated);           // the page's inflater (DecompressionStream)
  check(f.banks.every((b) => b.raw.length === b.rawLen && eq(b.raw, zlib.inflateRawSync(b.deflated))), 'banks inflate (DecompressionStream = zlib)');

  // 1. the file's own banks, kept as they are: the same bytes again
  check(eq(B.buildFmd5(f.pcm, f.banks), orig), 'rebuild from the file\'s own streams = the file, byte for byte');
  // 2. the same banks as raw files through tools/d50_pack.js (zlib level 9) and through the page's deflater with zlib level 9: identical
  const pcmFile = path.join(tmp, 'pcm.bin'); fs.writeFileSync(pcmFile, f.pcm);
  // d50_pack takes SysEx dumps only: write each bank as a DT1 dump (256-byte messages, as a D-50 sends), which also tests fromSyx
  const syx = (raw) => { const out = []; for (let o = 0; o < raw.length; o += 256) { const a = 0x8000 + o, d = [...raw.subarray(o, o + 256)];
    const body = [a >> 14 & 0x7F, a >> 7 & 0x7F, a & 0x7F, ...d]; const sum = (128 - body.reduce((s, x) => s + x, 0) % 128) % 128;
    out.push(0xF0, 0x41, 0x10, 0x14, 0x12, ...body, sum, 0xF7); } return Uint8Array.from(out); };
  const args = [path.join(ROOT, 'tools/d50_pack.js'), pcmFile, path.join(tmp, 'pack.fmd5')];
  f.banks.forEach((b, k) => { const p = path.join(tmp, `b${k}.syx`); fs.writeFileSync(p, syx(b.raw)); args.push('--bank', p); });
  execFileSync('node', args, { stdio: 'ignore' });
  const packed = new Uint8Array(fs.readFileSync(path.join(tmp, 'pack.fmd5')));
  check(eq(packed, orig), 'tools/d50_pack.js on the same banks = the file');
  const viaSyx = f.banks.map((b, k) => B.readBank(new Uint8Array(fs.readFileSync(path.join(tmp, `b${k}.syx`)))));
  check(viaSyx.every((r, k) => r.kind === 'SysEx dump' && eq(r.raw, f.banks[k].raw)), 'readBank(SysEx dump) = the bank');
  const z9 = f.banks.map((b) => ({ rawLen: b.raw.length, deflated: zlib.deflateRawSync(b.raw, { level: 9, memLevel: 9 }) }));
  check(eq(B.buildFmd5(f.pcm, z9), packed), 'buildFmd5 with zlib level 9 streams = d50_pack output, byte for byte');
  // 3. the browser's deflater (CompressionStream): another stream, the same banks once inflated; the firmware parser's view
  const cs = [];
  for (const b of f.banks) cs.push({ rawLen: b.raw.length, deflated: await B.deflateRaw(b.raw) });
  const built = B.buildFmd5(f.pcm, cs), again = B.parseFmd5(built);
  let same = again.banks.length === f.banks.length && eq(again.pcm, f.pcm) && built[4] === 3;
  for (let k = 0; k < again.banks.length && same; k++) same = eq(zlib.inflateRawSync(again.banks[k].deflated), f.banks[k].raw);
  const csBytes = cs.reduce((s, b) => s + b.deflated.length, 0), z9Bytes = z9.reduce((s, b) => s + b.deflated.length, 0);
  check(same, `CompressionStream build parses, banks inflate (zlib) to the same bytes; ${csBytes} B deflated vs ${z9Bytes} B at level 9`);
  console.log(`info payload ${built.length} B (zlib 9: ${packed.length}), room ${B.ROOM}`);
  // 4. the region head as device/res.c reads it, and parseFmd5 of a region
  const reg = B.region(orig);
  check(reg.length === orig.length + 32 && eq(B.parseFmd5(reg).pcm, f.pcm), 'RES1 region: head CRCs check, payload parses');
  const pageWrap = fs.readFileSync(path.join(ROOT, 'tools/bank_picker/firmware/d50-res.bin'));
  check(eq(reg, pageWrap), 'region(d50_d05.fmd5) = tools/bank_picker/firmware/d50-res.bin (the region the old page sent)');
  // 5. one bank and none: versions 2 and 1, as d50_pack writes them
  execFileSync('node', [path.join(ROOT, 'tools/d50_pack.js'), pcmFile, path.join(tmp, 'one.fmd5'), '--bank', path.join(tmp, 'b0.syx')], { stdio: 'ignore' });
  check(eq(B.buildFmd5(f.pcm, z9.slice(0, 1)), fs.readFileSync(path.join(tmp, 'one.fmd5'))), 'one bank: version 2 = d50_pack');
  check(B.parseFmd5(fs.readFileSync(path.join(tmp, 'one.fmd5'))).banks.length === 1, 'version 2 parses');

  // 6. the D-50 plugin's bank files: to_koa.py's output back to the bank; then every .bin/.syx pair of the cultofd50 conversion
  const py = path.join(tmp, 'k.py');
  fs.writeFileSync(py, `import sys; sys.path.insert(0, ${JSON.stringify(path.join(ROOT, 'tools'))}); import to_koa as K\n` +
    `open(sys.argv[2], 'wb').write(K.koa(K.load(sys.argv[1])))\n`);
  let rt = true;
  for (let k = 0; k < f.banks.length; k++) {
    execFileSync('python3', [py, path.join(tmp, `b${k}.syx`), path.join(tmp, `b${k}.koa`)]);
    const r = B.readBank(new Uint8Array(fs.readFileSync(path.join(tmp, `b${k}.koa`))));
    const want = f.banks[k].raw.slice();
    for (let p = 0; p < 64; p++) { const o = p * 448 + 384 + 44; if (want[o] === 3 && want[o + 1] === 15 && want[o + 2] === 13) want.fill(0, o, o + 3); }
    rt = rt && r.kind === 'D-50 plugin bank' && eq(r.raw, want);
  }
  check(rt, `to_koa.py then fromKoa = the bank, ${f.banks.length} banks (patch bytes 44..46 zero, as a D-50 dump has them)`);
  if (fs.existsSync(pairs)) {
    const walk = (d) => fs.readdirSync(d, { withFileTypes: true }).flatMap((e) => e.isDirectory() ? walk(path.join(d, e.name)) : [path.join(d, e.name)]);
    let n = 0, exact = 0, skipped = 0, off = 0;
    for (const bin of walk(pairs).filter((p) => p.endsWith('.bin'))) {
      const s = bin.slice(0, -4) + '.syx';
      if (!fs.existsSync(s)) continue;
      let a, b;
      try { a = B.readBank(new Uint8Array(fs.readFileSync(s))).raw; b = B.readBank(new Uint8Array(fs.readFileSync(bin))).raw; }
      catch (e) { skipped++; console.log("info unreadable " + path.basename(s) + ": " + e.message); continue; }
      n++;
      let d = 0; for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) d++;
      if (d === 0) exact++; else off += d;
    }
    check(n > 400 && exact / n > 0.97, `cultofd50 plugin banks vs their .syx: ${exact}/${n} identical, ${off} bytes differ in the rest, ${skipped} pairs unreadable`);
  }
  fs.rmSync(tmp, { recursive: true, force: true });
  console.log(failed ? `FAIL ${failed}` : 'ALL PASS');
  process.exit(failed ? 1 : 0);
})().catch((e) => { console.log('FAIL', e.stack); process.exit(1); });
