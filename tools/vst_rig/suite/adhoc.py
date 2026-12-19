"""adhoc helpers: rend(p1, note) -> (A, B) mono, B level-matched (global offset); fold(x, f0) -> one period (harmonic fit)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import suite as S
from cyc import hfit, f0est, cycle
from multiprocessing import Pool
SR = 44100
GO = 10 ** (7.34 / 20)
def _r(a):
    side, p1, note, secs, vel, p2, common = a
    if a[-1]: os.environ["RJS"] = a[-1]
    p = S.make(p1=p1, p2=p2, common=common)
    if side == "A": return S.abm.render_a(p, note, secs, secs - 0.4, vel).mean(1)
    return S.abm.render_b(p, note, secs, secs - 0.4, vel).mean(1) * GO
def rend_many(specs, sides="AB", jobs=8, js=None):
    """specs: list of dict(p1=, note=, secs=, vel=) -> list of {side: x}"""
    tasks = [(s, sp["p1"], sp.get("note", 60), sp.get("secs", 1.6), sp.get("vel", 100), sp.get("p2"), sp.get("common"), js) for sp in specs for s in sides]
    tasks = [t[:-1] + (t[-1],) for t in tasks]
    with Pool(jobs) as pool: R = pool.map(_r2, tasks)
    out = []; i = 0
    for sp in specs:
        d = {}
        for s in sides: d[s] = R[i]; i += 1
        out.append(d)
    return out
def _r2(t):
    side, p1, note, secs, vel, p2, common, js = t
    if js: os.environ["RJS"] = js
    p = S.make(p1=p1, p2=p2, common=common)
    tr = os.environ.get("TRIM", "0") == "1"
    if side == "A": return S.abm.render_a(p, note, secs, secs - 0.4, vel, trim=tr).mean(1)
    return S.abm.render_b(p, note, secs, secs - 0.4, vel, trim=tr).mean(1) * GO
def fold(x, f0, t0=0.3, t1=1.1, n=512, K=None, fixed=False):
    f0 = f0 if fixed else f0est(x, f0, t0, t1); K = K or int(15000 // f0)
    H = hfit(x, f0, t0, t1, K)
    return f0, H
def db(v): return 20 * np.log10(np.abs(v) + 1e-9)
