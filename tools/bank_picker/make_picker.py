#!/usr/bin/env python3
"""The D-50 install page with a bank picker: base_install.html (the install page tools/ci/make_install_page.py made; copy it here) with
its resource picker replaced by one that builds the D-50 data in the browser from the user's own files (d50banks.js).
The page holds no Roland data: no samples, no EPROM, no patches.

  python3 tools/bank_picker/make_picker.py            writes install/index.html (the local flasher, serve.sh) and
                                                 web/d50/index.html + web/d50/firmware/d50.fwsc (a noindex copy to host)
  python3 tools/bank_picker/make_picker.py --web-only
"""
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = HERE / "base_install.html"
LIB = HERE / "d50banks.js"
PKG = HERE / "firmware" / "d50-filter.fwsc"           # copy of the build without data (fm1base/build/d50.fwsc)
NOINDEX = '<meta name="robots" content="noindex, nofollow">'
ROOM = 144 * 4096 - 32

MARKUP = """<div id="respick">
    <h2>D-50 data: your samples and your banks</h2>
    <p class="small">This page holds no Roland data. The files you choose here are read in this browser only and are not
      uploaded anywhere. The page builds the D-50 data from them and writes it to the FM-1 after the firmware
      (Install), or on its own (Write only the data).</p>
    <p class="small"><label for="resfile"><b>1. Your D-50 data file</b> (.fmd5, or a region backup .bin): the samples, and its banks.</label><br>
      <input type="file" id="resfile" accept=".fmd5,.bin"></p>
    <p id="resname" class="small" role="status"></p>
    <p class="small"><label for="bankfiles"><b>2. Add banks</b> (several at once): D-50 SysEx bulk dumps (.syx), raw 64-patch banks
      (.bin, 28 672 bytes), Roland D-50 plugin bank files (.bin), or another .fmd5 (its banks).</label><br>
      <input type="file" id="bankfiles" multiple accept=".syx,.bin,.fmd5"></p>
    <p id="bankmsg" class="small" role="status"></p>
    <p class="small"><b>3. Banks for the FM-1.</b> Tick the ones to write and put them in order: the first is bank 1 (the screen's I),
      and so on, up to __MAX__. If the FM-1 holds a saved internal memory (SysEx written to bank 1), it plays that in place of bank 1.</p>
    <ol id="banklist" class="small banks"></ol>
    <meter id="roommeter" min="0" max="__ROOM__" low="__ROOM__" high="__ROOM__" optimum="0" value="0" style="width:100%"></meter>
    <p id="room" class="small" role="status"></p>
    <p><button type="button" id="resgo" class="plain" disabled>Write only the data (keep the firmware)</button>
      <button type="button" id="dlgo" class="plain" disabled>Download the built .fmd5</button></p>
  </div>"""

STYLE = """  ol.banks { padding-left: 1.4em; }
  ol.banks li { margin: 6px 0; }
  ol.banks li.off { opacity: .55; }
  ol.banks button { padding: 0 10px; margin-left: 4px; font-size: 12px; }
  ol.banks .nm { display: block; }
  #room.bad, #bankmsg.bad { color: var(--bad); }
</style>"""

