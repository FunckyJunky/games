import sys,random;sys.path.insert(0,'/home/claude/st/shared')
from geo import *
pi=math.pi
src=open('/home/claude/book/places.py').read();i=src.index('def house(');j=src.index('def room():');exec(src[i:j])
def oct_(p,x,y0,z,r,h,m,n=10,r2=None,occ=None,d=None):
    # a pillar that may get wider or narrower: leaning faces
    r2=r if r2 is None else r2
    for i in range(n):
        a=2*pi*i/n;b=2*pi*(i+1)/n;A=(x+r*math.sin(a),z+r*math.cos(a));B=(x+r*math.sin(b),z+r*math.cos(b));A2=(x+r2*math.sin(a),z+r2*math.cos(a));B2=(x+r2*math.sin(b),z+r2*math.cos(b))
        # a parallelogram as near as can be
        u=((B[0]-A[0]+B2[0]-A2[0])/2,0,(B[1]-A[1]+B2[1]-A2[1])/2);mx,mz=(A[0]+B[0])/2,(A[1]+B[1])/2;nx_,nz_=(A2[0]+B2[0])/2,(A2[1]+B2[1])/2
        p.quad((mx-u[0]*.51,y0,mz-u[2]*.51),(u[0]*1.02,0,u[2]*1.02),(nx_-mx,h,nz_-mz),m,d,occ)
def column(p,Y,detail=1):
    B=Y-16
    for k,(w,h) in enumerate(((3.6,.35),(3.0,.7),(2.45,1.05))):p.box(-w,B+(k*.35),-w,w,B+h,w,'stone',skip='b',d=3)
    p.box(-1.7,B+1.05,-1.7,1.7,B+3.5,1.7,'tile',skip='b',d=3);p.box(-1.95,B+3.4,-1.95,1.95,B+3.75,1.95,'stone',d=3);p.box(-1.9,B+1.05,-1.9,1.9,B+1.35,1.9,'stone',skip='b',d=3)
    p.quad((-.9,B+1.7,1.72),(1.8,0,0),(0,1.2,0),'brass',4)
    oct_(p,0,B+3.75,0,1.05,.35,'stone',12,.95,d=3);oct_(p,0,B+4.1,0,.86,10.1,'tile',14,.76,d=2);oct_(p,0,B+14.2,0,.82,.22,'brass',12,.86,d=4);oct_(p,0,B+14.42,0,.8,.95,'stone',12,1.35,d=3)
    p.box(-1.55,Y-.63,-1.55,1.55,Y,1.55,'stone',skip='',d=9);p.box(-1.62,Y-.5,-1.62,1.62,Y-.28,1.62,'stone',d=4)
