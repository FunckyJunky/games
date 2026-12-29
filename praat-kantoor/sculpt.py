import numpy as np, json, struct, sys
from skimage.measure import marching_cubes
N=np
def L(*v): return N.array(v,float)
def ln(p): return N.sqrt((p*p).sum(-1))
def el(p,c,r):
    q=p-L(*c); r=L(*r); k=ln(q/r); m=ln(q/(r*r)); return k*(k-1)/N.maximum(m,1e-4)
def cp(p,a,b,r,s=None):
    a=L(*a);b=L(*b);s=r if s is None else s;d=b-a;h=N.clip(((p-a)*d).sum(-1)/(d@d),0,1);return ln(p-a-d*h[...,None])-(r+(s-r)*h)
def path(p,pts,rs,k=.05):
    o=None
    for i in range(len(pts)-1):
        c=cp(p,pts[i],pts[i+1],rs[i],rs[i+1]); o=c if o is None else sn(o,c,k)
    return o
def sn(a,b,k): h=N.maximum(k-abs(a-b),0)/k; return N.minimum(a,b)-h*h*k*.25
def sx(a,b,k): return -sn(-a,-b,k)
def cut(a,b,k): return sx(a,-b,k)
def box(p,c,h,r=.05): q=abs(p-L(*c))-L(*h)+r; return ln(N.maximum(q,0))+N.minimum(q.max(-1),0)-r
def rot(ax,a):
    c,s=N.cos(a),N.sin(a); return {'x':N.array([[1,0,0],[0,c,-s],[0,s,c]]),'y':N.array([[c,0,s],[0,1,0],[-s,0,c]]),'z':N.array([[c,-s,0],[s,c,0],[0,0,1]])}[ax]
rng=N.random.RandomState(3); G=rng.rand(32,32,32)
def noise(p):
    i=N.floor(p).astype(int); f=p-i; f=f*f*(3-2*f); o=0
    for a in (0,1):
        for b in (0,1):
            for c in (0,1):
                w=(f[...,0] if a else 1-f[...,0])*(f[...,1] if b else 1-f[...,1])*(f[...,2] if c else 1-f[...,2]); o=o+w*G[(i[...,0]+a)%32,(i[...,1]+b)%32,(i[...,2]+c)%32]
    return o
parts={}
import fast_simplification as FS
KEEP=dict(head=.34,hair=.36,wisps=.45,cardigan=.24,blouse=.22,collar=.3,fist=.42,hand=.5)
def mesh(name,f,lo,hi,step,color,ao=True):
    lo,hi=L(*lo),L(*hi); n=N.ceil((hi-lo)/step).astype(int)+1
    g=N.stack(N.meshgrid(*[lo[i]+N.arange(n[i])*step for i in range(3)],indexing='ij'),-1)
    v=N.zeros(n)
    for i in range(n[0]): v[i]=f(g[i])
    V,F,_,_=marching_cubes(v,0,spacing=(step,)*3); V=V+lo
    V,F=FS.simplify(V.astype('f4'),F.astype('i4'),target_reduction=1-KEEP[name]); V=V.astype(float)
    e=step*.6; nr=N.stack([f(V+e*N.eye(3)[i])-f(V-e*N.eye(3)[i]) for i in range(3)],-1); nr/=N.maximum(ln(nr)[:,None],1e-6)
    occ=N.ones(len(V))
    for d,w in (((.03,5),(.07,3),(.14,1)) if name in('fist','hand') else ((.06,1.6),(.14,.9),(.3,.5))): occ-=w*(d-N.minimum(f(V+nr*d),d))
    occ=N.clip(occ,.0 if name in('fist','hand') else .35,1)
    C=color(V,nr) if callable(color) else N.tile(L(*color),(len(V),1))
    parts[name]=(V,nr,C*((.18+.82*occ) if name in('fist','hand') else (.55+.45*occ))[:,None],F); print(name,len(V),len(F))
