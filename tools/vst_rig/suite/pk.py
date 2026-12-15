import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  kf=int(sys.argv[1]); js=sys.argv[2]
  for n in (24,36,48,60,72,84):
    c=C('o','x','static',p1={**SAW,2:kf},note=n,secs=1.2,hold=1.0); _,A,B=run_case((c,js))
    def f0(x):
      s=x.mean(1)[int(.3*SR):int(.95*SR)]; P=np.abs(np.fft.rfft(s*np.hanning(len(s)),8*len(s))); fr=np.fft.rfftfreq(8*len(s),1/SR)
      m=(fr>20)&(fr<3000); i=np.argmax(P*m); return fr[i]
    a=f0(A); b=f0(B); print(n,'A %.2f B %.2f cents %.1f'%(a,b,1200*np.log2(b/a)))
