import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# eq2.py: EQ gain curves (EQ on / EQ flat, per harmonic of a saw at note 24, 1/3-oct smoothed) for A and B; flat A-B tilt
f0=32.703; K=360; FB=np.array([100,160,250,400,630,1000,1600,2500,4000,6300,10000])
def harm(X,t0=0.4,t1=1.9):
  m=X.mean(1)[int(t0*SR):int(t1*SR)]; n=len(m); S=np.abs(np.fft.rfft(m*np.hanning(n),1<<19)); fq=np.fft.rfftfreq(1<<19,1/SR)
  return np.array([S[(fq>k*f0-4)&(fq<k*f0+4)].max()+1e-12 for k in range(1,K+1)])
fq=f0*np.arange(1,K+1)
def bands(g,ok): return [20*np.log10(np.sqrt(np.mean(g[ok&(fq>f/2**(1/6))&(fq<f*2**(1/6))]**2))) for f in FB]
cfg={'low v4 +12':{37:4,38:24},'low v10 +12':{37:10,38:24},'low v10 -12':{37:10,38:0},'hi v8 q4 +12':{39:8,40:4,41:24},'hi v16 q4 +12':{39:16,40:4,41:24},'hi v16 q0 +12':{39:16,40:0,41:24},'hi v16 q8 +12':{39:16,40:8,41:24},'hi v12 q4 -12':{39:12,40:4,41:0}}
base={37:8,38:12,39:12,40:3,41:12}
print('      '+' '.join(f"{int(f):>6d}" for f in FB))
fl={}
for w,R in (('A',render_a),('B',render_b)):
  F=harm(R(make(p1={13:100},common=base),24,2.2)); fl[w]=F; ok=F>F.max()*1e-3
  for name,c in cfg.items():
    d=dict(base); d.update(c); G=harm(R(make(p1={13:100},common=d),24,2.2))/F
    print(f"{w} {name:14s}"+' '.join(f"{v:+6.1f}" for v in bands(G,ok)),flush=True)
ok=(fl['A']>fl['A'].max()*1e-3)&(fl['B']>fl['B'].max()*1e-3); d=bands(fl['A']/fl['B'],ok); print("flat A-B      "+' '.join(f"{v-d[5]:+6.1f}" for v in d))
