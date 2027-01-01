import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; t=int(sys.argv[2]); bals=[int(x) for x in sys.argv[3].split(',')]
  jobs=[(C("reverb", f"b{b}", "reverb", p1={**SAW, 44: 100, 13: 70}, patch={30: t-1, 31: b}, secs=4.0, hold=1.5),js) for b in bals]
  def lv(x,a,b): s=x[int(a*SR):int(b*SR)]; return 10*np.log10((s**2).sum(1).mean()+1e-20)
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      print(c['name'],'sustain A %.1f B %.1f | tail A %.1f B %.1f'%(lv(A,.5,1.4),lv(B,.5,1.4),lv(A,1.6,2.0),lv(B,1.6,2.0)))
