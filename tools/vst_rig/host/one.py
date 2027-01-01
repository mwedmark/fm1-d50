import sys,os; sys.path.insert(0,'host'); os.environ['NOCACHE']='1'; from ir import *
r=int(sys.argv[1]); tm,taus,h,f0=irs('A',0,r,25,K=1,hopper=0.25,secs=float(sys.argv[2]))
idx=np.where((taus>=25)&(taus<=40))[0]; a=np.abs(h[:,0][:,idx]); pos=taus[idx][np.argmax(a,1)]
step=max(1,int(0.25/(tm[1]-tm[0]))); print(r,' '.join(f"{p:.1f}" for p in pos[::step][:40]))
