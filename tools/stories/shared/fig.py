# people and things as soft shapes, turned into small meshes with bones
import numpy as np,json,base64,math,sys
from concurrent.futures import ProcessPoolExecutor
V=lambda *a:np.array(a,float)
def cap(P,a,b,r0,r1,sx=1,sz=1):
    k=V(sx,1,sz);p=P/k;a=V(*a)/k;b=V(*b)/k;d=b-a;t=np.clip(((p-a)@d)/(d@d),0,1);return (np.linalg.norm(p-a-t[...,None]*d,axis=-1)-(r0+(r1-r0)*t))*min(k)
def ell(P,c,r):
    r=V(*r);q=(P-V(*c));k=np.linalg.norm(q/r,axis=-1);l=np.linalg.norm(q/(r*r),axis=-1);return k*(k-1)/np.maximum(l,1e-6)
def bx(P,c,h,r=.01):
    q=np.abs(P-V(*c))-V(*h)+r;return np.linalg.norm(np.maximum(q,0),axis=-1)+np.minimum(q.max(-1),0)-r
def ring(P,c,R,r,ax=1):
    q=P-V(*c);i=[j for j in range(3) if j!=ax];d=np.hypot(q[...,i[0]],q[...,i[1]])-R;return np.hypot(d,q[...,ax])-r
def rot(P,c,ax,a):
    q=P-V(*c);c_,s=math.cos(a),math.sin(a);i,j=[(1,2),(2,0),(0,1)][ax];o=q.copy();o[...,i]=q[...,i]*c_+q[...,j]*s;o[...,j]=-q[...,i]*s+q[...,j]*c_;return o+V(*c)
# a shape is (function, bone, colour, softness, sign)
def nets(shapes,lo,hi,v):
    lo=V(*lo);n=np.ceil((V(*hi)-lo)/v).astype(int)+1;G=np.stack(np.meshgrid(*[lo[i]+np.arange(n[i])*v for i in range(3)],indexing='ij'),-1)
    D=np.full(n,9.);
    for f,b,c,k,s in shapes:
        d=f(G)
        if s>0:h=np.clip(.5+.5*(D-d)/k,0,1);D=D*(1-h)+d*h-k*h*(1-h)
        else:h=np.clip(.5-.5*(D+d)/k,0,1);D=D*(1-h)-d*h+k*h*(1-h)
    S=D<0;C=np.zeros(n-1,int)
    for i in range(8):a,b,c=i&1,i>>1&1,i>>2&1;C+=S[a:n[0]-1+a,b:n[1]-1+b,c:n[2]-1+c]
    act=(C>0)&(C<8);id_=np.full(n-1,-1);id_[act]=np.arange(act.sum());I=np.argwhere(act);acc=np.zeros((len(I),3));cnt=np.zeros(len(I))
    for ax in range(3):
        for u in(0,1):
            for w in(0,1):
                o=[0,0,0];o[(ax+1)%3]=u;o[(ax+2)%3]=w;A=I+o;B=A.copy();B[:,ax]+=1;da=D[tuple(A.T)];db=D[tuple(B.T)];m=(da<0)!=(db<0);t=np.where(m,da/np.where(m,da-db,1),0);p=A.astype(float);p[:,ax]+=t;acc[m]+=p[m];cnt[m]+=1
    P=lo+acc/cnt[:,None]*v;T=[]
    for ax in range(3):
        b,c=(ax+1)%3,(ax+2)%3;sl=[slice(None)]*3;s0=list(sl);s1=list(sl);s0[ax]=slice(0,n[ax]-1);s1[ax]=slice(1,n[ax]);E=np.argwhere(S[tuple(s0)]!=S[tuple(s1)]);E=E[(E[:,b]>0)&(E[:,c]>0)&(E[:,b]<n[b]-1)&(E[:,c]<n[c]-1)]
        q=[]
        for u,w in((1,1),(0,1),(0,0),(1,0)):F=E.copy();F[:,b]-=u;F[:,c]-=w;q.append(id_[tuple(F.T)])
        ins=S[tuple(E.T)];q=np.stack(q,1);q[~ins]=q[~ins][:,::-1];T+=[q[:,[0,1,2]],q[:,[0,2,3]]]
    T=np.concatenate(T);T=T[(T>=0).all(1)]
    # one step of smoothing, then bones and colour from the nearest shapes
    dd=np.stack([f(P)+(9 if s<0 else 0) for f,b,c,k,s in shapes],1);near=dd.argmin(1);col=np.array([c for _,_,c,_,_ in shapes])[near];bones=sorted({b for _,b,_,_,_ in shapes});bd=np.stack([dd[:,[i for i,q in enumerate(shapes) if q[1]==b]].min(1) for b in bones],1)
    o=np.argsort(bd,1);b0=np.array(bones)[o[:,0]];b1=np.array(bones)[o[:,1]] if len(bones)>1 else b0;d0=np.take_along_axis(bd,o[:,:1],1)[:,0];d1=np.take_along_axis(bd,o[:,1:2],1)[:,0] if len(bones)>1 else d0+9;w=np.clip(.5+(d1-d0)/.08,0,1)
    return P,T,col,b0,b1,w
