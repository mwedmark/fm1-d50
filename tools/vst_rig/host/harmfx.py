import sys; sys.path.insert(0,'host'); from ab import *
# harmfx.py patchidx: dH1-8 B-A with full effects / reverb off / chorus off / Upper chorus only off / Lower chorus only off
bank=abrig.load_bank(os.path.expanduser(os.environ.get('BANK',abrig.REPO + '/roms/d05/bin/D05-U1.bin')))
for i in map(int,sys.argv[1:]):
  p0=bytearray(bank[i*448:(i+1)*448]); print(i, abrig.patch_name(p0))
  def mod(rev=1,cu=1,cl=1):
    p=bytearray(p0)
    if not rev: p[384+31]=0
    if not cu: p[128+45]=0
    if not cl: p[320+45]=0
    return bytes(p)
  for nm,kw in (('full',{}),('norev',dict(rev=0)),('nocho',dict(cu=0,cl=0)),('noU-ch',dict(cu=0,rev=0)),('noL-ch',dict(cl=0,rev=0))):
    A,B=ab(mod(**kw),60,4.0); f0=261.63; t0,t1=0.25,2.95
    h=lambda x:abrig.harmonics(x.mean(1),f0,t0,t1)-abrig.db(np.sqrt((x[int(t0*SR):int(t1*SR)].mean(1)**2).mean()))
    hA=h(A); hB=h(B)
    print(f"  {nm:6s} A h1-8 "+" ".join(f"{v:4.0f}" for v in hA)+" | B-A "+" ".join(f"{v:+5.1f}" for v in hB-hA),flush=True)
