import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# cvlvl.py note kf: static level (dB) of a saw partial vs cutoff 0..100 step 5, depth 0, A and B (B offset to A at the top)
note,kf=int(sys.argv[1]),int(sys.argv[2])
def lv(x): s=x.mean(1)[int(0.4*SR):int(0.9*SR)]; return 10*np.log10((s**2).mean()+1e-14)
r={w:[lv(R(make(p1={6:1,8:50,13:c,15:kf,18:0}),note,1.2)) for c in range(0,101,5)] for w,R in (('A',render_a),('B',render_b))}
o=r['A'][-1]-r['B'][-1]
for i,c in enumerate(range(0,101,5)): print(f"c {c:3d} A {r['A'][i]:6.1f} B {r['B'][i]+o:6.1f}")
