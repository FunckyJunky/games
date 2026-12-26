#!/bin/bash
# pub.sh [version]: put build/erroroffline.opk on error.blue/funkey with a fresh screenshot. Version = the date (2026.12.27; the same day again: 2026.12.27.1).
set -e; cd "$(dirname "$0")/.."; DT=$(python3 -c "import json;print(json.load(open('day/day.json'))['date'])"); V=${1:-${DT//-/.}}
python3 - <<'P'
import subprocess,os,numpy as np
from PIL import Image
os.makedirs('build/look',exist_ok=True);subprocess.run(['build/tst','shots','build/look'],check=True,env=dict(os.environ,EO_DATA='build/data',EO_DIR='/tmp/eo-look'))
n=open('build/look/names.txt').read().split('\n');a=np.fromfile('build/look/all.raw','u1').reshape(-1,240,240,3);Image.fromarray(a[n.index('hut hello')]).resize((480,480),0).save('build/shot-480.png')
P
python3 pipe/phone.py
NOTES=$(python3 -c "
import json;D=json.load(open('day/day.json'));print(D.get('notes') or 'De dag van '+D['date'])")
../funkey-opkpub.sh build/erroroffline.opk --version "$V" --about "Elke ochtend iets nieuws: krant, brief, lied, radioshow, tijdmachine en Glovia in haar hutje. Werkt zonder internet." --notes "$NOTES" --shot build/shot-480.png

bash pipe/online.sh   # the same day for the phone: error.blue/error.online
