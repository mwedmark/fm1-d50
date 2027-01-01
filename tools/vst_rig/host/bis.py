import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
bank=abrig.load_bank(os.path.expanduser(abrig.REPO + '/roms/d05/bin/D05-U1.bin'))
real=bytearray(bank[0:448]); real[384+31]=0; real[128+45]=0; real[320+45]=0; real[320+46]=0  # upper only, dry
neu=bytearray(make(p1={6:1,8:50}))
def test(nm,p):
  A=render_a(bytes(p),60,3.0); sa,ca=side_mid(A); print(f"{nm}: S/M {sa:+.1f} corr {ca:+.2f}",flush=True)
test('real U dry',real)
for nm,(a,b) in {'UP1':(0,54),'UP2':(64,118),'UC':(138,176),'PB':(402,421)}.items():
  p=bytearray(real); p[a:b]=neu[a:b]; test('real but neutral '+nm,p)
for nm,(a,b) in {'UC':(138,176),'PB':(402,421)}.items():
  p=bytearray(neu); p[a:b]=real[a:b]; test('neutral but real '+nm,p)
