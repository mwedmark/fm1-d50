import sys,os; sys.path.insert(0,"host"); from ab import *; import ab as abm
# regress.py bank idx...: A vs B(old engine, render_old.js) vs B(new): level dB, max|dH1-8|, wobble Hz, L/R corr, S/M
OLD=os.path.join(os.path.dirname(os.path.abspath(__file__)),os.environ.get('OLDJS','render_old.js'))  # e9586c1's engine
def rb(p,js):
  here=abm.HERE; import tempfile; d=tempfile.mkdtemp(); pb=d+'/p.bin'; wb=d+'/b.wav'; open(pb,'wb').write(bytes(p))
  subprocess.run(['node',js,abm.FMD5,pb,'60','100','4.3','3.0',wb],check=True,stderr=subprocess.DEVNULL)
  x,_=sf.read(wb); return abrig.trim(abm.to44(x),4.0)
def hband(X,f0,t0,t1,n=8):
  # harmonics 1..n as the energy within +/-3 % of each, L and R powers summed, averaged over 0.5 s Hann frames (hop 0.25 s): a slow
  # chorus sweep moves energy between bins and between the sides, not out of the band, so its phase no longer decides the reading
  L=int(0.5*SR); w=np.hanning(L); P=0; k=0
  for i in range(int(t0*SR),int(t1*SR)-L+1,L//2):
    for ch in (0,1): P=P+np.abs(np.fft.rfft(X[i:i+L,ch]*w))**2
    k+=1
  fr=np.fft.rfftfreq(L,1/SR); P=P/k
  return np.array([10*np.log10(P[(fr>m*f0*0.97)&(fr<m*f0*1.03)].sum()+1e-30) for m in range(1,n+1)])
def met(X,A):
  f0=261.63; t0,t1=0.25,2.95; s=slice(int(t0*SR),int(t1*SR))
  if os.environ.get('HOLD_MET'):
    hA=abrig.harmonics(A.mean(1),f0,t0,t1)-abrig.db(np.sqrt((A[s].mean(1)**2).mean())); hX=abrig.harmonics(X.mean(1),f0,t0,t1)-abrig.db(np.sqrt((X[s].mean(1)**2).mean()))
  else:
    hA=hband(A,f0,t0,t1); hA-=10*np.log10((10**(hA/10)).sum()); hX=hband(X,f0,t0,t1); hX-=10*np.log10((10**(hX/10)).sum())
  hk=int(np.argmax(hA))+1; w=abrig.wobble(X.mean(1),hk*f0,t0,t1)
  L,R=X[s].T; c=np.corrcoef(L,R)[0,1]
  # level: 20 Hz high-pass first (SCORE.md 2026-12-15 s46): the VST passes a narrow pulse's DC, which follows the envelope and
  # read as level over the window; the FM-1's out is AC-coupled. LVL_HP=0 for the old reading.
  Y=X
  if os.environ.get('LVL_HP','1')!='0':
    from scipy.signal import butter,sosfilt
    Y=sosfilt(butter(2,20.0,'hp',fs=SR,output='sos'),X,axis=0)
  return abrig.db(np.sqrt(((Y[s]-Y[s].mean(0))**2).mean())), np.abs(hX-hA).max(), w[0], w[1], c
bank=abrig.load_bank(sys.argv[1])
for i in map(int,sys.argv[2:]):
  p=bank[i*448:(i+1)*448]; A=render_a(p,60,4.0); Bo=rb(p,OLD); Bn=render_b(p,60,4.0)
  la,_,wa,pa,ca=met(A,A); lo,ho,wo,po,co=met(Bo,A); ln,hn,wn,pn,cn=met(Bn,A)
  print(f"{i//8+1}{i%8+1} {abrig.patch_name(p)[:16]:16s} | lvl B-A {lo-la:+.1f} -> {ln-la:+.1f} | maxdH {ho:.1f} -> {hn:.1f} | wob A {wa:.2f}Hz/{pa:.0f}c B {wo:.2f}/{po:.0f} -> {wn:.2f}/{pn:.0f} | corr A {ca:+.2f} B {co:+.2f} -> {cn:+.2f}",flush=True)
