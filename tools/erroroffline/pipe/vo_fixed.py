#!/usr/bin/env python3
"""vo_fixed.py : assets/vo.mp3 and voice.h, the remarks that stay the same every day. Only needed when assets/fixed.json changes.
argument 1: the folder of the first day with web/vo.mp3 and voice.h (the 61 remarks and greetings)"""
from lib import *
import re
S=sys.argv[1];h=open(S+'/voice.h').read();N=re.search(r'VOX\[VON\]=\{(.*?)\};',h)[1];A=[float(x.rstrip('f')) for x in re.search(r'VOA\[VON\]=\{(.*?)\}',h)[1].split(',')];L=[float(x.rstrip('f')) for x in re.search(r'VOL_\[VON\]=\{(.*?)\}',h)[1].split(',')]
v=load(S+'/web/vo.mp3');o=[v,np.zeros(int(.3*SR),'f4')];t=(len(v)+len(o[1]))/SR;n0=len(A);names=N
for k,(s,w) in enumerate(split('vraag')+split('open')+split('doei')):
    s,w=trim(s,w);s=fadeio(level(s,.13));A.append(t);L.append(len(s)/SR);o+=[s,np.zeros(int(.2*SR),'f4')];t+=len(s)/SR+int(.2*SR)/SR;names+=',"~q%d"'%k;print(k,w[0][0],'...',w[-1][0],round(L[-1],2))
enc(np.concatenate(o),ROOT+'/assets/vo.mp3',lufs=None)
open(ROOT+'/voice.h','w').write('/* made by pipe/vo_fixed.py */\n#define VON %d\n#define QV0 %d\n#define G0 %d\nstatic const char*VOX[VON]={%s};\nstatic float VOA[VON+8]={%s},VOL_[VON+8]={%s};\n'%(len(A),n0,n0+29,names,','.join('%.3ff'%a for a in A),','.join('%.3ff'%a for a in L)))
