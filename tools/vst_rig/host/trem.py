import sys,os; sys.path.insert(0,'host'); from chpitch import *
# trem.py who type rate,depth ...: wet-only envelope of the fundamental: AM rate Hz, depth dB (p95/p5), L/R env corr; pitch rate/p2p
if __name__=="__main__":
  who=sys.argv[1]; t=int(sys.argv[2])
  for rd in sys.argv[3:]:
    v=list(map(int,rd.split(','))); o,cc=meas(who,t,*v)
    res=[]
    p=make(p1={6:1,8:50},common={42:t,43:v[0],44:v[1],45:100}); secs=float(os.environ.get("SECS",8))
    X=render_a(p,48,secs) if who=='A' else render_b(p,48,secs)
    envs=[]
    for ch in (0,1):
      _,e,fs=pitchtrack(X[:,ch],130.81); s=slice(int(0.6*fs),int((secs-1.2)*fs)); e=e[s]; envs.append(e)
      el=20*np.log10(e+1e-9); el-=el.mean(); n=1<<16; S=np.abs(np.fft.rfft(el*np.hanning(len(el)),n)); fq=np.fft.rfftfreq(n,1/fs); b=(fq>0.05)&(fq<20)
      res.append(f"{'LR'[ch]} AM {fq[b][np.argmax(S[b])]:.2f}Hz {np.percentile(el,97)-np.percentile(el,3):.1f}dB")
    print(f"{who} t{t+1} {rd}: "+" | ".join(res)+f" | envcorr {np.corrcoef(*envs)[0,1]:+.2f} | pitch {o[0][0]:.2f}Hz {o[0][1]:.0f}c",flush=True)
