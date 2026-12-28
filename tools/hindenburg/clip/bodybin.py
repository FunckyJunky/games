import sys,json; sys.path.insert(0,'/home/claude/six')
from b import *
H=json.load(open('blocked.json')); A=np.fromfile('cells.bin',np.float32).reshape(-1,3); I=np.array(sorted(map(int,H)))
with sync_playwright() as p:
    b,pg=boot(p,200,120); ok=[]
    for k in range(0,len(I),20000):
        ok+=pg.evaluate("L=>L.map(([i,k,y])=>__h.hits(i*.05,k*.05,y)?0:1)",A[I[k:k+20000]].astype(float).tolist())
    ok=np.array(ok,bool); print('new',ok.sum(),'of',len(I)); B=A[I[ok]]; Q=np.stack([np.round(B[:,0]),np.round(B[:,1]),np.round(B[:,2]/.4)],1).astype(int); Q=np.unique(Q,axis=0); Q=Q[np.lexsort((Q[:,0],Q[:,2],Q[:,1]))]
    R=[]
    for x,z,l in Q:
        if R and R[-1][1]==z and R[-1][2]==l and R[-1][0]+R[-1][3]==x: R[-1][3]+=1
        else: R.append([x,z,l,1])
    np.array(R,np.int16).tofile('/home/claude/games/public/hindenburg/js/body.bin'); print('runs',len(R))
    N=json.load(open('/home/claude/games/public/hindenburg/js/nav.json')); print({k:(len(v) if hasattr(v,'__len__') else v) for k,v in N.items()} if isinstance(N,dict) else len(N))
    S={tuple(q) for q in Q.tolist()}; json.dump(sorted(S),open('bodyset.json','w')); b.close()
