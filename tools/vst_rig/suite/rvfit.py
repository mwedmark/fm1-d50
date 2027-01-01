# rvfit.py TYPE [MAXEV]: fit wet, fb_ov, early, damp, size of one reverb type (modes 0..2) to the plugin; host build rvt.js
import sys, os, re, json; sys.path.insert(0, 'suite'); from suite import *
from scipy.optimize import minimize
FIELDS = "mode time wet tap_l tap_r fb gate reverse fb_ov echo pol_r cross pre damp onset early cluster er_l er_r fade size".split()
DEF = dict(echo=1, pol_r=1, cross=0, pre=0, damp=1, onset=-1, early=1, cluster=0, er_l=0, er_r=0, fade=0, size=1)
def table():
    s = open(os.path.expanduser(os.path.dirname(os.path.abspath(__file__)) + '/../../../third_party/picofaced5/include/d5_engine/d5_effects.h')).read()
    a = s.index('kReverbTypes[32] = {'); b = s.index('};', a)
    rows = []
    for m in re.finditer(r'^\s*\{([^}]*)\},', s[a:b], re.M):
        v = [x.strip().rstrip('f') for x in m.group(1).split(',')]
        v = [1.0 if x == 'true' else 0.0 if x == 'false' else float(x) for x in v]
        r = dict(DEF); r.update(dict(zip(FIELDS, v))); rows.append(r)
    return rows
def stim(t):
    return [C("reverb", f"type{t}", "reverb", p1={**SAW, 44: 100, 13: 70}, patch={30: t - 1, 31: 100}, secs=6.0, hold=0.15),
            C("reverb", f"type{t} long", "reverb", p1={**SAW, 44: 100, 13: 70}, patch={30: t - 1, 31: 100}, secs=6.0, hold=1.0)]
def bins(x):
    p = (x ** 2).sum(1); h = int(0.02 * SR)
    return 10 * np.log10(np.array([p[i:i + h].sum() for i in range(0, len(p) - h, h)]) + 1e-20)
if __name__ == '__main__':
    SPW = float(os.environ.get('SPW', '1.0'))
    t = int(sys.argv[1]); maxev = int(sys.argv[2]) if len(sys.argv) > 2 else 120
    r = table()[t - 1]
    os.environ.pop('RVT', None)
    goff = global_offset('rvt.js')
    S = stim(t); RA = [run_case((c, 'rvt.js'))[1] for c in S]; AA = [bins(x) for x in RA]
    def spec(x):   # tail colour: third-octave bands of the long note's tail, 1.05..2.5 s
        return band_db(x.mean(1), 1.05, 2.5, THIRD)
    SA = spec(RA[1])
    def obj(x, verbose=False):
        wet, fb, early, damp, size = (r['wet'] if os.environ.get('FIXWET') else np.exp(x[0])), x[1], x[2], x[3], x[4]
        if not (0.05 < fb < 0.97 and 0 <= early < 8 and 0.3 < damp < 3 and 0.35 < size <= 1.0): return 99.0
        os.environ['RVT'] = f"{t}:{wet:.4f},{fb:.4f},{early:.3f},{damp:.3f},{r['onset']:.2f},{size:.3f}"
        e = []; sp = 0.0
        for i, (c, eA) in enumerate(zip(S, AA)):
            XB = run_case((c, 'rvt.js'))[2]; eB = bins(XB); k = min(len(eA), len(eB)); ref = eA[:k].max(); v = eA[:k] > ref - 45
            e.append(np.abs(np.maximum(eB[:k] - goff, ref - 60) - np.maximum(eA[:k], ref - 60))[v])
            if i == 1 and SPW > 0:
                SB = spec(XB); ok = (SA > -40) & (THIRD[:-1] < 12000); sp = float(np.mean(np.abs(SB - SA)[ok]))
        e = np.concatenate(e); return float(np.mean(e) + 0.5 * np.percentile(e, 90) + SPW * sp)
    x0 = np.array([np.log(r['wet']), r['fb_ov'] if r['fb_ov'] > 0 else 0.6, r['early'], r['damp'], r['size']])
    f0 = obj(x0)
    res = minimize(obj, x0, method='Nelder-Mead', options=dict(maxfev=maxev, initial_simplex=np.array([x0] + [x0 + d for d in np.diag([0.3, 0.05, 0.5, 0.2, -0.1])]), xatol=1e-3, fatol=0.02))
    x = res.x; out = dict(t=t, before=round(f0, 3), after=round(float(res.fun), 3), wet=float(r['wet'] if os.environ.get('FIXWET') else np.exp(x[0])), fb_ov=float(x[1]), early=float(x[2]), damp=float(x[3]), size=float(x[4]), nfev=res.nfev)
    json.dump(out, open(f'suite/rvfit/t{t}.json', 'w')); print(json.dumps(out))
