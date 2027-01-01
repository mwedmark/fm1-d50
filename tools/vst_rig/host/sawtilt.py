import sys,os,warnings; warnings.filterwarnings('ignore'); sys.path.insert(0,'host'); from ab import *; from synth import make
# sawtilt.py: saw (cutoff given, KF 0) spectrum A-B per 1/3-oct band, re 1 kHz, notes 24..72
FB=np.array([250,500,1000,2000,3000,4000,6000,8000,11000,14000])
cut=int(sys.argv[1]) if len(sys.argv)>1 else 100
def spec(X,f0,t0=0.4,t1=1.9):
  m=X.mean(1)[int(t0*SR):int(t1*SR)]; n=len(m); S=np.abs(np.fft.rfft(m*np.hanning(n),1<<19)); fq=np.fft.rfftfreq(1<<19,1/SR)
  K=int(16000/f0); return f0*np.arange(1,K+1),np.array([S[(fq>k*f0*0.99)&(fq<k*f0*1.01)].max()+1e-12 for k in range(1,K+1)])
print('note '+' '.join(f"{int(f):>6d}" for f in FB))
for note in (24,36,48,60,72):
  f0=440*2**((note-69)/12); p=make(p1={13:cut})
  fa,A=spec(render_a(p,note,2.2),f0); _,B=spec(render_b(p,note,2.2),f0)
  r=[]
  for f in FB:
    s=(fa>f/2**(1/6))&(fa<f*2**(1/6)); r.append(20*np.log10(np.sqrt(np.mean(A[s]**2))/np.sqrt(np.mean(B[s]**2))) if s.any() else np.nan)
  r=np.array(r); print(f"{note:4d} "+' '.join(f"{v-r[2]:+6.1f}" for v in r),flush=True)
