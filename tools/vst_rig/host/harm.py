import sys; sys.path.insert(0,'host'); from ab import *
# harm.py patchidx: dH1-8 (B-A, each relative to own RMS) and dRMS for variants: full dry (no rev/chorus), each tone, each partial
bank=abrig.load_bank(os.path.expanduser(os.environ.get('BANK',abrig.REPO + '/roms/d05/bin/D05-U1.bin')))
NOTE=int(os.environ.get('NOTE',60))
for i in map(int,sys.argv[1:]):
  p0=bytearray(bank[i*448:(i+1)*448]); print(i, abrig.patch_name(p0))
  def mod(u=3,l=3):
    p=bytearray(p0); p[384+31]=0; p[128+45]=0; p[320+45]=0
    p[128+46]=p0[128+46]&u; p[320+46]=p0[320+46]&l; return bytes(p)
  for nm,kw in (('dry',{}),('U',dict(l=0)),('L',dict(u=0)),('U p1',dict(u=1,l=0)),('U p2',dict(u=2,l=0)),('L p1',dict(u=0,l=1)),('L p2',dict(u=0,l=2))):
    q=mod(**kw)
    if q[128+46]==0 and q[320+46]==0: continue
    A,B=ab(q,NOTE,4.0); f0=440*2**((NOTE-69)/12); t0,t1=0.25,2.95
    h=lambda x:abrig.harmonics(x.mean(1),f0,t0,t1)-abrig.db(np.sqrt((x[int(t0*SR):int(t1*SR)].mean(1)**2).mean()))
    hA=h(A); hB=h(B); ra=abrig.db(np.sqrt((A[int(t0*SR):int(t1*SR)]**2).mean())); rb=abrig.db(np.sqrt((B[int(t0*SR):int(t1*SR)]**2).mean()))
    print(f"  {nm:5s} dRMS {rb-ra:+5.1f} | A h1-8 "+" ".join(f"{v:4.0f}" for v in hA)+" | B-A "+" ".join(f"{v:+5.1f}" for v in hB-hA),flush=True)
