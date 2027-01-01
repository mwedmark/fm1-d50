import sys; sys.path.insert(0,'host'); from ab import *; from synth import side_mid
# variants.py patchidx: width of the real patch with reverb off / chorus off / both off
bank=abrig.load_bank(os.path.expanduser(abrig.REPO + '/roms/d05/bin/D05-U1.bin'))
for i in map(int,sys.argv[1:]):
  p0=bytearray(bank[i*448:(i+1)*448])
  def mod(rev=True,cho=True,up=True,lo=True):
    p=bytearray(p0)
    if not rev: p[384+31]=0
    if not cho: p[128+45]=0; p[320+45]=0
    if not up: p[128+46]=0
    if not lo: p[320+46]=0
    return bytes(p)
  for nm,kw in (('full',{}),('norev',dict(rev=False)),('nocho',dict(cho=False)),('dry',dict(rev=False,cho=False)),('U norev',dict(rev=False,lo=False)),('L norev',dict(rev=False,up=False))):
    A,B=ab(mod(**kw),60,4.0); sa,ca=side_mid(A); sb,cb=side_mid(B)
    print(f"{i} {nm:8s} S/M A {sa:+.1f} B {sb:+.1f} corr A {ca:+.2f} B {cb:+.2f} rms A {abrig.db(np.sqrt((A[13000:120000]**2).mean())):.1f} B {abrig.db(np.sqrt((B[13000:120000]**2).mean())):.1f}",flush=True)
