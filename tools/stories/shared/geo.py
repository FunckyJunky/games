import math,subprocess,json,base64,numpy as np,sys,os
from PIL import Image
# materials: id, how much light they give back
M=dict(plaster=(0,.62),boards=(1,.34),panel=(2,.2),floor=(3,.32),stone=(4,.42),cloth=(5,.24),paper=(6,.75),grass=(7,.22),roof=(8,.24),pane=(9,.1),brass=(10,.5),black=(11,.05),books=(12,.28),pic=(13,.4),ember=(14,.2),parquet=(15,.3),leaf=(16,.2),cobble=(17,.3),water=(18,.1),linen=(19,.7),earth=(20,.2),brick=(21,.26),soot=(22,.09),face=(23,.4),timber=(24,.13),night=(25,0.02),stripe=(26,.4),rock=(27,.3),wet=(28,.24),ballast=(29,.2),iron=(30,.08),path=(31,.26),glow=(32,.1),glow1=(33,.1),gold=(34,.6),tile=(35,.24),sea=(36,.08),dark=(37,.03),drain=(38,.05))
class P:
    def __init__(s,name,dens=9,sky=((0,0),(0,0),(0,0)),ns=10,nb=48):
        s.name=name;s.q=[];s.l=[];s.dens=dens;s.sky=sky;s.ns=ns;s.nb=nb;s.parts=[None];s.part=0;s.occ=1;s.spots={};s.flames=[];s.pics={};s.xf=None;s.wy=1.95;s.meshes=[];s.refl=0;s.nofaces=()
    def quad(s,o,u,w,m,d=None,occ=None,pic=0):
        if s.xf:
            cx,cz,a=s.xf;c,k=math.cos(a),math.sin(a);r=lambda p:(p[0]*c+p[2]*k,p[1],-p[0]*k+p[2]*c);o=r(o);o=(o[0]+cx,o[1],o[2]+cz);u=r(u);w=r(w)
        s.q.append((o,u,w,M[m][0],M[m][1],s.part,(s.occ if occ is None else occ) and not s.part,d or s.dens,pic))
    def box(s,x0,y0,z0,x1,y1,z1,m,skip='',top=None,d=None,occ=None):
        x0,x1=min(x0,x1),max(x0,x1);y0,y1=min(y0,y1),max(y0,y1);z0,z1=min(z0,z1),max(z0,z1);X,Y,Z=x1-x0,y1-y0,z1-z0
        F={'w':((x0,y0,z0),(0,0,Z),(0,Y,0)),'e':((x1,y0,z1),(0,0,-Z),(0,Y,0)),'n':((x1,y0,z0),(-X,0,0),(0,Y,0)),'s':((x0,y0,z1),(X,0,0),(0,Y,0)),'t':((x0,y1,z1),(X,0,0),(0,0,-Z)),'b':((x0,y0,z0),(X,0,0),(0,0,Z))}
        for k,(o,u,w) in F.items():
            if k not in skip:s.quad(o,u,w,top if k=='t' and top else m,d,occ)
    def at(s,cx,cz,yaw):s.xf=(cx,cz,yaw);return s
    def off(s):s.xf=None
    def disc(s,x,y0,z,r,h,m,n=4):
        k=s.xf
        for i in range(n):
            a=math.pi/2/n*i;e=.0008*i;w=r*math.cos(math.pi/4/n)
            w2=r*math.sqrt(.5)*1.02 if n==1 else r*.92
            s.xf=(x,z,a) if not k else (k[0]+x*math.cos(k[2])+z*math.sin(k[2]),k[1]-x*math.sin(k[2])+z*math.cos(k[2]),k[2]+a)
            L=r*.98;W=r*math.tan(math.pi/4/n)*1.0
            s.box(-L,y0+e,-W,L,y0+h+e,W,m,skip='b',occ=1);s.box(-W,y0+e+.0004,-L,W,y0+h+e+.0004,L,m,skip='b',occ=1)
        s.xf=k
    def cyl(s,x,y0,z,r,h,m,n=8,occ=None):
        W=2*r*math.tan(math.pi/n)
        for i in range(n):
            a=2*math.pi*i/n;c,k=math.cos(a),math.sin(a);s.quad((x+r*k-W/2*c,y0,z+r*c+W/2*k),(W*c,0,-W*k),(0,h,0),m,occ=occ)
        s.box(x-r*.7,y0+h-.004,z-r*.7,x+r*.7,y0+h,z+r*.7,m,skip='bnsew')
    # a wall along x or z seen from one side, with holes (a0,a1,y0,y1); thick: depth of the reveals
    def wall(s,ax,at,a0,a1,y0,y1,side,m,holes=(),thick=.18,rev=None,low=None):
        xs=sorted({a0,a1,*[h[0] for h in holes],*[h[1] for h in holes]});ys=sorted({y0,y1,*[h[2] for h in holes],*[h[3] for h in holes]}|({low[0]} if low else set()))
        for i in range(len(xs)-1):
            j=0
            while j<len(ys)-1:
                A,B,C,D=xs[i],xs[i+1],ys[j],ys[j+1];j+=1
                if any(h[0]<=A and B<=h[1] and h[2]<=C and D<=h[3] for h in holes):continue
                s._w(ax,at,A,B,C,D,side,low[1] if low and D<=low[0]+1e-6 else m)
        for h in holes:
            r=rev or m;b=at-side*thick;lo,hi=min(at,b),max(at,b)
            if ax=='x':
                s.quad((h[0],h[2],lo),(0,h[3]-h[2],0),(0,0,hi-lo),r);s.quad((h[1],h[2],hi),(0,h[3]-h[2],0),(0,0,lo-hi),r);s.quad((h[0],h[3],lo),(h[1]-h[0],0,0),(0,0,hi-lo),r);
                if h[2]>y0+.01:s.quad((h[0],h[2],hi),(h[1]-h[0],0,0),(0,0,lo-hi),r)
            else:
                s.quad((lo,h[2],h[1]),(0,h[3]-h[2],0),(hi-lo,0,0),r);s.quad((hi,h[2],h[0]),(0,h[3]-h[2],0),(lo-hi,0,0),r);s.quad((lo,h[3],h[1]),(0,0,h[0]-h[1]),(hi-lo,0,0),r)
                if h[2]>y0+.01:s.quad((hi,h[2],h[1]),(0,0,h[0]-h[1]),(lo-hi,0,0),r)
    def _w(s,ax,at,A,B,C,D,side,m):
        if ax=='x':
            if side>0:s.quad((A,C,at),(B-A,0,0),(0,D-C,0),m)
            else:s.quad((B,C,at),(A-B,0,0),(0,D-C,0),m)
        else:
            if side>0:s.quad((at,C,B),(0,0,A-B),(0,D-C,0),m)
            else:s.quad((at,C,A),(0,0,B-A),(0,D-C,0),m)
    def room(s,x0,z0,x1,z1,h,floor='floor',wall='plaster',ceil='plaster',holes={},low=None,rev=None,thick=.18):
        s.quad((x0,0,z1),(x1-x0,0,0),(0,0,z0-z1),floor)
        if ceil:s.quad((x0,h,z0),(x1-x0,0,0),(0,0,z1-z0),ceil)
        s.wall('x',z0,x0,x1,0,h,1,wall,holes.get('n',()),thick,rev,low);s.wall('x',z1,x0,x1,0,h,-1,wall,holes.get('s',()),thick,rev,low)
        s.wall('z',x0,z0,z1,0,h,1,wall,holes.get('w',()),thick,rev,low);s.wall('z',x1,z0,z1,0,h,-1,wall,holes.get('e',()),thick,rev,low)
    def window(s,ax,at,a0,a1,y0,y1,side,nx=2,ny=3,pane='pane',m='timber'):
        t=.035;b=at-side*.12
        def bx(A,C,B,D):
            if ax=='x':s.box(A,C,b-.02,B,D,b+.02,m,occ=1)
            else:s.box(b-.02,C,A,b+.02,D,B,m,occ=1)
        for i in range(nx+1):x=a0+(a1-a0-t)*i/nx;bx(x,y0,x+t,y1)
        for i in range(ny+1):y=y0+(y1-y0-t)*i/ny;bx(a0,y,a1,y+t)
        if pane:
            k=at-side*.17
            s._w(ax,k,a0-.02,a1+.02,y0-.02,y1+.02,side,pane);o=list(s.q[-1]);o[6]=0;s.q[-1]=tuple(o)
    def begin(s,name,pivot,axis='y',ang=0,mv=(0,0,0)):
        s.parts.append(dict(n=name,p=pivot,a=axis,r=ang,m=mv));s.part=len(s.parts)-1
    def end(s):s.part=0
    def point(s,g,x,y,z,i,size=.03,rng=0):s.l.append((g,0,(x,y,z),(0,1,0),rng,size,i,(0,0,0),(0,0,0)))
    def rect(s,g,o,u,w,i):
        n=np.cross(u,w);s.l.append((g,1,o,tuple(n),0,0,i*float(np.linalg.norm(n)),u,w))
    def sun(s,g,d,i,size=.04):s.l.append((g,2,(0,0,0),d,0,size,i,(0,0,0),(0,0,0)))
    def flame(s,g,x,y,z,r=.02,k=1.2):s.flames.append([g,round(x,3),round(y,3),round(z,3),r,k])
    def mesh(s,name,x,y,z,yaw=0,sc=1,al=None,g=None):s.meshes.append([name,round(x,3),round(y,3),round(z,3),round(yaw,3),sc]+([al] if al is not None else []))
    # ---- furniture
    def table(s,x,z,w,d,h=.76,m='boards',yaw=0,leg=.06):
        s.at(x,z,yaw);s.box(-w/2,h-.045,-d/2,w/2,h,d/2,m);k=leg
        for a in(-1,1):
            for b in(-1,1):s.box(a*(w/2-.05)-k/2,0,b*(d/2-.05)-k/2,a*(w/2-.05)+k/2,h-.045,b*(d/2-.05)+k/2,m,skip='tb')
        s.box(-w/2+.06,h-.13,-d/2+.05,w/2-.06,h-.045,d/2-.05,m,skip='tb');s.off()
    def chair(s,x,z,yaw=0,m='boards',seat='cloth',h=.45,arm=0):
        s.at(x,z,yaw);w=.23
        for a in(-1,1):
            s.box(a*w-.02,0,w-.04,a*w+.02,h,w,m,skip='tb');s.box(a*w-.02,0,-w,a*w+.02,1.02,-w+.045,m,skip='b')
            if arm:s.box(a*(w+.02)-.03,h+.2,-w,a*(w+.02)+.03,h+.24,w,m);s.box(a*(w+.02)-.02,h,w-.06,a*(w+.02)+.02,h+.2,w-.02,m,skip='tb')
        s.box(-w-.01,h-.05,-w,w+.01,h,w+.01,seat);s.box(-w,.78,-w+.005,w,1.0,-w+.035,seat if arm else m)
        if arm:s.box(-w,h,-w+.005,w,.8,-w+.05,seat)
        else:s.box(-w,.6,-w+.01,w,.66,-w+.03,m)
        s.off()
    def bed(s,x,z,yaw=0,L=1.95,W=.95,m='panel',post=0):
        s.at(x,z,yaw)
        s.box(-W/2,.12,-L/2,W/2,.36,L/2,m);s.box(-W/2+.03,.36,-L/2+.03,W/2-.03,.52,L/2-.03,'linen',skip='b');s.box(-W/2-.01,.44,-L/2+.62,W/2+.01,.6,L/2-.01,'cloth',skip='b');s.box(-W/2+.12,.52,-L/2+.08,W/2-.12,.64,-L/2+.46,'linen',skip='b')
        s.box(-W/2-.03,0,-L/2-.05,W/2+.03,1.05,-L/2,m);s.box(-W/2-.03,0,L/2,W/2+.03,.68,L/2+.05,m)
        if post:
            for a in(-1,1):
                for b in(-1,1):s.box(a*W/2-.03,0,b*L/2-.03,a*W/2+.03,2.05,b*L/2+.03,m)
            s.box(-W/2-.05,2.0,-L/2-.05,W/2+.05,2.1,L/2+.05,'cloth');s.box(-W/2-.05,1.8,-L/2-.05,-W/2,2.0,L/2+.05,'cloth')
        s.off()
    def shelf(s,x,z,yaw=0,w=1.1,h=1.9,d=.28,n=5,m='panel'):
        s.at(x,z,yaw);s.box(-w/2,0,-d/2,-w/2+.03,h,d/2,m);s.box(w/2-.03,0,-d/2,w/2,h,d/2,m);s.box(-w/2,0,-d/2,w/2,h,-d/2+.015,m)
        for i in range(n+1):
            y=(h-.03)*i/n;s.box(-w/2+.03,y,-d/2+.015,w/2-.03,y+.03,d/2,m)
            if i<n:
                r=(i*37+int(x*10))%5;a=-w/2+.05+.05*r;b=w/2-.06-.09*((r*3)%4);s.box(a,y+.03,-d/2+.04,b,y+.03+h/n*.68,d/2-.04-.01*r,'books',skip='b')
        s.off()
    def frame(s,ax,at,a,y,w,h,side,pic,m='brass',t=.045):
        A,B,C,D=a-w/2,a+w/2,y-h/2,y+h/2;b=at+side*.035
        for q in((A-t,C-t,B+t,C),(A-t,D,B+t,D+t),(A-t,C,A,D),(B,C,B+t,D)):
            if ax=='x':s.box(q[0],q[1],at,q[2],q[3],b,m)
            else:s.box(at,q[1],q[0],b,q[3],q[2],m)
        s._w(ax,at+side*.012,A,B,C,D,side,'pic');k=list(s.q[-1]);k[8]=pic;s.q[-1]=tuple(k)
    def picq(s,o,u,w,pic,occ=0,d=None):s.quad(o,u,w,'pic',d,occ,pic)
    def candle(s,g,x,y,z,i=.5,hold=1):
        if hold:s.cyl(x,y,z,.045,.012,'brass',6);s.cyl(x,y+.012,z,.012,.05,'brass',4)
        s.cyl(x,y+(.06 if hold else 0),z,.013,.12,'linen',5,occ=0);Y=y+(.06 if hold else 0)+.15;s.point(g,x,Y+.03,z,i,.02);s.flame(g,x,Y,z)
    def door(s,name,ax,at,a0,a1,h,hinge,ang,m='panel',glass=0,th=.045):
        # a door leaf that turns; hinge is a0 or a1
        x=hinge;s.begin(name,(x,0,at) if ax=='x' else (at,0,x),'y',ang)
        if ax=='x':
            if glass:
                s.box(a0,0,at-th/2,a1,.85,at+th/2,m);s.box(a0,h-.12,at-th/2,a1,h,at+th/2,m);s.box(a0,.85,at-th/2,a0+.1,h-.12,at+th/2,m);s.box(a1-.1,.85,at-th/2,a1,h-.12,at+th/2,m);s.box((a0+a1)/2-.02,.85,at-.015,(a0+a1)/2+.02,h-.12,at+.015,m)
            else:s.box(a0,0,at-th/2,a1,h,at+th/2,m)
        else:s.box(at-th/2,0,a0,at+th/2,h,a1,m)
        s.end()
    # ---- finish
    def save(s,out='out'):
        d=[];W=512;order=[];sz=[]
        for q in s.q:
            U=np.linalg.norm(q[1]);V_=np.linalg.norm(q[2]);k=q[7]*1.5;sz.append((int(min(110,max(2,round(U*k)+1))),int(min(110,max(2,round(V_*k)+1)))))
        pos=[None]*len(sz);x=y=0;row=0
        for i in sorted(range(len(sz)),key=lambda i:(-sz[i][1],-sz[i][0])):
            w,h=sz[i]
            if x+w>W:x=0;y+=row;row=0
            pos[i]=(x,y);x+=w;row=max(row,h)
        H=y+row;H=(H+7)//8*8
        P_=np.array([[q[0][k]+a*q[1][k]+b*q[2][k] for k in(0,2)] for q in s.q for a in(0,1) for b in(0,1) if q[6]]);b0=s.bounds if hasattr(s,'bounds') else (P_[:,0].min(),P_[:,1].min(),P_[:,0].max(),P_[:,1].max())
        gs=max(.5,(b0[2]-b0[0])/24,(b0[3]-b0[1])/24);gx=int(math.ceil((b0[2]-b0[0])/gs))+1;gz=int(math.ceil((b0[3]-b0[1])/gs))+1;hy=getattr(s,'hy',(.35,1.05,1.65))
        f=f'/tmp/{s.name}.txt'
        with open(f,'w') as o:
            print(len(s.q),len(s.l),W,H,s.ns,s.nb,file=o)
            for a,b in s.sky:print(a,b,file=o)
            for q,(w,h),(x,y) in zip(s.q,sz,pos):print(*['%.4f'%c for v in q[:3] for c in v],q[4],int(bool(q[6])),x,y,w,h,file=o)
            for l in s.l:print(l[0],l[1],*l[2],*l[3],l[4],l[5],l[6],*l[7],*l[8],file=o)
            print(b0[0],b0[1],gs,gx,gz,*hy,s.wy,file=o)
        r=subprocess.run(['/home/claude/st/shared/bake',f,f'/tmp/{s.name}.lm',f'/tmp/{s.name}.pr']);assert r.returncode==0,r.returncode
        lm=np.fromfile(f'/tmp/{s.name}.lm',np.float32).reshape(H,W,3);im=np.sqrt(np.clip(lm/4,0,1))*255;os.makedirs(out,exist_ok=True)
        Image.fromarray(im.round().astype(np.uint8)).save(f'{out}/p_{s.name}.jpg',quality=90,subsampling=0)
        n=3*gz*gx*18;raw=np.fromfile(f'/tmp/{s.name}.pr',np.float32);pr=np.sqrt(np.clip(raw[:n]/4,0,1))*255;wk=raw[n:];wx=int((gx-1)*gs/.125)+1;wz=int((gz-1)*gs/.125)+1
        if len(wk)!=wx*wz:
            for a in(-1,0,1):
                for b in(-1,0,1):
                    if (wx+a)*(wz+b)==len(wk):wx+=a;wz+=b;break
                else:continue
                break
        hh=np.where(wk<-50,255,np.clip(np.round((wk+2)*20),0,254)).astype(np.uint8)
        F=[]
        for q,(w,h),(x,y) in zip(s.q,sz,pos):F.append([round(float(c),3) for v in q[:3] for c in v]+[x,y,w,h,q[3],q[5],q[8]])
        J=dict(n=s.name,H=H,f=F,parts=s.parts[1:],fl=s.flames,ms=s.meshes,sp=s.spots,refl=s.refl,g=[round(float(b0[0]),3),round(float(b0[1]),3),gs,gx,gz],hy=hy,pr=base64.b64encode(pr.round().astype(np.uint8).tobytes()).decode(),w=[wx,wz],wk=base64.b64encode(hh.tobytes()).decode())
        json.dump(J,open(f'{out}/p_{s.name}.json','w'),separators=(',',':'));print(s.name,len(s.q),'vlakken',W,H,'loopbaar',int((hh<255).sum()),'licht',lm.reshape(-1,3).mean(0).round(3),np.percentile(lm.reshape(-1,3),98,0).round(2),flush=True)