def normals(P,T):
    n=np.zeros_like(P);c=np.cross(P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]])
    for i in range(3):np.add.at(n,T[:,i],c)
    return n/np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]
def ao(P,N,shapes):
    s=0
    for h in(.03,.08):
        q=P+N*h;D=np.min([f(q) for f,_,_,_,g in shapes if g>0],0);s+=np.clip(D/h,0,1)
    return .25+.75*s/2
def pack(parts):
    P=[];T=[];C=[];B=[];W=[];A=[];N=[];o=0
    for p,t,c,b0,b1,w,sh in parts:n=normals(p,t);P.append(p);T.append(t+o);C.append(c);B.append(np.stack([b0,b1],1));W.append(w);N.append(n);A.append(ao(p,n,sh));o+=len(p)
    P=np.concatenate(P);T=np.concatenate(T);assert len(P)<65536;e=lambda a,t:base64.b64encode(np.asarray(a).astype(t).tobytes()).decode()
    m=np.concatenate([np.concatenate(B),np.round(np.concatenate(W)*255)[:,None],np.round(np.clip(np.concatenate(C)*np.concatenate(A),0,1)*255)[:,None]],1);sc=max(1,abs(P).max()/30)
    return dict(n=len(P),t=len(T),s=sc/1000,p=e(np.round(P*1000/sc),'<i2'),N=e(np.round(np.concatenate(N)*127),'i1'),m=e(m,'u1'),i=e(T,'<u2'))
