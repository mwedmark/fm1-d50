import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); g=global_offset(js); d=int(sys.argv[3]); r=int(sys.argv[4])
  c=C('c','x','static',p1=SAW,common={42:ct-1,43:r,44:d,45:50},note=48,secs=8.0,hold=7.8)
  _,A,B=run_case((c,js))
  E=[25*2**(k/1.0) for k in range(10)]
  def bands(X,gg):
    s=X[int(0.3*SR):int(7.5*SR)]; sd=(s[:,0]-s[:,1])/2; md=(s[:,0]+s[:,1])/2
    out=[]
    for y in (md,sd):
      P=np.abs(np.fft.rfft(y))**2; f=np.fft.rfftfreq(len(y),1/SR)
      out.append([10*np.log10(P[(f>=E[k])&(f<E[k+1])].sum()+1e-20)-gg for k in range(9)])
    return np.array(out)
  a=bands(A,0); b=bands(B,g)
  print('oct  ',' '.join(f'{int(E[k]):6d}' for k in range(9)))
  print('mid B-A',' '.join(f'{x:+6.1f}' for x in b[0]-a[0])); print('side B-A',' '.join(f'{x:+6.1f}' for x in b[1]-a[1]))
