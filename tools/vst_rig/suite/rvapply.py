# rvapply.py T1 T2 ...: write the fitted rows (suite/rvfit/tN.json) into kReverbTypes
import sys, os, re, json
F = os.path.expanduser(os.path.dirname(os.path.abspath(__file__)) + '/../../../third_party/picofaced5/include/d5_engine/d5_effects.h')
FIELDS = "mode time wet tap_l tap_r fb gate reverse fb_ov echo pol_r cross pre damp onset early cluster er_l er_r fade size".split()
DEF = dict(echo=1, pol_r=1, cross=0, pre=0, damp=1, onset=-1, early=1, cluster=0, er_l=0, er_r=0, fade=0, size=1)
s = open(F).read(); a = s.index('kReverbTypes[32] = {'); b = s.index('};', a)
blk = s[a:b]; rows = list(re.finditer(r'^(\s*)\{([^}]*)\},(.*)$', blk, re.M))
for t in map(int, sys.argv[1:]):
    d = json.load(open(f'suite/rvfit/t{t}.json')); m = rows[t - 1]
    v = [x.strip() for x in m.group(2).split(',')]
    r = dict(DEF); r.update(dict(zip(FIELDS, v)))
    r['wet'] = f"{d['wet']:.3f}f"; r['fb_ov'] = f"{d['fb_ov']:.4f}f"; r['early'] = f"{d['early']:.2f}f"; r['damp'] = f"{d['damp']:.2f}f"; r['size'] = f"{d['size']:.3f}f"
    def fmt(k):
        x = str(r[k]);
        if k == 'cross' or k == 'cluster': return 'true' if x in ('true', '1', '1.0') else 'false'
        if k in ('mode', 'time'): return str(int(float(x.rstrip('f'))))
        return x if x.endswith('f') else f"{float(x):.2f}f"
    new = m.group(1) + '{' + ', '.join(fmt(k) for k in FIELDS) + '},' + m.group(3)
    blk = blk.replace(m.group(0), new, 1)
s = s[:a] + blk + s[b:]; open(F, 'w').write(s)
