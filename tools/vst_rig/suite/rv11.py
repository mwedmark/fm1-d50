import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; t=int(sys.argv[2])
  c=[x for x in cases() if x['name']==f'type{t}'][0]
  _,A,B=run_case((c,js))
  def bins(x):
    p=(x**2).sum(1); h=int(0.02*SR); return 10*np.log10(np.array([p[i:i+h].sum() for i in range(0,len(p)-h,h)])+1e-20)
  a=bins(A); b=bins(B); print('A',' '.join(f'{v:.0f}' for v in a[:30])); print('B',' '.join(f'{v:.0f}' for v in b[:30]))
