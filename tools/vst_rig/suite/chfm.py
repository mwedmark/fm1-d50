import sys; sys.path.insert(0,'suite'); from suite import *
from scipy.signal import hilbert, butter, sosfiltfilt
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); dp=int(sys.argv[3]); hk=int(sys.argv[4]) if len(sys.argv)>4 else 8
  jobs=[(C("chorus", f"r{rt}", "chorus", p1=SAW, common={42: ct, 43: rt, 44: dp, 45: 100}, secs=4.0, hold=3.6),js) for rt in (10,30,50,60,70,85,100)]
  f0=261.63*hk
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      o=[]
      for X in (A,B):
        y=X[int(0.3*SR):int(3.5*SR),0]; sos=butter(4,[f0-120,f0+120],'bandpass',fs=SR,output='sos'); z=hilbert(sosfiltfilt(sos,y))
        ph=np.unwrap(np.angle(z)); fi=np.diff(ph)*SR/2/np.pi; fi=np.convolve(fi,np.ones(200)/200,'same')[2000:-2000]
        sp=np.abs(np.fft.rfft(fi-fi.mean())); fr=np.fft.rfftfreq(len(fi),1/SR); k=np.argmax(sp[1:])+1
        o.append((fr[k],np.percentile(fi,99)-np.percentile(fi,1)))
      print(c['name'],'A rate %.2f dev %.1f Hz | B rate %.2f dev %.1f'%(o[0][0],o[0][1],o[1][0],o[1][1]))
