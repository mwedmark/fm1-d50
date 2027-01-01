#!/usr/bin/env python3
"""Build the D-50 librarian as a static site: tools/librarian/dist/ (git-ignored) and an offline copy, tools/librarian/d50-librarian.zip.

    python3 tools/librarian/build_web.py [--emu fm1base/build/emu] [--serve [PORT]]

dist/ holds the page (web/), d50banks.js (lib/), the FM-1 emulator (emu/: a copy of fm1base/build/emu, built in fm1-base with
`python3 tools/build.py ../fm1-d50/fm1base --web`), the icons, manifest.json and sw.js (the service worker, with this build's version
and file list). It holds no Roland data: the build refuses data files and data headers. --serve then serves dist/ on 127.0.0.1 (a
development server; the page itself needs none: it runs from any static host, in a subfolder too)."""
import argparse
import hashlib
import http.server
import json
import re
import shutil
import struct
import sys
import zipfile
import zlib
from functools import partial
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
DIST = HERE / "dist"
ZIP = HERE / "d50-librarian.zip"
NOINDEX = '<meta name="robots" content="noindex, nofollow">'
BAD_EXT = {".fmd5", ".syx", ".bin", ".bak", ".rom", ".pcm", ".o", ".zip"}
BAD_BYTES = (b"FMD5\x01", b"FMD5\x02", b"FMD5\x03", b"RES1")
BAD_TEXT = ("/Users/", "/home/", "localhost:", "/api/")   # (local paths, a local server)


def die(msg):
    sys.exit(f"build_web: {msg}")


def png(size):
    """the app icon: a keyboard on the page's dark ground (an RGB PNG, no libraries)"""
    bg, acc, white, black = (0x16, 0x18, 0x1C), (0x4F, 0xB3, 0xA9), (0xE4, 0xE6, 0xEA), (0x16, 0x18, 0x1C)
    rows = []
    s = size / 192
    kx0, kx1, ky0, ky1 = int(24 * s), int(168 * s), int(70 * s), int(150 * s)
    keyw = (kx1 - kx0) / 7
    for y in range(size):
        row = bytearray([0])
        for x in range(size):
            c = bg
            if int(24 * s) <= y < int(46 * s) and kx0 <= x < kx1:
                c = acc
            elif ky0 <= y < ky1 and kx0 <= x < kx1:
                k = (x - kx0) / keyw
                c = white if (k - int(k)) * keyw > max(1, 2 * s) else bg
                if y < ky0 + (ky1 - ky0) * 0.6:
                    for b in (1, 2, 4, 5, 6):
                        if abs(x - (kx0 + b * keyw)) < keyw * 0.3:
                            c = black
            row += bytes(c)
        rows.append(bytes(row))
    raw = zlib.compress(b"".join(rows), 9)

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", raw) + chunk(b"IEND", b""))


def check_emu(src):
    """the librarian's bridge (fm1base/web/emu/app.js) in the emulator: one built before it runs, but the page cannot reach it, and a
    click on a patch says that the emulator did not start"""
    own = src / "app_own.js"
    if own.exists() and 'd50: "state"' not in own.read_text(encoding="utf-8"):
        die(f"the emulator in {src} is older than the librarian: build it again in fm1-base with tools/build.py ../fm1-d50/fm1base --web")


def copy_emu(src, dst):
    if not (src / "index.html").exists() or not (src / "app.wasm").exists():
        die(f"no emulator in {src}: build it in fm1-base with tools/build.py ../fm1-d50/fm1base --web")
    for p in sorted(src.rglob("*")):
        if p.is_dir() or p.name.startswith(".") or p.suffix in BAD_EXT:
            continue
        out = dst / p.relative_to(src)
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, out)
    page = dst / "index.html"
    t = page.read_text(encoding="utf-8")
    if "noindex" not in t:
        page.write_text(t.replace("<head>", "<head>\n" + NOINDEX, 1), encoding="utf-8")


