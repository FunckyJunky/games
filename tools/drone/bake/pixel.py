import numpy as np, math
from PIL import Image
P=['14101f','1b1f3f','27315f','3a4b86','4f78b8','86b8e0','cfe6f0','fff0dc','3b2447','5a3560','7a5a88','a8647a','cbb8b8','ff6fae','4fe0e8','f6d080','d2603a','9c3f3a','1f4038','3a7048','6fa858','d8c078','6e3420','9a4a2c','ffb0b8','c98a68','f2bd98','e08a96']
K,N1,N2,N3,B,S,F,C,V8,V9,V10,DD,ST,PK,CY,YE,OR,BR,G1,G2,G3,SA,H1,H2,DL,K1,K2,DR=range(28)
pal=np.array([[int(h[i:i+2],16) for i in(0,2,4)] for h in P],float); W,H=180,320
rng=np.random.RandomState(7)
her=np.fromfile('glovia.rgba','u1').reshape(9,8,72,72,4).astype(float)
only=[K,C,YE,PK,N3,OR,BR,H1,H2,DL,K1,K2,DR,DD]
def spr(r,k):
    a=her[r,k];d=((a[:,:,None,:3]-pal[only][None,None])**2*np.array([.3,.59,.11])).sum(-1);o=np.array(only)[d.argmin(-1)];o[a[...,3]==0]=-1;return o
def outline(o):
    m=o>=0;n=np.zeros_like(m);n[1:]|=m[:-1];n[:-1]|=m[1:];n[:,1:]|=m[:,:-1];n[:,:-1]|=m[:,1:];o=o.copy();o[n&~m]=K;return o
def rect(a,x,y,w,h,c,wrap=True):
    for i in range(x,x+w):
        X=i%a.shape[1] if wrap else i
        if 0<=X<a.shape[1]: a[max(0,y):max(0,y+h),X]=c
def lights(a,x,y,w,h,dx,dy,p,s=1,t=1):
    for j in range(y,y+h-t+1,dy):
        for i in range(x,x+w-s+1,dx):
            r=rng.rand()
            if r<p: rect(a,i,j,s,t,[YE,YE,PK,CY,YE,CY,PK][rng.randint(7)])
