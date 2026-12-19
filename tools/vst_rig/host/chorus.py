import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
# chorus.py type rate depth [which A|B]: wet-only chorus tracks vs dry, notes 24/36/48
def meas(x, dry, f0, sr=44100, hop=64, t0=0.4, t1=1.9):
  out=[]
  for ch in (0,1):
    tr,amp=delay_track(x[:,ch],dry[:,0],f0,sr,hop); s=slice(int(t0*sr/hop),int(t1*sr/hop)); tr=tr[s]; amp=amp[s]
    out.append((tr,amp))
  return out
def run(t,rate,depth,who,notes=(24,36,48)):
  res={}
  for n in notes:
    f0=440*2**((n-69)/12)
    c=dict(common={42:t,43:rate,44:depth,45:100}); d=dict(common={42:t,43:rate,44:depth,45:0})
    if who=='A': X=render_a(make(**c),n,3.0); D=render_a(make(**d),n,3.0)
    else: X=render_b(make(**c),n,3.0); D=render_b(make(**d),n,3.0)
    ar=np.sqrt((X[20000:110000]**2).mean(0)); dr=np.sqrt((D[20000:110000,0]**2).mean())
    tr=meas(X,D,f0); line=f" n{n} wet/dry L {20*np.log10(ar[0]/dr):+.1f} R {20*np.log10(ar[1]/dr):+.1f}dB"
    fits=[]
    for ch,(tk,amp) in enumerate(tr):
      per=1000/f0; mean=tk.mean()%per
      f,a,ph=sine_fit(tk,sr_tr:=44100/64); fits.append((f,a,ph))
      am=20*np.log10(np.percentile(amp,95)/np.percentile(amp,5)+1e-9)
      line+=f" | {'LR'[ch]} delay%per{per:.1f}={mean:.2f}ms mod {f:.2f}Hz ±{a:.3f}ms ampmod {am:.1f}dB"
    dph=((fits[1][2]-fits[0][2])/(2*np.pi))%1
    line+=f" | R-L phase {dph:.2f}turn"
    print(line,flush=True)
if __name__=="__main__":
  t,r,d=map(int,sys.argv[1:4]); who=sys.argv[4] if len(sys.argv)>4 else 'AB'
  for w in who: print(w,f"type{t+1} rate{r} depth{d}"); run(t,r,d,w)
