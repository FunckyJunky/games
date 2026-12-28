import pickle,json,collections,sys,numpy as np
from run import *
K=pickle.load(open('spots.pkl','rb')); J=json.load(open('tri.json')); DOOR={i for i,q in enumerate(J) if q[0].startswith('luik') and q[3]==2 or q[0]=='decks'}
SK={'lamp','bulb'}
res={}; X=[]; ref=[]
for a,k in enumerate(K):
    for q in k['out']: X.append(q); ref.append((a,tuple(q['c']),q['w']))
print(len(X)); H=hits(X); W=np.zeros(len(X)); why=collections.defaultdict(list)
BIG={'head':3,'chest':3,'shoulders':2,'torso':3,'belly':3,'thighL':2,'thighR':2,'shinL':1.5,'shinR':1.5,'uparmL':1.5,'uparmR':1.5,'forearmL':1.2,'forearmR':1.2,'handL':.5,'handR':.5,'footL':1,'footR':1}
best={}
for i,l,m,d,p,c in H:
    if c in DOOR or J[c][1] in SK: continue
    lim={'handL':.4,'handR':.4,'footL':.5,'footR':.5}.get(l,.85); 
    if d>=lim: continue
    w=BIG[l]*(1-d/lim); k=(i,l)
    if w>best.get(k,(0,))[0]: best[k]=(w,m,d)
for (i,l),(w,m,d) in best.items(): W[i]+=w; why[i].append((round(w,1),l,m.split('/')[-1]))
for i,q in enumerate(X): W[i]+=max(0,q['miss']-.06)*8+2.5*max(0,.6-np.hypot(q['c'][0]-204.55,q['c'][2]))/.6*(abs(q['c'][1]-2.85)<.3)
C=collections.defaultdict(list); 
for i,(a,c,w) in enumerate(ref): C[(a,c)].append(i)
out={}; tot0=tot1=0; rows=[]
for a,k in enumerate(K):
    S=[(np.mean([W[i] for i in I])+c[3]*.25,c,I) for (b,c),I in C.items() if b==a]
    base=[s for s in S if s[1][3]==0]; b0=base[0][0] if base else 9; s=min(S,key=lambda q:q[0]); w0=s[0]-s[1][3]*.25; tot0+=b0; tot1+=w0
    out[k['id']]=(s[1],b0,w0); y=max(s[2],key=lambda i:W[i]); rows.append((w0,b0,k['id'],X[y]['w'],sorted(why[y],reverse=True)[:4],round(X[y]['miss'],2),[round(v,2) for v in s[1]],[round(v,2) for v in k['T']]))
print('before %.1f after %.1f'%(tot0,tot1)); pickle.dump(out,open('best.pkl','wb'))
for r in sorted(rows,key=lambda r:-r[0])[:int(sys.argv[1])]: print('%.2f (%.2f)'%r[:2],*r[2:])

import re
P='/home/claude/games/public/hindenburg/js/stand.js'; old=json.loads(re.search(r'STAND = (\{.*\})',open(P).read()).group(1)); new=dict(old)
for i,(c,b0,w0) in out.items():
    if w0<b0-.02 or i in old: new[i]=[round(v,3) for v in c[:3]]
print(len(old),len(new)); open(P,'w').write('// Where one stands at each place of work so that no limb, hand or foot goes through anything. Found by tools/hindenburg/clip (spots.py, spcost.py), which tries every pose used there against every triangle of the ship.\nexport const STAND = '+json.dumps(new,separators=(',',':'))+';\n')
