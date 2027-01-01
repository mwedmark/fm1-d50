import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import *
# pwm.py wave,pw,lfodepth,lforate ...: per-harmonic level tracks (h1..h4, note 48): mod rate of h1 and p2p dB of h1..h4
def tracks(x,f0,sr=44100,fr=0.06):
  m=x.mean(1); n=int(fr*sr); hop=n//2; out=[]
  for i in range(int(0.3*sr),len(m)-n-int(1.2*sr),hop):
    w=m[i:i+n]*np.hanning(n); S=np.abs(np.fft.rfft(w,1<<15)); fq=np.fft.rfftfreq(1<<15,1/sr)
    out.append([20*np.log10(S[(fq>k*f0*0.97)&(fq<k*f0*1.03)].max()+1e-9) for k in range(1,5)])
  return np.array(out),sr/hop
for sp in sys.argv[1:]:
  wv,pw,dp,rt=map(int,sp.split(',')); p=make(p1={6:wv,8:pw,10:0,11:dp},common={26:rt}); f0=130.81
  line=sp
  for w,X in zip('AB',ab(p,48,8.0)):
    T,fs=tracks(X,f0); t=T[:,0]-T[:,0].mean(); S=np.abs(np.fft.rfft(t*np.hanning(len(t)),1<<14)); fq=np.fft.rfftfreq(1<<14,1/fs); b=(fq>0.1)&(fq<15)
    line+=f" | {w} {fq[b][np.argmax(S[b])]:.2f}Hz p2p "+" ".join(f"{np.percentile(T[:,k],95)-np.percentile(T[:,k],5):.1f}" for k in range(4))+" mean "+" ".join(f"{T[:,k].mean()-T[:,0].mean():.1f}" for k in range(1,4))
  print(line,flush=True)