def cathedral(p,g0,zf=-15.5,det=1):
    H=11;p.box(-4.6,g0,zf,4.6,g0+H,zf-16,'stone',skip='b',d=1.6)
    # the gable, step by step
    for i in range(6):a=4.6*i/6;p.box(-4.6+a,g0+H+i*.75,zf,4.6-a,g0+H+(i+1)*.75,zf-.5,'stone',skip='b',d=2)
    L_=math.hypot(4.8,4.6);p.quad((-4.8,g0+H-.1,zf-16),(0,0,15.6),(4.8,4.6,0),'roof',1.2);p.quad((4.8,g0+H-.1,zf-.4),(0,0,-15.6),(-4.8,4.6,0),'roof',1.2)
    # the porch: rings of stone, one behind the other
    for k,(r,y,e) in enumerate(((1.9,3.0,.55),(1.6,2.9,.38),(1.3,2.8,.2))):
        for s in(-1,1):p.box(s*r,g0,zf,s*(r+.32),g0+y,zf+e,'stone',skip='b',d=3)
        n=9
        for i in range(n):
            a=pi*i/n;b=pi*(i+1)/n;c0,s0,c1,s1=math.cos(a),math.sin(a),math.cos(b),math.sin(b)
            p.quad((r*c0,g0+y+r*s0,zf+e),(.32*(c0+c1)/2,.32*(s0+s1)/2,0),((r+.05)*(c1-c0),(r+.05)*(s1-s0),0),'stone',3);p.quad((r*c0,g0+y+r*s0,zf),(r*(c1-c0),r*(s1-s0),0),(0,0,e),'stone',3)
    p.box(-1.3,g0+.3,zf+.02,1.3,g0+2.9,zf+.06,'panel',d=4);p.quad((-1.25,g0+2.9,zf+.05),(2.5,0,0),(0,1.0,0),'panel',4)
    for k in range(3):p.box(-3.0+.35*k,g0,zf+2.1-.5*k,3.0-.35*k,g0+.12*(k+1),zf,'stone',skip='b',d=3)
    # the round window
    n=16;R1=1.55;yc=g0+8.0
    for i in range(n):
        a=2*pi*i/n;b=2*pi*(i+1)/n;c0,s0,c1,s1=math.cos(a),math.sin(a),math.cos(b),math.sin(b);p.quad((R1*c0,yc+R1*s0,zf+.14),(.28*(c0+c1)/2,.28*(s0+s1)/2,0),(R1*1.14*(c1-c0),R1*1.14*(s1-s0),0),'stone',4)
        if i%2==0:p.quad((.25*c0-.05*s0,yc+.25*s0+.05*c0,zf+.09),(1.32*c0,1.32*s0,0),(-.10*s0*-1*-1,.10*c0,0),'stone',4)
    p.quad((-1.5,yc-1.05,zf+.03),(3.0,0,0),(0,2.1,0),'glow',2);p.quad((-1.05,yc-1.5,zf+.032),(2.1,0,0),(0,3.0,0),'glow',2)
    # two towers
    for s in(-1,1):
        x0,x1=sorted((s*4.6,s*8.2));p.box(x0,g0,zf+.9,x1,g0+15.5,zf-2.8,'stone',skip='b',d=1.8)
        for y in(5.2,10.4,15.4):p.box(x0-.15,g0+y,zf+1.05,x1+.15,g0+y+.3,zf-2.95,'stone',d=2)
        c=(x0+x1)/2
        for y,h in((6.6,2.8),(11.6,2.9)):
            for dx in(-.75,.75):
                p.quad((c+dx-.35,g0+y,zf+.92),(.7,0,0),(0,h,0),'night',2)
                for e in(-.43,.35):p.box(c+dx+e,g0+y-.1,zf+.9,c+dx+e+.08,g0+y+h+.1,zf+1.02,'stone',d=3)
                p.box(c+dx-.43,g0+y+h,zf+.9,c+dx+.43,g0+y+h+.18,zf+1.05,'stone',d=3)
        for k in range(4):
            q=k*pi/2;cx,cz=c,zf-.95;a=1.95
            p.quad((cx+a*(math.cos(q)-math.sin(q)),g0+15.7,cz-a*(math.sin(q)+math.cos(q))) if 0 else (cx+a*(math.sin(q)*0+[-1,1,1,-1][k]),g0+15.7,cz+a*[1,1,-1,-1][k]),([2*a,0,-2*a,0][k],0,[0,-2*a,0,2*a][k]),([a,-a,-a,a][k]*1.0-[a,0,-a,0][k],7.2,[-a,-a,a,a][k]+[0,a,0,-a][k]),'roof',1.2) if 0 else None
        # a spire of eight rings
        for k in range(8):
            w=1.95*(1-k/8);p.box(c-w,g0+15.7+k*.95,zf-.95-w,c+w,g0+16.7+k*.95,zf-.95+w,'roof',skip='b',d=2)
        p.box(c-.04,g0+23.2,zf-.99,c+.04,g0+24.6,zf-.91,'brass',d=2);p.box(c-.35,g0+24.0,zf-.98,c+.35,g0+24.1,zf-.92,'brass',d=2)
def lampost(p,x,z,g0,g=2,i=2.6):
    p.box(x-.05,g0,z-.05,x+.05,g0+3.0,z+.05,'soot',skip='b',d=4);p.box(x-.14,g0,z-.14,x+.14,g0+.3,z+.14,'soot',skip='b',d=4);p.box(x-.14,g0+3.0,z-.14,x+.14,g0+3.05,z+.14,'soot',d=4,occ=0);p.box(x-.16,g0+3.42,z-.16,x+.16,g0+3.5,z+.16,'soot',d=4,occ=0);p.point(g,x,g0+3.2,z,i,.12);p.flame(g,x,g0+3.22,z,.09,1.8)
