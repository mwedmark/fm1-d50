import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ws=[int(x) for x in sys.argv[2].split(',')]; ns=[int(x) for x in sys.argv[3].split(',')]
  g=global_offset(js)
  jobs=[(C('p',f'w{w} n{n}','pcm',p1={7:w},common={10:2,46:1},note=n,secs=1.5,hold=1.2),js) for w in ws for n in ns]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=A.mean(1)[int(0.05*SR):int(0.6*SR)]; b=B.mean(1)[int(0.05*SR):int(0.6*SR)]
      R[c['name']]=(rms_db(a),rms_db(b)-g-rms_db(a))
  for w in ws: print(f'w{w}',' '.join(f"n{n}:{R[f'w{w} n{n}'][0]:.0f}/{R[f'w{w} n{n}'][1]:+.1f}" for n in ns))
