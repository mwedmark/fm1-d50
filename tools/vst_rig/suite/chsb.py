import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); rt=int(sys.argv[3]); dp=int(sys.argv[4])
  c=C("chorus", "x", "chorus", p1=SAW, common={42: ct, 43: rt, 44: dp, 45: 50}, secs=4.0, hold=3.6)
  _,A,B=run_case((c,js))
  for nm,X in (('A',A),('B',B)):
    for ch in (0,1):
      y=X[int(0.3*SR):int(3.5*SR),ch]; P=np.abs(np.fft.rfft(y*np.hanning(len(y))))**2; f=np.fft.rfftfreq(len(y),1/SR)
      m=(f>480)&(f<830); Pm=10*np.log10(P[m]/P.max()); fm=f[m]
      pk=[i for i in range(1,len(Pm)-1) if Pm[i]>Pm[i-1] and Pm[i]>=Pm[i+1] and Pm[i]>-60]
      print(nm,ch,' '.join(f'{fm[i]:.1f}:{Pm[i]:.0f}' for i in pk[:24]))