def town(p,g0,night):
    R=random.Random(11);L=lambda k:[(f,i) for f in range(3) for i in range(5) if R.random()<k] if night else []
    q=.42
    # west and east: fronts along z are made by turning the house maker a quarter
    n0=len(p.q)
    def turned(cx,cz,yaw,*a,**k):
        s=len(p.q);l=len(p.l);house(p,*a,**k);c,n=math.cos(yaw),math.sin(yaw);r=lambda v:(v[0]*c+v[2]*n,v[1],-v[0]*n+v[2]*c)
        for i in range(s,len(p.q)):
            t=list(p.q[i]);o=r(t[0]);t[0]=(o[0]+cx,o[1],o[2]+cz);t[1]=r(t[1]);t[2]=r(t[2]);p.q[i]=tuple(t)
        for i in range(l,len(p.l)):
            t=list(p.l[i]);o=r(t[2]);t[2]=(o[0]+cx,o[1],o[2]+cz);t[3]=r(t[3]);t[7]=r(t[7]);t[8]=r(t[8]);p.l[i]=tuple(t)
    M_=['plaster','brick','stripe','plaster','brick']
    for side,yaw in((-1,pi/2),(1,-pi/2)):
        x=-13.0
        for i,(w,h,n) in enumerate(((5.2,7.2,3),(4.6,8.4,2),(5.6,6.6,3),(5.0,8.0,3),(5.4,7.0,3))):
            turned(side*14,0,yaw,x,x+w-.05,0,1,h,n,1 if i%2 else 0,M_[(i+(side>0))%5],6,2 if h<8 else 3,L(q),1,g0,2,2.6+.3*(i%2));x+=w
    x=-15
    for i,(w,h,n) in enumerate(((5.6,7.4,3),(5.0,6.6,2),(5.8,8.4,3),(4.8,7.0,2),(5.4,7.8,3),(5.0,6.8,2))):
        turned(0,14.5,pi,x,x+w-.05,0,1,h,n,1 if i%2 else 0,M_[(i*2)%5],6,2 if h<8 else 3,L(q),1,g0,2,2.7);x+=w
    for s in(-1,1):
        for i,(a,b,h) in enumerate(((8.6,12.6,7.4),(12.7,17,6.6))):house(p,min(s*a,s*b),max(s*a,s*b),-16.5,1,h,2,0,M_[i+1],6,2,L(q),1,g0,2,2.6)
def outskirts(p,g0,rmax=78):
    R=random.Random(5);out=[]
    for i in range(-9,10):
        for j in range(-9,10):
            x,z=i*9.2+R.uniform(-1.4,1.4),j*9.6+R.uniform(-1.4,1.4)
            if abs(x)<24 and -36<z<25 or math.hypot(x,z)>rmax or 30<z+.25*x<42:continue
            w,d,h=R.uniform(5.2,7.6),R.uniform(5.6,8),R.uniform(4.5,8.6);m=R.choice(['plaster','brick','stripe','plaster']);p.box(x-w/2,g0,z-d/2,x+w/2,g0+h,z+d/2,m,skip='b',d=.45);y=g0+h;r=R.uniform(2.4,3.8)
            p.quad((x-w/2-.3,y,z-d/2),(0,0,d),(w/2+.3,r,0),'roof',.45);p.quad((x+w/2+.3,y,z+d/2),(0,0,-d),(-w/2-.3,r,0),'roof',.45)
            for k in range(3):a=w/2*k/3;p.box(x-w/2+a,y+r*k/3,z-d/2+.1,x+w/2-a,y+r*(k+1)/3,z+d/2-.1,m,skip='tb',d=.45)
            p.box(x+w*.18,y+r*.3,z-.35,x+w*.32,y+r*1.18,z+.35,'brick',skip='b',d=.6)
            for sx in(-1,1):
                for k in range(3):
                    if R.random()<.30:
                        yy=g0+1.2+R.choice([0,2.6]) ;zz=z-d/2+.8+k*(d-1.6)/2.6
                        if sx>0:p.quad((x+w/2+.03,yy,zz+.8),(0,0,-.8),(0,1.15,0),'glow',1,0)
                        else:p.quad((x-w/2-.03,yy,zz),(0,0,.8),(0,1.15,0),'glow',1,0)
            for sz in(-1,1):
                for k in range(2):
                    if R.random()<.34:
                        yy=g0+1.2+R.choice([0,2.6]);xx=x-w/2+.9+k*(w-1.8)*.6
                        if sz>0:p.quad((xx,yy,z+d/2+.03),(.8,0,0),(0,1.15,0),'glow',1,0)
                        else:p.quad((xx+.8,yy,z-d/2-.03),(-.8,0,0),(0,1.15,0),'glow',1,0)
def hills(p,y,m='soot',r0=150,h0=10):
    for i in range(26):
        a=i*2*pi/26;r=r0+22*((i*7)%3);h=h0+h0*.8*((i*5)%4)/3;w=66;c,k=math.cos(a),math.sin(a);x,z=r*k,r*c
        for q in(-1,1):o=(x+w/2*c,y,z-w/2*k);p.quad(o,(-w*c,0,w*k),(q*w*.45*c,h,-q*w*.45*k),m,.1,0)
