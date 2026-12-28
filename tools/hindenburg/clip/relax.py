import json,numpy as np,sys,subprocess; sys.path.insert(0,'/home/claude/six')
from b import *
N=json.load(open('nav0.json')); P=np.array(N['n'],float).reshape(-1,3)/100; E=np.array(N['e']).reshape(-1,2); J=json.load(open('tri.json'))
M=[]
for i,q in enumerate(J): M+=[-1 if q[1] in('cell','hull','glow','lamp','bulb') or q[0].startswith('luik') and q[3]==2 or q[0]=='decks' else i]*int(q[2])
np.array(M,np.int32).tofile('mesh4.bin')
fixed=set(N['s'])|{i for l in N['l'] for i in l[:2]}; adj=[[] for _ in P]
for k,(a,b) in enumerate(E): adj[a].append((b,k)); adj[b].append((a,k))
def test(S): # S: list of (a,b) 3d segments -> severity per segment, floor by straight line
    A=[];own=[]
    for i,(a,b) in enumerate(S):
        d=b-a; L=np.hypot(d[0],d[2]); n=max(1,int(np.ceil(L/.12))); f=np.array([d[0],0,d[2]])/(L+1e-9); s=np.array([f[2],0,-f[0]])
        stair=abs(d[1])>.35*L
        for t in range(n+1):
            c=a+d*t/n
            for lat,lo,hi,r in((0,.9,1.35,.1),(0,1.52,1.66,.08),(.19,1.0,1.36,.045),(-.19,1.0,1.36,.045))+(() if stair else ((.07,.3,.8,.05),(-.07,.3,.8,.05))):
                A.append((len(own),0,*(c+s*lat+[0,lo,0]),*(c+s*lat+[0,hi,0]),r)); own.append(i)
    if not A: return np.zeros(len(S))
    np.array(A,np.float32).tofile('n.bin'); o=subprocess.run(['./hit','n.bin','tri.bin','mesh4.bin'],capture_output=True,text=True).stdout
    b=np.zeros(len(own))
    for l in o.splitlines():
        q=l.split(); i=int(q[0]); b[i]=max(b[i],1-float(q[3]))
    w=np.zeros(len(S)); np.add.at(w,own,b); return w
# the real floor heights are close to the straight line except at kinks
if __name__=='__main__':
    seg=lambda P:[(P[a],P[b]) for a,b in E]
    W=test(seg(P)); print('edges',len(E),'clipping',(W>.15).sum(),'sum',W.sum())
    with sync_playwright() as p:
        b,pg=boot(p,200,120); pg.evaluate("window.CW=(L)=>L.map(([a,b])=>{const V=(q)=>new __h.THREE.Vector3(...q);const A=V(a),B=V(b);return __h.clearWay(A,B)&&__h.clearWay(B,A)?1:0});window.FL=L=>L.map(([x,y,z])=>{const h=__h.floorAt(x,z,y+.05);return Number.isNaN(h)||__h.hits(x,z,h)||Math.abs(h-y)>.3?null:h});0")
        for it in range(4):
            bad=[i for i in range(len(P)) if i not in fixed and P[i][1]>2 and sum(W[k] for _,k in adj[i])>.2]; used=set(); sel=[]
            for i in sorted(bad,key=lambda i:-sum(W[k] for _,k in adj[i])):
                if i in used: continue
                sel.append(i); used|={j for j,_ in adj[i]}
            C=[];own=[]
            for i in sel:
                for r in(.05,.1,.16,.24):
                    for t in range(8): C.append([P[i][0]+np.cos(t*.785)*r,P[i][1],P[i][2]+np.sin(t*.785)*r]); own.append(i)
            F=pg.evaluate("L=>FL(L)",C); segs=[];ref=[]
            for c,(q,h) in enumerate(zip(C,F)):
                if h is None: continue
                q=np.array([q[0],h,q[2]]); C[c]=q
                for j,k in adj[own[c]]: segs.append((q,P[j])); ref.append((c,k))
            w=test(segs); cost={}
            for (c,k),v in zip(ref,w): cost[c]=cost.get(c,0)+v
            mv=0
            for i in sel:
                L=sorted((cost[c]+.1*np.hypot(*(C[c]-P[i])[[0,2]]),c) for c in cost if own[c]==i); cur=sum(W[k] for _,k in adj[i])
                for v,c in L[:3]:
                    if v>=cur-.1: break
                    if all(pg.evaluate("L=>CW(L)",[[C[c].tolist(),P[j].tolist()] for j,_ in adj[i]])): P[i]=C[c]; mv+=1; break
            W=test(seg(P)); print(it,'moved',mv,'of',len(sel),'clipping',(W>.15).sum(),'sum',W.sum(),flush=True)
            if not mv: break
        b.close()
    N['n']=[int(round(v*100)) for v in P.reshape(-1)]; N['t']=[[int(k),int(min(99,round(W[k]*10)))] for k in range(len(E)) if W[k]>.15]
    json.dump(N,open('/home/claude/games/public/hindenburg/js/nav.json','w'),separators=(',',':')); 
    for k in np.argsort(-W)[:14]: print(round(W[k],1),P[E[k][0]].round(2),P[E[k][1]].round(2))