PICKER = r"""/* the bank picker (tools/bank_picker/make_picker.py): the D-50 data built here from the user's own files, as the FM-1 holds it */
__LIB__
const pick = { pcm: null, banks: [] };   /* banks: {raw, rawLen, deflated, names, from, data, on}; data: from the data file of step 1 */
let built = null;
const kb = (n) => (n / 1024).toFixed(1) + " KB";
async function bankOf(raw, deflated, from, data) {
  if (!deflated) deflated = await D50B.deflateRaw(raw);
  else raw = await D50B.inflateRaw(deflated);
  return { raw, rawLen: raw.length, deflated, names: D50B.names(raw), from, data, on: true };
}
async function banksOfFmd5(d, name, data) {
  const f = D50B.parseFmd5(d);
  const out = [];
  for (let k = 0; k < f.banks.length; k++) {
    const b = await bankOf(null, f.banks[k].deflated, `${name}, bank ${k + 1}`, data);
    if (b.rawLen !== f.banks[k].rawLen || !b.rawLen || b.rawLen % D50B.PATCH) throw new Error(`bank ${k + 1} does not unpack`);
    out.push(b);
  }
  return { f, out };
}
const isFmd5 = (d) => d.length > 4 && ((d[0] === 0x46 && d[1] === 0x4D && d[2] === 0x44 && d[3] === 0x35) ||
                                       (d[0] === 0x52 && d[1] === 0x45 && d[2] === 0x53 && d[3] === 0x31));
function pickBlocked() { return !!pick.pcm && !res; }
function render() {
  const list = $("banklist");
  list.textContent = "";
  let num = 0;
  pick.banks.forEach((b, i) => {
    const li = document.createElement("li");
    li.className = b.on ? "" : "off";
    const cb = document.createElement("input");
    cb.type = "checkbox"; cb.checked = b.on; cb.id = "bk" + i;
    cb.addEventListener("change", () => { b.on = cb.checked; render(); });
    const lb = document.createElement("label");
    lb.htmlFor = cb.id;
    const n = b.names.length;
    lb.textContent = ` ${b.on ? "Bank " + ++num : "(not written)"}: ${b.from}, ${n} patches, ${kb(b.deflated.length)} packed`;
    const nm = document.createElement("span");
    nm.className = "nm";
    nm.textContent = `11 ${b.names[0]} · 12 ${b.names[1] || ""} · 13 ${b.names[2] || ""} · … · ${n === 64 ? "88" : n} ${b.names[n - 1]}`;
    li.append(cb, lb);
    for (const [txt, act, off] of [["↑", -1, i === 0], ["↓", 1, i === pick.banks.length - 1], ["✕", 0, false]]) {
      const bt = document.createElement("button");
      bt.type = "button"; bt.className = "plain"; bt.textContent = txt; bt.disabled = off;
      bt.setAttribute("aria-label", act < 0 ? "Move up" : act > 0 ? "Move down" : "Remove");
      bt.addEventListener("click", () => {
        if (act) [pick.banks[i], pick.banks[i + act]] = [pick.banks[i + act], pick.banks[i]];
        else pick.banks.splice(i, 1);
        render();
      });
      li.append(bt);
    }
    li.append(nm);
    list.append(li);
  });
  const chosen = pick.banks.filter((b) => b.on), bytes = D50B.payloadBytes(chosen);
  $("roommeter").value = Math.min(bytes, D50B.ROOM);
  res = built = null;
  let msg = "", bad = false;
  if (!pick.pcm) msg = pick.banks.length ? "Choose your data file (step 1) too: it gives the samples." : "";
  else if (chosen.length > D50B.MAX_BANKS) { bad = true; msg = `${chosen.length} banks ticked: the FM-1 takes up to ${D50B.MAX_BANKS}. Untick some.`; }
  else if (bytes > D50B.ROOM) { bad = true; msg = `Too big: ${bytes.toLocaleString("en")} bytes, the FM-1 has room for ${D50B.ROOM.toLocaleString("en")}. Untick a bank (${(bytes - D50B.ROOM).toLocaleString("en")} bytes over).`; }
  else {
    built = D50B.buildFmd5(pick.pcm, chosen);
    res = D50B.region(built);
    msg = `Ready: the samples and ${chosen.length} bank${chosen.length === 1 ? "" : "s"}, ${bytes.toLocaleString("en")} of ${D50B.ROOM.toLocaleString("en")} bytes (${(D50B.ROOM - bytes).toLocaleString("en")} free). Install writes the firmware and then this data.`;
  }
  $("room").textContent = msg;
  $("room").className = "small" + (bad ? " bad" : "");
  $("resgo").disabled = writing || !res;
  $("dlgo").disabled = !built;
}
$("resfile").addEventListener("change", async (e) => {
  const f = e.target.files && e.target.files[0];
  if (!f) return;
  $("resname").textContent = "Reading…";
  try {
    const d = new Uint8Array(await f.arrayBuffer());
    if (!isFmd5(d)) throw new Error("not D-50 data (no FMD5 or RES1 header)");
    const { f: parsed, out } = await banksOfFmd5(d, f.name, true);
    pick.pcm = parsed.pcm;
    pick.banks = out.concat(pick.banks.filter((b) => !b.data));
    $("resname").textContent = `${f.name}: the samples and ${out.length} bank${out.length === 1 ? "" : "s"} (FMD5 version ${parsed.version}).`;
  } catch (err) {
    pick.pcm = null;
    pick.banks = pick.banks.filter((b) => !b.data);
    $("resname").textContent = `${f.name}: ${err.message}`;
  }
  render();
});
$("bankfiles").addEventListener("change", async (e) => {
  const files = [...(e.target.files || [])];
  const notes = [];
  for (const f of files) {
    try {
      const d = new Uint8Array(await f.arrayBuffer());
      if (isFmd5(d)) {
        const { out } = await banksOfFmd5(d, f.name, false);
        pick.banks.push(...out);
        notes.push(`${f.name}: ${out.length} banks`);
      } else {
        const r = D50B.readBank(d);
        pick.banks.push(await bankOf(r.raw, null, `${f.name} (${r.kind})`, false));
      }
    } catch (err) { notes.push(`${f.name}: ${err.message}`); }
  }
  e.target.value = "";
  $("bankmsg").textContent = notes.join(" · ");
  render();
});
$("dlgo").addEventListener("click", () => {
  if (!built) return;
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([built], { type: "application/octet-stream" }));
  a.download = "d50_picked.fmd5";
  document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
});
/* the data on its own: the FM-1 already runs this firmware */
$("resgo").addEventListener("click", async () => {
  if (!res || writing) return;
  let midi;
  try { midi = await navigator.requestMIDIAccess({ sysex: true }); }
  catch (e) { sayK("denied"); return; }
  writing = true;
  $("go").disabled = $("resgo").disabled = true;
  await writeRes(midi, meta.product);
  writing = false;
  $("go").disabled = !image;
  $("resgo").disabled = !res;
});
render();

"""


