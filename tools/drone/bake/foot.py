# foot.py glovia.rgba OUT: ../foot.png (Glovia on foot, 12 rows of 8, 72 x 72) and ../him.png (he, in his yellow oilskin, hood up and then down, 5 rows of 8 each, 48 x 64, and the same rows small, 24 x 32), ../leeg.png (her drone without her).
import sys, math, numpy as np
from PIL import Image
P='14101f 1b1f3f 27315f 3a4b86 4f78b8 86b8e0 cfe6f0 fff0dc 3b2447 5a3560 7a5a88 a8647a cbb8b8 ff6fae 4fe0e8 f6d080 d2603a 9c3f3a 1f4038 3a7048 6fa858 d8c078 6e3420 9a4a2c ffb0b8 c98a68 f2bd98 e08a96'.split()
K,N1,N2,N3,B,S,F,C,V8,V9,V10,DD,ST,PK,CY,YE,OR,BR,G1,G2,G3,SA,H1,H2,DL,K1,K2,DR=range(28)
pal=np.array([[int(h[i:i+2],16) for i in(0,2,4)] for h in P],float)
def outline(o):
    m=o>=0;n=np.zeros_like(m);n[1:]|=m[:-1];n[:-1]|=m[1:];n[:,1:]|=m[:,:-1];n[:,:-1]|=m[:,1:];o=o.copy();o[n&~m]=K;return o
def save(im,f):
    o=Image.fromarray(im.astype('u1'),'P');o.putpalette([int(v) for v in pal.flatten()]+[0,0,0]);o.save(f,transparency=28,optimize=True)
OUT=sys.argv[2]
her=np.fromfile(sys.argv[1],'u1').reshape(12,8,72,72,4).astype(float);only=[K,C,YE,PK,N3,OR,BR,H1,H2,DL,K1,K2,DR,DD]
im=np.full((72*12,72*8),28)
for r in range(12):
    for k in range(8):
        a=her[r,k];d=((a[:,:,None,:3]-pal[only][None,None])**2*np.array([.3,.59,.11])).sum(-1);o=np.array(only)[d.argmin(-1)];o[a[...,3]==0]=-1;o=outline(o);im[r*72:r*72+72,k*72:k*72+72]=np.where(o<0,28,o)
