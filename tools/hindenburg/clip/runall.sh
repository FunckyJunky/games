cd /home/claude/clip; python3 ../games/tools/hindenburg/stamp.py
timeout 280 python3 tri.py 2>&1 | grep -v "LOG\|\[" | tail -2; cp tri.bin tri0.bin; cp tri.json tri0.json; python3 cut.py >/dev/null
python3 - <<'P'
import json,numpy as np,subprocess
J=json.load(open('tri.json')); M=[]
for i,q in enumerate(J): M+=[-1 if q[1] in('cell','hull','glow','skin','skinIn') or q[0].startswith('luik') and q[3]==2 else i]*int(q[2])
np.array(M,np.int32).tofile('mesh2.bin'); subprocess.run(['./top','cells.bin','tri.bin','mesh2.bin'])
P
python3 feetbin.py; python3 body.py >/dev/null; python3 bodybin.py | grep "new\|runs"; python3 ../games/tools/hindenburg/stamp.py
