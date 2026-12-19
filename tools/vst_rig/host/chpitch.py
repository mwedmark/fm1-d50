import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import *
from scipy.signal import butter, sosfiltfilt, hilbert
# chpitch.py who type rate,depth[,bal] ...: wet-only (bal 100) pitch track of the fundamental (saw PW50, note 48) on L and R:
# modulation rate (Hz), p2p cents (median per-second), env mod dB, L/R corr of the pitch tracks
SRA=44100
def pitchtrack(x,f0,sr=SRA,dec=147):
  sos=butter(4,[f0*0.75,f0*1.3],btype='band',fs=sr,output='sos'); a=hilbert(sosfiltfilt(sos,x))
  ph=np.unwrap(np.angle(a)); fi=np.diff(ph)*sr/(2*np.pi); 
  k=len(fi)//dec*dec; fi=fi[:k].reshape(-1,dec).mean(1); env=np.abs(a)[:k].reshape(-1,dec).mean(1)
  return 1200*np.log2(np.maximum(fi,1)/f0), env, sr/dec
def meas(who,t,r,d,bal=100,note=48,secs=float(os.environ.get("SECS",12))):
  p=make(p1={6:1,8:50},common={42:t,43:r,44:d,45:bal})
  X=render_a(p,note,secs) if who=='A' else render_b(p,note,secs)
  f0=440*2**((note-69)/12); out=[]
  for ch in (0,1):
    c,e,fs=pitchtrack(X[:,ch],f0); s=slice(int(0.6*fs),int((secs-1.2)*fs)); c=c[s]; e=e[s]
    cm=c-np.median(c); n=1<<16; S=np.abs(np.fft.rfft(np.clip(cm,-200,200)*np.hanning(len(cm)),n)); fq=np.fft.rfftfreq(n,1/fs); b=(fq>0.05)&(fq<15)
    f=fq[b][np.argmax(S[b])]; per=int(fs)
    p2p=np.median([np.percentile(c[i:i+per],95)-np.percentile(c[i:i+per],5) for i in range(0,len(c)-per,per)])
    out.append((f,p2p,20*np.log10(np.percentile(e,95)/np.percentile(e,5)),c))
  cc=np.corrcoef(out[0][3],out[1][3])[0,1]
  return out,cc
if __name__=="__main__":
  who=sys.argv[1]; t=int(sys.argv[2])
  for rd in sys.argv[3:]:
    v=list(map(int,rd.split(','))); o,cc=meas(who,t,*v)
    print(f"{who} t{t+1} {rd}: "+" | ".join(f"{'LR'[i]} {f:.2f}Hz {p:.1f}c env{e:.1f}dB" for i,(f,p,e,_) in enumerate(o))+f" | pitch corr {cc:+.2f}",flush=True)
