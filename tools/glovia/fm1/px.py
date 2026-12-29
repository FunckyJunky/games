import numpy as np, json
from PIL import Image
J=json.load(open('info.json')); H=lambda h:np.array([int(h[i:i+2],16) for i in (0,2,4)],float)
R={1:['7e2c1c','a03a1e','c04e24','d25c28','de6a2e','e67634'],2:['3a1420','6e2419','8a2f1c'],3:['7e2c1c','a43c20','c04a26','d86030','f0824a'],4:['8a3220','aa4024','c8502a','de6c38'],5:['100c1c','1a1430','2c2448'],6:['1f1836','342a56','4e4076'],7:['fff0dc']*2,8:['120d20','1c1532','2a2148'],9:['0c0818'],
10:['2a1838','43223f','5e3050','7a4060','955070','ad6480'],20:['1a1434','241a46','312358','3e2d6a'],21:['2c1d52','46307a','634498','8460b4'],22:['1b2858','25377a'],23:['ffe9a8','fff6d6'],24:['8f2c2c','c8402f','f05c3e','ff8a60','ffb48c'],25:['8a5a2c','c08a3c','ecc05c'],26:['174a66','1f7490','2f9cb0','6cc8d0'],27:['3a1c1c','5c2e22'],28:['7a3020','ab4a28','d66c38','f09858'],29:['2a1624','3e2030'],30:['124a48','1c6e58','2f9468','5cb87c'],36:['0f3c40','185a4e','247c5e','44a070'],31:['14606a','20908a','36b8a4','74d8c0'],32:['a06a24','d8a038','f6c850','ffe48c'],33:['7a2850','b03c6c','dc5c8a','f890ac'],34:['a08c9c','d8c4bc','fff0dc'],35:['ffd98a','fff0c0'],11:['3a1a24','4a2028']}
OUT=H('1a1030'); G4=['b0701c','e09a34','ffc85c','ffe9a8','fff8e0']; P4=['a03060','d85888','ff8cb0','ffb8cc','fff0f4']
B4=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16+1/32; N=240
def load(n):
    a=np.array(Image.open(f'{n}_id.png').convert('RGB')).astype(int); l=np.array(Image.open(f'{n}_li.png').convert('L')).astype(float)/255; k=a.shape[0]//N; I=np.zeros((N,N),int);K=I.copy();Q=I.copy();L=np.zeros((N,N))
    kk=(a[...,1]+2)//4; qq=(a[...,2]+2)//4
    for y in range(N):
        for x in range(N):
            s=(slice(y*k,y*k+k),slice(x*k,x*k+k)); b=a[s][...,0].ravel(); c=np.bincount(b); v=c.argmax()
            # a thin light in a key is worth more than its share
            q=kk[s].ravel(); 
            if (q==11).mean()>.3: v=b[q==11][0]
            m=b==v; I[y,x]=v; K[y,x]=q[m][0]; Q[y,x]=qq[s].ravel()[m][0]; L[y,x]=l[s].ravel()[m].mean()
    return I,K,Q,L
e=lambda a,dy,dx:np.roll(a,(dy,dx),(0,1)); D4=((1,0),(-1,0),(0,1),(0,-1))
def tone(K,L,y,x):
    r=R.get(K,['ff00ff']); t=np.clip((L-.16)/.84,0,.999); f=t*len(r)
    if K in (10,20): f+=(B4[y%4,x%4]-.5)*.5
    return H(r[int(np.clip(f,0,len(r)-1))])
I,K,Q,L=load('far'); im=np.zeros((N,N,3))
yy,xx=np.mgrid[0:N,0:N]; pool=np.hypot((xx-62)*.8,(yy-34)*1.0)
for y in range(N):
    for x in range(N):
        l=L[y,x]
        if K[y,x]==20: l=.16+.5*np.clip(1-pool[y,x]/95,0,1)+.18*(1-y/90)
        if K[y,x]==10: l=min(l,.16+.80*np.clip(1.12-np.hypot((x-95)*.72,(y-120)*.95)/118,0,1))*(1 if L[y,x]>.42 else .62)
        if K[y,x]==22: l=.3+.6*(1-y/70)
        im[y,x]=tone(K[y,x],l,y,x)