def square():
    p=P('square',2.4,ns=6,nb=40);p.quad((-40,0,40),(80,0,0),(0,0,-80),'cobble',1.2)
    column(p,16);cathedral(p,0);town(p,0,0)
    for x,z in((-6.5,6.5),(6.5,6.5),(-6.5,-6.5),(6.5,-6.5)):lampost(p,x,z,0,2,1.2)
    for s in(-1,1):p.at(s*7.5,1,s*pi/2);p.box(-.9,.42,-.2,.9,.48,.2,'boards',d=5);p.box(-.8,0,-.15,-.7,.42,.15,'soot',d=5);p.box(.7,0,-.15,.8,.42,.15,'soot',d=5);p.off()
    p.sun(0,(-.45,-.72,-.42),1.5,.05);p.sky=((.95,.16),(.2,.04),(0,0));p.bounds=(-13.4,-13.4,13.4,13.6);p.wy=2.4;p.spots['open']=1;return p
def high():
    g=-16;p=P('high',2.0,ns=5,nb=36);p.quad((-26,g,26),(52,0,0),(0,0,-52),'cobble',.8);p.quad((-150,g-.05,150),(300,0,0),(0,0,-300),'earth',.12)
    column(p,0);cathedral(p,g);town(p,g,1);outskirts(p,g)
    # the river through the town, and a bridge
    p.quad((-90,g+.02,62.5),(180,0,-45),(0,0,-8.5),'sea',.3)
    p.at(-6,34,.245);p.box(-2.2,g+.9,-6.4,2.2,g+1.3,6.4,'stone',d=1);[p.box(s*2.2-.15,g+1.3,-6.4,s*2.2+.15,g+2.1,6.4,'stone',d=1) for s in(-1,1)];[p.box(-2.2,g,z-.6,2.2,g+1,z+.6,'stone',d=1) for z in(-5.6,0,5.6)];p.off()
    for x,z in((-6.5,6.5),(6.5,6.5),(-6.5,-6.5),(6.5,-6.5)):lampost(p,x,z,g,2,3.4)
    hills(p,g-1);p.sun(1,(-.30,-.62,.72),1.15,.03);p.sky=((.7,.1),(.13,.035),(0,0));p.point(2,0,-8,14,.001)
    p.bounds=(-2,-2,2,2);p.wy=2.2;p.hy=(.3,2.0,3.8);p.spots['open']=1;return p
def river():
    p=P('river',1.6,ns=6,nb=40);p.quad((-70,0,9),(140,0,0),(0,0,-19),'sea',.25)
    p.quad((-70,-.02,70),(140,0,0),(0,0,-61.5),'grass',.35);p.quad((-70,.0,-9.5),(140,0,0),(0,0,-70),'grass',.35)
    R=random.Random(2)
    for i in range(70):
        x=-34+i*1.0;p.box(x,-.3,8.3+.35*math.sin(i*.9),x+1.02,.05+.05*math.sin(i*2.3),9.6,'earth',skip='bn' if 0 else 'b',d=1.5);p.box(x,-.3,-9.0+.4*math.sin(i*.7),x+1.02,.05+.05*math.sin(i*1.9),-10.4,'earth',skip='b',d=1.5)
    # an old post and a leaning plank to sit on
    p.at(1.9,2.7,.3);p.box(-.07,-.4,-.07,.07,.92,.07,'timber',d=9);p.off();p.at(2.9,3.4,.9);p.box(-.07,-.4,-.07,.07,.62,.07,'timber',d=9);p.off();p.box(-7.2,-.3,7.2,-6.9,.9,7.5,'timber',d=5)
    for x,z,s in((-13,12,1.5),(-6,15.5,1.7),(9,13,1.6),(17,16,1.9),(-15,-14,1.6),(-3,-17,1.8),(12,-15,1.5),(22,-19,1.9),(-26,-18,1.8),(4,-24,1.6),(27,-13,1.4)):p.mesh('tree',x,-.1,z,x,s)
    for i in range(22):p.mesh('bush',-24+2.3*i,-.15,(-10.4 if i%2 else 10.2)+.6*math.sin(i*1.7),i,.6+.5*(i%3)/2)
    for i in range(12):p.mesh('lily',-6+1.35*i+.5*math.sin(i*3),.012,-1.5+3.5*math.sin(i*2.1),i,1+.4*(i%3))
    # the town, small, on the horizon, with the column
    for i in range(34):
        x=-46+i*2.1+R.uniform(-.5,.5);h=R.uniform(2.2,4.4);z=-88-R.uniform(0,6);w=R.uniform(1.6,2.6);p.box(x,0,z,x+w,h,z-3,'soot',skip='b',d=.3,occ=0);p.quad((x-.1,h,z+.01),(w+.2,0,0),(w*.0,1.3,-1.4),'soot',.3,0)
    p.box(-12.4,0,-88,-11.6,13,-88.8,'soot',d=.3,occ=0);p.box(-9,0,-93,-7,12,-95,'soot',d=.3,occ=0);p.box(-4,0,-93,-2,12,-95,'soot',d=.3,occ=0);p.box(-7,0,-93,-4,8,-95,'soot',d=.3,occ=0)
    for a,b in((-8,1.0),(-3,1.0)):
        for k in range(5):p.box(a-b*(1-k/5),12+k*1.1,-94-b*(1-k/5),a+b*(1-k/5),13.1+k*1.1,-94+b*(1-k/5),'soot',skip='b',d=.3,occ=0)
    p.flame(1,-12,13.9,-88.2,.35,2.2);p.box(-12.2,13,-88.2,-11.8,14.6,-88.6,'soot',d=.3,occ=0);hills(p,-1,r0=135,h0=9)
    p.sun(0,(-.4,-.75,-.5),1.35,.05);p.sun(1,(.62,-.22,.75),1.7,.05);p.sky=((.95,.16),(.30,.04),(.12,.03));p.sun(2,(.2,-.7,.68),.55,.04);p.refl=1;p.bounds=(-9,-7,9,9);p.wy=4;p.hy=(.2,.9,1.8);p.spots['open']=1;return p
