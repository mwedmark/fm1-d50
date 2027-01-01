import sys; sys.path.insert(0,'host'); from ir import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
# irplot.py out.png who,t,r,d [who,t,r,d ...]  heatmaps of signed IR (L and R) over time
specs=sys.argv[2:]; fig,ax=plt.subplots(len(specs),2,figsize=(12,2.3*len(specs)),squeeze=False)
for i,sp in enumerate(specs):
  w,t,r,d=sp.split(',')[:4]; secs=float(sp.split(',')[4]) if len(sp.split(','))>4 else 6.0
  tm,taus,h,f0=irs(w,int(t),int(r),int(d),K=1,hopper=0.25,secs=secs)
  for ch in (0,1):
    a=ax[i,ch]; a.imshow(h[:,ch,:].T,aspect='auto',origin='lower',extent=[tm[0],tm[-1],0,taus[-1]],cmap='RdBu',vmin=-0.6,vmax=0.6); a.set_ylim(0,50); a.set_title(f"{sp} {'LR'[ch]}",fontsize=8)
plt.tight_layout(); plt.savefig(sys.argv[1],dpi=70)
