#!/usr/bin/env python3
# pack.py: turns the browser game's material (/home/claude/book, see README.md) into the small files the FunKey reads: data/*.bin
import json,struct,base64,sys,os,re,subprocess
import numpy as np
from PIL import Image
G=os.environ['G'];S='/home/claude/st/%s/'%G;O=G+'/data/'
# ---- tiles: what the shader draws per pixel in the browser is painted here once, with smaller copies for far away
def lat(ix,iy,s):
    v=np.sin(ix*127.1+iy*311.7+s*17.3)*43758.5453;return v-np.floor(v)
def ns(x,y,px,py,s=0):
    ix,iy=np.floor(x),np.floor(y);fx,fy=x-ix,y-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);L=lambda a,b:lat((ix+a)%px,(iy+b)%py,s)
    return (L(0,0)*(1-fx)+L(1,0)*fx)*(1-fy)+(L(0,1)*(1-fx)+L(1,1)*fx)*fy
sst=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
h1=lambda p:(lambda v:v-np.floor(v))(np.sin(p*127.1)*43758.5453)
hs2=lambda a,b:lat(a,b,0)
def N(x,y,f,SX,SY,s=0):  # noise of about f waves a metre that closes on the tile
    fx,fy=(f if isinstance(f,tuple) else (f,f));px,py=max(1,round(fx*SX)),max(1,round(fy*SY));return ns(x/SX*px,y/SY*py,px,py,s)
def boards(x,y,w,ln,SX,SY):  # x along, y across
    n=round(SY/w);m=max(1,round(SX/ln));i=np.floor(y/w)%n;f=y/w-np.floor(y/w);X=x/SX*m+h1(i+3);j=np.floor(X)%m;fr=X-np.floor(X);g=sst(0,.07,f)*sst(1,.93,f)*sst(0,.02,fr)
    return .75+.5*h1(i*7+j*3+1)*(.75+.5*ns(x/SX*max(2,round(3*SX))+0*i,y/SY*round(38*SY),max(2,round(3*SX)),round(38*SY))),g
TX=[]
def tile(name,SX,SY,w,h,amax,sh,fn):
    k=2;x=(np.arange(w*k)+.5)/(w*k)*SX;y=(np.arange(h*k)+.5)/(h*k)*SY;X,Y=np.meshgrid(x,y);A=np.broadcast_to(fn(X,Y,SX,SY),X.shape);A=A.reshape(h,k,w,k).mean((1,3))
    TX.append((name,SX,SY,w,h,amax,sh,A))
def stone(c,tone,ns_,wd,cob=False):
    def f(x,y,SX,SY):
        nx,ny=round(SX/c[0]),round(SY/c[1]);r=np.floor(y/c[1])%ny;u=x/c[0]+.5*(r%2);v=y/c[1];fx,fy=u-np.floor(u),v-np.floor(v);g=sst(0,wd,fx)*sst(1,1-wd,fx)*sst(0,wd*2,fy)*sst(1,1-wd*2,fy)
        if cob:g=np.clip(1.35-((fx-.5)**2+(fy-.5)**2)*4,0,1)
        return tone*(.72+.5*hs2(np.floor(u)%nx,r))*(.45+.55*g)*(.85+.3*N(x,y,14,SX,SY))
    return f
def panel(x,y,SX,SY):
    c=(.55,.62);fx=np.abs(x/c[0]%1-.5)*c[0];fy=np.abs(y/c[1]%1-.5)*c[1];e=np.minimum(c[0]*.5-fx,c[1]*.5-fy);r=sst(.05,.06,e)-.7*sst(.075,.085,e)+.6*sst(.10,.11,e);return .19*(.75+.35*r)*(.8+.4*N(x,y,(30,3),SX,SY))
def books(x,y,SX,SY):
    n=x/.042;i=np.floor(n)%round(SX/.042);f=n-np.floor(n);k=.55+.45*h1(i*3.7+2);q=y;g=(q<k+.05*np.sin(i))*sst(0,.15,f)*sst(1,.85,f);return (.08+.4*h1(i*3.1+5))*g*((np.abs(q-.6)>.06)*.5+.5)+.015