def hexc(h): return (N.array([int(h[i:i+2],16) for i in (1,3,5)])/255)**2.2
SK,LIP,BL=hexc('#dba88c'),hexc('#a8433f'),hexc('#c97764')
X=lambda p:N.stack([abs(p[...,0]),p[...,1],p[...,2]],-1)
# ---------------- head, in its own space
def head(p):
    q=X(p)
    s=el(p,(0,.25,-.12),(.92,.98,1.04))
    s=sn(s,el(p,(0,-.36,.12),(.72,.90,.80)),.35)
    s=sn(s,cp(p,(-.08,-1.03,.5),(.08,-1.03,.5),.19),.3)
    s=sn(s,el(q,(.42,-.27,.52),(.31,.27,.27)),.25)
    s=sn(s,el(q,(.43,-.76,.36),(.23,.26,.27)),.25)                      # jowls: gravity has won
    s=cut(s,el(q,(.345,.05,.99),(.27,.19,.24)),.16)
    s=sn(s,cp(q,(.12,.27,.86),(.56,.24,.68),.075,.05),.14)
    s=sn(s,cp(p,(0,.14,.86),(0,-.24,1.11),.075,.105),.12); s=sn(s,el(p,(0,-.28,1.12),(.125,.11,.12)),.06)
    s=sn(s,el(q,(.105,-.33,1.0),(.075,.065,.085)),.05); s=cut(s,el(q,(.055,-.385,1.07),(.032,.025,.05)),.03)
    s=sn(s,cp(q,(.16,-.12,.80),(.5,-.1,.66),.05,.04),.1)                 # bags under the eyes
    s=cut(s,cp(q,(.19,-.38,.965),(.37,-.72,.80),.018,.012),.09)          # the fold beside the nose
    s=sn(s,el(p,(0,-.63,.80),(.30,.17,.2)),.15)
    s=sn(s,path(q,[(0,-.622,.965),(.08,-.612,.96),(.17,-.645,.925),(.26,-.71,.865)],[.036,.04,.034,.014]),.05)
    s=sn(s,path(q,[(0,-.742,.95),(.1,-.738,.935),(.18,-.732,.90),(.25,-.728,.86)],[.056,.052,.036,.014]),.05)
    s=cut(s,path(q,[(0,-.680,1.01),(.12,-.684,.985),(.24,-.722,.90),(.33,-.80,.82)],[.012,.012,.012,.014]),.03)
    s=sn(s,el(q,(.93,-.06,-.08),(.09,.26,.17)),.06); s=cut(s,el(q,(1.0,-.02,-.03),(.06,.15,.09)),.05)
    s=sn(s,cp(p,(0,-.7,-.25),(0,-1.75,-.55),.46,.5),.2)
    return s
def headc(V,n):
    c=N.tile(SK,(len(V),1)); q=X(V); lip=N.clip(1-(N.minimum(path(q,[(0,-.622,.975),(.08,-.612,.97),(.17,-.645,.935),(.26,-.71,.875)],[.044,.048,.04,.014]),path(q,[(0,-.742,.96),(.1,-.738,.945),(.18,-.732,.91),(.25,-.728,.87)],[.062,.058,.04,.014]))-.012)/.03,0,1)
    b=N.exp(-(((q-L(.5,-.32,.72))/L(.24,.2,.3))**2).sum(-1))[:,None]*.55; c=c*(1-b)+BL*b
    b=N.exp(-(((q-L(0,-.3,1.15))/L(.14,.12,.2))**2).sum(-1))[:,None]*.45; c=c*(1-b)+BL*b
    c=c*(1-lip[:,None])+LIP*lip[:,None]; g=N.clip(1.3-path(q,[(0,-.680,1.0),(.12,-.684,.975),(.24,-.722,.89),(.31,-.78,.83)],[.012]*4)/.016,0,1)[:,None]; return c*(1-g)+L(.03,.006,.006)*g
