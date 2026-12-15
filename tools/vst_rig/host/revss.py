import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
# revss.py type...: steady-state (held saw, note 60, 0.8-2.5 s) wet-only (bal 100) over dry (bal 0) RMS per side, A and B, and wet L/R corr
for t in map(int,sys.argv[1:]):
  out=[]
  for w in 'AB':
    R=(lambda p:render_a(p,60,3.5,hold=3.0,trim=False)) if w=='A' else (lambda p:render_b(p,60,3.5,hold=3.0,trim=False))
    W=R(make(p1={6:1,8:50},patch={30:t,31:100})); D=R(make(p1={6:1,8:50},patch={30:t,31:0})); s=slice(int(0.8*44100),int(2.5*44100))
    g=[20*np.log10(np.sqrt((W[s,c]**2).mean()/(D[s,c]**2).mean())) for c in (0,1)]
    out.append(f"{w} {g[0]:+.1f}/{g[1]:+.1f} dB corr {np.corrcoef(W[s,0],W[s,1])[0,1]:+.2f}")
  print(t,' | '.join(out),flush=True)
