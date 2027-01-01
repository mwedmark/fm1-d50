import sys; sys.path.insert(0,'suite'); from suite import *
def pk(h,f0,kmin):
  h=np.nan_to_num(np.array(h),nan=-120); k=kmin+int(np.argmax(h[kmin:]))
  if 0<k<len(h)-1:
    a,b,c=h[k-1],h[k],h[k+1]; d=0.5*(a-c)/(a-2*b+c) if (a-2*b+c)!=0 else 0
  else: d=0
  return (k+1+d)*f0, h[k]
if __name__=='__main__':
  js=sys.argv[1]; n=int(sys.argv[2]); res=int(sys.argv[3]); cuts=range(int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6]))
  jobs=[(C('m',f'c{c}','static',p1={**SAW,13:c,14:res},note=n,secs=1.0,hold=0.8),js) for c in cuts]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); K=int(9000/f0); hA=harm_db(A.mean(1),f0,.2,.75,K); hB=harm_db(B.mean(1),f0,.2,.75,K)
      fa,la=pk(hA,f0,2); fb,lb=pk(hB,f0,2)
      print(f"{c['name']} A {fa:6.0f} Hz {la:5.1f} | B {fb:6.0f} {lb:5.1f} | ratio {fb/fa:.3f}")