mesh('head',head,(-1.15,-1.9,-1.35),(1.15,1.4,1.35),.021,headc)
HA,HB=hexc('#6b4334'),hexc('#8f5f45')
def strands(p,a,f): return .5*N.sin(a*f+1.6*noise(p*1.2+9))+.5*N.sin(a*f*2.3+2*noise(p*1.1))
def hair(p):
    a=N.arctan2(p[...,0]-.06,p[...,2]+.34)
    s=el(p,(0,.33,-.2),(1.04,1.06,1.12))
    s=cut(s,el(p,(.02,-.30,1.02),(.80,.98,.92)),.12)
    s=cut(s,el(p,(0,-1.6,.2),(1.4,1.0,1.4)),.2)
    s=sn(s,path(p,[(.42,1.12,.55),(-.1,.93,.86),(-.62,.52,.76),(-.95,.0,.36)],[.10,.17,.16,.07],.1),.14)   # a tired fringe, swept to one side
    s=sn(s,path(p,[(.40,1.12,.55),(.70,.72,.68),(.97,.05,.28)],[.10,.13,.07],.1),.12)
    s=s-.026*strands(p,a,19)
    k=p-L(.06,1.62,-.32); an=N.arctan2(k[...,0],k[...,2]); bun=el(p,(.06,1.58,-.32),(.56,.45,.54))-.035*N.sin(an*3+k[...,1]*13+noise(p*4)*3)
    return N.minimum(s,sn(s,bun,.08))
mesh('hair',hair,(-1.3,-1.0,-1.55),(1.3,2.2,1.35),.034,lambda V,n:HA+(HB-HA)*noise(V*L(7,2,7))[:,None])
def wisps(p):
    o=None
    def sm(q):
        q=N.array(q); t=N.linspace(0,1,len(q)); u=N.linspace(0,1,13); from scipy.interpolate import CubicSpline; return [tuple(x) for x in CubicSpline(t,q)(u)]
    for q in ([(-.93,.1,.35),(-1.02,-.35,.42),(-.92,-.85,.46),(-.98,-1.12,.5)],[(.95,.05,.3),(1.05,-.4,.36),(.98,-.78,.38)],[(.3,1.9,-.2),(.55,2.12,-.1),(.72,2.05,.0)],[(-.25,1.85,-.3),(-.5,2.05,-.25),(-.72,1.98,-.2)],[(-.05,.95,.9),(-.22,.62,1.02),(-.18,.36,1.03)]):
        c=path(p,sm(q),list(N.linspace(.05,.012,13)),.03); o=c if o is None else N.minimum(o,c)
    return o
mesh('wisps',wisps,(-1.2,-1.2,-.5),(1.2,2.25,1.2),.026,lambda V,n:N.tile(HB,(len(V),1)))
# ---------------- body, in the room (1 = 10 cm; the desk top is y=0)
EL=(-2.0,.42,-1.6); HP=L(-.10,4.86,-2.6); HR=rot('y',.10)@rot('x',.06)@rot('z',.20)   # the head as scene.js places it
FI=(-.76,3.70,-1.86)
SR,SL=(-1.62,2.55,-3.3),(1.62,2.55,-3.3)
def torso(p,g=0):
    s=el(p,(0,.9,-3.45),(1.66+g,2.5+g,.98+g)); s=sn(s,cp(p,SR,SL,.55+g),.55); s=sn(s,el(X(p),(.62,1.15,-2.75),(.66+g,.62+g,.56+g)),.5)
    return sn(s,cp(p,(0,2.7,-3.4),(0,3.5,-3.1),.62+g,.52+g),.4)
def folds(p,k=1): return .10*k*(noise(p*L(1.1,1.7,1.1)+3)-.5)+.05*k*(noise(p*L(2.2,3.6,2.2)+7)-.5)
def sleeve(p,a,b,c,g=0):
    u=cp(p,a,b,.60+g,.50+g); f=cp(p,b,c,.49+g,.36+g); s=sn(u,f,.2); d=ln(p-L(*b)); return s-.05*N.sin(d*8.5+noise(p*1.5)*2)*N.exp(-d*d*.7)