def paper(x,y,SX,SY):
    f=x/.17%1;kx,ky=f-.5,y/.24%1-.5;return .42*np.where(f<.5,1,.72)*(.92+.12*N(x,y,8,SX,SY))*(1-.25*sst(.12,.08,np.hypot(kx,ky*1.4)))
def roof(x,y,SX,SY):
    r=np.floor(y/.22)%round(SY/.22);f=y/.22%1;u=x/.2+.5*(r%2);c=u%1;return .25*(.7+.5*hs2(np.floor(u)%round(SX/.2),r))*(.6+.4*sst(0,.25,f))*(.75+.25*sst(0,.12,c))
def b1(x,y,SX,SY):A,g=boards(x,y,.13,1.7,SX,SY);return .34*A*(.35+.65*g)
def b3(x,y,SX,SY):A,g=boards(x,y,.17,2.1,SX,SY);return .30*A*(.3+.7*g)
def b15(x,y,SX,SY):A,g=boards(x,y,.11,.62,SX,SY);return .34*A*(.3+.7*g)
tile('plaster',3.2,3.2,128,128,.8,0,lambda x,y,X,Y:.60*(.86+.2*N(x,y,1.3,X,Y)+.08*N(x,y,9,X,Y,1)))      #0
tile('timber',3.4,2.08,256,256,.5,0,b1)                                                                 #1
tile('panel',1.1,1.24,128,128,.32,0,panel)                                                              #2
tile('floor',4.2,2.72,256,256,.5,.3,b3)                                                                 #3
tile('stone',2.48,2.4,256,256,.7,0,stone((.62,.3),.42,14,.05))                                          #4
tile('cloth',1.108,1.6,128,64,.32,0,lambda x,y,X,Y:.23*(.62+.5*(.5+.5*np.sin(x*2*np.pi*6/X+2*N(x,y,2,X,Y)))))  #5
tile('paper',1.6,1.6,64,64,1,0,lambda x,y,X,Y:.78*(.9+.12*N(x,y,30,X,Y)))                                #6
tile('grass',2.4,2.4,128,128,.4,0,lambda x,y,X,Y:.23*(.55+.85*(N(x,y,9,X,Y)*.6+N(x,y,31,X,Y,1)*.5)))     #7
tile('roof',1.6,1.76,128,128,.35,0,roof)                                                                #8
tile('wood',1.6,1.6,128,128,.3,0,lambda x,y,X,Y:.19*(.8+.4*N(x,y,(3,30),X,Y)))                          #9 narrow panel
tile('brass',1.6,1.6,64,64,.7,.5,lambda x,y,X,Y:.55*(.8+.3*N(x,y,30,X,Y)))                              #10
tile('dark',1,1,16,16,.1,1.2,lambda x,y,X,Y:np.full(x.shape,.05))                                       #11
tile('books',2.688,1,256,64,.55,0,books)                                                                #12
tile('booktop',1,1,16,16,.5,0,lambda x,y,X,Y:np.full(x.shape,.4))                                       #13
tile('ember',1,1,32,32,1.6,0,lambda x,y,X,Y:(.7+.6*N(x,y,9,X,Y))*1.1)                                   #14
tile('parquet',2.48,1.76,256,256,.55,1,b15)                                                             #15
tile('earth',2.4,2.4,128,128,.35,0,lambda x,y,X,Y:.18*(.55+.85*(N(x,y,5,X,Y)*.6+N(x,y,31,X,Y,1)*.5)))    #16
tile('cobble',1.52,1.2,128,128,.5,.35,stone((.19,.15),.30,14,.05,True))                                 #17
tile('water',5,4,128,128,.2,1.6,lambda x,y,X,Y:.07+.05*(N(x,y,(1.6,5),X,Y)+.6*N(x,y,(3.7,11.5),X,Y,3)))  #18
tile('linen',1.108,1.6,128,64,.95,0,lambda x,y,X,Y:.74*(.62+.5*(.5+.5*np.sin(x*2*np.pi*6/X+2*N(x,y,2,X,Y)))))  #19
tile('leaf',2.4,2.4,128,128,.35,0,lambda x,y,X,Y:.20*(.55+.85*(N(x,y,9,X,Y)*.6+N(x,y,31,X,Y,1)*.5)))     #20
tile('brick',1.92,1.2,256,128,.45,0,stone((.24,.075),.27,14,.07))                                       #21
tile('soot',2.4,2.4,64,64,.2,0,lambda x,y,X,Y:.09*(.6+.8*N(x,y,6,X,Y)))                                 #22
tile('linenflat',1.6,1.6,64,64,.95,0,lambda x,y,X,Y:.74*(.85+.25*N(x,y,20,X,Y)))                         #23
tile('oak',1.6,1.6,128,128,.25,0,lambda x,y,X,Y:.14*(.65+.7*N(x,y,(3,45),X,Y)))                          #24
tile('clothflat',1.6,1.6,64,64,.32,0,lambda x,y,X,Y:.23*(.85+.25*N(x,y,20,X,Y)))                         #25
tile('wallpaper',.68,.48,128,64,.55,0,paper)                                                            #26
# ---- the stories' own ground, rock and gold
def rock(x,y,SX,SY):
    n=N(x,y,2.3,SX,SY)*.6+N(x,y,7.1,SX,SY,1)*.35+N(x,y,21,SX,SY,2)*.2;c=sst(0,.09,np.abs(N(x,y,(1.7,3.1),SX,SY,5)-.5));return .30*(.35+.95*n)*(.72+.28*c)*.86
