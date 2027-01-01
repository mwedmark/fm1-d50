import sys,re,numpy as np
# regsum.py LOG: level spread (std of B-A over the patches; the global offset left out) and sum of max|dH| for base vs new
o=[];n=[];ho=[];hn=[]
for l in open(sys.argv[1]):
  m=re.search(r'lvl B-A ([-+\d.]+) -> ([-+\d.]+) \| maxdH ([\d.]+) -> ([\d.]+)',l)
  if m: a,b,c,d=map(float,m.groups()); o.append(a); n.append(b); ho.append(c); hn.append(d)
print(f"n={len(o)} lvl std {np.std(o):.2f} -> {np.std(n):.2f} dB (mean {np.mean(o):+.1f} -> {np.mean(n):+.1f}) | sum maxdH {sum(ho):.1f} -> {sum(hn):.1f}")
