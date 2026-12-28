import sys,random;sys.path.insert(0,'/home/claude/st/shared')
from geo import *
pi=math.pi;H=9.0
off=lambda z:max(0,z-13)**2*.075
def rock(p,side,z0,z1,y0,y1,seed,base,slope=.10,zz=None,m='rock'):
    # a wall of rough blocks; side -1 stands in the west and looks east
    R=random.Random(seed);y=y0
    while y<y1-.05:
        h=min(R.uniform(.55,1.25),y1-y);h=y1-y if y1-y-h<.4 else h;z=z0-R.uniform(0,1)
        while z<z1:
            w=R.uniform(.9,2.9);a,b=max(z,z0),min(z+w,z1);z+=w
            if b-a<.15:continue
            zc=(a+b)/2;x=base+slope*(y-y0)+R.uniform(-.28,.30)*(1 if y>y0+.1 else .5);o=off(zc)
            D=1.5 if zc<13 else 6
            if side<0:p.box(-x-D+o,y,a,-x+o,y+h,b,m,skip='w' if y+h<y1-.01 else 'w')
            else:p.box(x+o,y,a,x+D+o,y+h,b,m,skip='e')
        y+=h
def wheel(p,x,y,z,r,s,m='black'):
    for k in range(3):
        a=k*pi/3;c,q=math.cos(a)*r,math.sin(a)*r;t=.5*r
        # three bars make a wheel that reads as round
        u=(0,q*2,c*2);v_=(0,c*t*1.15,-q*t*1.15);o=(x,y-q-v_[1]/2,z-c-v_[2]/2)
        if s>0:p.quad(o,v_,u,m,d=3)
        else:p.quad(o,u,v_,m,d=3)
def train(p):
    p.begin('train',(0,0,0),'y',0,(0,0,60));d=3
    y0=1.0
    # engine, nose to +z
    n=10;r=.72;yc=2.05
    for i in range(n):
        a,b=2*pi*i/n,2*pi*(i+1)/n;A=(r*math.sin(a),yc+r*math.cos(a));B=(r*math.sin(b),yc+r*math.cos(b))
        p.quad((A[0],A[1],4.2),(0,0,-5.2),(B[0]-A[0],B[1]-A[1],0),'black',d=d)
    for i in range(9):
        h=2*r/9;y=-r+h*i;w=math.sqrt(max(.0,(r*.985)**2-(y+h/2)**2));p.quad((-w,yc+y,4.2),(2*w,0,0),(0,h,0),'black',d=d)
    for i in range(5):
        h=.9/5;y=-.45+h*i;w=math.sqrt(.46**2-(y+h/2)**2);p.quad((-w,yc+y,4.24),(2*w,0,0),(0,h,0),'soot',d=d)
    p.box(-.05,yc-.05,4.24,.05,yc+.05,4.34,'brass',d=d)
    p.box(-1.2,.75,-3.4,1.2,1.05,4.5,'black',d=d);p.box(-1.25,.55,4.4,1.25,.95,4.65,'black',d=d)
    p.cyl(0,2.6,3.55,.2,1.0,'black',8);p.cyl(0,3.55,3.55,.27,.12,'black',8);p.cyl(0,2.65,1.4,.3,.45,'brass',8)
    p.box(-1.2,1.05,-3.3,1.2,2.0,-1.1,'black',d=d);p.box(-1.2,2.0,-3.3,-1.1,3.3,-1.1,'black',d=d);p.box(1.1,2.0,-3.3,1.2,3.3,-1.1,'black',d=d);p.box(-1.3,3.3,-3.6,1.3,3.42,-.9,'black',d=d);p.box(-1.0,2.0,-1.2,1.0,3.3,-1.12,'black',d=d)
    for s in(-1,1):
        for z,R_ in((2.6,.62),(.9,.62),(-.8,.62),(3.9,.42)):wheel(p,s*1.02,R_+.18,z,R_,s)
        p.box(s*1.05-.04,.72,-.9,s*1.05+.04,.84,2.7,'brass',d=d)
        p.box(s*.8-.14,1.0,4.5,s*.8+.14,1.32,4.75,'brass',d=d);p.quad((s*.8-.10,1.04,4.76),(.2,0,0),(0,.24,0),'glow',d=2)
    p.quad((-.9,1.2,-3.32),(0,0,0.001),(0,1.6,0),'glow') if 0 else p.quad((1.0,1.25,-3.31),(-2.0,0,0),(0,1.7,0),'glow',d=2)
    # tender and carriages
    p.box(-1.2,.8,-7.6,1.2,2.4,-3.9,'black',d=d);p.box(-1.0,2.4,-7.4,1.0,2.65,-4.2,'soot',d=d)
    for s in(-1,1):
        for z in(-4.6,-6.9):wheel(p,s*1.02,.6,z,.45,s)
    for k in range(4):
        z1=-8.1-k*9.4;z0=z1-8.8;p.box(-1.35,.95,z0,1.35,3.0,z1,'panel',d=2);p.box(-1.45,3.0,z0-.1,1.45,3.14,z1+.1,'black',d=2);p.box(-1.0,3.14,z0,1.0,3.3,z1,'black',d=2)
        for s in(-1,1):
            for j in range(5):
                a=z0+.55+j*1.65;x=s*1.362
                if s>0:p.quad((x,1.95,a+1.1),(0,0,-1.1),(0,.75,0),'glow',d=2)
                else:p.quad((x,1.95,a),(0,0,1.1),(0,.75,0),'glow',d=2)
            for z in(z0+1.1,z1-1.1):wheel(p,s*1.02,.55,z,.42,s)
    p.end()
