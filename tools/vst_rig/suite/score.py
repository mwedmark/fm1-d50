#!/usr/bin/env python3
"""score.py TAG [NOTE]: append a scoreboard entry for suite/res_TAG.json to ../SCORE.md (per area pass/total, median err, worst 5)."""
import json, sys, os, time
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
tag = sys.argv[1]; note = " ".join(sys.argv[2:])
d = json.load(open(os.path.join(HERE, f"res_{tag}.json")))
R = d["res"]; areas = sorted(set(r["area"] for r in R))
out = [f"\n## {time.strftime('%Y-%m-%d %H:%M')} — {tag}{(': ' + note) if note else ''}\n",
       f"global offset B-A {d['goff']:+.2f} dB. Pass = every metric within tolerance (err <= 1).\n",
       "| area | pass | median err | worst cases (err, metric) |", "|---|---|---|---|"]
for a in areas:
    rs = sorted([r for r in R if r["area"] == a], key=lambda r: -r["err"])
    p = sum(r["err"] <= 1 for r in rs)
    w = "; ".join(f"{r['name']} {r['err']:.1f} {r['worst']}" for r in rs[:4])
    out.append(f"| {a} | {p}/{len(rs)} | {np.median([r['err'] for r in rs]):.2f} | {w} |")
tot = sum(r["err"] <= 1 for r in R)
out.append(f"| **all** | **{tot}/{len(R)}** | {np.median([r['err'] for r in R]):.2f} | |")
open(os.path.join(os.path.dirname(HERE), "SCORE.md"), "a").write("\n".join(out) + "\n")
print("\n".join(out))
