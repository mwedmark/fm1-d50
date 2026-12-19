import sys,os,json; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfmap.py: static map level(dB) vs TVF cutoff 0..100 (saw, note 60, KF 0, depth 0), A and B -> host/tvfmap.json
out={}
for w,R in (('A',render_a),('B',render_b)):
  m=[]
  for c in range(0,101,4):
    X=R(make(p1={6:1,8:50,13:c,15:0,18:0}),60,1.5); x=X.mean(1)[int(0.3*SR):int(1.0*SR)]; m.append(10*np.log10((x**2).mean()+1e-14))
  out[w]=m
json.dump(out,open('host/tvfmap.json','w')); print(' '.join(f"{c}:{a:.1f}/{b:.1f}" for c,a,b in zip(range(0,101,4),out['A'],out['B'])))