WR=tuple(N.array(EL)+(N.array(FI)-N.array(EL))*.74)
E2,W2=(2.55,.5,-1.95),(.98,.36,-.95)
def cardi(p):
    s=torso(p,.10); v=L(0,0,0); w=.16+.42*N.clip((p[...,1]-.2)/2.9,0,1)**1.2
    s=cut(s,N.maximum(abs(p[...,0])-w,-(p[...,2]+3.0)),.1); s=cut(s,cp(p,(0,3.1,-3.2),(0,4.2,-2.9),.72,.8),.1)
    s=sn(s,sleeve(p,SR,EL,WR),.28); s=sn(s,sleeve(p,SL,E2,W2),.28)
    cu=N.minimum(cp(p,tuple(N.array(WR)-(N.array(WR)-N.array(EL))*.10),WR,.41,.40),cp(p,tuple(N.array(W2)-(N.array(W2)-N.array(E2))*.12),W2,.41,.40)); s=sn(s,cu,.03)
    rib=0
    return s-folds(p)-rib
def blouse(p):
    s=torso(p)-folds(p,.5); return s
CA,CB=hexc('#c8963e'),hexc('#b07c2c')
mesh('cardigan',cardi,(-3.3,-1.2,-4.9),(3.3,3.75,-.45),.055,lambda V,n:CB+(CA-CB)*noise(V*3)[:,None])
mesh('blouse',blouse,(-1.5,-1.2,-3.6),(1.5,3.9,-1.9),.055,lambda V,n:N.tile(hexc('#efe6d6'),(len(V),1)))
def collar(p):
    q=X(p); s=None
    for a,b,c in (((.30,3.28,-2.62),(.16,2.62,-2.28),(.72,2.68,-2.38)),((.55,3.4,-2.85),(.30,3.28,-2.62),(.72,2.68,-2.38))):
        a,b,c=L(*a),L(*b),L(*c); n=N.cross(b-a,c-a); n/=N.linalg.norm(n); d=abs(((q-a)*n).sum(-1))-.035; e=-9
        for u,v,w in ((a,b,c),(b,c,a),(c,a,b)):
            m=N.cross(v-u,n); m=m*(1 if ((w-u)@m)<0 else -1); m/=N.linalg.norm(m); e=N.maximum(e,((q-u)*m).sum(-1))
        t=N.maximum(d,e)-.02; s=t if s is None else sn(s,t,.05)
    return s
mesh('collar',collar,(-1.0,2.4,-3.1),(1.0,3.6,-2.0),.03,lambda V,n:N.tile(hexc('#f7f0e2'),(len(V),1)))
# her RIGHT hand: her cheek leans on it. We see the back of the hand: four fingers up along the cheek, forefinger outermost, the thumb behind the jaw
# joints in the room: knuckle, second joint, last joint, tip
FJ=[([L(*q) for q in f],r) for f,r in (
 ([(-1.05,3.95,-1.95),(-1.14,4.30,-1.87),(-1.13,4.54,-1.97),(-1.07,4.71,-2.10)],.115),
 ([(-.86,4.01,-1.84),(-.91,4.38,-1.72),(-.90,4.63,-1.82),(-.85,4.79,-1.97)],.120),
 ([(-.67,3.95,-1.76),(-.71,4.22,-1.62),(-.72,4.37,-1.68),(-.72,4.46,-1.80)],.114),
 ([(-.49,3.82,-1.72),(-.49,4.04,-1.58),(-.49,4.18,-1.62),(-.48,4.27,-1.74)],.100))]
HEEL,WRI=L(-.84,3.36,-1.82),N.array(EL)+(N.array(FI)-N.array(EL))*.80
TJ=[L(-1.0,3.42,-1.92),L(-1.21,3.66,-2.02),L(-1.31,3.92,-2.10),L(-1.30,4.13,-2.18)]
def fist(p):
    m=[f[0][0] for f in FJ]; k=(m[1]+m[2])/2; s=cp(p,tuple(N.array(EL)+(N.array(FI)-N.array(EL))*.66),tuple(WRI),.27,.265); s=sn(s,cp(p,tuple(WRI),tuple(HEEL),.265,.27),.12)
    for j in m: s=sn(s,cp(p,tuple(HEEL),tuple(j),.24,.135),.10)                      # the back of the hand
    for f,r in FJ: s=sn(s,path(p,[tuple(x) for x in f],[r*1.12,r*1.04,r*.94,r*.80],.035),.02)
    return sn(s,path(p,[tuple(x) for x in TJ],[.17,.145,.125,.10],.05),.05)
