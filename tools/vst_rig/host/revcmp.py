import sys,os,warnings; warnings.filterwarnings('ignore'); sys.path.insert(0,'host'); from revir import *
# revcmp.py who type...: reverb IR metrics: onset ms (first 1 ms bin within 20 dB of max), energy dB per window re total
# (0-50, 50-100, 100-300, 300-1000, 1000-2000 ms after onset), T30 s from the EDC (both sides summed), L/R corr of the IR
def met(h):
  e=(h**2).sum(0); b=int(0.001*SRA); E=np.add.reduceat(e,np.arange(0,len(e),b)); on=int(np.argmax(E>E.max()*0.01))
  tot=e.sum(); s=on*b; W=[(0,50),(50,100),(100,300),(300,1000),(1000,2000)]
  wd=[10*np.log10(e[s+int(a*SRA/1000):s+int(c*SRA/1000)].sum()/tot+1e-12) for a,c in W]
  edc=10*np.log10(np.cumsum(e[::-1])[::-1]/tot+1e-12); t=np.arange(len(e))/SRA
  i5=np.argmax(edc<-5); i35=np.argmax(edc<-35); t30=2*(t[i35]-t[i5]) if i35>i5 else float('nan')
  i25=np.argmax(edc<-25); t20=3*(t[i25]-t[i5]) if i25>i5 else float('nan')
  c=np.corrcoef(h[0],h[1])[0,1]
  return on,wd,t20,t30,c,10*np.log10(tot)
w=sys.argv[1]
for t in map(int,sys.argv[2:]):
  h,D,W=rev_ir(w,t); on,wd,t20,t30,c,tot=met(h)
  print(f"{w} t{t:2d} on {on:3d}ms win "+' '.join(f"{v:+6.1f}" for v in wd)+f" T20 {t20:.2f} T30 {t30:.2f} corr {c:+.2f} E {tot:+.1f}",flush=True)
