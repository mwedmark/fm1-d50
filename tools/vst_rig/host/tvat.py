import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvat.py note,vel,k=v,k=v ...: saw partial, TVA attack: times (ms) to reach -30/-12/-3 dB of the final level, and the level; A vs B
def times(X,f0=261.6):
  x=X.mean(1); n=int(max(0.002,3.0/f0)*SR); e=np.sqrt(np.convolve(x**2,np.ones(n)/n,'same'))+1e-9; d=20*np.log10(e)
  fin=np.median(d[int((float(os.environ.get("SECS",4))-2.0)*SR):int((float(os.environ.get("SECS",4))-1.6)*SR)]); on=np.argmax(d>fin-60)
  if os.environ.get('DOWN'):
    D=d[on+int(0.06*SR):]; return [np.argmax(D<fin+k)/SR*1000+60 for k in (12,6,2)], fin
  return [ (np.argmax(d>fin-k)-on)/SR*1000 for k in (30,12,3)], fin
for sp in sys.argv[1:]:
  a=sp.split(','); note,vel=int(a[0]),int(a[1]); p1={6:1,8:50}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in a[2:])})
  q=make(p1=p1); line=sp
  for w,X in zip('AB',ab(q,note,float(os.environ.get("SECS",4)),vel=vel)):
    t,f=times(X,440*2**((note-69)/12)); line+=f" | {w} "+' '.join(f"{v:6.0f}" for v in t)+f" ms {f:+.1f}dB"
  print(line,flush=True)