def cells(f,tone):
    def q(x,y,SX,SY):
        a,b=x*f,y*f;i,j=np.floor(a),np.floor(b);u,v=a-i-.5,b-j-.5;return tone*(.45+.9*hs2(i%round(SX*f),j%round(SY*f)))*(1.25-1.5*(u*u+v*v))
    return q
def flag(x,y,SX,SY):
    a,b=x/.45,y/.45;u,v=a%1,b%1;return .33*(.7+.5*hs2(np.floor(a)%round(SX/.45),np.floor(b)%round(SY/.45)))*(.5+.5*sst(0,.05,np.minimum(u,v)))
tile('rock',3,3,256,256,.5,0,rock)
tile('ballast',2,2,128,128,.4,0,cells(11,.21))
tile('iron',1.6,1.6,64,64,.2,0,lambda x,y,X,Y:.11*(.8+.4*N(x,y,9,X,Y)))
tile('path',2,2,128,128,.5,0,lambda x,y,X,Y:.30*(.5+.6*N(x,y,3,X,Y)+.4*lat(np.floor(x*17)%34,np.floor(y*17)%34,3)))
tile('gold',1.6,1.6,64,64,.8,.5,lambda x,y,X,Y:.55*(.8+.25*N(x,y,7,X,Y)))
tile('flag',1.8,1.8,128,128,.45,0,flag)
tile('sea',4,4,64,64,.12,2.0,lambda x,y,X,Y:.03+.035*N(x,y,(1.5,5),X,Y))
tile('drain',2,2,64,64,.12,0,lambda x,y,X,Y:.05*(.5+1.0*N(x,y,(4,1.5),X,Y)))
tile('hole',1,1,16,16,.1,0,lambda x,y,X,Y:np.full(x.shape,.03))
TI={t[0]:i for i,t in enumerate(TX)}
def wtex():
    b=struct.pack('<I',len(TX))
    for n,SX,SY,w,h,am,sh,A in TX:
        L=[];a=A
        while True:
            L.append(np.clip(a/am*255+.5,0,255).astype(np.uint8))
            if min(a.shape)<=2:break
            a=a.reshape(a.shape[0]//2,2,a.shape[1]//2,2).mean((1,3))
        b+=struct.pack('<HHHHff',w,h,len(L),0,am,sh)+b''.join(q.tobytes() for q in L)
        while len(b)%4:b+=b'\0'
    open(O+'tex.bin','wb').write(b);print('tex',len(b))
# ---- places
def wplace(n):
    P=json.load(open(S+'out/p_%s.json'%n));im=np.asarray(Image.open(S+'out/p_%s.jpg'%n).convert('RGB'));F=[f for f in P['f'] if f[13]>=0]
    b=struct.pack('<12sHHHHHHHH',n.encode(),len(F),len(P['parts']),len(P['fl']),len(P['ms']),im.shape[1],im.shape[0],P['refl'],len(P['sp'].get('path',[])))
    b+=struct.pack('<fffii',*P['g'])+struct.pack('<ii',*P['w'])+struct.pack('<fff',*P['hy'])
    rng=np.random.RandomState(5)
    for f in F:
        o,u,w=f[0:3],f[3:6],f[6:9];lx,ly,lw,lh,M,part,pic=f[9:16];U=np.linalg.norm(u);W=np.linalg.norm(w);nn=np.cross(u,w);nn=nn/(np.linalg.norm(nn) or 1);flat=abs(nn[1])>.5
        t=-1;k=0;sw=0
        if M in(9,13,25):k={9:1,13:2,25:3}[M]
        elif M==32:k=6;t=TI['hole']
        elif M==33:k=7;t=TI['hole']
        elif M==37:k=8;t=TI['hole']
        elif M==14:k=4;t=TI['ember']
        elif M==18:k=5;t=TI['water']
        elif M==1:t=TI['timber'];sw=U<W
        elif M in(3,15):t=TI['floor' if M==3 else 'parquet'];sw=1
        elif M==2:t=TI['wood'] if min(U,W)<.4 else TI['panel'];sw=min(U,W)<.4
        elif M==24:t=TI['oak'];sw=not U>W
        elif M in(5,19):t=TI[('clothflat' if M==5 else 'linenflat') if flat else ('cloth' if M==5 else 'linen')]
        elif M==12:t=TI['booktop' if flat else 'books'];k=0
        else:t=TI[{0:'plaster',4:'stone',6:'paper',7:'grass',8:'roof',10:'brass',11:'dark',16:'earth',17:'cobble',20:'leaf',21:'brick',22:'soot',26:'wallpaper',27:'rock',28:'rock',29:'ballast',30:'iron',31:'path',34:'gold',35:'flag',36:'sea',38:'drain'}[M]]
        ua=ub=va=vb=u0=v0=0.
        if t>=0:
            q=TX[t];sx,sy=q[3]/q[1],q[4]/q[2]
            if sw:ub=W*sx;va=U*sy
            else:ua=U*sx;vb=W*sy
            u0,v0=float(rng.randint(0,q[3])),float(rng.randint(0,q[4]))
            if M in(8,2,17,4,21) :v0=0.
            if M==12 and not flat:vb=q[4]*.98;v0=0.
        b+=struct.pack('<9f6f4HBBBb',*o,*u,*w,ua,ub,va,vb,u0,v0,lx,ly,lw,lh,t if t>=0 else 255,k,part,int(pic))
    for q in P['parts']:b+=struct.pack('<12s3fi f3f',q['n'].encode(),*q['p'],1 if q['a']=='y' else 0,q['r'],*q['m'])
    for q in P['fl']:b+=struct.pack('<i5f',int(q[0]),*q[1:6])
    for q in P['ms']:b+=struct.pack('<12s6f',q[0].encode(),*q[1:6],q[6] if len(q)>6 else 1)
    for q in P['sp'].get('path',[]):b+=struct.pack('<3f',*q)
    pr=base64.b64decode(P['pr']);wk=base64.b64decode(P['wk']);b+=pr
    while len(b)%4:b+=b'\0'
    b+=wk
    while len(b)%4:b+=b'\0'
    b+=im.tobytes();open(O+'p_%s.bin'%n,'wb').write(b);return len(b)
# ---- people and things, with fewer triangles
def wfigs():
    import fast_simplification as fs
    from scipy.spatial import cKDTree
    R=json.load(open(S+'out/figs.json'));b=b'';T=0
    big='man prince council sad child master nath clara lothair siegmund olimpia spal coppola coppelius father mother nurse guestm guestw prof boy girl maid townsman'.split()
    H=[]
    for n,M in R.items():
        p=np.frombuffer(base64.b64decode(M['p']),np.int16).reshape(-1,3).astype(float);nn=np.frombuffer(base64.b64decode(M['N']),np.int8).reshape(-1,3).astype(float)/127;m=np.frombuffer(base64.b64decode(M['m']),np.uint8).reshape(-1,4);t=np.frombuffer(base64.b64decode(M['i']),np.uint16).reshape(-1,3).astype(np.int64)
        if n in big:
            # the head hangs on the head bone (in the browser's file it hung on the chest, so nobody could turn it); the neck bends softly
            m=m.copy();y=p[:,1]*M['s'];q=(m[:,0]<=2)&(y>1.45);t2=np.clip((y-1.45)/.075,0,1);t2=t2*t2*(3-2*t2);m[q,0]=2;m[q,1]=1;m[q,2]=np.round(255*t2[q])
        P=p*M['s'];a,c,d=P[t[:,0]],P[t[:,1]],P[t[:,2]];g=np.cross(c-a,d-a);s=np.sum(g*nn[t[:,0]]);
        if s<0:t=t[:,[0,2,1]]
        lods=[3000,900] if n in big else [min(700,len(t)),]
        if n=='prince':lods=[4200,1200]
        if n=='man':lods=[3800,1100]
        if n in('swb','swl','swf','moth'):lods=[{'swb':420,'swl':170,'swf':90,'moth':120}[n]]
        if n in('reeds','reeds2'):lods=[420,150]
        if n=='lady':lods=[600]
        if n in('sword','lantern','flag'):lods=[260]
        if n=='lily':lods=[60]
        if n in('tree','bush'):lods=[420]
        if n in('chand',):lods=[1100]
        if n in('cup','bell','pstick','candle','inkpot','specs','book','sheet','pipe','cane','rapier','glass','hang'):lods=[260 if n!='specs' else 130]
        L=[]
        for q in lods:
            if q>=len(t):v,f=P,t
            else:
                # the face gets more than its share: its triangles are measured as if it were bigger
                Q=P.copy();hd=n in big
                if hd:k=np.clip((Q[:,1]-1.44)/.06,0,1);Q[:,1]=np.where(Q[:,1]>1.44,1.44+(Q[:,1]-1.44)*1.0,Q[:,1]);sc=1+0*k
                v,f=fs.simplify(Q.astype(np.float32),t.astype(np.int32),target_count=q,agg=4)
            # colour and bones come from the nearest old point that faces the same way
            fn=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]]);vn=np.zeros_like(v,dtype=float)
            for i in range(3):np.add.at(vn,f[:,i],fn)
            vn/=np.linalg.norm(vn,axis=1,keepdims=True)+1e-12
            tr=cKDTree(P);D,I=tr.query(v,k=min(12,len(P)));dt=np.einsum('ijk,ik->ij',nn[I],vn);cost=D/(.012 if n in big else 1e9)+(1-dt)*.8+(dt<0)*2;J=I[np.arange(len(v)),cost.argmin(1)]
            keep=(fn**2).sum(1)>1e-16;f=f[keep]
            # order the points as the triangles need them
            o=np.full(len(v),-1);k=0;order=[]
            for x in f.ravel():
                if o[x]<0:o[x]=k;k+=1;order.append(x)
            order=np.array(order);f=o[f];V=np.zeros(len(order),dtype=[('p','<i2',3),('n','i1',3),('m','u1',4),('z','u1',3)]);sc=np.abs(P).max()/32000
            V['p']=np.round(v[order]/sc);V['n']=np.round(nn[J[order]]*127);V['m']=m[J[order]];L.append((sc,V.tobytes(),f.astype('<u2').tobytes(),len(order),len(f)))
        b+=struct.pack('<12sI',n.encode(),len(L));H.append((n,[(l[3],l[4]) for l in L]))
        for sc,v,f,nv,nt in L:
            b+=struct.pack('<fII',sc,nv,nt)+v+f
            while len(b)%4:b+=b'\0'
    open(O+'figs.bin','wb').write(struct.pack('<I',len(R))+b);print('figs',len(b),H)
if __name__=='__main__':
    os.makedirs(O,exist_ok=True);w=sys.argv[1:] or ['tex','places','figs']
    if 'tex' in w:
        wtex();R=[Image.fromarray(np.clip(np.sqrt(t[7])*255,0,255).astype(np.uint8)).resize((160,160)) for t in TX];Q=Image.new('L',(160*9,480));[Q.paste(r,(i%9*160,i//9*160)) for i,r in enumerate(R)];Q.save('/tmp/tex.png')
    if 'places' in w:print('places',{n:wplace(n) for n in {'sig':['cut'],'pri':['square','high','river','sans']}[G]})
    if 'figs' in w:wfigs()