# far: skyline of the town with Lange Jaap, 144 wide
far=np.full((H,144),-1);base=196;x=0
while x<144:
    w=min(rng.randint(7,15),144-x);h=rng.randint(12,34);
    if 60<x<84:h=min(h,14)
    rect(far,x,base-h,w,h,N2);rect(far,x,base-h,1,h,N3)
    if rng.rand()<.5:
        for k in range(w//2): rect(far,x+k,base-h-k//2-1,w-2*k,1,N2)
    lights(far,x+2,base-h+2,w-2,h-3,2,3,.42);x+=w
for i in range(52): # the lighthouse of Huisduinen
    w=9-i//11;rect(far,72-w//2,base-1-i,w,1,BR);rect(far,72-w//2,base-1-i,2,1,OR);rect(far,72+w-w//2-2,base-1-i,2,1,V9)
for y in(12,24,36):rect(far,72,base-y,2,2,YE)
rect(far,67,base-54,11,2,DD);rect(far,69,base-60,7,6,YE);rect(far,71,base-60,2,6,C);rect(far,68,base-62,9,2,BR);rect(far,70,base-64,5,2,BR);rect(far,72,base-68,1,4,BR)
# near: Dutch gables along the water, 192 wide
near=np.full((H,192),-1);nb=232;x=0
while x<192:
    w=min([18,22,20,24][rng.randint(4)],192-x);
    if 192-x-w<14:w=192-x
    h=rng.randint(26,44);m,l,d=[(V9,V10,V8),(BR,OR,H1),(V8,V9,K),(N3,B,N2)][rng.randint(4)]
    rect(near,x,nb-h,w,h,m);rect(near,x,nb-h,1,h,l);rect(near,x+w-1,nb-h,1,h,K);t=rng.randint(3)
    for k in range(w//2):
        hh=(k if t==0 else (k//3)*3 if t==1 else int(8*math.sin(k/(w/2)*1.57)));rect(near,x+k,nb-h-hh,1,hh,m);rect(near,x+w-1-k,nb-h-hh,1,hh,d);
        if hh: near[nb-h-hh-1,(x+k)%192]=C if t else l;near[nb-h-hh-1,(x+w-1-k)%192]=C if t else l
    for j in range(nb-h+4,nb-9,9):
        for i in range(x+3,x+w-5,6):
            c=[YE,YE,PK,CY,N1,N1,YE][rng.randint(7)];rect(near,i-1,j-1,5,7,d);rect(near,i,j,3,5,c);rect(near,i+1,j,1,5,d if c==N1 else C)
    rect(near,x+w//2-2,nb-8,5,8,K);rect(near,x+w//2-1,nb-7,3,7,H1);x+=w
rect(near,0,nb,192,2,ST);rect(near,0,nb+2,192,4,V8)
# water and boats: 240 wide
sea=np.full((H,240),-1);rect(sea,0,238,240,30,N1)
for j in range(238,268):
    for q in range(3+(j-238)//4):
        i=rng.randint(240);l=rng.randint(3,9);rect(sea,i,j,l,1,[N2,N2,N3,B,N2,YE,PK,CY][rng.randint(8)] if j<252 else [N2,N3,N2,B][rng.randint(4)])
def boat(x,y,L,hc,hl):
    for j in range(9): rect(sea,x+j//2,y+j,L-j,1,hc if j>2 else hl)
    rect(sea,x-1,y-1,L+3,1,K);rect(sea,x+6,y-9,L//3,8,C);rect(sea,x+6,y-9,L//3,1,OR);lights(sea,x+8,y-6,L//3-3,3,4,4,1,2,3);rect(sea,x+L-12,y-22,1,21,ST);
    for k in range(9):rect(sea,x+L-12-k,y-20+k*2,1,1,V10)
    rect(sea,x+L-13,y-24,3,2,YE)
boat(20,250,54,BR,OR);boat(140,253,46,N3,B);boat(200,247,30,G2,G3)
# the dike under her: brick, 288 wide
dk=np.full((H,288),-1)
for j in range(266,320):
    r=(j-266)//6;
    for i in range(288):
        c=V9 if (j-266)%6 else V8
        if (i+(6 if r&1 else 0))%12==0:c=V8
        elif c==V9 and (j-266)%6==1:c=V10
        dk[j,i]=c
for r in range(9):
    for k in range(9):
        i=rng.randint(24)*12+(0 if r&1 else 6);
        if r*6+266+6<=320:rect(dk,i+1,266+r*6+1,11,5,[DD,V8,V9][k%3])
rect(dk,0,264,288,2,ST);rect(dk,0,266,288,1,K)
for x in(30,126,222): # lamps on the dike
    rect(dk,x,226,2,40,K);rect(dk,x-1,226,1,40,V10);rect(dk,x-4,220,10,6,K);rect(dk,x-3,221,8,4,YE);rect(dk,x-1,222,4,2,C);rect(dk,x-3,219,8,1,V9)
    for j in range(268,284):
        w=int(26*math.sqrt(max(0,1-((j-276)/8)**2)))
        for i in range(x-w,x+w):
            c=dk[j,i%288];dk[j,i%288]={V8:V9,V9:DD,V10:SA,DD:SA}.get(c,c)
for x in(70,170,262):rect(dk,x,256,5,9,K);rect(dk,x+1,256,3,8,V10);rect(dk,x+1,256,1,8,ST)
# sky: checker pattern only here
bands=[(0,N1),(60,N2),(118,V9),(150,DD),(176,OR)]
sky=np.zeros((H,W),int)
for y in range(H):
    for i,(b,c) in enumerate(bands):
        if y>=b:
            sky[y]=c
            if i+1<len(bands):
                n=bands[i+1][0];t=(y-b)/(n-b)
                X=np.arange(W)
                if t>.80:sky[y,(X+y)%2==0]=bands[i+1][1]
                elif t>.60 and y%2==0:sky[y,X%2==(y//2)%2]=bands[i+1][1]
for _ in range(46):
    y=rng.randint(4,112);sky[y,rng.randint(W)]=[F,S,C,YE][rng.randint(4)]
yy,xx=np.mgrid[:H,:W];m=(xx-146)**2+(yy-36)**2<=12**2;sky[m]=C;sky[m&((xx-151)**2+(yy-32)**2>13**2)]=YE;sky[(xx-143)**2+(yy-40)**2<=4]=SA
def cloud(x,y,w):
    for k,(dx,r) in enumerate([(-.3,.18),(-.05,.27),(.22,.2),(.38,.12),(-.45,.1)]):
        q=(xx-x-dx*w)**2+((yy-y)*1.5)**2<=(r*w)**2;q&=yy<=y+2;sky[q]=N3;sky[q&((xx-x-dx*w-1)**2+((yy-y-3)*1.5)**2>(r*w)**2)]=B
cloud(38,78,56);cloud(120,104,44)
Ln=her.shape
def drone(k):
    a=np.full((110,130),-1);cx,cy=65,72
    def R(x,y,w,h,c):a[y:y+h,x:x+w]=c
    def ring(x,y,back):
        w=[15,13,9,4,2,6,11,14][k];R(x-16,y,33,3,V10 if back else B);R(x-16,y,33,1,B if back else S);R(x-w,y-2,2*w+1,1,F);R(x-2,y-3,5,3,YE);R(x-1,y+3,3,3,K);R(x-16,y+2,33,1,N2 if back else N3)
    for s in(-1,1):
        for q in range(26):a[cy-1+q//13*0+(-q//9):cy+2-q//9,cx+s*(20+q)]=N1
        ring(cx+s*38,cy-9,True)
    bob=[0,0,1,1,1,1,0,0][k]
    g=outline(spr(0 if k!=6 else 1,k))
    for y in range(72):
        for x in range(72):
            if g[y,x]>=0 and y+cy-54<cy+4:a[y+cy-54,x+cx-36]=g[y,x]
    for j in range(24): # the tub
        w=int(24*math.sqrt(max(0,1-(j/25)**2.2)))
        for x in range(-w,w+1):
            c=C if x<w*.35 else ST if x<w*.75 else V10
            if 4<=j<=9:c=S if x<-w*.55 else B if x<w*.5 else N3
            if j<2:c=YE if x<w*.4 else SA
            if x in(-w,w) :c=K
            a[cy+j,cx+x]=c
        if j==23:a[cy+j+1,cx-w:cx+w+1]=K
    a[cy-1,cx-23:cx+24]=np.where(a[cy-1,cx-23:cx+24]<0,K,a[cy-1,cx-23:cx+24])
    for y,x0,x1 in[(13,-2,3),(14,-3,4),(15,-3,4),(16,-3,4),(17,-2,3)]:a[cy+y,cx+x0:cx+x1]=YE
    a[cy+14:cy+16,cx-1:cx+1]=C;a[cy+12,cx-2:cx+3]=K;a[cy+18,cx-2:cx+3]=K
    for s in(-1,1):
        R(cx+s*13-1,cy+21,2,8,K);R(cx+s*13-8,cy+29,17,2,V10);R(cx+s*13-8,cy+31,17,1,K)
        for q in range(26):a[cy+5+q//8:cy+8+q//8,cx+s*(23+q)]=N2;a[cy+5+q//8,cx+s*(23+q)]=N3
        ring(cx+s*46,cy+7,False)
    R(cx-21,cy-17,1,17,ST);R(cx-22,cy-20,3,3,PK if k%4<2 else BR)
    return a,bob
def frame(f):
    k=(f//3)%8;o=sky.copy()
    for L,v in((far,3),(near,4),(sea,5),(dk,6)):
        q=np.roll(L,-v*f,1);q=np.tile(q,(1,2))[:,:W];o=np.where(q>=0,q,o)
    a,b=drone(k);y0,x0=88+b,25
    sh=(np.abs(xx-90)/30)**2+((yy-296)/4)**2<=1;mp={V9:V8,V10:V9,DD:V9,V8:K,SA:DD}
    for c,d in mp.items():o[sh&(o==c)&False]=d
    t=o.copy()
    for c,d in mp.items():t[sh&(o==c)]=d
    o=t;w=o[y0:y0+110,x0:x0+130];w[a>=0]=a[a>=0]
    return o
fr=[]
for f in range(48):
    im=Image.fromarray(frame(f).astype('u1'),'P');im.putpalette([int(v) for v in pal.flatten()]);fr.append(im)
big=[i.resize((1080,1920),0) for i in fr];big[0].convert('RGB').save('out/pixel.png')
for i,b in enumerate(big):b.save(f'px/{i:02d}.png')
a=np.array(big[0].convert('RGB'));print('kleuren beeld 1',len(np.unique(a.reshape(-1,3),axis=0)),'hele lus',len(set().union(*[set(map(tuple,np.array(i.convert('RGB')).reshape(-1,3))) for i in fr])))
b=a.reshape(320,6,180,6,3);print('alle vakjes 6x6:',bool((b==b[:,:1,:,:1]).all()));print('lus sluit:',(frame(48)==frame(0)).all())
