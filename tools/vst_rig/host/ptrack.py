import numpy as np, sys
from scipy.io import wavfile
f=sys.argv[1]; targets=[float(a) for a in sys.argv[2:]]
sr,x=wavfile.read(f); x=x.astype(float); x/=np.abs(x).max()
import os; ch=os.environ.get("CH"); m=(x[:,0] if ch=="L" else x[:,1] if ch=="R" else x[:,0]-x[:,1] if ch=="S" else x.mean(1)) if x.ndim>1 else x
act=np.where(np.abs(m)>0.02)[0]; s,e=act[0],act[-1]; seg=m[s:e]
for h in targets:
    n=int(0.12*sr); hop=int(0.02*sr); ce=[]
    for i in range(0,len(seg)-n,hop):
        w=seg[i:i+n]*np.hanning(n); P=np.abs(np.fft.rfft(w,8*n)); ff=np.fft.rfftfreq(8*n,1/sr)
        b=(ff>h*0.97)&(ff<h*1.03); idx=np.where(b)[0]; k=idx[np.argmax(P[b])]
        a,bb,c=np.log(P[k-1:k+2]+1e-12); d=0.5*(a-c)/(a-2*bb+c); ce.append(1200*np.log2((ff[k]+d*(ff[1]-ff[0]))/h))
    ce=np.array(ce); t=np.arange(len(ce))*hop/sr
    cs=ce-ce.mean(); sp=np.abs(np.fft.rfft(cs*np.hanning(len(cs)))); fq=np.fft.rfftfreq(len(cs),hop/sr); bd=(fq>1.5)&(fq<15)
    top=np.argsort(sp[bd])[-3:][::-1]
    per=' '.join('%.0f'%np.ptp(ce[(t>=a)&(t<a+1)]) for a in range(int(t[-1])))
    print(f'{h:.0f}Hz: peaks '+' '.join('%.2f'%fq[bd][j] for j in top)+f' | p2p/s: {per}')
