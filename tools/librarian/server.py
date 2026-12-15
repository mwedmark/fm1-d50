#!/usr/bin/env python3
"""The D-50 librarian's local server: http://localhost:8651/ (localhost only).

    python3 tools/librarian/server.py [--banks roms/banks] [--base ../fm1-base] [--port 8651]

Serves the page (tools/librarian/web/), the emulator (fm1base/build/emu/, built with fm1-base's tools/build.py --web) and:
  GET  /api/banks            roms/banks/index.json (tools/librarian/collect.py writes it)
  GET  /api/file?f=REL       a bank file under the bank folder
  GET  /api/data             the D-50 data for the emulator: the newest .fmd5 in roms/out/
  GET  /api/pcm              roms/gen/d5_pcm.bin (the samples, for a new data region)
  GET  /api/backups          the FM-1 backups (roms/banks/FM-1 backups/*/manifest.json)
  POST /api/backup?name=N    body: JSON {banks: [{name, syx (base64)}...]}: a backup folder of .syx dumps + manifest.json
  POST /api/region           body: the data region (RES1): written into the FM-1 by fm1-base's tools/fm1_resources.py
  POST /api/collect          runs collect.py again (new banks on this computer)
Nothing leaves this computer: the server binds 127.0.0.1 and the page talks to the FM-1 through the browser's Web MIDI.
"""
import argparse
import base64
import datetime
import json
import mimetypes
import re
import subprocess
import sys
import tempfile
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, unquote, urlparse

sys.path.insert(0, str(Path(__file__).resolve().parent))
import d50lib as L  # noqa: E402

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
mimetypes.add_type("application/wasm", ".wasm")
mimetypes.add_type("text/javascript", ".js")
mimetypes.add_type("text/javascript", ".mjs")
region_lock = threading.Lock()


def inside(root: Path, rel: str):
    p = (root / unquote(rel)).resolve()
    if root.resolve() not in p.parents and p != root.resolve():
        raise PermissionError(rel)
    return p