def cut():
    p=P('cut',2.0,ns=6,nb=40)
    # the bed, the drain, the line
    for i in range(24):
        z=-20+i*2;o=off(z+1);p.quad((-4.6+o,0,z+2),(9.6,0,0),(0,0,-2),'ballast',3)
    p.box(-1.9,.0,-20,1.9,.05,13,'ballast',skip='b',d=2)
    for i in range(62):
        z=-19.8+i*.75;o=off(z);p.at(o,z,-math.atan(.15*max(0,z-13)));p.box(-1.25,.05,-.12,1.25,.15,.12,'timber',skip='b',d=4);p.off()
    for i in range(24):
        z=-20+i*2;a,b=off(z),off(z+2)
        for s in(-.72,.72):
            for e,w in((-.035,1),(.035,-1)):
                if w>0:p.quad((s+a+e,.15,z),(b-a,0,2),(0,.13,0),'iron',3)
                else:p.quad((s+b+e,.15,z+2),(a-b,0,-2),(0,.13,0),'iron',3)
            p.quad((s+b-.035,.28,z+2),(.07,0,0),(a-b,0,-2),'iron',3)
    p.box(-3.95,-.05,-20,-3.25,.03,13,'drain',skip='bnsew',d=2);p.box(-3.25,0,-20,-3.1,.09,13,'stone',skip='bns',d=2)
    # west: one high wall
    rock(p,-1,-20,30,0,H,5,4.0,.12)
    # east: beyond the path one high wall, at the path three ledges
    rock(p,1,-20,-7.2,0,H,9,4.0,.12);rock(p,1,11.2,30,0,H,12,4.0,.12)
    X=[4.0,5.35,6.7,8.05]
    legs=[(9.0,6.0,10,-6,2),(6.0,3.0,-6,10,1),(3.0,0,10,-6,0)]
    for y0,y1,za,zb,k in legs:
        n=34;s=1 if zb>za else -1
        for i in range(n):
            y=y0+(y1-y0)*(i+.5)/n;z=za+(zb-za)*i/n;w=16/n;a,b=sorted((z,z+s*w));p.box(X[k],0,a,X[k+1]+.02,y,b,'rock',top='path',skip='be'+('ns' if i%3 else ''),d=2.4)
        # the turning places
    p.box(X[1],3.0,-7.25,X[3],6.0,-6,'rock',top='path',skip='be',d=2);p.box(X[0],0,10,X[2],3.0,11.25,'rock',top='path',skip='be',d=2);p.box(X[2],3.0,10,X[3],H,11.25,'rock',top='path',skip='be',d=2);p.box(X[0]+.6,0,-7.25,X[1]+.1,3.0,-6,'rock',skip='be',d=2)
    # behind the ledges
    R=random.Random(3)
    for y0,y1,za,zb,k in legs:
        for i in range(9):
            a=-7.25+i*18.5/9;b=a+18.5/9;x=X[k+1];
            if k==2:p.box(x+R.uniform(0,.12),5.6,a,x+1.2,H,b,'rock',skip='eb',d=2)
    p.wall('x',10.0,X[0],X[1],0,3.0,1,'rock') if 0 else None
    # fallen stones
    for i in range(26):
        z=R.uniform(-18,12);x=R.choice([-1,1])*R.uniform(2.5,3.0) if i%2 else 3.6+R.uniform(-.5,.2);r=R.uniform(.07,.2);p.at(x,z,R.uniform(0,3));p.box(-r,0,-r*.8,r,r*1.1,r*.8,'rock',skip='b',d=5);p.off()
    # the black tunnel: portal, ring, buttresses
    zp=-20;r0,sp=2.35,2.75
    ys=[0,sp]+[sp+r0*math.sin(pi/2*i/9) for i in range(1,10)]+[6.2]
    for i in range(len(ys)-1):
        y0,y1=ys[i],ys[i+1];ym=(y0+y1)/2;w=r0 if ym<sp else (math.sqrt(max(0,r0*r0-(ym-sp)**2)) if ym<sp+r0 else 0)
        for a,b in((-6.4,-w),(w,6.4)):
            if b-a>.02:p.quad((a,y0,zp),(b-a,0,0),(0,y1-y0,0),'stone',2)
    n=13
    for i in range(n):
        a=pi*i/n;b=pi*(i+.94)/n;c0,s0,c1,s1=math.cos(a),math.sin(a),math.cos(b),math.sin(b);R1=r0+.62;e=.16+.12*(i==n//2)
        o=(r0*c0,sp+r0*s0,zp+e);u=((R1-r0)*(c0+c1)/2,(R1-r0)*(s0+s1)/2,0);w=(r0*1.12*(c1-c0),r0*1.12*(s1-s0),0);p.quad(o,u,w,'stone',3)
        p.quad((r0*c0,sp+r0*s0,zp-.02),(r0*(c1-c0),r0*(s1-s0),0),(0,0,e),'stone',3)
        a2,b2=pi*i/n,pi*(i+1)/n;A=(r0*math.cos(a2),sp+r0*math.sin(a2));B=(r0*math.cos(b2),sp+r0*math.sin(b2));p.quad((A[0],A[1],zp),(B[0]-A[0],B[1]-A[1],0),(0,0,-16),'dark',1)
    p.quad((-r0,0,zp),(0,0,-16),(0,sp,0),'soot',1) if 0 else p.box(-r0-.3,0,zp-16,-r0,sp,zp,'dark',skip='wtb',d=1);p.box(r0,0,zp-16,r0+.3,sp,zp,'dark',skip='etb',d=1);p.quad((-r0,.01,zp),(2*r0,0,0),(0,0,-16),'dark',1);p.quad((-r0,0,zp-15.9),(2*r0,0,0),(0,5.2,0),'dark',1)
    for s in(-1,1):p.box(s*3.35,0,zp,s*4.5,6.2,zp+.75,'stone',skip='b',d=2);p.box(s*3.25,0,zp,s*4.6,.7,zp+.95,'stone',skip='b',d=2);p.box(s*3.25,5.6,zp,s*4.6,6.2,zp+.95,'stone',d=2)
    p.box(-6.6,6.2,zp-1,6.6,6.75,zp+1.05,'stone',d=2);p.box(-6.4,6.75,zp-1,6.4,8.1,zp+.35,'stone',d=2);p.box(-6.6,8.1,zp-1,6.6,8.4,zp+.6,'stone',d=2);p.box(-6.4,8.4,zp-1.2,6.4,H,zp-.6,'rock',d=1.5)
    # the light near its mouth
    x,z=2.75,-17.2;p.box(x-.09,0,z-.09,x+.09,3.3,z+.09,'timber',d=5);p.box(x-.25,0,z-.25,x+.25,.25,z+.25,'stone',skip='b',d=5);p.box(x-.2,3.3,z-.18,x+.2,3.36,z+.18,'iron',d=6);p.box(x-.17,3.36,z-.15,x+.17,3.8,z+.10,'iron',d=6,occ=0);p.box(x-.1,3.8,z-.1,x+.1,3.92,z+.1,'iron',d=6,occ=0);p.quad((x-.12,3.42,z+.105),(.24,0,0),(0,.3,0),'glow1',d=4,occ=0)
    for i in range(9):p.box(x-.2,.4+.32*i,z+.09,x+.2,.44+.32*i,z+.13,'timber',d=4,occ=0)
    p.point(1,x,3.57,z+.42,5.5,.1);p.flame(1,x,3.57,z+.14,.13,2.4);p.point(1,-1.55,1.75,-9.0,.42,.05);p.flame(1,-1.72,1.72,-9.02,.028,1.3);p.mesh('lantern',-1.72,1.58,-9.02,0,.9);p.point(1,3.35,1.95,-6.75,.75,.05);p.box(3.62,0,-6.95,3.72,2.15,-6.85,'timber',d=5);p.box(3.3,2.08,-6.93,3.7,2.14,-6.87,'timber',d=5);p.mesh('lantern',3.38,1.80,-6.9,0,1);p.flame(1,3.38,1.93,-6.9,.03,1.3)
    # his box
    a,b,c,e,h=-3.9,-1.95,-11.6,-8.6,2.35
    p.wall('z',b,c,e,0,h,1,'boards',[(-10.0,-9.15,0,2.0),(-11.2,-10.4,1.0,1.75)],.1,'boards');p.wall('z',b-.1,c,e,0,h,-1,'boards',[(-10.0,-9.15,0,2.0),(-11.2,-10.4,1.0,1.75)],.0,'boards');p.wall('x',e,a,b,0,h,1,'boards',[(-3.4,-2.5,1.0,1.75)],.1,'boards');p.wall('x',e-.1,a,b-.1,0,h,-1,'boards',[(-3.4,-2.5,1.0,1.75)],0,'boards');p.wall('x',c,a,b,0,h,-1,'boards');p.wall('x',c+.02,a,b-.1,0,h,1,'boards');p.wall('z',a+.05,c,e,0,h,1,'boards')
    p.box(a-.1,h,c-.2,b+.35,h+.12,e+.25,'roof',d=3);p.box(a-.1,h+.12,c-.05,b+.05,h+.3,e+.1,'roof',d=3);p.quad((a,.06,e),(b-a,0,0),(0,0,c-e),'floor',4)
    p.window('z',b,-11.2,-10.4,1.0,1.75,1,2,2,None);p.window('x',e,-3.4,-2.5,1.0,1.75,1,2,2,None)
    p.box(b,0,-10.1,b+.5,.1,-9.05,'stone',skip='b',d=4);p.box(a+.1,0,c+.1,a+.75,.95,c+.7,'iron',d=5);p.quad((a+.76,.3,c+.6),(0,0,-.4),(0,.35,0),'ember',5);p.cyl(a+.4,.95,c+.4,.07,2.3,'iron',6);p.box(a+.1,.0,-10.6,a+.65,.82,-9.2,'boards',d=5);p.box(a+.12,.82,-10.2,a+.6,.87,-9.7,'paper',d=6)
    p.point(1,-3.0,.75,-10.9,.7,.12);p.point(1,-2.9,1.75,-10.1,.5,.05);p.flame(1,-2.9,1.75,-10.1,.03,1.3)
    p.mesh('lantern',b+.28,.1,-10.5,0,1);p.mesh('lantern',-2.9,1.62,-10.1,0,.9)
    # wires along the line
    for z in(-14,-2,12):
        x=-4.7-.0;o=off(z);p.box(x+.1+o-.6,H,z-.08,x+.26+o-.6,H+4.2,z+.08,'timber',d=3)
        for y in(12.3,12.8):p.box(x-.35+o-.6,y,z-.04,x+.75+o-.6,y+.09,z+.04,'timber',d=3)
    # the field above, on both sides and over the tunnel
    for x0,x1,z0,z1 in((8.05,40,-20.6,11),(5.3,40,-20.6,-7.2),(5.2,40,11.2,14)):p.quad((x0,H,z1),(x1-x0,0,0),(0,0,z0-z1),'grass',.6)
    for i in range(8):z=14+2*i;o=off(z+1);p.quad((5.2+o,H,z+2),(40,0,0),(0,0,-2),'grass',.5);p.quad((-45+o,H,z+2),(39.8,0,0),(0,0,-2),'grass',.5)
    p.quad((-45,H,14),(39.8,0,0),(0,0,-34.6),'grass',.6);p.quad((-60,H,-20.6),(120,0,0),(0,0,-50),'grass',.4);p.quad((-60,H,80),(120,0,0),(0,0,-50),'grass',.3)
    # the edge, a broken fence, bare trees, hills
    for i in range(15):
        z=-19+i*2.0;x=9.6+.25*math.sin(i*2.1)
        if 8<z<12:continue
        p.box(x-.05,H,z-.05,x+.05,H+1.05-.2*(i%3==1),z+.05,'timber',d=4)
        if i<14 and not 6<z<12:
            for y in(.45,.85):p.box(x-.02,H+y,z,x+.02,H+y+.05,z+2,'timber',d=2)
    for x,z,s,m in((15,-13,1.5,'bare'),(20,3,1.8,'bare'),(-9.5,-6,1.6,'bare'),(-15,6,1.9,'bare'),(12.5,13,1.4,'bare'),(-11,-17,1.4,'bare')):p.mesh(m,x,H-.05,z,x*1.3,s)
    for i in range(14):p.mesh('bush',(9.0 if i%2 else -6.3)+.6*math.sin(i*2.3),H-.25,-18+2.3*i,i*1.9,.55+.25*(i%3))
    for i in range(26):
        a=i*2*pi/26;r=100+18*((i*7)%3);h=6+5*((i*5)%4)/3;w=44;c,k=math.cos(a),math.sin(a);x,z=r*k,r*c
        for q in(-1,1):o=(x+w/2*c,H-1,z-w/2*k);p.quad(o,(-w*c,0,w*k),(q*w*.45*c,h,-q*w*.45*k),'soot',.1,0)
    train(p)
    p.sun(0,(.95,-.20,-.24),1.7,.06);p.sky=((.16,.0),(0,0),(.20,.03));p.point(2,0,3,-4,.001)
    p.bounds=(-4,-20,14,13);p.wy=10.1;p.hy=(.35,1.1,1.75);p.spots['path']=[[7.4,9,10.4],[7.4,6,-6.6],[6,6,-6.6],[6,3,10.4],[4.7,3,10.4],[4.7,0,-6]];return p
if __name__=='__main__':
    from geo import M as MM
    os.chdir('/home/claude/st/sig');p=cut();print(len(p.q),'vlakken');p.save()
