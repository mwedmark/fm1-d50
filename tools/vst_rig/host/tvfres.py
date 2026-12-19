import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfres.py note,vel,k=v ...: saw partial, resonance 30, KF 0: the resonant peak (cutoff) in semitones re 1 kHz per 50 ms, A vs B
SECS=float(os.environ.get("SECS",4)); STEP=float(os.environ.get("STEP",0.05))
def track(X,f0):
  x=X.mean(1); n=4096; out=[]
  for t in np.arange(0.02,SECS-1.2,STEP):
    i=int(t*SR); s=x[i:i+n]*np.hanning(n); S=np.abs(np.fft.rfft(s,1<<15)); fq=np.fft.rfftfreq(1<<15,1/SR)
    b=fq>1.5*f0; k=np.argmax(S*b*fq); out.append(12*np.log2(max(fq[k],1)/1000))
  return np.array(out)
for sp in sys.argv[1:]:
  a=sp.split(','); note,vel=int(a[0]),int(a[1]); p1={6:1,8:50,13:10,14:30,15:0,18:100,27:100,28:100,29:100,30:100}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in a[2:])})
  f0=440*2**((note-69)/12); print(sp,flush=True)
  for w,X in zip('AB',ab(make(p1=p1),note,SECS,vel=vel)):
    print(' ',w,' '.join(f"{v:+4.0f}" for v in track(X,f0)),flush=True)
