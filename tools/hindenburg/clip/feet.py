import json,numpy as np,collections,sys
from run import B
X=[json.loads(l) for l in open('fine.jsonl')]; G=collections.defaultdict(list)
for x in X: G[x['i']].append(x)
C=collections.Counter(); W=collections.Counter(); n=0
for i,L in G.items():
    for q,x in zip(L,L[1:]):
        if x['k'] or q['k'] or x['w']!='walk' or q['w']!='walk': continue
        b,b0=[np.array(e['b']).reshape(21,3) for e in(x,q)]; S=lambda e,b,k,z:b[17+3*k]+np.array(e['fd'][k])*.085+np.array(e['ft'][k])*z; dv=np.hypot(x['p'][0]-q['p'][0],x['p'][2]-q['p'][2])/.1; f=[]
        
        for k in(0,1): f.append(min(np.hypot(*(S(x,b,k,z)-S(q,b0,k,z))[[0,2]])/.1 for z in(-.055,.1)))
        n+=1; m=min(f); C['ok' if m<.12 else 'some' if m<.4 else 'bad']+=1
        if m>=.4: W[i]+=1
        if m>=.4 and C['bad']<int(sys.argv[1]): print(i,x['t'],'v',x['v'],'moved',round(dv,2),'yaw',x['y'],'tn',x.get('tn'),'feet',np.round(f,2),'y',np.round([b[17][1]-x['p'][1],b[20][1]-x['p'][1]],2),x['p'])
print(n,C,W.most_common(8))