def check(files):
    for p in files:
        rel = p.relative_to(DIST).as_posix()
        if p.suffix.lower() in BAD_EXT or "pcm" in p.name.lower():
            die(f"refusing {rel}: a data file")
        raw = p.read_bytes()
        for b in BAD_BYTES:
            if b in raw and not (b == b"RES1" and p.suffix in (".html", ".js")):   # (the code names the region's magic)
                die(f"refusing {rel}: it holds {b!r} (D-50 data?)")
        if re.search(rb"\xF0\x41[\x00-\x1F]\x14\x12", raw):
            die(f"refusing {rel}: it holds a D-50 SysEx message")
        if p.suffix in (".html", ".js", ".json", ".css"):
            t = raw.decode("utf-8")
            for m in BAD_TEXT:
                if m.lower() in t.lower():
                    die(f"refusing {rel}: it contains {m!r}")
            if p.suffix == ".html" and "noindex" not in t:
                die(f"refusing {rel}: no noindex")


def build(emu):
    if DIST.exists():
        shutil.rmtree(DIST)
    DIST.mkdir()
    for p in (HERE / "web").iterdir():
        if p.is_file() and not p.name.startswith("."):
            shutil.copyfile(p, DIST / p.name)
    (DIST / "lib").mkdir()
    shutil.copyfile(REPO / "tools" / "bank_picker" / "d50banks.js", DIST / "lib" / "d50banks.js")
    copy_emu(emu, DIST / "emu")
    for n in (192, 512):
        (DIST / f"icon-{n}.png").write_bytes(png(n))
    (DIST / "manifest.json").write_text(json.dumps({
        "name": "D-50 librarian", "short_name": "D-50 librarian",
        "description": "The D-50 banks on this computer and on the FM-1: preview, drag and drop, write, back up.",
        "start_url": "./", "scope": "./", "display": "standalone", "background_color": "#16181c", "theme_color": "#16181c",
        "icons": [{"src": "icon-192.png", "sizes": "192x192", "type": "image/png"},
                  {"src": "icon-512.png", "sizes": "512x512", "type": "image/png", "purpose": "any maskable"}],
    }, indent=1) + "\n")
    files = sorted(p for p in DIST.rglob("*") if p.is_file())
    h = hashlib.sha256()
    for p in files:
        h.update(p.relative_to(DIST).as_posix().encode() + b"\0" + p.read_bytes())
    version = h.hexdigest()[:12]
    names = ["./"] + [p.relative_to(DIST).as_posix() for p in files]
    sw = (HERE / "sw.js").read_text(encoding="utf-8")
    sw = sw.replace("/*VERSION*/'dev'", json.dumps(version)).replace("/*FILES*/[]", json.dumps(names))
    (DIST / "sw.js").write_text(sw, encoding="utf-8")
    files = sorted(p for p in DIST.rglob("*") if p.is_file())
    check(files)
    if ZIP.exists():
        ZIP.unlink()
    with zipfile.ZipFile(ZIP, "w", zipfile.ZIP_DEFLATED) as z:
        for p in files:
            z.write(p, "d50-librarian/" + p.relative_to(DIST).as_posix())
    size = sum(p.stat().st_size for p in files)
    print(f"dist/: {len(files)} files, {size // 1024} KB, version {version}; {ZIP.name}: {ZIP.stat().st_size // 1024} KB")


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm",
                      ".js": "text/javascript", ".json": "application/json"}

    def log_message(self, *a):
        pass


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--emu", type=Path, default=REPO / "fm1base" / "build" / "emu")
    ap.add_argument("--serve", type=int, nargs="?", const=8653, metavar="PORT")
    a = ap.parse_args()
    check_emu(a.emu.resolve())
    build(a.emu.resolve())
    if a.serve:
        print(f"serving dist/ on http://127.0.0.1:{a.serve}/ (Ctrl-C stops)")
        http.server.ThreadingHTTPServer(("127.0.0.1", a.serve), partial(Handler, directory=str(DIST))).serve_forever()


if __name__ == "__main__":
    main()
