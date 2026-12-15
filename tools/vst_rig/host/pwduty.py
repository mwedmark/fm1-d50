import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# pwduty.py pw,depth[,rate] ...: square (cutoff 100, KF 11) at note 36 with the PW LFO; per 80 ms frame the duty whose pulse spectrum
# |sin(pi k d)| (k=1..48) fits best; prints 2/50/98th percentile duty and register-equivalent (64*(-log2 d - 1)), A vs B
NOTE=36; f0=440*2**((NOTE-69)/12); K=48; D=np.exp(np.linspace(np.log(0.004),np.log(0.5),400))
T=np.abs(np.sin(np.pi*np.outer(D,np.arange(1,K+1)))); T=20*np.log10(T+1e-3); T-=T.max(1,keepdims=True)
def duty(x):
  n=len(x); S=np.abs(np.fft.rfft(x*np.hanning(n))); h=np.array([S[int(round(k*f0*n/SR))-1:int(round(k*f0*n/SR))+2].max() for k in range(1,K+1)])
  h=20*np.log10(h+1e-12); h-=h.max(); return D[np.argmin(np.abs(np.maximum(T,-40)-np.maximum(h,-40)).mean(1))]
for sp in sys.argv[1:]:
  a=list(map(int,sp.split(','))); pw,dp=a[0],a[1]; rt=a[2] if len(a)>2 else 20
  p=make(p1={6:0,8:pw,13:100,15:11,18:0,10:0 if dp else 0,11:dp},common={26:rt}); line=sp
  for w,R in (('A',render_a),('B',render_b)):
    x=R(p,NOTE,8.0).mean(1); n=int(0.08*SR); ds=np.array([duty(x[i:i+n]) for i in range(int(0.5*SR),int(6.5*SR),n//2)])
    q=np.percentile(ds,[2,50,98]); line+=f" | {w} duty "+' '.join(f"{v:.3f}" for v in q)+" reg "+' '.join(f"{64*(-np.log2(v)-1):4.0f}" for v in q)
  print(line,flush=True)
if os.environ.get('SER'):
  pw,dp=map(int,os.environ['SER'].split(','))
  p=make(p1={6:0,8:pw,13:100,15:11,18:0,11:dp},common={26:int(os.environ.get('RATE',20))})
  for w,R in (('A',render_a),('B',render_b)):
    x=R(p,NOTE,8.0).mean(1); n=int(0.08*SR); print(w,' '.join(f"{64*(-np.log2(duty(x[i:i+n]))-1):.0f}" for i in range(int(0.5*SR),int(4.5*SR),n//2)))
if os.environ.get('VELS'):
  for sp in os.environ['VELS'].split():
    pw,pv,vel=map(int,sp.split(',')); p=make(p1={6:0,8:pw,9:pv,13:100,15:11,18:0,11:0}); line=sp
    for w,R in (('A',render_a),('B',render_b)):
      x=R(p,NOTE,1.5,vel=vel).mean(1); d=duty(x[int(0.4*SR):int(0.9*SR)]); line+=f" | {w} duty {d:.3f} reg {64*(-np.log2(d)-1):4.0f}"
    print(line,flush=True)
