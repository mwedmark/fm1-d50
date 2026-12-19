import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
bank=abrig.load_bank(os.path.expanduser(abrig.REPO + '/roms/d05/bin/D05-U1.bin'))
for i in range(4):
  for nm,mute in (('U',320),('L',128)):
    p=bytearray(bank[i*448:(i+1)*448]); p[mute+46]=0
    A=render_b(bytes(p),60,4.0); r=np.sqrt((A[13000:120000]**2).mean(0)); print(i,nm,'only: B L %.1f R %.1f dB'%tuple(20*np.log10(r+1e-12)),flush=True)