SK=.62
def person(sex='m',coat=.12,leg=.2,vest=.5,hair=.08,hairs='short',fat=0,broad=0,hs=1,hat=None,robe=0,apron=0,shawl=0,cap_=0,brow=0,nose=1,wig=0,frill=0,old=0,skin=SK,jaw=0,cape=0,sleeve=None,belt=0,puff=0,beard=0,crown=0,tunic=0,shoe=.05):
    S=[];s=lambda f,b,c,k=.03,g=1:S.append((f,b,c,k,g));sl=coat if sleeve is None else sleeve;w_=sex=='w';br=(.86 if w_ else 1)+broad*.18;lip=.88 if w_ else .74
    for q in(1,-1):
        sx=q*.175*br;s(lambda P,sx=sx,q=q:cap(P,(sx,1.40-.012*w_,-.01),(q*.235*br,1.13,-.02),.058+.01*fat+.012*broad-.014*w_,.046-.01*w_),3 if q>0 else 5,sl,.016);s(lambda P,q=q:cap(P,(q*.235*br,1.13,-.02),(q*.26*br,.90,.02),.046-.012*w_,.036-.008*w_),4 if q>0 else 6,sl if sex=='m' or not puff else skin,.02)
        if puff:s(lambda P,q=q:ell(P,(q*.165,1.365,-.01),(.058,.062,.062)),3 if q>0 else 5,sl,.02)
        s(lambda P,q=q:cap(P,(q*.262*br,.885,.022),(q*.265*br,.845,.03),.026,.024,.7,1.1),4 if q>0 else 6,skin,.008)
        if sex=='m':
            s(lambda P,q=q:cap(P,(q*.09,.92,-.005),(q*.095,.50,.0),.085+.01*fat,.056),7 if q>0 else 9,leg,.035);s(lambda P,q=q:cap(P,(q*.095,.50,0),(q*.1,.10,-.02),.054,.040),8 if q>0 else 10,leg if not old else .5,.02);s(lambda P,q=q:cap(P,(q*.1,.045,-.03),(q*.112,.035,.13),.042,.032),8 if q>0 else 10,shoe,.02)
            if old:s(lambda P,q=q:bx(P,(q*.108,.07,.09),(.022,.012,.016),.004),8 if q>0 else 10,.8,.004)
    f=fat*.045
    s(lambda P:ell(P,(0,.98,-.01),(.145+f,.13,.115+f)),0,coat,.06);s(lambda P:cap(P,(0,1.06,f*.4),(0,1.32,-.01),.115+f-.012*w_,.13+.02*broad-.022*w_,1.18*br,.86),1,coat,.05);s(lambda P:cap(P,(-.12*br,1.40-.012*w_,-.015),(.12*br,1.40-.012*w_,-.015),.062+.015*broad-.016*w_,.062+.015*broad-.016*w_),1,coat,.05)
    if broad:s(lambda P:ell(P,(0,1.36,-.09),(.17,.11,.08)),1,coat,.06)
    if sex=='m':
        if not tunic:s(lambda P:cap(P,(0,1.04,.045+f*1.1),(0,1.38,.05),.08+f*.5,.055,.9,1),1,vest,.012)
        s(lambda P:cap(P,(0,1.42,.035),(0,1.475,.02),.055,.052),1,.85,.01)
        if frill:s(lambda P:cap(P,(0,1.42,.075),(0,1.27,.105+f),.03,.035),1,.9,.01)
        L=.42 if not robe else .1
        def tail(P,L=L):
            t=np.clip((.98-P[...,1])/(.98-L),0,1);r=.14+f+(.06+.05*robe)*t;q=np.hypot(P[...,0]/1.12,(P[...,2]+.02)*1.05);d=np.abs(q-r)-.021;d=np.maximum(d,np.maximum(P[...,1]-1.0,L-P[...,1]));
            if not robe:d=np.maximum(d,P[...,2]-(.05-.16*t)-.0)
            else:d=np.maximum(d,np.minimum(.03+.05*t-np.abs(P[...,0]),P[...,2]*-1) if robe<2 else -9)
            return d
        for b,y0 in((0,.8),(7,.0),(9,.0)):s((lambda P,b=b:tail(P)+(np.maximum(0,.78-P[...,1])*.7 if b==0 else np.maximum(0,P[...,1]-.8)*.7+np.maximum(0,(-1 if b==7 else 1)*P[...,0])*1.2)),b,coat,.012)
        for q in(1,-1) if not tunic else():s(lambda P,q=q:cap(P,(q*.05,1.44,.06),(q*.075,1.22,.105+f),.022,.03),1,coat*1.25+.02,.01)
    else:
        s(lambda P:ell(P,(0,1.30,.045),(.10+f,.062,.068+f)),1,coat,.03);s(lambda P:cap(P,(0,1.385,.055),(0,1.455,.02),.052,.042,1.45,1),1,skin if not shawl else coat,.012)
        def skirt(P):
            t=np.clip((1.2-P[...,1])/1.18,0,1);r=.112+f+.20*t**.8+.012*np.sin(np.arctan2(P[...,0],P[...,2])*9)*t;q=np.hypot(P[...,0],(P[...,2]+.01+.03*t)*1.08);d=(q-r)*.85;return np.maximum(d,np.maximum(P[...,1]-1.2,.015-P[...,1]))
        for b,lo,hi in((0,.72,9),(7,.42,.86),(9,.42,.86),(8,-1,.52),(10,-1,.52)):
            s((lambda P,b=b,lo=lo,hi=hi:skirt(P)+np.maximum(0,lo-P[...,1])*.6+np.maximum(0,P[...,1]-hi)*.6+(np.maximum(0,(-1 if b in(7,8) else 1)*P[...,0])*.8 if b else 0)),b,coat,.02)
        s(lambda P:ring(P,(0,.05,-.04),.33,.018),0 if 0 else 8,min(.9,coat*1.3+.05),.02);s(lambda P:cap(P,(-.09,1.2,.0),(.09,1.2,.0),.103+f,.103+f,1.05,1),0,coat*1.15+.05 if belt else coat,.02)
        if apron:s(lambda P:np.maximum(skirt(P)-.014,np.maximum(.03-P[...,2],np.abs(P[...,0])-.17)),0,.75,.008);s(lambda P:bx(P,(0,1.28,.12+f),(.075,.09,.012)),1,.75,.01)
        if shawl:s(lambda P:np.maximum(ell(P,(0,1.33,-.01),(.195,.155,.14)),-(P[...,1]-1.18)-0),1,shawl,.03)
    if tunic:
        def kilt(P):
            t=np.clip((1.06-P[...,1])/.44,0,1);a=np.arctan2(P[...,0],P[...,2]);r=.128+f+.075*t+.009*np.cos(a*13)*t;q=np.hypot(P[...,0]/1.10,(P[...,2]+.01)*1.12);return np.maximum((q-r)*.8,np.maximum(P[...,1]-1.06,.62-P[...,1]))
        for b in(0,7,9):s((lambda P,b=b:kilt(P)+(np.maximum(0,.80-P[...,1])*.6 if b==0 else np.maximum(0,P[...,1]-.86)*.6+np.maximum(0,(-1 if b==7 else 1)*P[...,0])*.9)),b,tunic,.012)
        s(lambda P:np.maximum(np.abs(np.hypot(P[...,0]/1.13,(P[...,2]+.005)*1.08)-(.142+f))-.016,np.abs(P[...,1]-1.045)-.030),0,.16,.004);s(lambda P:bx(P,(0,1.045,.138+f),(.034,.036,.016),.006),0,.95,.004)
        s(lambda P:np.maximum(ring(P,(0,1.445,.0),.072,.026),-9),1,.95,.01)
    if cape:s(lambda P:cap(P,(0,1.36,-.07),(0,.75,-.16),.15,.2,1.2,.45),1,coat*.8,.03)
    s(lambda P:cap(P,(0,1.42,-.005),(0,1.55,.005),.05-.011*w_,.047-.011*w_),1,skin,.02)
    AR=[]
    for bs in((3,4),(5,6)):
        A_=[q for q in S if q[1] in bs];sg=1 if bs[0]==3 else -1;xs=sorted((sg*.07,sg*.42));A_=[(f,b,c,min(k,.02),g) for f,b,c,k,g in A_];AR.append(nets(A_,(xs[0],.80,-.13),(xs[1],1.52,.13),.0195)+(A_,))
    S=[q for q in S if q[1] not in(3,4,5,6)]
    body=nets(S,(-.42,-.02,-.44),(.42,1.52,.40),.027)+(S,)
    HD=[]
    for q in(1,-1):
        T_=[];b_=4 if q>0 else 6;X=q*.264*br;hb=1.25 if broad else 1;g=lambda f,k=.006:T_.append((f,b_,skin,k,1))
        g(lambda P:cap(P,(q*.26*br,.90,.02),(X,.862,.027),.027,.022,.8,1.1));g(lambda P:cap(P,(X,.862,.03),(X,.825,.036),.020*hb,.022*hb,.55,1.35),.012)
        for i in range(4):
            z=.036+(.0165*(i-1.5))*hb;l=[.052,.064,.058,.042][i]*hb;g(lambda P,z=z,l=l:cap(P,(X,.815,z),(X-q*.004,.815-l*.55,z+.004),.0085*hb,.0078*hb));g(lambda P,z=z,l=l:cap(P,(X-q*.004,.815-l*.55,z+.004),(X-q*.018,.815-l,z+.006),.0078*hb,.0062*hb))
        g(lambda P:cap(P,(X-q*.006,.85,.052),(X-q*.016,.812,.076*(1 if hb==1 else 1.06)),.0095*hb,.0075*hb),.01)
        xs=sorted((X-q*.055,X+q*.04));HD.append(nets(T_,(xs[0],.72,-.02),(xs[1],.905,.105),.0088)+(T_,))
    H=[];h=lambda f,c,k=.012,g=1:H.append((f,2,c,k,g));o=skin
    h(lambda P:ell(P,(0,1.625,-.005),(.074,.092,.088)),o,.02);h(lambda P:cap(P,(0,1.56,.02),(0,1.528,.052),.052+.008*jaw-.004*w_,.024+.008*jaw-.006*w_,1,1),o,.035);h(lambda P:cap(P,(0,1.47,-.004),(0,1.56,-.008),.047-.011*w_,.047-.009*w_),o,.03)
    for q in(1,-1):
        h(lambda P,q=q:ell(P,(q*.032,1.614,.087),(.02,.013,.02)),o,.016,-1);h(lambda P,q=q:ell(P,(q*.032,1.612,.062),(.017,.0145,.0165)),o,.004);h(lambda P,q=q:ell(P,(q*.043,1.578,.05),(.024,.02,.022)),o*(1 if not old else .92),.02);h(lambda P,q=q:ell(P,(q*.078,1.602,-.002),(.010,.026,.017)),o,.006)
        h(lambda P,q=q,bw=brow:cap(P,(q*.012,1.632,.082),(q*.05,1.637,.064),.007+.005*bw,.006+.005*bw),(.5 if wig or old>1 else hair) if brow else o*.95,.008)
    h(lambda P:cap(P,(0,1.622,.082),(0,1.588,.098+.012*nose-.006*w_),.009-.002*w_,.0125+.004*(nose-1)-.003*w_),o,.012)
    if nose>1.3:h(lambda P:cap(P,(0,1.6,.1),(0,1.578,.112),.013,.012),o,.01)
    h(lambda P:ell(P,(0,1.556,.076),(.022,.008,.013)),o*lip,.006);h(lambda P:ell(P,(0,1.545,.074),(.018,.007,.012)),o*lip,.006)
    c=hair
    if hairs!='bald':h(lambda P:np.maximum(ell(P,(0,1.642,-.018),(.084,.095,.092)),(P[...,2]-.035)-(P[...,1]-1.64)*.9),c,.012)
    if hairs=='wild':
        for i in range(24):
            a=i*2.4;y=1.645+.06*math.sin(i*1.7);r=.072;h(lambda P,a=a,y=y,r=r:cap(P,(r*math.sin(a),y,-.02+r*math.cos(a)*.9-.012),((r+.014)*math.sin(a),y+.012,-.026+(r+.012)*math.cos(a)*.88-.012),.021,.015),c,.012)
        h(lambda P:cap(P,(-.045,1.705,.05),(.045,1.70,.055),.02,.014),c,.012)
    if hairs=='neat':h(lambda P:cap(P,(-.05,1.70,.035),(.05,1.712,.03),.022,.024),c,.015);[h(lambda P,q=q:cap(P,(q*.074,1.62,.02),(q*.068,1.565,.03),.011,.008),c,.008) for q in(1,-1)]
    if w_ and not cap_ or hairs=='bun':
        for q in(1,-1):
            h(lambda P,q=q:cap(P,(q*.012,1.712,.045),(q*.07,1.655,.03),.022,.024),c,.012);h(lambda P,q=q:cap(P,(q*.07,1.655,.03),(q*.066,1.59,-.005),.022,.016),c,.012)
            for i in range(4):h(lambda P,q=q,i=i:ell(P,(q*(.074+.003*(i%2)),1.618-.026*i,.022-.008*i),(.011,.016,.013)),c,.005)
    if hairs=='bun':
        h(lambda P:ell(P,(0,1.715,-.085),(.05,.045,.045)),c,.012);h(lambda P:ring(P,(0,1.70,-.07),.05,.012,2),c*.8+.05,.006)
    if hairs=='high':
        for i,(x,y,z,r) in enumerate([(0,1.735,-.02,.05),(.035,1.75,-.035,.036),(-.035,1.75,-.035,.036),(.018,1.785,-.03,.034),(-.02,1.785,-.028,.034),(0,1.76,-.07,.04)]):h(lambda P,x=x,y=y,z=z,r=r:ell(P,(x,y,z),(r,r*.95,r)),c,.006)
        for i in range(9):
            a=-1.1+i*.275;h(lambda P,a=a:ell(P,(.073*math.sin(a),1.715,-.012+.068*math.cos(a)),(.0085,.0085,.0085)),.95,.002)
    if wig:
        for q in(1,-1):
            for i in range(3):h(lambda P,q=q,i=i:cap(P,(q*.088,1.655-.034*i,-.035),(q*.088,1.655-.034*i,.012),.0165,.0165),.9,.004)
        h(lambda P:cap(P,(0,1.55,-.1),(0,1.42,-.115),.022,.028),.6,.01)
    if cap_:h(lambda P:np.maximum(ell(P,(0,1.655,-.02),(.10,.098,.105)),(P[...,2]-.03)-(P[...,1]-1.64)*1.1),.82,.01);h(lambda P:np.maximum(ring(P,(0,1.665,-.004),.094,.013),-9),.88,.006)
    if beard:
        h(lambda P:ell(P,(0,1.518,.052),(.05,.052*beard,.040)),c,.012);h(lambda P:ell(P,(0,1.5635,.088),(.030,.0075,.012)),c,.004)
        for q in(1,-1):h(lambda P,q=q:cap(P,(q*.066,1.60,.018),(q*.045,1.535,.045),.013,.022),c,.012)
    if crown:
        h(lambda P:np.maximum(np.abs(np.hypot(P[...,0],P[...,2]+.012)-.094)-.009,np.abs(P[...,1]-1.70)-.018),crown,.004)
        for i in range(7):
            a=i*math.pi*2/7;h(lambda P,a=a:cap(P,(.094*math.sin(a),1.705,-.012+.094*math.cos(a)),(.103*math.sin(a),1.775,-.012+.103*math.cos(a)),.020,.008),crown,.004)
            h(lambda P,a=a:ell(P,(.104*math.sin(a),1.785,-.012+.104*math.cos(a)),(.013,.013,.013)),crown,.002)
    if hat=='tri':
        h(lambda P:ell(P,(0,1.715,-.01),(.092,.06,.095)),.05,.01);[h(lambda P,a=a:cap(rot(P,(0,1.71,0),1,a),(-.12,1.715,.105),(.12,1.715,.105),.016,.016,1,1),.06,.02) for a in(0,2.094,4.188)]
    if hat=='wide':h(lambda P:np.maximum(ell(P,(0,1.69,-.01),(.19,.022,.19)),-9),.05,.01);h(lambda P:cap(P,(0,1.70,-.01),(0,1.76,-.01),.085,.075),.05,.012)
    if hat=='cap':h(lambda P:ell(P,(0,1.712,-.01),(.105,.04,.105)),.2,.01);h(lambda P:ell(P,(0,1.688,.07),(.07,.010,.06)),.04,.006)
    if hat=='top':h(lambda P:ell(P,(0,1.69,-.01),(.13,.014,.14)),.04,.008);h(lambda P:cap(P,(0,1.72,-.01),(0,1.82,-.012),.08,.085),.04,.01)
    if hs!=1:H=[((lambda P,f=f:f((P-V(0,1.5,0))/hs+V(0,1.5,0))*hs),b,c,k*hs,g) for f,b,c,k,g in H]
    r=.135*max(1,hs)+(.08 if hat=='wide' else 0);head=nets(H,(-r,1.47,-r-.02),(r,1.5+.27*hs+(.12 if hat=='top' else .09 if crown else .02),r+.01),.0108*max(1,hs*.9))
    p,t,cc,b0,b1,w=head;b0[:]=2;b1[:]=1;w=np.clip((p[:,1]-1.47)/.05,0,1);return pack([body,(p,t,cc,b0,b1,w,H)]+AR+HD)
