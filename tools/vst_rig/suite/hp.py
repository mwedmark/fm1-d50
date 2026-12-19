# hp.py: print A and B harmonic levels (dB re total) for suite cases by name substring
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from suite import *
n=int(os.environ.get('NH','24'))
for c in cases():
  if not any(m==c['area']+' '+c['name'] for m in sys.argv[1:]): continue
  _,A,B=run_case((c,os.environ.get('RJS','render.js')))
  f0=F(c['note']) if not c['p1'].get(0) else F(c['note']+c['p1'][0]-36)
  for w,X in (('A',A),('B',B)):
    m=X.mean(1); print(c['name'],w,f"rms {rms_db(m[int(.3*SR):int(1.1*SR)]):.1f}",' '.join(f"{v:.0f}" for v in harm_db(m,f0,.3,c['hold']-.05,n)))
