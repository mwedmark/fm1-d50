"""resdiff.py BASE RES [png]: one period of RES-BASE (the resonance part) for A and B, phase from BASE's h1 per side."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import suite as S
from cyc import hfit, f0est, cycle
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
SR = 44100
L = {c["name"]: c for c in S.cases()}
def get(nm, side):
    c = L[nm]; p = S.patch_of(c)
    f = S.abm.render_a if side == "A" else S.abm.render_b
    x = f(p, c["note"], c["secs"], c["hold"], c["vel"]).mean(1)
    return x * (1 if side == "A" else 10**(7.34/20)), c
out = {}
for side in "AB":
    xb, c = get(sys.argv[1], side); xr, _ = get(sys.argv[2], side)
    f0 = f0est(xb, S.F(c["note"]) * (2 if c["p1"].get(6) == 1 else 1), 0.3, 1.1)
    K = int(15000 // f0)
    Hb, Hr = hfit(xb, f0, 0.3, 1.1, K), hfit(xr, f0, 0.3, 1.1, K)
    rot = np.exp(-1j * np.angle(Hb[0]) * np.arange(1, K + 1))
    out[side] = (cycle(Hb * rot), cycle(Hr * rot), f0, Hb, Hr)
    print(side, f"f0 {f0:.2f}", "res-part h:", " ".join(f"{20*np.log10(abs(v)+1e-9):4.0f}" for v in (Hr - Hb)[:20]))
fig, ax = plt.subplots(2, 1, figsize=(10, 7))
for side in "AB":
    b, r, *_ = out[side]
    ax[0].plot(b, label=side + " base"); ax[0].plot(r, label=side + " res")
    ax[1].plot(r - b, label=side + " res-base")
ax[0].legend(); ax[1].legend(); ax[0].set_title(sys.argv[2])
fig.savefig(sys.argv[3] if len(sys.argv) > 3 else "t/resdiff.png", dpi=70)
