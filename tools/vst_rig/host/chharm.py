import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
# chharm.py type rate depth bal [note]: held saw, dH1-8 (B-A, each re own RMS) and level B-A, through the chorus only
t,r,d,b=map(int,sys.argv[1:5]); note=int(sys.argv[5]) if len(sys.argv)>5 else 60
q=make(p1={6:1,8:50},common={42:t,43:r,44:d,45:b}); A,B=ab(q,note,4.0); f0=440*2**((note-69)/12); t0,t1=0.25,2.95
h=lambda x:abrig.harmonics(x.mean(1),f0,t0,t1)-abrig.db(np.sqrt((x[int(t0*SR):int(t1*SR)].mean(1)**2).mean()))
q0=make(p1={6:1,8:50}); A0,B0=ab(q0,note,4.0)
lv=lambda x,y:abrig.db(np.sqrt((x[int(t0*SR):int(t1*SR)]**2).mean()))-abrig.db(np.sqrt((y[int(t0*SR):int(t1*SR)]**2).mean()))
print(f"t{t+1} r{r} d{d} b{b} n{note}: B-A "+" ".join(f"{v:+5.1f}" for v in h(B)-h(A))+f" | gain over dry A {lv(A,A0):+.1f} B {lv(B,B0):+.1f}")
