import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  t=int(sys.argv[1]); jss=sys.argv[2].split(','); rds=[tuple(map(int,x.split(','))) for x in sys.argv[3].split(';')]
  cs=[C("chorus", f"type{t} r{r} d{d}", "chorus", p1=SAW, common={42: t-1, 43: r, 44: d, 45: 50}, secs=4.0, hold=3.6) for r,d in rds]
  for js in jss:
    g=global_offset(js)
    with Pool(8) as P: R=list(P.imap(run_case,[(c,js) for c in cs]))
    out=[measure(c,A,B,g) for c,A,B in R]
    print(js,' '.join(f"{c['name'].split(' ',1)[1]}:{o['err']:.1f}{o['worst'][0]}" for c,o in zip(cs,out)),'sum %.1f'%sum(min(o['err'],10) for o in out))
