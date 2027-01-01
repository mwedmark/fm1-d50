import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# ringlvl.py: ring-structure levels, A vs B, each re its own struct-1 partial-1-alone level (saw, note 60). Cases: structure,
# partials_on (1 P1, 2 P2 / ring only, 3 both), P2 coarse, P1/P2 wave (0 sq,1 saw) and PCM numbers (byte 7).
NOTE=60
def lvl(R,p):
  x=R(p,NOTE,1.5).mean(1)[int(0.4*SR):int(1.2*SR)]; return 10*np.log10((x**2).mean()+1e-14)
CASES=[]
for st in [int(s) for s in os.environ.get("ST","1,2,4,5,7").split(",")]:
  for on in (1,2,3):
    for c2 in (36,43,48):
      for w in ((1,1),(0,1),(1,0)) if st==2 else ((1,1),):
        CASES.append((st,on,c2,w))
ref={w:lvl(R,make(p1={6:1,8:50},common={10:0,46:1})) for w,R in (('A',render_a),('B',render_b))}
print(f"ref P1 alone: A {ref['A']:.1f} B {ref['B']:.1f}",flush=True)
for st,on,c2,w in CASES:
  if on==1 and c2!=36: continue
  p1={6:w[0],8:50,7:20}; p2={0:c2,6:w[1],8:50,7:20}
  p=make(p1=p1,p2=p2,common={10:st-1,46:on})
  a=lvl(render_a,p)-ref['A']; b=lvl(render_b,p)-ref['B']
  print(f"st {st} on {on} c2 {c2} w {w}: A {a:+6.1f} B {b:+6.1f} B-A {b-a:+5.1f}",flush=True)
