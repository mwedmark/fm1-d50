# reg.sh TAG: regress (base 2c1b696+hall engine vs working tree) on D-05 U1 11..14 and PND50-00 11..18 -> host/reg_TAG.log
cd "$(dirname "$0")/.."; L=host/reg_$1.log
OLDJS=${OLD:-render_2c3.js} venv/bin/python host/regress.py ../d05/bin/D05-U1.bin 0 1 2 3 > $L 2>&1
OLDJS=${OLD:-render_2c3.js} venv/bin/python host/regress.py ../d05/syx/PND50-00.syx 0 1 2 3 4 5 6 7 >> $L 2>&1
venv/bin/python host/regsum.py $L | tee -a $L
