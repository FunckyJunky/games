#!/usr/bin/env python3
"""zie.py what t t t [what t ..]: look at chosen moments of the pictures of the day on one sheet, build/zie.png (what = tm dc play song walk slide paper0 paper1 news2..5 way). Quicker than look.py. After "build.sh pc"."""
import subprocess,os,sys,numpy as np
from PIL import Image,ImageDraw
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));o=R+'/build/zie';os.makedirs(o,exist_ok=True)
subprocess.run([R+'/build/tst','zie',o]+sys.argv[1:],check=True,env=dict(os.environ,EO_DATA=R+'/build/data',EO_DIR='/tmp/eo-zie'))
n=open(o+'/names.txt').read().split('\n')[:-1];a=np.fromfile(o+'/all.raw','u1').reshape(-1,240,240,3);C=5;im=Image.new('RGB',(C*246,(len(n)+C-1)//C*258),(20,20,24));d=ImageDraw.Draw(im)
for k,x in enumerate(n):im.paste(Image.fromarray(a[k]),(k%C*246+3,k//C*258+15));d.text((k%C*246+4,k//C*258+1),x,fill=(255,220,120))
im.save(R+'/build/zie.png');print(len(n),'pictures in build/zie.png')