def thing(S,lo,hi,v):
    S=[(f,0,c,k,g) for f,c,k,g in S];return pack([nets(S,lo,hi,v)+(S,)])
def lathe(pr):
    pr=np.array(pr,float)
    def f(P):
        r=np.hypot(P[...,0],P[...,2]);R=np.interp(P[...,1],pr[:,1],pr[:,0]);return np.maximum((r-R)*.8,np.maximum(pr[0,1]-P[...,1],P[...,1]-pr[-1,1]))
    return f
PEOPLE={}
def tree(P):
    d=np.full(P.shape[:-1],9.)
    for i in range(11):
        a=i*2.4;r=.75 if i else 0;c=(r*math.sin(a),2.9+.6*math.sin(i*1.9),r*math.cos(a));d=np.minimum(d,np.linalg.norm(P-V(*c),axis=-1)-(.62+.12*math.sin(i*5)))
    return d+.05*np.sin(P[...,0]*11)*np.sin(P[...,1]*12)*np.sin(P[...,2]*11.)
THINGS=dict(
 lamp=([(lathe([[.075,0],[.07,.03],[.03,.05],[.02,.08],[.036,.13],[.03,.2],[.02,.24]]),.35,.004,1),(lathe([[.15,.31],[.13,.36],[.10,.42],[.085,.47]]),.95,.004,1)],(-.17,-.01,-.17),(.17,.49,.17),.012),
 inkpot=([(lathe([[.03,0],[.035,.03],[.018,.045],[.02,.055]]),.12,.004,1),(lambda P:cap(P,(0,.05,0),(.05,.2,.03),.004,.011),.85,.004,1)],(-.05,-.01,-.05),(.08,.23,.07),.007),
 coat=([(lambda P:cap(P,(0,0,.10),(0,-.12,.10),.08,.17,1.4,.75),.07,.04,1),(lambda P:cap(P,(0,-.1,.10),(0,-1.1,.11),.16,.22,1.2,.7),.06,.05,1),(lambda P:ell(P,(0,.15,.10),(.1,.07,.1)),.05,.02,1),(lambda P:ell(P,(0,.11,.10),(.19,.02,.17)),.05,.01,1)]+[((lambda P,q=q:cap(P,(q*.2,-.08,.1),(q*.27,-.75,.12),.06,.05)),.07,.03,1) for q in(1,-1)],(-.36,-1.38,-.12),(.36,.25,.34),.022),
 flowers=([(lathe([[.05,0],[.07,.07],[.035,.15],[.045,.18]]),.6,.004,1)]+[((lambda P,a=i*2.4,i=i:ell(P,(.08*math.sin(a)*(1+.1*i%2),.27+.05*math.sin(i*1.3),.08*math.cos(a)),(.038,.034,.038))),.85 if i%2 else .55,.008,1) for i in range(9)]+[(lambda P:ell(P,(0,.22,0),(.09,.06,.09)),.2,.02,1)],(-.16,-.01,-.16),(.16,.38,.16),.012),
 horse=([(lambda P:cap(P,(0,.42,-.14),(0,.44,.14),.09,.085),.5,.03,1),(lambda P:cap(P,(0,.47,.15),(0,.66,.26),.06,.045),.5,.03,1),(lambda P:cap(P,(0,.67,.26),(0,.61,.38),.045,.03),.5,.02,1)]+[((lambda P,a=a,b=b:cap(P,(a*.06,.4,b*.13),(a*.09,.1,b*.2),.032,.024)),.5,.02,1) for a in(1,-1) for b in(1,-1)]+[((lambda P,a=a:cap(P,(a*.1,.09,-.34),(a*.1,.03,0),.02,.02)),.2,.01,1) for a in(1,-1)]+[((lambda P,a=a:cap(P,(a*.1,.03,0),(a*.1,.09,.34),.02,.02)),.2,.01,1) for a in(1,-1)],(-.17,-.01,-.38),(.17,.76,.45),.017),
 flask=([(lathe([[.03,0],[.075,.03],[.08,.07],[.05,.12],[.018,.15],[.016,.24],[.024,.26]]),.55,.004,1)],(-.1,-.01,-.1),(.1,.28,.1),.01),
 retort=([(lambda P:ell(P,(0,.13,0),(.08,.08,.08)),.6,.02,1),(lambda P:cap(P,(0,.2,.02),(0,.13,.26),.022,.010),.6,.03,1),(lathe([[.05,0],[.05,.05],[.035,.06]]),.15,.01,1)],(-.1,-.01,-.1),(.1,.24,.29),.011),
 pan=([(lambda P:np.maximum(ell(P,(0,-.24,.03),(.1,.1,.05)),-(ell(P,(0,-.24,.07),(.09,.09,.05)))),.6,.004,1),(lambda P:cap(P,(0,0,.02),(0,-.15,.02),.008,.010),.3,.01,1)],(-.12,-.36,-.03),(.12,.02,.1),.011),
 jug=([(lathe([[.05,0],[.085,.06],[.08,.12],[.045,.18],[.055,.22]]),.7,.004,1),(lambda P:ring(P,(.085,.12,0),.05,.011,2),.7,.006,1)],(-.11,-.01,-.11),(.16,.24,.11),.012),
 cup=([(lathe([[.03,0],[.042,.03],[.045,.075]]),.85,.004,1),(lambda P:ring(P,(.05,.04,0),.02,.006,2),.85,.004,1)],(-.06,-.01,-.06),(.09,.09,.06),.008),
 pot=([(lathe([[.085,0],[.1,.04],[.075,.14],[.055,.2],[.06,.215],[.02,.25]]),.42,.004,1),(lambda P:cap(P,(0,.12,.08),(0,.2,.17),.022,.013),.42,.01,1),(lambda P:cap(P,(-.09,.13,0),(-.24,.16,0),.012,.014),.12,.006,1)],(-.27,-.01,-.12),(.12,.28,.2),.012),
 bush=([(lambda P:ell(P,(0,.35,0),(.5,.42,.48))+.05*np.sin(P[...,0]*17)*np.sin(P[...,1]*16)*np.sin(P[...,2]*18),.17,.05,1),(lambda P:ell(P,(.25,.5,.15),(.3,.3,.3))+.04*np.sin(P[...,0]*17)*np.sin(P[...,1]*16)*np.sin(P[...,2]*18),.2,.05,1)],(-.6,-.02,-.6),(.62,.9,.6),.055),
 tree=([(tree,.17,.05,1),(lambda P:cap(P,(0,-.1,0),(.05,2.5,0),.17,.11),.12,.1,1)],(-1.6,0,-1.6),(1.6,4.3,1.6),.13),
 chand=([(lambda P:ring(P,(0,.12,0),.52,.022),.7,.02,1),(lambda P:cap(P,(0,.05,0),(0,1.5,0),.025,.012),.6,.02,1),(lambda P:ell(P,(0,.1,0),(.09,.11,.09)),.8,.03,1)]+[((lambda P,a=a:cap(P,(0,.35,0),(.52*math.sin(a),.12,.52*math.cos(a)),.012,.012)),.6,.02,1) for a in[k*math.pi/4 for k in range(8)]]+[((lambda P,a=a:cap(P,(.52*math.sin(a),.12,.52*math.cos(a)),(.52*math.sin(a),.2,.52*math.cos(a)),.014,.014)),.9,.004,1) for a in[k*math.pi/4 for k in range(8)]],(-.58,-.05,-.58),(.58,1.5,.58),.026),
 hang=([(lathe([[.03,-.12],[.09,-.08],[.10,-.02],[.03,.04],[.012,.05],[.012,1.0]]),.4,.004,1)],(-.13,-.14,-.13),(.13,1.0,.13),.018),
 specs=([((lambda P,q=q:ring(P,(q*.034,.03,0),.026,.0045,2)),.6,.002,1) for q in(1,-1)]+[(lambda P:cap(P,(-.01,.036,0),(.01,.036,0),.004,.004),.6,.002,1)]+[((lambda P,q=q:cap(P,(q*.06,.034,0),(q*.058,.02,-.10),.0035,.0035)),.6,.002,1) for q in(1,-1)],(-.07,-.005,-.11),(.07,.065,.012),.0052),
 glass=([(lambda P:cap(P,(0,0,-.09),(0,0,.0),.018,.018),.55,.002,1),(lambda P:cap(P,(0,0,.0),(0,0,.08),.023,.023),.4,.002,1),(lambda P:ring(P,(0,0,.095),.022,.006,2),.8,.003,1),(lambda P:ring(P,(0,0,-.1),.018,.005,2),.8,.003,1)],(-.04,-.04,-.125),(.04,.04,.115),.006),
 book=([(lambda P:bx(P,(0,.018,0),(.085,.018,.12),.004),.25,.002,1),(lambda P:bx(P,(.005,.018,0),(.082,.012,.123),.002),.8,.001,1)],(-.1,-.005,-.135),(.1,.045,.135),.0085),
 sheet=([(lambda P:bx(P,(0,0,0),(.10,.004,.145),.003)+.0*P[...,0],.85,.002,1)],(-.115,-.012,-.16),(.115,.012,.16),.0075),
 rapier=([(lambda P:cap(P,(0,0,0),(0,0,.9),.008,.004),.7,.002,1),(lambda P:cap(P,(0,0,-.12),(0,0,0),.012,.012),.15,.002,1),(lambda P:ring(P,(0,0,.01),.035,.008,2),.6,.004,1)],(-.05,-.05,-.14),(.05,.05,.92),.0095),
 pipe=([(lambda P:cap(P,(0,0,0),(0,-.03,.3),.007,.007),.2,.004,1),(lambda P:cap(P,(0,-.045,.31),(0,.01,.315),.018,.021),.6,.004,1)],(-.03,-.075,-.015),(.03,.04,.35),.0065),
 cane=([(lambda P:cap(P,(0,0,0),(0,.95,0),.012,.013),.1,.004,1),(lambda P:ell(P,(0,.96,0),(.025,.02,.025)),.7,.004,1)],(-.03,-.02,-.03),(.03,1,.03),.012),
 candle=([(lathe([[.05,0],[.045,.015],[.012,.02],[.012,.06],[.02,.065]]),.5,.002,1),(lathe([[.013,.06],[.013,.2]]),.9,.002,1)],(-.06,-.01,-.06),(.06,.21,.06),.0075),
 bell=([(lathe([[.05,0],[.045,.03],[.012,.05],[.008,.09]]),.55,.004,1)],(-.06,-.01,-.06),(.06,.1,.06),.009),
 trunkm=([(lambda P:bx(P,(0,.22,0),(.4,.22,.25),.02),.17,.01,1)],(-.43,-.01,-.28),(.43,.46,.28),.03),
 pstick=([(lathe([[.035,0],[.05,.02],[.05,.09],[.04,.1]]),.5,.002,1)],(-.06,-.01,-.06),(.06,.12,.06),.01))
KEEP='tree bush candle'.split()
def job(n):
    return n,(person(**PEOPLE[n]) if n in PEOPLE else thing(*THINGS[n]))