def sans():
    p=P('sans',2.4,ns=6,nb=48);p.quad((-12,0,12),(24,0,0),(0,0,-24),'grass',1);p.box(-1.3,0,-8.5,1.3,.02,11.5,'path',skip='b',d=3);p.box(-10,0,-9.2,10,.025,-6.9,'path',skip='b',d=3)
    # the very lofty wall
    for s in(-1,1):p.box(s*11.4,0,-12,s*12.2,7.6,12,'stone',skip='b',d=2);p.box(s*11.2,7.6,-12,s*12.4,7.95,12,'stone',d=2)
    p.box(-12,0,11.4,12,7.6,12.2,'stone',skip='b',d=2);p.box(-12,7.6,11.2,12,7.95,12.4,'stone',d=2)
    for i in range(9):z=-10+2.5*i;[p.box(s*11.05,0,z-.3,s*11.4,7.6,z+.3,'stone',skip='b',d=2) for s in(-1,1)]
    # the Great Hall: high windows, light inside
    W=[(-9+3.7*i,-6.9+3.7*i,.5,5.2) for i in range(5)];p.wall('x',-9.4,-12,12,0,8.2,1,'linen',W,.45,'linen')
    for a,b,c,d in W:p.window('x',-9.4,a,b,c,d,1,2,4,None,'brass');p.box(a-.25,d,-9.4,b+.25,d+.25,-9.2,'linen',d=4);p.quad((a-.8,c-.2,-12.9),(b-a+1.6,0,0),(0,5.4,0),'glow',1,0);p.rect(1,(a,c,-9.9),(b-a,0,0),(0,d-c,0),1.5)
    p.quad((-12,.4,-9.45),(24,0,0),(0,0,-3.5),'parquet',2);p.box(-12,8.2,-9.9,12,8.7,-9.1,'linen',d=3)
    for i in range(6):x=-10.8+3.7*i;p.box(x-.28,0,-9.4,x+.28,8.2,-9.12,'linen',skip='b',d=3)
    # fountain
    for r,y,h in((1.7,0,.45),(.35,.45,1.1),(.95,1.5,.14)):oct_(p,3.8,y,1.5,r,h,'stone',12,r,d=4)
    p.disc(3.8,.36,1.5,1.55,.03,'water',3);p.disc(3.8,1.6,1.5,.86,.03,'water',3)
    for i in range(14):s=-1 if i%2 else 1;p.mesh('bush',s*2.3,-.05,-5.5+2.3*(i//2),i,.85)
    for x,z in((-8.5,7.5),(8.6,7),(-8.8,-1),(8.9,-3.5)):p.mesh('tree',x,0,z,x,1.25)
    p.sun(0,(.5,-.72,-.48),1.45,.05);p.sky=((1.0,.16),(.06,.01),(.14,.03));p.sun(2,(.4,-.75,.3),.4,.04);p.bounds=(-11,-9,11,11);p.wy=2.6;p.spots['open']=1;return p
ALL=dict(square=square,high=high,river=river,sans=sans)
def go(n):
    os.chdir('/home/claude/st/pri');p=ALL[n]();print(n,len(p.q),flush=True);p.save()
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(2) as ex:list(ex.map(go,sys.argv[1:] or ['high','square','river','sans']))
