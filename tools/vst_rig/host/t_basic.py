import sys; sys.path.insert(0,'host'); from ab import *; from synth import *; import abrig
for wave in (0,1):
  for note in (48,60,72):
    p=make(p1={6:wave})
    A,B=ab(p,note,3.0)
    f0=440*2**((note-69)/12)
    hA=abrig.harmonics(A.mean(1),f0,0.3,1.8); hB=abrig.harmonics(B.mean(1),f0,0.3,1.8)
    rA=abrig.db(np.sqrt((A[13000:80000]**2).mean())); rB=abrig.db(np.sqrt((B[13000:80000]**2).mean()))
    # pitch: strongest peak near f0
    def pk(x):
      m=x.mean(1)[13000:80000]; S=np.abs(np.fft.rfft(m*np.hanning(len(m)),1<<20)); fq=np.fft.rfftfreq(1<<20,1/44100); b=(fq>f0/2.5)&(fq<f0*1.2); return fq[b][np.argmax(S[b])]
    print(f"wave{wave} n{note} rms A {rA:.1f} B {rB:.1f} f A {pk(A):.1f} B {pk(B):.1f} | hA-rA "+" ".join(f"{v:.0f}" for v in hA-hA[0])+" | hB "+" ".join(f"{v:.0f}" for v in hB-hB[0])+" | SM/corr A %.1f %.2f B %.1f %.2f"%(side_mid(A)+side_mid(B)))
