#!/usr/bin/env python3
"""prev.py : take yesterday's voices for the diary out of the OPK that is on the site now -> cache/prev/D1..D5 (mp3, capt, capb), and vo.mp3 stays the same."""
from lib import *
import tempfile,shutil
opk=os.path.join(ROOT,'../../public/funkey/opk/erroroffline.opk');d=tempfile.mkdtemp();subprocess.run(['unsquashfs','-q','-n','-f','-d',d,opk],check=True,stdout=subprocess.DEVNULL)
j=json.load(open(d+'/tracks.json'));b=open(d+'/day.bin','rb').read();o=CACHE+'/prev';shutil.rmtree(o,ignore_errors=True);os.makedirs(o)
for k in range(1,6):
    t=j['tracks'][f'D{k}'];shutil.copy(d+f'/D{k}.mp3',o);open(o+f'/D{k}.capt','wb').write(b[t['t']:t['t']+t['nt']]);open(o+f'/D{k}.capb','wb').write(b[t['b']:t['b']+t['nb']])
json.dump({'date':j['date']},open(o+'/date.json','w'));shutil.rmtree(d);print('voices of',j['date'])