# her LEFT hand, flat on the desk, palm down. Local: along the fingers, up, side (+ = her thumb, towards her own body)
HO,HA_=L(.52,0,-.62),.40; HD=L(-N.cos(HA_),0,N.sin(HA_)); HT=N.cross(HD,L(0,1,0)); HB_=N.stack([HD,L(0,1,0),HT])
fing=[[(.20,.30,.31),(.58,.37,.35),(.90,.24,.36),(1.09,.12,.35)],[(.24,.32,.10),(.67,.39,.11),(1.03,.25,.10),(1.25,.12,.09)],[(.20,.31,-.11),(.61,.37,-.13),(.95,.23,-.15),(1.15,.12,-.16)],[(.12,.28,-.31),(.42,.32,-.37),(.68,.19,-.41),(.84,.10,-.43)]]
TH=[(-.34,.25,.24),(-.04,.24,.64),(.24,.18,.86),(.44,.13,.94)]
def hand(p):
    q=(p-HO)@HB_.T
    s=cp(q,(-1.0,.34,-.02),(-.42,.32,0),.255,.265); s=sn(s,el(q,(-.02,.27,.0),(.46,.19,.41)),.22)
    for f in fing: s=sn(s,path(q,f,[.135,.122,.108,.085],.04),.045)
    return sn(s,path(q,TH,[.17,.14,.118,.092],.05),.09)
NAIL=hexc('#b3302f')
def nails(V,q,ends):
    c=N.tile(SK,(len(V),1))
    for e,r in ends: d=ln((q-L(*e))/L(*r)); m=N.clip((1-d)*8,0,1)[:,None]; c=c*(1-m)+NAIL*m
    return c
def handc(V,n): return nails(V,(V-HO)@HB_.T,[(N.array(f[-1])+L(.03,.07,0),(.10,.07,.07)) for f in fing+[TH]])
def fistc(V,n):
    c=N.tile(SK,(len(V),1))
    for f,r in FJ:
        al=f[3]-f[2]; al/=N.linalg.norm(al); o=L(-.12,0,1); o=o-al*(o@al); o/=N.linalg.norm(o); q=V-(f[3]+al*.02+o*r*.75); u=q@al; w=q-u[:,None]*al; v=w@o; w=ln(w-v[:,None]*o)
        m=N.clip((1-N.sqrt((u/.105)**2+(w/.072)**2+(v/.08)**2))*8,0,1)[:,None]; c=c*(1-m)+NAIL*m
    return c
mesh('fist',fist,tuple(FJ[1][0][0]-L(1.3,1.6,1.0)),tuple(FJ[1][0][0]+L(1.0,1.5,1.2)),.024,fistc)
mesh('hand',hand,(-1.1,-.1,-2.0),(1.75,.8,.55),.026,handc)
# ---------------- pack: positions and normals in 16 bits, colours in 8
out=open('sec.bin','wb'); idx=[]
for n,(V,nr,C,F) in parts.items():
    lo,hi=V.min(0),V.max(0); q=N.round((V-lo)/(hi-lo)*65535).astype('<u2'); q4=N.zeros((len(V),4),'<u2'); q4[:,:3]=q
    a=N.zeros((len(V),4),'i1'); a[:,:3]=N.round(nr*127); c=N.zeros((len(V),4),'u1'); c[:,:3]=N.round(N.clip(C,0,1)**(1/2.2)*255); o=out.tell(); out.write(q4.tobytes()); out.write(a.tobytes()); out.write(c.tobytes()); out.write(F.astype('<u4').tobytes())
    idx.append(dict(n=n,at=o,v=len(V),f=len(F),lo=lo.tolist(),hi=hi.tolist()))
json.dump(dict(parts=idx,elbow=EL,fist=FI,hand=dict(o=HO.tolist(),along=HD.tolist(),side=HT.tolist(),lanes=[.355,.11,-.135,-.38])),open('sec.json','w')); print(out.tell()/1e6,'MB')
