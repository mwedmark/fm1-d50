# penvA.py BANK IDX PART [k=v ...]: envelope (dB, 0.1 s) of one partial alone, A vs B
import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
if __name__=='__main__':
  bank=abrig.load_bank(sys.argv[1]); i=int(sys.argv[2]); pt=int(sys.argv[3]); p=bank[i*448:(i+1)*448]
  off=[0,64,192,256][pt]; P=dict(enumerate(p[off:off+54])); P.update({int(k):int(v) for k,v in (x.split('=') for x in sys.argv[4:])})
  q=make(p1=P); A=render_a(q,60,6.0); B=render_b(q,60,6.0)
  def env(X): h=int(0.1*SR); s=(X**2).sum(1); return [10*np.log10(s[j:j+h].mean()+1e-20) for j in range(0,len(s)-h,h)]
  ea=env(A); eb=env(B); g=max(ea); gb=max(eb)
  print('A',' '.join(f"{v-g:.0f}" for v in ea)); print('B',' '.join(f"{v-gb:.0f}" for v in eb))
