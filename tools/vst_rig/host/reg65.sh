# reg65.sh TAG: regress 65d9c49 (render_65.js) vs working tree on D-05 U1 11..14 and PND50-00 11..18 -> host/reg65_TAG.log
cd "$(dirname "$0")/.."; L=host/reg65_$1.log
OLDJS=render_65.js venv/bin/python host/regress.py ../d05/bin/D05-U1.bin 0 1 2 3 > $L 2>&1
OLDJS=render_65.js venv/bin/python host/regress.py ../d05/syx/PND50-00.syx 0 1 2 3 4 5 6 7 >> $L 2>&1
venv/bin/python host/regsum.py $L | tee -a $L
