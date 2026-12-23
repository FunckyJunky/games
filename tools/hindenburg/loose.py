# lists every beam, bar, rail and pipe with an end that touches nothing: python3 loose.py
import sys,json; sys.path.insert(0,'/home/claude/test')
from shot import *
import numpy as np
from collections import defaultdict
with sync_playwright() as p:
    b,pg=open_page(p,400,300); pg.set_default_timeout(900000); P=[]; n=pg.evaluate("__h.PRIMS.length")
    for i in range(0,n,40000): P+=json.loads(pg.evaluate(f"JSON.stringify(__h.PRIMS.slice({i},{i+40000}),(k,v)=>typeof v=='number'?+v.toFixed(3):v)"))
    R=pg.evaluate("Array.from({length:260},(_,i)=>i)"); b.close()
print(len(P),'pieces')
C=2.0; H=defaultdict(list)
for i,q in enumerate(P):
    lo,hi=q[2:5],q[5:8]
    if (hi[0]-lo[0])*(hi[1]-lo[1])*(hi[2]-lo[2])>4e5 or q[8]=='hall': continue
    for x in range(int((lo[0]-.1)//C),int((hi[0]+.1)//C)+1):
        for y in range(int((lo[1]-.1)//C),int((hi[1]+.1)//C)+1):
            for z in range(int((lo[2]-.1)//C),int((hi[2]+.1)//C)+1): H[x,y,z].append(i)
def segd(p,a,b):
    d=b-a; t=np.clip(np.dot(p-a,d)/max(1e-9,np.dot(d,d)),0,1); return np.linalg.norm(p-a-d*t)
grp=defaultdict(list)
for i,q in enumerate(P): grp[q[0]].append(i)
out=[]
for i,q in enumerate(P):
    s=q[1]
    if not s or q[8] in('hall','door','post','person') : continue
    a,b=np.array(s[0:3]),np.array(s[3:6]); L=np.linalg.norm(b-a); r=s[6]
    if L<.45 or r<.009: continue
    for e,E in enumerate((a,b)):
        ok=False; pad=.05+(r*1.1 if q[9]=='girder' else .03)
        for j in H.get((int(E[0]//C),int(E[1]//C),int(E[2]//C)),()):
            t=P[j]
            if j==i: continue
            if any(E[k]<t[2+k]-pad-r or E[k]>t[5+k]+pad+r for k in range(3)): continue
            if t[0]==q[0]: # same bent pipe: only its joints
                if t[1] and min(np.linalg.norm(E-np.array(t[1][:3])),np.linalg.norm(E-np.array(t[1][3:6])))<.01: ok=True; break
                continue
            if t[1] and not t[1][7]:
                if segd(E,np.array(t[1][:3]),np.array(t[1][3:6]))<t[1][6]+pad+r*.5: ok=True; break
            else: ok=True; break
        if not ok: out.append((q[8],q[9],[round(v,2) for v in E],round(L,2),round(r,3)))
# at the hull itself?
c=defaultdict(list)
for o in out: c[o[0],o[1],o[4]].append(o)
print(len(out),'loose ends')
for k,l in sorted(c.items(),key=lambda t:-len(t[1])): print(k,len(l),[x[2] for x in l[:7]])
