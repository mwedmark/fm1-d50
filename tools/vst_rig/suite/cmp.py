import json,sys
R=[{r['area']+' '+r['name']:r for r in json.load(open(f'suite/res_{t}.json'))['res']} for t in sys.argv[1:]]
for k in sorted(R[0]):
  print(f"{k:32s}"+' '.join(f"{(r[k]['err'] if k in r else -1):6.2f} {r[k].get('worst','')[:5]:5s}" for r in R))
