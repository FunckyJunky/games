import sys,json,re,difflib,os; from asr import *; from split import norm,J
def energy(x):
    h=80; n=len(x)//h; e=20*np.log10(np.sqrt((x[:n*h].reshape(n,h)**2).mean(1))+1e-6); e=np.convolve(e,np.ones(3)/3,'same'); return e-np.percentile(e,95)   # 5 ms steps
def one(who,k,gen,R,W):
    j=J[who,k]; x=load(f'raw/{gen}.mp3'); D=len(x)/16000; e=energy(x)
    # pieces of at most 25 s, cut in silences
    G=[(a+b)/2 for a,b in gaps(x,mn=.3)]; P=[0]
    while D-P[-1]>W:
        c=[g for g in G if P[-1]+4<g<P[-1]+W]; P.append(c[-1] if c else P[-1]+W)
    P.append(D); S='';T=[]
    for a,b in zip(P,P[1:]):
        q=hear(R,np.concatenate([np.zeros(1600,np.float32),x[int(a*16000):int(b*16000)],np.zeros(4800,np.float32)])); txt='';tm=[]
        for t,u in zip(q.tokens,q.timestamps):
            for c in t: txt+=c; tm.append(a+u-.1)
        for A1,B1 in (('yeah','ja  '),('Yeah','ja  '),('Good morning','Guten Morgen'),('good morning','guten morgen'),('Ya,','ja,'),('ya,','ja,')): txt=txt.replace(A1,B1)
        i=0
        for m in re.finditer(r'\d+|[^\d]+',txt):
            w=norm(m[0]); n0=len(m[0])
            for z,c in enumerate(w): S+=c; T.append(tm[m.start()+min(n0-1,z*n0//max(1,len(w)))] if m[0][0].isdigit() else None)
            if not m[0][0].isdigit():
                ix=[p for p in range(m.start(),m.end()) for c in norm(txt[p])]; 
                for z in range(len(w)): T[len(T)-len(w)+z]=tm[ix[z]] if z<len(ix) else tm[m.end()-1]
    L=[norm(l['t']) for l in j['lines']]; A=''.join(L); own=np.repeat(np.arange(len(L)),[len(l) for l in L]); n,m=len(A),len(S)
    a=np.frombuffer(A.encode('ascii','replace'),np.uint8); s=np.frombuffer(S.encode('ascii','replace'),np.uint8)
    F=np.zeros((n+1,m+1),np.int32); F[0]=-np.arange(m+1); F[:,0]=-np.arange(n+1); r=np.arange(m+1)
    for i in range(1,n+1):
        v=np.full(m+1,-10**6); v[1:]=np.maximum(F[i-1,:-1]+np.where(s==a[i-1],2,-1),F[i-1,1:]-1); v[0]=-i; F[i]=np.maximum.accumulate(v+r)-r
    M={};i,q=n,m
    while i and q:
        if F[i,q]==F[i-1,q-1]+(2 if a[i-1]==s[q-1] else -1):
            if a[i-1]==s[q-1]: M[i-1]=q-1
            i-=1;q-=1
        elif F[i,q]==F[i-1,q]-1: i-=1
        else: q-=1
    first={};last={}
    for c,z in sorted(M.items()):
        o=own[c]; first.setdefault(o,z); last[o]=z
    O=[];prev=None; cuts=[0.]; quiet=[9.]
    N=len(L)
    for i in range(N-1):
        z1=last.get(i); z0=first.get(i+1)
        if z1 is None or z0 is None: cuts.append(None); quiet.append(0); continue
        t1=T[z1]; t0=max(T[z0],t1+.05); u,v=int(max(0,t1-.05)*200),int((t0+.27)*200)
        w=e[u:v]<-28; best=(0,(u+v)//2,(u+v)//2); st=None
        for p in range(len(w)+1):
            if p<len(w) and w[p]: st=p if st is None else st
            elif st is not None:
                if p-st>best[0]: best=(p-st,u+st,u+p)
                st=None
        cuts.append((best[1]/200,best[2]/200)); quiet.append(best[0]/200)
    for i in range(N):
        ca=cuts[i] if i else (0,0); cb=cuts[i+1] if i+1<N else (D,D)
        if ca is None or cb is None: O.append(dict(id=j['lines'][i]['id'],t=j['lines'][i]['t'],who=who,gen=gen,r=0,h='',a=0,b=0,q=0)); continue
        A0,B0=ca[1],cb[0]; h=''.join(S[z] for z in range(m) if A0-.12<=T[z]<=B0+.03)
        O.append(dict(id=j['lines'][i]['id'],t=j['lines'][i]['t'],who=who,gen=gen,h=h,r=round(difflib.SequenceMatcher(None,h,L[i],autojunk=False).ratio(),3),a=round(A0,3),b=round(B0,3),q=round(min(quiet[i],quiet[i+1] if i+1<N else 9),3)))
    return O
def do(who,k,gen,R):
    V=None
    for W in (25,14,19):
        O=one(who,k,gen,R,W); sc=lambda o:o['r']-(.5 if o['q']<.12 else 0)
        V=O if V is None else [p if sc(p)>=sc(o) else o for p,o in zip(V,O)]
        if all(sc(o)>=.8 for o in V): break
    O=V
    N=len(O); D=0; json.dump(O,open(f'cut/{who}{k}.json','w'),ensure_ascii=False,indent=0); bad=[o for o in O if o['r']<.8 or o['q']<.12]
    print(f"{who}{k}: {D:.0f}s, {N} lines, mean {np.mean([o['r'] for o in O]):.3f}, shortest pause {min(o['q'] for o in O)}, low {len(bad)}",flush=True)
    for o in bad: print('   ',o['r'],o['q'],o['t'][:90],'|',o['h'][:90],round(o['b']-o['a'],1))
if __name__=='__main__':
    R=None
    for l in open('gens.txt').readlines():
        w,k,g=l.split()
        if not os.path.exists(f'cut/{w}{k}.json') and os.path.exists(f'raw/{g}.mp3'): R=R or rec(); do(w,int(k),g,R)
