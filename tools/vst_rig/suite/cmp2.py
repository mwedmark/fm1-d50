"""cmp2.py OLD NEW [N]: per-area pass and error sum (err capped at 20), and the N biggest per-case changes"""
import json, sys, os
H = os.path.dirname(os.path.abspath(__file__))
a = {(r['area'], r['name']): r for r in json.load(open(f"{H}/res_{sys.argv[1]}.json"))['res']}
b = {(r['area'], r['name']): r for r in json.load(open(f"{H}/res_{sys.argv[2]}.json"))['res']}
n = int(sys.argv[3]) if len(sys.argv) > 3 else 8
ks = [k for k in b if k in a]; C = lambda e: min(e, 20)
for ar in sorted(set(k[0] for k in ks)):
    kk = [k for k in ks if k[0] == ar]
    pa = sum(a[k]['err'] <= 1 for k in kk); pb = sum(b[k]['err'] <= 1 for k in kk)
    sa = sum(C(a[k]['err']) for k in kk); sb = sum(C(b[k]['err']) for k in kk)
    if pa != pb or abs(sa - sb) > 0.05: print(f"{ar:7s} pass {pa}->{pb}  errsum {sa:.1f}->{sb:.1f}")
print(f"ALL pass {sum(a[k]['err']<=1 for k in ks)}->{sum(b[k]['err']<=1 for k in ks)} errsum {sum(C(a[k]['err']) for k in ks):.1f}->{sum(C(b[k]['err']) for k in ks):.1f}")
d = sorted(ks, key=lambda k: -abs(C(b[k]['err']) - C(a[k]['err'])))[:n]
for k in d: print(f"  {k[0]} {k[1]:28s} {a[k]['err']:6.2f} -> {b[k]['err']:6.2f} {b[k]['worst']}")
