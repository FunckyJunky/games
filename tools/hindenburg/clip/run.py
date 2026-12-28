import json,sys,subprocess,numpy as np,collections
B=dict(hips=0,spine=1,chest=2,neck=3,head=4,aL=7,fL=8,hL=9,gL=10,aR=11,fR=12,hR=13,gR=14,tL=15,kL=16,nL=17,tR=18,kR=19,nR=20)
LIMB=[]
for s in 'LR':
    LIMB+=[('shin'+s,'k'+s,'n'+s,.045),('thigh'+s,'t'+s,'k'+s,.055),('uparm'+s,'a'+s,'f'+s,.038),('forearm'+s,'f'+s,'h'+s,.030)]
LIMB+=[('belly','hips','spine',.10),('torso','spine','chest',.11),('chest','chest','neck',.10)]
NAMES=[l[0] for l in LIMB]+['shoulders','head','handL','handR','footL','footR']
def caps(x):
    b=np.array(x['b'],float).reshape(21,3); h=x['h']; o=[]
    for n,a,c,r in LIMB: o.append((b[B[a]],b[B[c]],r*h))
    o.append((b[B['aL']],b[B['aR']],.045*h))
    up=b[B['head']]-b[B['neck']]; up/=np.linalg.norm(up)+1e-9
    o.append((b[4]+up*.04*h,b[4]+up*.13*h,.075*h))
    for k,s in enumerate('LR'):
        w=b[B['h'+s]]; d=np.array(x['hn'][k])/h; o.append((w,w+d*.15*h,.014*h))
    for k,s in enumerate('LR'):
        w=b[B['n'+s]]; f=np.array(x['ft'][k])/h; d=np.array(x['fd'][k])/h; o.append((w+d*.05*h-f*.03*h,w+d*.053*h+f*.12*h,.022*h))
    return o
def load(files):
    X=[]
    for f in files:
        for l in open(f):
            x=json.loads(l)
            if abs(x['b'][0])<1 and abs(x['b'][2])<1: continue
            X.append(x)
    return X
def hits(X,tag='t'):
    J=json.load(open('tri.json')); M=[]
    for i,q in enumerate(J):
        skip=q[1] in ('cell','hull','glow') or q[4] and 0
        M+= [-1 if skip else i]*int(q[2])
    np.array(M,np.int32).tofile('mesh.bin'); A=[]
    for i,x in enumerate(X):
        for k,(p,q,r) in enumerate(caps(x)): A.append([i,k,*p,*q,r])
    np.array(A,np.float32).tofile(tag+'.bin'); o=subprocess.run(['./hit',tag+'.bin','tri.bin','mesh.bin'],capture_output=True,text=True).stdout
    return [(int(a),NAMES[int(b)],J[int(c)][0]+'/'+J[int(c)][1],float(d),(float(e),float(f),float(g)),int(c)) for a,b,c,d,e,f,g in (l.split() for l in o.splitlines())]
if __name__=='__main__':
    X=load(sys.argv[1:]); print(len(X)); H=hits(X); C=collections.defaultdict(list)
    for i,l,m,d,p,_ in H:
        if d>.45: continue
        x=X[i]; C[(l.rstrip('LR'),m,x['w'],x['k'] or x['op'],x['sp'] if x['op']!='go' else '')].append((d,x['i'],x['t'],p))
    N=len(set((X[i]["t"],X[i]["i"]) for i,*_ in H)); print("bodies",len(X))
    import signal; signal.signal(signal.SIGPIPE,signal.SIG_DFL)
    for k,v in sorted(C.items(),key=lambda q:-len(q[1])): print(len(v),*k,min(v)[:4])
