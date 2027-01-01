import sys; sys.path.insert(0,'host'); from ir import *
# wetrms.py rate depth types...: wet/dry RMS per side, A and B, and B/A
r,d=int(sys.argv[1]),int(sys.argv[2]); BAL=int(__import__("os").environ.get("BAL",100))
for t in map(int,sys.argv[3:]):
  out=[]
  for w in 'AB':
    R=(lambda p:render_a(p,36,3.0,trim=False)) if w=='A' else (lambda p:render_b(p,36,3.0,trim=False))
    W=R(stim(t,r,d,BAL)); D=R(stim(t,r,d,0)); s=slice(int(0.5*44100),int(1.8*44100))
    out.append([float(np.sqrt((W[s,c]**2).mean()/(D[s,c]**2).mean())) for c in (0,1)])
  print(f"type{t+1} r{r} d{d}: A {out[0][0]:.2f}/{out[0][1]:.2f} B {out[1][0]:.2f}/{out[1][1]:.2f} B/A dB {20*np.log10(out[1][0]/out[0][0]):+.1f}/{20*np.log10(out[1][1]/out[0][1]):+.1f}",flush=True)
