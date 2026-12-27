#!/usr/bin/env python3
"""vo_add.py take [take ...] : new fixed remarks behind the ones that are in assets/vo.mp3, and voice.h with them. The old clips stay byte for byte: an mp3 without a bit reservoir can be joined frame by frame.
The takes stand in assets/fixed.json and, after fetch.py --fixed, in the cache. Run it once for each new take; the clips get the names ~<take><number>."""
from lib import *
P=ROOT+'/assets/vo.mp3';h=open(ROOT+'/voice.h').read();g=lambda n:re.search(n+r'\]=\{(.*?)\}',h)[1]
N=re.search(r'VOX\[VON\]=\{(.*?)\};',h)[1];A=[float(x.rstrip('f')) for x in g(r'VOA\[VON\+8').split(',')];L=[float(x.rstrip('f')) for x in g(r'VOL_\[VON\+8').split(',')];n0=len(A);old=open(P,'rb').read()
def frames(b):
    """how many mp3 frames of 576 samples (MPEG 2, layer 3)"""
    i=n=0
    while i+4<=len(b):
        assert b[i]==255 and b[i+1]>>5==7,'not a frame at %d'%i
        br=[0,8,16,24,32,40,48,56,64,80,96,112,128,144,160][b[i+2]>>4]*1000;sr=[22050,24000,16000][b[i+2]>>2&3];i+=72*br//sr+(b[i+2]>>1&1);n+=1
    return n
t0=frames(old)*576/22050;o=[np.zeros(int(.1*SR),'f4')];t=t0+.1
for take in sys.argv[1:]:
    assert f'"~{take}0"' not in N,f'{take} is in voice.h already'
    for k,(s,w) in enumerate(split(take)):
        s,w=trim(s,w);s=fadeio(level(s,.13));A.append(t);L.append(len(s)/SR);z=int(.2*SR);o+=[s,np.zeros(z,'f4')];t+=len(s)/SR+z/SR;N+=',"~%s%d"'%(take,k);print(len(A)-1,w[0][0],'...',w[-1][0],round(L[-1],2))
enc(np.concatenate(o),'/tmp/vo_add.mp3',lufs=None);open(P,'wb').write(old+open('/tmp/vo_add.mp3','rb').read())
d=dict(re.findall(r'#define (\w+) (\d+)',h));d['VON']=len(A);d.setdefault('WV0',n0)
open(ROOT+'/voice.h','w').write('/* made by pipe/vo_fixed.py and vo_add.py */\n'+''.join(f'#define {k} {v}\n' for k,v in d.items())+'static const char*VOX[VON]={%s};\nstatic float VOA[VON+8]={%s},VOL_[VON+8]={%s};\n'%(N,','.join('%.3ff'%a for a in A),','.join('%.3ff'%a for a in L)))
