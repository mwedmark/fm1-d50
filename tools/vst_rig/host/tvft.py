import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvft.py note,vel,k=v ...: saw partial, cutoff 20, TVF env depth 100 (levels 100) with the caller's times: total level (dB re its
# final) per 40 ms frame until the filter is open -> times (ms) to come within 20/6/2 dB; A vs B. The TVA is flat, so the level
# follows the cutoff.
SECS=float(os.environ.get("SECS",4)); CUT=int(os.environ.get("CUT",20))
def times(X,f0):
  x=X.mean(1); n=int(0.004*SR); e=10*np.log10(np.convolve(x**2,np.ones(n)/n,'same')+1e-14)
  fin=np.median(e[int((SECS-1.5)*SR):int((SECS-1.1)*SR)]); on=np.argmax(e>fin-70)
  st=e[on+int(0.003*SR)]; up=fin>st; E=e[on+int(0.003*SR):]
  return [(np.argmax(E>fin-k) if up else np.argmax(E<fin+k))/SR*1000+3 for k in (20,6,2)], st-fin
for sp in sys.argv[1:]:
  a=sp.split(','); note,vel=int(a[0]),int(a[1]); p1={6:1,8:50,13:CUT,15:0,18:100,27:100,28:100,29:100,30:100}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in a[2:])})
  f0=440*2**((note-69)/12); line=sp
  for w,X in zip('AB',ab(make(p1=p1),note,SECS,vel=vel)):
    t,s=times(X,f0); line+=f" | {w} "+' '.join(f"{v:6.0f}" for v in t)+f" ms start {s:+.1f}dB"
  print(line,flush=True)
