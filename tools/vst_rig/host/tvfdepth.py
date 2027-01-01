import sys,json; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfdepth.py base d1 d2 ...: saw note 60, TVF KF 0, env levels 100 (sustain 100) at depth d: the sustained level read back as a static
# cutoff through host/tvfmap.json (each side its own map): the envelope's effective swing in panel units, A vs B
m=json.load(open('host/tvfmap.json'))
def inv(w,l): M=np.array(m[w][:12]); return np.interp(l,M,np.arange(0,45,4))
base=int(sys.argv[1]); vel=int(os.environ.get('VEL',100)); ex={int(k):int(v) for k,v in (x.split('=') for x in os.environ.get('EX','').split(',') if x)}
for d in map(int,sys.argv[2:]):
  r=[]
  for w,R in (('A',render_a),('B',render_b)):
    p1={6:1,8:50,13:base,15:0,18:d,22:0,27:100,28:100,29:100,30:100}; p1.update(ex)
    X=R(make(p1=p1),60,1.5,vel=vel); x=X.mean(1)[int(0.5*SR):int(1.0*SR)]; l=10*np.log10((x**2).mean()+1e-14); r.append(f"{w} {inv(w,l)-base:+5.1f}")
  print(f'base {base} depth {d} vel {vel}:',' | '.join(r),flush=True)
