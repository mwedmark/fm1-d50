import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  c=[c for c in cases() if c['name']==sys.argv[1]][0]; _,A,B=run_case((c,'s14.js'))
  f0=fund(c); t0,t1=0.3,max(0.6,c['hold']-0.05)
  fA=find_f0(A.mean(1),f0,t0,t1); fB=peak_freq(B.mean(1),fA,t0,t1); print('f0',f0,'fA',fA,'fB',fB)
  seg=A.mean(1)[int(t0*SR):int(t1*SR)]; P=np.abs(np.fft.rfft(seg*np.hanning(len(seg)))); fr=np.fft.rfftfreq(len(seg),1/SR)
  b=(fr>25)&(fr<f0*5); k=np.argsort(-P*b)[:5]; print('A top',[(round(fr[i],1),round(20*np.log10(P[i]/P[b].max()),1)) for i in k])
  seg=B.mean(1)[int(t0*SR):int(t1*SR)]; P=np.abs(np.fft.rfft(seg*np.hanning(len(seg)))); k=np.argsort(-P*b)[:5]; print('B top',[(round(fr[i],1),round(20*np.log10(P[i]/P[b].max()),1)) for i in k])
