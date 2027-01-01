import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# vc1cmp.py WHO [groups]: VC-1 probes (FINDINGS 3/3b/4) on A (VST) or B (host engine, RJS): tvf res lvl att dec
who=sys.argv[1]; G=sys.argv[2:] or ['tvf','res','lvl','att','dec']
R=render_a if who=='A' else render_b
def harm(X,f0,t0=0.4,t1=1.4,K=40):
  m=X.mean(1)[int(t0*SR):int(t1*SR)]; n=len(m); S=np.abs(np.fft.rfft(m*np.hanning(n),1<<18)); fq=np.fft.rfftfreq(1<<18,1/SR)
  return np.array([20*np.log10(S[(fq>k*f0*0.98)&(fq<k*f0*1.02)].max()+1e-12) for k in range(1,K+1)])
def env(X,hop=0.01):
  m=X.mean(1); n=int(hop*SR); k=len(m)//n; return 20*np.log10(np.sqrt((m[:k*n].reshape(k,n)**2).mean(1))+1e-12)
f0=65.406
if 'tvf' in G:
  ref=harm(R(make(p1={13:100}),36,2.0),f0)
  for c in (20,30,40,50,60,64,70):
    h=harm(R(make(p1={13:c}),36,2.0),f0)-ref; k=np.where(h<-3)[0]
    if len(k)==0: print(f"{who} tvf c{c}: open"); continue
    i=k[0]; fc=f0*(i+1) if i==0 else f0*(i+(h[i-1]+3)/(h[i-1]-h[i]))
    j=np.where(h<-18)[0]; f18=f0*(j[0]+1) if len(j) else 0
    print(f"{who} tvf c{c}: f-3 {fc:.0f} Hz f-18/f-3 {f18/fc:.2f} h1 {h[0]:+.1f}",flush=True)
if 'res' in G:
  r0=harm(R(make(p1={13:50,14:0}),36,2.0),f0)
  for q in (10,20,24,26,30):
    h=harm(R(make(p1={13:50,14:q}),36,2.0),f0)-r0; print(f"{who} res {q}: h1 {h[0]:+.1f} peak {h.max():+.1f} at h{np.argmax(h)+1}",flush=True)
if 'lvl' in G:
  e100=env(R(make(),60,2.0))[40:140].mean()
  for L in (90,70,50,30,10,0):
    e=env(R(make(p1={44:L,45:L,46:L,47:L}),60,2.0))[40:140].mean(); print(f"{who} lvl L{L}: {e-e100:+.1f} dB",flush=True)
if 'att' in G:
  for T in (40,50,60,70,80):
    e=env(R(make(p1={39:T}),60,8.0,hold=7.5)); a=10**(e/20); top=a[int(6.5/0.01):int(7.3/0.01)].mean()
    t90=np.argmax(a>=0.9*top)*0.01-0.0; t50=np.argmax(a>=0.5*top)*0.01; print(f"{who} att T1 {T}: t50 {t50:.2f} t90 {t90:.2f} s",flush=True)
if 'dec' in G:
  for T in (50,60,70,80):
    e=env(R(make(p1={40:T,45:0,46:0,47:0}),60,6.0,hold=5.5)); a=10**(e/20); pk=np.argmax(a); top=a[pk]
    t50=(np.argmax(a[pk:]<=0.5*top))*0.01; t10=(np.argmax(a[pk:]<=0.1*top))*0.01; print(f"{who} dec T2 {T}: t50 {t50:.2f} t10 {t10:.2f} s",flush=True)
