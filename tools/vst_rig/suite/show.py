import json,sys
d=json.load(open(f'suite/res_{sys.argv[1]}.json'))['res']; ar=sys.argv[2]; n=int(sys.argv[3]) if len(sys.argv)>3 else 8
rs=[r for r in d if r['area']==ar]
import random; random.seed(1)
sel=sorted(rs,key=lambda r:-r['err'] if r['err']==r['err'] else -1e9)
for r in (sel[:n] if '-r' not in sys.argv else random.sample(rs,n)):
  x={k:v for k,v in r.items() if k not in('area','dh')}; print(json.dumps(x)[:330])
