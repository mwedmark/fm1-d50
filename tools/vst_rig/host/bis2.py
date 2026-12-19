import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
bank=abrig.load_bank(os.path.expanduser(abrig.REPO + '/roms/d05/bin/D05-U1.bin'))
real=bank[0:448]; neu=bytearray(make(p1={6:1,8:50}))
print('real PB', list(real[402:421]), 'neu', list(neu[402:421]))
for k in range(18,37):
  if real[384+k]!=neu[384+k] and k!=31:
    p=bytearray(neu); p[384+k]=real[384+k]; A=render_a(bytes(p),60,3.0); sa,ca=side_mid(A); print(f"pb[{k}]={real[384+k]}: S/M {sa:+.1f} corr {ca:+.2f}",flush=True)
