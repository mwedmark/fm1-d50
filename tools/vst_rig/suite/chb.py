import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js); cts=[int(x) for x in sys.argv[2].split(',')]; rt=int(sys.argv[3]); dp=int(sys.argv[4])
  jobs=[(C("chorus", f"type{ct + 1}", "chorus", p1=SAW, common={42: ct, 43: rt, 44: dp, 45: 50}, secs=4.0, hold=3.6),js) for ct in cts]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      bA=band_db(A.mean(1),0.3,3.6,THIRD); bB=band_db(B.mean(1),0.3,3.6,THIRD)-g
      print(c['name'],' '.join(f'{int(THIRD[k])}:{bB[k]-bA[k]:+.1f}' for k in range(len(bA)) if bA[k]>-50 or bB[k]>-50))