save(im,OUT+'/foot.png')
# ---- he: a long yellow oilskin with the hood up, dark trousers, sea boots. mode: 0 stands, 1 walks right, 2 walks to you, 3 walks away, 4 stands, seen from behind
def he(mode,k,hood=True):
    a=np.full((64,48),-1);cx=24;ph=k*math.pi/4;go=mode in(1,2,3);side=mode==1;back=mode in(3,4);bob=int(go and k%4 in(1,2));br=0 if go else int(k in(3,4,5));g=60
    def R(x,y,w,h,c):
        x,y,w,h=(int(round(v)) for v in(x,y,w,h));a[max(0,y):max(0,y+h),max(0,x):max(0,x+w)]=c
    # legs and boots
    for s in((-1,1)):
        f=math.sin(ph+(0 if s<0 else math.pi)) if go else 0;l=max(0,math.cos(ph+(0 if s<0 else math.pi)))*3 if go else 0
        x=cx-3+(f*6 if side else s*4);y=g-l if side else g-(max(0,f)*3 if go else 0)
        far=side and s<0;R(x+(0 if not side else -f*2),44,6,y-52+2,N1 if far else N2);R(x,y-9,6,9,K);R(x,y-9,6,2,V10 if not far else V9);R(x+1,y-6,1,4,N3)
        if side:R(x,y-3,9,3,K)
        else:R(x-1,y-3,8,3,K)
    top=22-bob+br
    # the coat: wide at the hem
    for j in range(27):
        w=8.2+j*.17+(1 if j>23 else 0);sw=(math.sin(ph)*1.2*(j/26) if go else 0)
        for x in range(int(-w),int(w)+1):
            t=x/w;c=C if t<-.72 and not back else YE if t<.34 else SA if t<.78 else K1
            if j>24:c=SA if t<.5 else K1
            a[top+j,int(round(cx+x+sw))]=c
    if not back:
        fx=cx+(4 if side else 0);R(fx,top+3,1,22,K1)
        for j in(5,11,17):R(fx-2,top+j,2,2,BR);R(fx+1,top+j,2,2,H1)
        for s in((-1,1) if not side else(-1,)):R(cx+s*6-2+(2 if side else 0),top+16,5,1,K1);R(cx+s*6-2+(2 if side else 0),top+17,5,1,SA)
    else:
        R(cx,top+15,1,11,K1);R(cx-7,top+9,15,1,SA)
    # arms
    for s in(-1,1):
        f=math.sin(ph+(math.pi if s<0 else 0)) if go else 0
        if side:
            if s<0:continue
            for q in range(15):
                x=cx-2-f*q*.42;R(x,top+3+q,5,1,YE if q<12 else SA);R(x+4,top+3+q,1,1,K1);R(x-1,top+3+q,1,1,K1)
            R(cx-1-f*6.2,top+18,4,3,K2)
        else:
            y=top+3-(1 if f>0 else 0);x=cx+s*9-2
            for q in range(15):R(x+s*(q//5),y+q,4,1,(YE if q<12 else SA) if s<0 else(SA if q<12 else K1))
            R(x+s*3,y+15,4,3,K2 if s<0 else K1);R(x+(3 if s<0 else 0)+s*1,y+4,1,10,K1)
    if not hood:                                   # dry weather: the hood lies on his back, short brown hair
        hy=top-8;hx=cx+(1 if side else 0)
        for x in range(-9,10):
            for y in range(3-abs(x)//5):a[top-1+y,cx+x]=YE if x<4 else SA
        if back:R(cx-7,top-1,15,8,SA);R(cx-6,top,13,5,YE);R(cx-7,top+7,15,1,K1)
        for j in range(-10,9):
            w=8.6*math.sqrt(max(0,1-(j/10.4)**2))
            for x in range(int(-w),int(w)+1):a[hy+j,hx+x]=(H2 if x<3 and (x+j)%5 else H1) if back or j<-3 or side and x<-2 and j<4 else (K2 if x<5 else K1)
        if not back:
            for x in range(-7,8):
                for j in range(-4,-2+(x%4==0)):
                    if a[hy+j,hx+x]>=0:a[hy+j,hx+x]=H1 if x>2 else H2
            e=hx+(4 if side else 0);blink=mode==0 and k==6
            for s in(-1,1):
                x=e+(-4 if s<0 else 3)
                if side and s>0:x-=1
                if blink:R(x,hy+2,2,1,H1)
                else:R(x,hy,2,3,N1);R(x,hy,1,1,C)
            R(e,hy+3,1,1,K1);R(e-1,hy+5,3,1,BR);R(cx-5,top+2,1,3,BR);R(cx+5,top+2,1,3,BR)
            if not side:R(hx-9,hy,1,3,K2);R(hx+9,hy,1,3,K1)
        return outline(a)
    # head in the hood
    hy=top-9;hx=cx+(1 if side else 0)
    for j in range(-11,11):
        w=9.6*math.sqrt(max(0,1-(j/11.2)**2))
        if j>5:w=max(w,7.4)
        for x in range(int(-w),int(w)+1):
            t=x/11;c=C if t<-.55 and j<3 else YE if t<.35 else SA if t<.72 else K1
            a[hy+j,hx+x]=c
    if back:
        R(hx,hy-9,1,16,SA);R(hx-7,hy+9,15,1,K1)
    else:
        ox=hx+(3 if side else 0)
        for j in range(-6,8):
            w=6.8*math.sqrt(max(0,1-(j/8)**2))
            for x in range(int(-w)-1,int(w)+2):a[hy+j,ox+x]=K1 if abs(x)>w-.4 or j<-5 else a[hy+j,ox+x]
            for x in range(int(-w),int(w)+1):a[hy+j,ox+x]=K2 if x<4 else K1
        for x in range(-5,6):                      # hair under the hood
            for j in range(-6,-3+(x%3==0)):a[hy+j,ox+x]=H1 if x>1 else H2
        e=ox+(2 if side else 0);blink=mode==0 and k==6
        for s in(-1,1):
            x=e+(-4 if s<0 else 3)
            if blink:R(x,hy+2,2,1,H1)
            else:R(x,hy-0,2,3,N1);R(x,hy,1,1,C)
            R(x,hy-2,2,1,H1)
        R(e,hy+3,1,1,K1);R(e-1,hy+5,3,1,BR)
        R(hx-5,hy+10,1,4,BR);R(hx+5,hy+10,1,4,BR)     # the cords of the hood
    return outline(a)
im=np.full((64*10+32*10,48*8),28)
for r in range(10):
    for k in range(8):
        o=he(r%5,k,r<5);im[r*64:r*64+64,k*48:k*48+48]=np.where(o<0,28,o)
        for y in range(32):                     # small, for when she hangs high above him: the colour that is there most, dark only when it is all dark
            for x in range(24):
                q=[c for c in o[y*2:y*2+2,x*2:x*2+2].flatten() if c>=0]
                if len(q)<2:continue
                l=[c for c in q if c!=K] or q;im[640+r*32+y,k*24+x]=max(set(l),key=l.count) if len(q)-len(l)<3 else K
save(im,OUT+'/him.png')
# ---- her drone, empty, on its feet: propellers still. 112 x 64, the feet on the last line; second picture: it hovers along by itself
im=np.full((64,112*3),28)
for n in range(3):
    a=np.full((104,112),-1);cx,cy=56,68
    def R(x,y,w,h,c):a[y:y+h,x:x+w]=c
    def ring(x,y,b):
        w=[13,9,3][n] if n else 6;R(x-14,y,29,3,V10 if b else B);R(x-14,y,29,1,B if b else S);R(x-w,y-2,2*w+1,1,F if n else ST);R(x-2,y-3,5,3,YE);R(x-1,y+3,3,3,K);R(x-14,y+2,29,1,N2 if b else N3)
    for s in(-1,1):
        for q in range(18):a[cy-1-q//9:cy+2-q//9,cx+s*(18+q)]=N1
        ring(cx+s*32,cy-9,True)
    for j in range(24):
        w=int(24*math.sqrt(max(0,1-(j/25)**2.2)))
        for x in range(-w,w+1):
            c=C if x<w*.35 else ST if x<w*.75 else V10
            if 4<=j<=9:c=S if x<-w*.55 else B if x<w*.5 else N3
            if j<2:c=YE if x<w*.4 else SA
            if x in(-w,w):c=K
            a[cy+j,cx+x]=c
        if j==23:a[cy+24,cx-w:cx+w+1]=K
    for x in range(-23,24):a[cy-1,cx+x]=K
    R(cx-20,cy,40,1,V8);R(cx-8,cy-4,16,4,DD);R(cx-8,cy-4,16,1,DR)     # her cushion looks out
    for y,h in((12,2),(13,3),(14,4),(15,4),(16,4),(17,3),(18,2)):a[cy+y,cx-h:cx+h+1]=OR
    for y,h in((13,2),(14,3),(15,3),(16,3),(17,2)):a[cy+y,cx-h:cx+h+1]=YE
    for s in(-1,1):
        R(cx+s*13-1,cy+21,2,8,K);R(cx+s*13-8,cy+29,17,2,V10);R(cx+s*13-8,cy+31,17,1,K)
        for q in range(18):a[cy+5+q//8:cy+8+q//8,cx+s*(23+q)]=N2;a[cy+5+q//8,cx+s*(23+q)]=N3
        ring(cx+s*38,cy+7,False)
    R(cx-21,cy-17,1,17,ST);R(cx-22,cy-20,3,3,PK if n<2 else BR)
    q=a[36:100];im[:,n*112:n*112+112]=np.where(q<0,28,q)
save(im,OUT+'/leeg.png')
