import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
from scipy.signal import find_peaks
def peaks(x,n=10,t0=0.3,t1=1.8):
  m=x.mean(1)[int(t0*44100):int(t1*44100)]; S=20*np.log10(np.abs(np.fft.rfft(m*np.hanning(len(m)),1<<18))+1e-9); fq=np.fft.rfftfreq(1<<18,1/44100)
  S-=S.max(); i,_=find_peaks(S,distance=40); i=i[np.argsort(S[i])[-n:]]; i=np.sort(i); return " ".join(f"{fq[k]:.0f}:{S[k]:.0f}" for k in i)
if __name__=="__main__":
  for kv in sys.argv[1:]:
    d=eval(kv); A,B=ab(make(**d),60,3.0); print(kv); print(" A",peaks(A)); print(" B",peaks(B))
