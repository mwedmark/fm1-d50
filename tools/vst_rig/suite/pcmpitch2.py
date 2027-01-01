import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  w=int(sys.argv[1]); notes=range(int(sys.argv[2]),int(sys.argv[3]))
  jobs=[(C('pp',f'n{n}','pcm',p1={7:w},common={10:2,46:1},note=n,secs=1.6,hold=1.3),'render.js') for n in notes]
  out=[]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      mA,mB=A.mean(1),B.mean(1); seg=mA[int(.3*SR):int(1.25*SR)]
      S=np.abs(np.fft.rfft(seg*np.hanning(len(seg)))); fr=np.fft.rfftfreq(len(seg),1/SR); b=(fr>60)&(fr<6000); fp=fr[b][np.argmax(S[b])]
      fa=peak_freq(mA,fp,.3,1.25,0.99,1.01); fb=peak_freq(mB,fp,.3,1.25,0.99,1.01); out.append(f"{c['note']}:{1200*np.log2(fb/fa):+.1f}")
  print(' '.join(out))
