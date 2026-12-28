# body.bin: runs of cells where a standing man would be in something although the walking plane says free
import json,numpy as np,subprocess,sys
J=json.load(open('tri.json')); A=np.fromfile('cells.bin',np.float32).reshape(-1,3); n=len(A); O=np.fromfile('top.bin',np.float32,n)
SK=('cell','hull','glow','lamp','bulb')
M=[]
for i,q in enumerate(J): M+=[-1 if q[1] in SK or q[3]==2 and q[0].split(':')[0] in('luik','') or q[0]=='decks' else i]*int(q[2])
np.array(M,np.int32).tofile('mesh3.bin')
x,z,y=A[:,0]*.05,A[:,1]*.05,np.where(O>-90,O,A[:,2]); y=np.maximum(np.minimum(y,A[:,2]+.02),A[:,2]-.05)
C=[]
STAIR=(abs(x-174.8)<.85)&(A[:,2]>4.45)&(A[:,2]<6.78)
for k,(lo,hi,r) in enumerate(((.24,.8,.085),(.88,1.32,.125),(1.5,1.66,.08))):
    c=np.zeros((n,9),np.float32); c[:,0]=np.arange(n); c[:,1]=k; c[:,2]=c[:,5]=x; c[:,4]=c[:,7]=z; c[:,3]=y+lo; c[:,6]=y+hi; c[:,8]=r; C.append(c[~STAIR] if k==0 else c)
np.concatenate(C).tofile('b.bin'); o=subprocess.run(['./hit','b.bin','tri.bin','mesh3.bin'],capture_output=True,text=True).stdout
H={}
import collections; W=collections.Counter()
for l in o.splitlines():
    q=l.split(); i=int(q[0]); H.setdefault(i,set()).add(int(q[1])); W[(J[int(q[2])][0],J[int(q[2])][1])]+=1
print(n,'blocked',len(H)); print(W.most_common(25)); json.dump({k:sorted(v) for k,v in H.items()},open('blocked.json','w'))
