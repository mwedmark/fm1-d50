import re,numpy as np
from scipy.optimize import minimize
from scipy.signal import freqz
fs=32000
G,T=np.load('roms/abrig/suite/lpf_target.npy').T
s=open('d50/resample_table.inc').read()
Tb=np.array([[int(v) for v in r.split(',')] for r in re.findall(r'\{([-\d,]+)\}',s)])/16384.
ts=np.array([k-5-p/256 for p in range(256) for k in range(12)]); hs=Tb.flatten()
R=np.array([20*np.log10(abs(np.sum(hs*np.exp(-1j*2*np.pi*f/fs*ts))/256)) for f in G])
need=T-R
sel=G<=15000; W=np.where(G<12000,1.0,0.3)
def bq(p):
  b0,b1,b2,a1,a2=p
  w,h=freqz([b0,b1,b2],[1,a1,a2],worN=2*np.pi*G/fs); return 20*np.log10(abs(h)+1e-9)
def cost(p):
  r=np.roots([1,p[3],p[4]])
  if np.any(abs(r)>=0.98): return 1e6
  return np.sum((W*(bq(p)-need))[sel]**2)
best=None
for x0 in ([0.3,0.4,0.1,-0.3,0.1],[0.5,0.5,0,0,0],[0.25,0.5,0.25,-0.2,0.2]):
  r=minimize(cost,x0,method='Nelder-Mead',options=dict(maxiter=20000,xatol=1e-9,fatol=1e-12))
  if best is None or r.fun<best.fun: best=r
p=best.x; print('biquad',np.round(p,6), 'cost',round(best.fun,3))
e=bq(p)-need
print(' '.join(f"{g/1000:.1f}:{v:+.2f}" for g,v in zip(G[::4],e[::4])))
print('need',' '.join(f"{g/1000:.1f}:{v:.1f}" for g,v in zip(G[::4],need[::4])))
np.save('roms/abrig/suite/lpf_bq.npy',p)
