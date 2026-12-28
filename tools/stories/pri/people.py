import sys;sys.path.insert(0,'/home/claude/st/shared')
import fig;from fig import *
P_=fig.PEOPLE
P_.update(prince=dict(coat=.36,leg=.74,vest=.36,hair=.34,hairs='neat',skin=.88,cape=1,crown=.98,nose=.9,tunic=.38,shoe=.45),
 council=dict(coat=.09,leg=.2,vest=.7,hair=.55,hairs='short',fat=1.2,hat='top',nose=1.3,old=1,jaw=1),mother=dict(sex='w',coat=.3,hair=.16,hairs='bun',shawl=.5),boy=dict(coat=.3,leg=.16,vest=.5,hair=.14,hairs='short',hs=1.42),
 sad=dict(coat=.2,leg=.13,vest=.24,hair=.3,hairs='short',hat='wide',old=1,brow=1),child=dict(sex='w',coat=.17,hair=.3,hairs='bun',hs=1.42,apron=1,cap_=1),master=dict(coat=.05,leg=.08,vest=.12,hair=.6,hairs='wild',old=1,nose=1.5,brow=1.5,robe=1))
def reed(P,seed=0,n=7,h=1.7,sp=.28):
    d=np.full(P.shape[:-1],9.)
    for i in range(n):
        a=i*2.4+seed;r=sp*math.sqrt((i+.3)/n);x,z=r*math.sin(a),r*math.cos(a);H=h*(.72+.28*math.sin(i*1.7+seed)**2);l=.12*math.sin(i*2.1+seed)
        d=np.minimum(d,cap(P,(x,-.3,z),(x+l,H,z+l*.6),.019,.015));d=np.minimum(d,cap(P,(x+l*.86,H*.86,z+l*.5),(x+l,H*1.02,z+l*.6),.026,.022) if i%2 else 9)
        d=np.minimum(d,cap(P,(x,.2,z),(x+.32*math.sin(a+1),H*.75,z+.32*math.cos(a+1)),.016,.004))
    return d
def lady(P):
    d=cap(P,(0,-.3,0),(.02,1.2,0),.017,.013);d=np.minimum(d,cap(P,(.02,1.2,0),(.06,1.95,.02),.015,.013))
    d=np.minimum(d,cap(P,(.052,1.72,.016),(.075,2.02,.024),.030,.022))
    for a,y,l in((.6,.35,.75),(3.6,.55,.8),(2.2,.8,.62),(5.2,1.0,.5)):d=np.minimum(d,np.minimum(cap(P,(.01,y,0),(.16*math.sin(a),y+l*.62,.16*math.cos(a)),.014,.017),cap(P,(.16*math.sin(a),y+l*.62,.16*math.cos(a)),(.36*math.sin(a),y+l*.72,.36*math.cos(a)),.017,.003)))
    return d
# the swallow, one metre long here, drawn small; the beak looks to +z
fig.THINGS.update(
 swb=([(lambda P:cap(P,(0,0,-.12),(0,.03,.16),.085,.10),.07,.05,1),(lambda P:cap(P,(0,-.035,-.1),(0,-.02,.18),.072,.08),.85,.02,1),(lambda P:ell(P,(0,.06,.27),(.082,.080,.092)),.06,.03,1),(lambda P:ell(P,(0,.02,.325),(.052,.040,.045)),.42,.012,1),(lambda P:cap(P,(0,.045,.34),(0,.032,.415),.020,.003),.04,.006,1)]+[((lambda P,q=q:cap(P,(q*.02,.0,-.15),(q*.13,.015,-.62),.034,.004,1,1)),.05,.03,1) for q in(1,-1)]+[((lambda P,q=q:ell(P,(q*.066,.078,.315),(.014,.016,.014))),.9,.002,1) for q in(1,-1)]+[((lambda P,q=q:ell(P,(q*.072,.078,.32),(.011,.012,.011))),.01,.001,1) for q in(1,-1)],(-.2,-.14,-.68),(.2,.17,.45),.0145),
 swl=([(lambda P:np.maximum(np.maximum(cap(P,(.04,.03,.07),(.38,.05,.12),.06,.045,1,1),-9),np.abs(P[...,1]-.035)-.016),.06,.02,1),(lambda P:np.maximum(cap(P,(.36,.05,.10),(.95,.03,-.28),.075,.012),np.abs(P[...,1]-.04)-.011),.045,.03,1),(lambda P:np.maximum(cap(P,(.10,.03,-.02),(.42,.04,-.06),.09,.09),np.abs(P[...,1]-.035)-.011),.09,.03,1)],(-.05,-.05,-.36),(1.0,.12,.24),.017),
 swf=([(lambda P:cap(P,(.085,.03,.12),(.05,.0,-.42),.055,.010,.6,1),.05,.02,1)],(-.02,-.09,-.46),(.17,.12,.22),.015),
 moth=([(lambda P:ell(P,(0,0,0),(.05,.05,.16)),.6,.02,1)]+[((lambda P,q=q:ell(P,(q*.16,.05,.03),(.15,.012,.12))),.9,.01,1) for q in(1,-1)],(-.34,-.08,-.2),(.34,.1,.2),.022),
 sword=([(lambda P:cap(P,(0,0,0),(0,.86,0),.010,.021),.75,.002,1),(lambda P:cap(P,(-.13,.88,0),(.13,.88,0),.018,.018),.8,.006,1),(lambda P:cap(P,(0,.88,0),(0,1.04,0),.017,.017),.6,.004,1),(lambda P:ell(P,(0,1.075,0),(.036,.036,.036)),.9,.004,1)],(-.16,-.01,-.05),(.16,1.13,.05),.013),
 reeds=([(lambda P:reed(P,0),.4,.02,1)],(-.65,-.02,-.65),(.65,1.95,.65),.024),reeds2=([(lambda P:reed(P,2.1,9,1.35,.34),.34,.02,1)],(-.7,-.02,-.7),(.7,1.6,.7),.025),
 lady=([(lady,.8,.02,1)],(-.42,-.02,-.42),(.42,2.08,.42),.0165),lily=([(lambda P:np.maximum(ell(P,(0,0,0),(.2,.018,.2)),-9),.4,.004,1)],(-.22,-.03,-.22),(.22,.03,.22),.02))
N=['prince','council','mother','boy','sad','child','master','swb','swl','swf','moth','sword','reeds','reeds2','lady','lily','tree','bush']
if __name__=='__main__':
    with ProcessPoolExecutor(2) as ex:R=dict(ex.map(job,N))
    json.dump(R,open('/home/claude/st/pri/out/figs.json','w'),separators=(',',':'));print({k:(v['n'],v['t']) for k,v in R.items()})
