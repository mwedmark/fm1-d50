import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# velo.py: TVA velocity range law. Saw partial, p36 (velocity range) 100/75/25/0, vel 20..127: level dB rel. vel 100, A vs B (RJS env picks B)
def lv(X): s=slice(int(0.3*SR),int(1.5*SR)); return 20*np.log10(np.sqrt((X[s]**2).mean())+1e-12)
for p36 in (100,75,25,0):
  for who in 'AB':
    r={v:lv((render_a if who=='A' else render_b)(make(p1={36:p36}),60,2.0,vel=v)) for v in (20,50,100,127)}
    print(f"p36 {p36} {who}: "+' '.join(f"v{v} {r[v]-r[100]:+.1f}" for v in r)+f" | abs v100 {r[100]:.1f}",flush=True)