class H(BaseHTTPRequestHandler):
    cfg = None

    def log_message(self, fmt, *a):
        if "/api/" in (a[0] if a else ""):
            sys.stderr.write("%s\n" % (fmt % a))

    def send(self, code, body=b"", ctype="application/json"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body).encode()
        elif isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def file(self, p: Path):
        if not p.is_file():
            return self.send(404, {"error": "not found"})
        self.send(200, p.read_bytes(), mimetypes.guess_type(p.name)[0] or "application/octet-stream")

    def do_GET(self):
        c = self.cfg
        u = urlparse(self.path)
        q = parse_qs(u.query)
        try:
            if u.path == "/api/banks":
                idx = c.banks / "index.json"
                return self.send(200, idx.read_bytes() if idx.exists() else b'{"banks": []}')
            if u.path == "/api/file":
                return self.file(inside(c.banks, q["f"][0]))
            if u.path == "/api/data":
                fm = sorted((REPO / "roms" / "out").glob("*.fmd5"), key=lambda p: p.stat().st_mtime)
                return self.file(fm[-1]) if fm else self.send(404, {"error": "no .fmd5 in roms/out (INSTALL.md)"})
            if u.path == "/api/pcm":
                return self.file(REPO / "roms" / "gen" / "d5_pcm.bin")
            if u.path == "/api/backups":
                out = []
                for m in sorted((c.banks / "FM-1 backups").glob("*/manifest.json"), reverse=True):
                    j = json.loads(m.read_text())
                    j["dir"] = str(m.parent.relative_to(c.banks))
                    out.append(j)
                return self.send(200, out)
            if u.path.startswith("/emu/"):
                rel = u.path[5:] or "index.html"
                return self.file(inside(c.emu, rel if not rel.endswith("/") else rel + "index.html"))
            if u.path.startswith("/lib/d50banks.js"):
                return self.file(REPO / "tools" / "bank_picker" / "d50banks.js")
            rel = u.path.lstrip("/") or "index.html"
            return self.file(inside(HERE / "web", rel))
        except (PermissionError, KeyError) as e:
            return self.send(400, {"error": str(e)})

    def body(self):
        n = int(self.headers.get("Content-Length", "0"))
        return self.rfile.read(n)

    def do_POST(self):
        c = self.cfg
        u = urlparse(self.path)
        q = parse_qs(u.query)
        if u.path == "/api/backup":
            j = json.loads(self.body())
            name = re.sub(r"[^\w .-]+", "_", (q.get("name") or [""])[0]).strip() or "backup"
            d = c.banks / "FM-1 backups" / f"{datetime.datetime.now():%Y-%m-%d %H%M%S} {name}"
            d.mkdir(parents=True)
            man = {"name": name, "at": datetime.datetime.now().isoformat(timespec="seconds"), "banks": []}
            for k, b in enumerate(j["banks"]):
                raw = base64.b64decode(b["raw"])
                if len(raw) != L.BANK:
                    return self.send(400, {"error": f"bank {k + 1}: {len(raw)} bytes"})
                fn = f"{k + 1:02d} {re.sub(r'[^\w .-]+', '_', b.get('label', ''))}".strip() + ".syx"
                (d / fn).write_bytes(L.to_syx(raw))
                man["banks"].append({"file": fn, "label": b.get("label", ""), "names": L.names(raw)})
            (d / "manifest.json").write_text(json.dumps(man, indent=1, ensure_ascii=False))
            return self.send(200, {"dir": str(d.relative_to(c.banks)), "banks": len(man["banks"])})
        if u.path == "/api/region":
            data = self.body()
            if not region_lock.acquire(blocking=False):
                return self.send(409, {"error": "a write is under way"})
            try:
                with tempfile.NamedTemporaryFile(suffix="-res.bin", delete=False) as f:
                    f.write(data)
                cmd = [sys.executable, str(c.base / "tools" / "fm1_resources.py"), f.name, "--port", c.midi_port]
                r = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
                Path(f.name).unlink(missing_ok=True)
                tail = "\n".join((r.stdout + r.stderr).strip().splitlines()[-6:])
                return self.send(200 if r.returncode == 0 else 500, {"rc": r.returncode, "log": tail})
            finally:
                region_lock.release()
        if u.path == "/api/collect":
            r = subprocess.run([sys.executable, str(HERE / "collect.py"), "--dest", str(c.banks)], capture_output=True, text=True,
                               timeout=900)
            return self.send(200 if r.returncode == 0 else 500, {"log": (r.stdout + r.stderr).strip()[-400:]})
        return self.send(404, {"error": "no such call"})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--banks", type=Path, default=REPO / "roms" / "banks")
    ap.add_argument("--base", type=Path, default=REPO.parent / "fm1-base", help="the fm1-base checkout (tools/fm1_resources.py)")
    ap.add_argument("--emu", type=Path, default=REPO / "fm1base" / "build" / "emu")
    ap.add_argument("--midi-port", default="FM-1", help="part of the FM-1's MIDI port name, for the data region's write")
    ap.add_argument("--port", type=int, default=8651)
    a = ap.parse_args()
    a.banks = a.banks.resolve()
    if not (a.base / "tools" / "fm1_resources.py").exists() and (REPO.parent / "fm1-base-d50" / "tools" / "fm1_resources.py").exists():
        a.base = REPO.parent / "fm1-base-d50"
    H.cfg = a
    if not (a.base / "tools" / "fm1_resources.py").exists():
        print(f"note: no {a.base}/tools/fm1_resources.py: writing banks 2..9 needs --base (an fm1-base checkout)")
    print(f"D-50 librarian: http://localhost:{a.port}/  (banks: {a.banks})")
    ThreadingHTTPServer(("127.0.0.1", a.port), H).serve_forever()


if __name__ == "__main__":
    main()
