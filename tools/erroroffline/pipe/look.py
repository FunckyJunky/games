#!/usr/bin/env python3
"""look.py [names]: all screens of the day (or only those that start with these names) on sheets to look at: build/look-N.png. Uses build/tst."""
import subprocess,os,sys
import numpy as np
from PIL import Image,ImageDraw
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));os.makedirs(R+'/build/look',exist_ok=True)
subprocess.run([R+'/build/tst','shots',R+'/build/look'],check=True,env=dict(os.environ,EO_DATA=R+'/build/data',EO_DIR='/tmp/eo-look'))
n=open(R+'/build/look/names.txt').read().split('\n')[:-1];a=np.fromfile(R+'/build/look/all.raw','u1').reshape(-1,240,240,3);want=sys.argv[1:]
q=[i for i in range(len(n)) if not want or any(n[i].startswith(w) for w in want)];C,P=6,24
for f in os.listdir(R+'/build'):
    if f.startswith('look-'):os.remove(R+'/build/'+f)
for p in range(0,len(q),P):
    g=q[p:p+P];rows=(len(g)+C-1)//C;im=Image.new('RGB',(C*246,rows*258),(20,20,24));d=ImageDraw.Draw(im)
    for k,i in enumerate(g):im.paste(Image.fromarray(a[i]),(k%C*246+3,k//C*258+15));d.text((k%C*246+4,k//C*258+1),f'{i} {n[i]}',fill=(255,220,120))
    im.save(R+f'/build/look-{p//P+1}.png');print(f'build/look-{p//P+1}.png')
