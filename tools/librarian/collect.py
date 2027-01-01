#!/usr/bin/env python3
"""Collect every D-50 bank on this computer into one folder (default roms/banks/, git-ignored: Roland data stays out of git).

    python3 tools/librarian/collect.py [--dest roms/banks] [ROOT ...]

Scans the roots (default: the home folder, iCloud Drive and the Roland D-50 plugin's library) for SysEx dumps, raw banks,
plugin bank files (.bin and the plugin's renamed .bak) and .fmd5 files; keeps each distinct bank once (by its 28 672 bytes)
and writes it as a SysEx bulk dump: DEST/<group>/<name>.syx. The group is where it came from (the plugin library, Cult of
D-50/<author>, the folder's name). DEST/index.json lists the banks with their patch names and sources. Files are copied,
never moved; a second run adds only banks it has not seen.
"""
import argparse
import hashlib
import json
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import d50lib as L  # noqa: E402

REPO = Path(__file__).resolve().parents[2]
HOME = Path.home()
PLUGIN = Path("/Library/Application Support/Roland Cloud/D-50")
SKIP = re.compile(r"/(Library/(Caches|Containers|Group Containers|Application Support/(?!Roland Cloud))|node_modules|\.git|\.Trash|"
                  r"build|dist|__pycache__|\.venv|venv|site-packages|tasks)(/|$)")
EXT = {".syx", ".bin", ".bak", ".fmd5", ".d50", ".mid"}


def roots_default():
    r = [HOME, PLUGIN]
    return r


def group_of(p: Path, dest: Path):
    s = str(p)
    if s.startswith(str(PLUGIN)) or "d50-library-backup" in s:
        return "D-50 plugin library"
    parts = p.parent.parts
    for i, x in enumerate(parts):
        if x.lower().startswith("cultofd50") or x == "Roland D50":
            rest = [y for y in parts[i + 1:] if y != "Roland D50"]
            return "Cult of D-50" + ("/" + "/".join(rest) if rest else "")
    if "d05" in [x.lower() for x in parts]:
        return "D-05 backup"
    if "fm1-backups" in parts:
        return "FM-1 backups"
    return p.parent.name or "misc"


def rank(p: Path):
    """which copy names a bank best: an author's folder over the plugin's library over a numbered staging copy"""
    s = str(p)
    if "cultofd50" in s.lower() or "/Roland D50/" in s:
        return 0
    if "/D05-backup/" in s or "/d05/" in s:
        return 1
    if "/factory/" in s:
        return 2
    if s.startswith(str(PLUGIN)):
        return 3
    if "d50-library-backup" in s:
        return 4
    if re.fullmatch(r"\d+-D50", p.stem):
        return 9
    return 5


def safe(s):
    s = re.sub(r"[^\w .,()&+'-]+", "_", s).strip(" ._")
    return s[:80] or "bank"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("roots", nargs="*", type=Path)
    ap.add_argument("--dest", type=Path, default=REPO / "roms" / "banks")
    a = ap.parse_args()
    dest = a.dest.resolve()
    dest.mkdir(parents=True, exist_ok=True)
    idx_path = dest / "index.json"
    index = json.loads(idx_path.read_text()) if idx_path.exists() else {"banks": []}
    seen = {b["sha1"]: b for b in index["banks"]}
    found = files = 0
    hits = {}                                    # sha1 -> (raw, [(path, k, of)])
    for root in a.roots or roots_default():
        for dp, dns, fns in os.walk(root):
            if str(dest) in dp or SKIP.search(dp + "/"):
                dns[:] = []
                continue
            dns[:] = [d for d in dns if not SKIP.search(f"{dp}/{d}/")]
            for fn in fns:
                p = Path(dp) / fn
                if p.suffix.lower() not in EXT:
                    continue
                try:
                    if not (7000 < p.stat().st_size < 1_200_000):
                        continue
                    banks = L.read_banks(p.read_bytes())
                except Exception:
                    continue
                files += 1
                for k, raw in enumerate(banks):
                    if len(raw) != L.BANK or not L.plausible(raw):
                        continue
                    found += 1
                    h = hashlib.sha1(raw).hexdigest()
                    hits.setdefault(h, (raw, []))[1].append((p, k, len(banks)))
    new = 0
    for h, (raw, srcs) in hits.items():
        if h in seen:
            for p, _, _ in srcs:
                if str(p) not in seen[h]["sources"]:
                    seen[h]["sources"].append(str(p))
            continue
        p, k, of = min(srcs, key=lambda s: (rank(s[0]), len(str(s[0]))))
        g = group_of(p, dest)
        stem = safe(p.stem + (f" {k + 1}" if of > 1 else ""))
        out = dest / g / f"{stem}.syx"
        n = 2
        while out.exists():
            out = dest / g / f"{stem} ({n}).syx"
            n += 1
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(L.to_syx(raw))
        e = {"sha1": h, "file": out.relative_to(dest).as_posix(), "group": g, "names": L.names(raw),
             "sources": sorted({str(s[0]) for s in srcs})}
        index["banks"].append(e)
        seen[h] = e
        new += 1
    index["banks"].sort(key=lambda b: b["file"].lower())
    idx_path.write_text(json.dumps(index, indent=1, ensure_ascii=False))
    print(f"{files} bank files, {found} banks, {new} new; {len(index['banks'])} distinct banks in {dest}")


if __name__ == "__main__":
    main()
