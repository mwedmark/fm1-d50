import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# kflvl.py note cut kf...: saw, TVF env depth DEPTH (levels 100, T1 T1): level (dB) per 20 ms over the first 400 ms and at 2 s, re
# the same patch at KF 11 (pitch-tracking) and depth 0, per side
note,cut=int(sys.argv[1]),int(sys.argv[2]); D=int(os.environ.get('DEPTH',100)); T1=int(os.environ.get('T1',60))
def lv(x,t,w=0.02): s=x.mean(1)[int(t*SR):int((t+w)*SR)]; return 10*np.log10((s**2).mean()+1e-14)
for kf in map(int,sys.argv[3:]):
  for w,R in (('A',render_a),('B',render_b)):
    ref=lv(R(make(p1={6:1,8:50,13:cut,15:11,18:0}),note,3.0),1.5,0.3)
    x=R(make(p1={6:1,8:50,13:cut,15:kf,18:D,22:T1,27:100,28:100,29:100,30:100}),note,3.0)
    print(f"kf {kf:2d} {w}",' '.join(f"{lv(x,t)-ref:5.0f}" for t in np.arange(0.0,0.4,0.02)),f"| 1.5s {lv(x,1.5,0.3)-ref:+.1f}",flush=True)