dev=np.isin(K,(1,2,4,5,6,7,8,9))
out=np.zeros((N,N),bool)
for d in D4: 
    o=e(I,*d); ok=e(K,*d)
    out|=(~dev)&e(dev,*d)
    solo=np.isin(K,(24,25,26,27,28,30,31,32,33,34,36,21)); bg=np.isin(K,(10,20,22)); out|=bg&e(solo,*d)
    out|=np.isin(K,(1,2))&np.isin(ok,(4,5,8))&(o!=I)
    out|=(K==30)&(ok==36); out|=np.isin(K,(31,32,33))&np.isin(ok,(31,32,33))&(o!=I)&(d==(1,0))
im[out]=OUT
up=(K==1)&(e(K,1,0)!=1)&~out; im[up&(L>.4)]=H('ffb070')
def text(t,cx,cy,col,w):
    X=int(round(cx*N-w/2)); Y=int(round(cy*N)); 
    for i in range(w):
        if i%3!=2 or w<5: im[Y,X+i]=H(col)
for t,cx,cy,z in J['labs']:
    if z==1: text(t,cx,cy-.006,'ffd9a8',{6:8,7:9,9:11,5:7}[len(t)])
    else: text(t,cx,cy,'b8ff9c' if t=='PLAY' else 'ffd0c8' if t=='REC' else '4a1a1c',5 if len(t)>2 else 4)
Image.fromarray(im.astype('uint8')).save('fm1.png',optimize=True)
# the keys apart: as they are, lit like the lamp, lit like her dress, and their sides (for a key that comes up)
I,K,Q,L=load('key'); S=np.zeros((N,N*4,4),'uint8'); on=K>0; rects=[]
for k,(cx,cy,u) in enumerate(J['keys']):
    X=int(cx*N-.5); h=(4 if u and k!=26 else 7); Y=int(round(cy*N-h/2)); K[(K==11)&(Q==k+1)]=3
    K[Y:Y+h,X:X+2]=11; Q[Y:Y+h,X:X+2]=k+1
for c,(a4) in enumerate((None,G4,P4,None)):
    a=np.zeros((N,N,4))
    for y in range(N):
        for x in range(N):
            if not on[y,x]: continue
            if a4: q=a4[4] if K[y,x]==11 else a4[int(np.clip((L[y,x]-.2)/.8,0,.999)*3)+1]; v=H(q)
            elif c==3: v=H('6e2419')
            else: v=tone(K[y,x],L[y,x],y,x)
            a[y,x,:3]=v; a[y,x,3]=255
    o=np.zeros((N,N),bool)
    for d in D4: o|=(~on)&e(on,*d)
    o2=on&(e(Q,1,0)!=Q)&(e(Q,1,0)>0); o|=o2
    a[o]=[*(OUT if not a4 else H('6e3018') if c==1 else H('6a1e44')),255]
    if c==3: a[o]=[*OUT,255]
    S[:,N*c:N*c+N]=a
    if c==0: KK=a
for k in range(1,28):
    m=np.argwhere(Q==k); rects.append([int(m[:,1].min())-1,int(m[:,0].min())-1,int(m[:,1].max()-m[:,1].min())+3,int(m[:,0].max()-m[:,0].min())+3])
Image.fromarray(S).save('fm1-keys.png',optimize=True); json.dump({'scr':J['scr'],'rects':rects},open('fm1.json','w')); print(J['scr'],rects)
q=Image.fromarray(im.astype('uint8')).convert('RGBA'); 
for n,z in (('o',0),): w=q.copy(); w.alpha_composite(Image.fromarray(S[:,:N])); w.convert('RGB').resize((960,960),0).save('o.png')
