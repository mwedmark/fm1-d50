import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[2]; dt=float(sys.argv[3]) if len(sys.argv)>3 else 0.01; n=int(sys.argv[4]) if len(sys.argv)>4 else 60
  for nm in sys.argv[1].split('|'):
    c=[c for c in cases() if c['name']==nm and c['area'] in ('tva',)][0]; _,A,B=run_case((c,js))
    eA=env_db(A.mean(1),dt,dt); eB=env_db(B.mean(1),dt,dt); g=eA.max()
    print(nm,'A',' '.join(f"{v-g:.0f}" for v in eA[:n])); print(nm,'B',' '.join(f"{v-g:.0f}" for v in eB[:n]))
