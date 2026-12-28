# things that stick through walls, floors or table tops: connected pieces that lie well on both sides of a big flat face and really cross it
import json,numpy as np,collections
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
J=json.load(open('tri0.json')); T=np.fromfile('tri0.bin',np.float32).reshape(-1,3,3); WALL={'wallA','wallB','canvas','fabric','white','enamel','rivet','beigeW','carpet','lino','kfloor','plank','dado','panel','seatM','greyW'}
o=0; C=[]; F=[]
for i,q in enumerate(J):
    n=int(q[2]); t=T[o:o+n]; o+=n
    if q[1] in('cell','skin','skinIn','hull','glow','girder','steel') or q[0].split(':')[0] in('frame','bands','cells','skin','fins','luik','foldtrack','letters','engine','podout','hoods'): continue
    v,inv=np.unique((t.reshape(-1,3)*2000).round().astype(np.int64),axis=0,return_inverse=True); inv=inv.reshape(-1,3); m=len(v); r=np.concatenate([inv[:,0],inv[:,1]]); c=np.concatenate([inv[:,1],inv[:,2]])
    k,lab=connected_components(coo_matrix((np.ones(len(r)),(r,c)),shape=(m,m)),False); lt=lab[inv[:,0]]; od=np.argsort(lt,kind='stable'); b=np.flatnonzero(np.r_[True,np.diff(lt[od])>0,True])
    for a,e in zip(b[:-1],b[1:]):
        p=t[od[a:e]]; lo,hi=p.reshape(-1,3).min(0),p.reshape(-1,3).max(0); C.append((i,p,lo,hi))
    nn=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); A=np.linalg.norm(nn,axis=1)/2
    if q[1] in WALL:
        for j in np.flatnonzero(A>.12): F.append((i,t[j],nn[j]/(2*A[j])))
print(len(C),'pieces',len(F),'faces'); L=np.array([c[2] for c in C]); H=np.array([c[3] for c in C]); S=(H-L).max(1); R={}
for i,f,n in F:
    a,b=f.min(0),f.max(0); 
    if a[0]<30 or b[0]>236: continue
    for k in np.flatnonzero(((H>a-.0)&(L<b+.0)).all(1)&(S>.08)&(S<3)):
        ci,p,_,_=C[k]
        if ci==i: continue
        d=(p-f[0])@n; 
        if d.min()>-.06 or d.max()<.06: continue
        m=(d.min(1)<0)&(d.max(1)>0)
        if not m.any(): continue
        # crossing points inside the face
        q=p[m]; dd=d[m]; ok=0
        for e in((0,1),(1,2),(2,0)):
            s=dd[:,e[0]]*dd[:,e[1]]<0
            if s.any():
                u=dd[s,e[0]]/(dd[s,e[0]]-dd[s,e[1]]); x=q[s][:,e[0]]+(q[s][:,e[1]]-q[s][:,e[0]])*u[:,None]
                B=[np.cross(f[(j+1)%3]-f[j],x-f[j])@n for j in range(3)]; ok+=(np.min(B,0)>1e-4).sum()
        if ok: R.setdefault((ci,k),[]).append((min(-d.min(),d.max()),J[i][0]+'/'+J[i][1],ok))
G=collections.defaultdict(list)
for (ci,k),v in R.items():
    w=max(v); G[(J[ci][0]+'/'+J[ci][1],w[1])].append((round(float(w[0]),2),tuple(((C[k][2]+C[k][3])/2).round(2).tolist()),tuple((C[k][3]-C[k][2]).round(2).tolist())))
for k,v in sorted(G.items(),key=lambda q:-len(q[1])): print(len(v),*k,sorted(v,reverse=True)[:3])
