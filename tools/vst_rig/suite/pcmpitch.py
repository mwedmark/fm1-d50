import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  jobs=[]
  for w in (60,63,75,80,85,99):
    for n in (36,48,60,72,84):
      jobs.append((C('pp',f'w{w+1} n{n}','pcm',p1={7:w},common={10:2,46:1},note=n,secs=2.0,hold=1.6),'render.js'))
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      mA,mB=A.mean(1),B.mean(1); seg=mA[int(.4*SR):int(1.5*SR)]
      S=np.abs(np.fft.rfft(seg*np.hanning(len(seg)))); fr=np.fft.rfftfreq(len(seg),1/SR); b=(fr>80)&(fr<5000); fp=fr[b][np.argmax(S[b])]
      fa=peak_freq(mA,fp,.4,1.5,0.99,1.01); fb=peak_freq(mB,fp,.4,1.5,0.99,1.01)
      print(c['name'],f"{fp:.0f}Hz {1200*np.log2(fb/fa):+.2f}c",flush=True)