def make(pkg_url, web):
    html = BASE.read_text(encoding="utf-8")
    lib = LIB.read_text(encoding="utf-8")
    meta = json.dumps({"version": "d50-picker", "product": "FM-1_5000", "pkg": pkg_url, "backup": False, "res": None,
                       "resPick": {"magic": "FMD5", "max": ROOM}, "boot": None})

    def sub(pattern, repl, text, flags=0):
        out, n = re.subn(pattern, lambda _m: repl, text, flags=flags)
        if n != 1:
            raise SystemExit(f"base_install.html: {pattern!r} matched {n} times")
        return out

    html = sub(r"^const meta = .*;$", f"const meta = {meta};", html, re.M)
    html = sub(r'<div id="respick" hidden>.*?\n  </div>', MARKUP.replace("__MAX__", "9").replace("__ROOM__", str(ROOM)), html, re.S)
    html = sub(r"/\* your own resource file \(meta\.resPick.*?(?=\$\(\"go\"\)\.addEventListener)",
               PICKER.replace("__LIB__", lib), html, re.S)
    html = sub(r'\$\("go"\)\.addEventListener\("click", \(\) => run\(image, meta\.product, false\)\);',
               '$("go").addEventListener("click", () => { if (pickBlocked()) { render(); $("room").scrollIntoView(); return; } run(image, meta.product, false); });', html)
    html = sub(r'res = raw; if \(\$\("resname"\)\).*$', "res = raw;", html, re.M)
    html = sub(r"</style>", STYLE, html)
    html = sub(r"<title>Install · D50</title>", "<title>Install D-50 (bank picker)</title>", html)
    html = sub(r"<h1>Install D50</h1>", "<h1>Install D-50 <small>(bank picker)</small></h1>", html)
    if web:
        html = sub(r'<meta charset="utf-8">\n', '<meta charset="utf-8">\n' + NOINDEX + "\n", html)
    return html


def main():
    web = HERE / "web" / "d50"
    (web / "firmware").mkdir(parents=True, exist_ok=True)
    (web / "index.html").write_text(make("firmware/d50.fwsc", True), encoding="utf-8")
    shutil.copy(PKG, web / "firmware" / "d50.fwsc")
    print("wrote", web / "index.html", "and", web / "firmware" / "d50.fwsc")
    if "--web-only" not in sys.argv:
        (HERE / "install" / "index.html").write_text(make("../firmware/d50-filter.fwsc", False), encoding="utf-8")
        print("wrote", HERE / "install" / "index.html")


if __name__ == "__main__":
    main()
