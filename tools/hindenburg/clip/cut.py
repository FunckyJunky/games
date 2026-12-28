import json,numpy as np
J=json.load(open('tri.json')); H=json.load(open('holes.json')); T=np.fromfile('tri.bin',np.float32).reshape(-1,3,3); Y0=22.9
box=[(('skin','skinIn'),203.94,204.81,0,7,-.36,.36),(('skin','skinIn'),*H['B'][:2],0,16,-H['B'][2],H['B'][2]),(('skin','skinIn'),236.95,240.55,0,20,-.52,.52)]
for s in(1,-1): box.append((('skin','skinIn'),*H['A'][:2],0,4,*sorted((s*H['A'][2],s*H['A'][3]))))
for h in H['H']: c=h[6] if len(h)>6 else 0; box.append((tuple(h[0]),*h[1:5],c-h[5],c+h[5]))
D=H['D']
for x,y,z,s in H['P']: box.append((('podskin','gm','fabric','lino'),x+D[0]-D[2],x+D[0]+D[2],y+Y0+D[1]-D[3],y+Y0+D[1]+D[3],*sorted((z-s*.2,z-s*1.6))))
out=[];o=0;J2=[]
for q in J:
    n=int(q[2]); t=T[o:o+n]; o+=n
    if q[1]=='gm' and q[0] not in('',): B=[b for b in box if 'gm' in b[0] and 0]
    else: B=[b for b in box if q[1] in b[0] and (q[0]=='' or q[1] not in('podskin','gm','fabric','lino'))]
    if not B: out.append(t); J2.append(q); continue
    for _,x0,x1,y0,y1,z0,z1 in B:
        a,b=t.min(1),t.max(1); m=(b[:,0]>x0)&(a[:,0]<x1)&(b[:,1]>y0)&(a[:,1]<y1)&(b[:,2]>z0)&(a[:,2]<z1)
        if not m.any(): continue
        k=t[m]
        for _ in range(9):
            e=np.linalg.norm(k-np.roll(k,1,1),axis=2).max(1); a,b=k.min(1),k.max(1); g=(e>.05)&(b[:,0]>x0)&(a[:,0]<x1)&(b[:,1]>y0)&(a[:,1]<y1)&(b[:,2]>z0)&(a[:,2]<z1)
            if not g.any(): break
            p=k[g]; A,Bb,C=p[:,0],p[:,1],p[:,2]; ab,bc,ca=(A+Bb)/2,(Bb+C)/2,(C+A)/2
            k=np.concatenate([k[~g]]+[np.stack(v,1) for v in((A,ab,ca),(ab,Bb,bc),(ca,bc,C),(ab,bc,ca))])
        c=k.mean(1); ins=(c[:,0]>x0)&(c[:,0]<x1)&(c[:,1]>y0)&(c[:,1]<y1)&(c[:,2]>z0)&(c[:,2]<z1); print(q[:2],m.sum(),'->',len(k),'cut',ins.sum()); t=np.concatenate([t[~m],k[~ins]])
    q=list(q); q[2]=len(t); out.append(t); J2.append(q)
np.concatenate(out).astype(np.float32).tofile('tri.bin'); json.dump(J2,open('tri.json','w'))
