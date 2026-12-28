import json,sys,collections,numpy as np
from run import *
X=load([sys.argv[1]]); C=collections.Counter(); ex={}; P=collections.defaultdict(list)
def add(k,x): C[k]+=1; ex.setdefault(k,(x['i'],x['t'],x['p'],x['sp']))
def seg(p1,q1,p2,q2):
    d1,d2,r=q1-p1,q2-p2,p1-p2; a=d1@d1+1e-9;e=d2@d2+1e-9;f=d2@r;c=d1@r;b=d1@d2;D=a*e-b*b;s=np.clip((b*f-c*e)/D,0,1) if D>1e-9 else 0;t=(b*s+f)/e
    if t<0:t=0;s=np.clip(-c/a,0,1)
    elif t>1:t=1;s=np.clip((b-c)/a,0,1)
    return np.linalg.norm(p1+d1*s-p2-d2*t)
MOVE={'walk','run','climb','rope'}; SITW={'sit','eat','read','sitwork','key','play'}
T=collections.defaultdict(list); prev={}
for x in X:
    k0=x['k'].split(':')[0]; T[x['t']].append(x); x['c']=caps(x)
    if x['w'] in MOVE and not x['op'] and not k0: add('moving pose, not going',x)
    if x['w'] in SITW and k0!='seat': add('sits without seat '+x['w'],x)
    if k0=='climb' and x['w'] not in('climb','walk') and x['v']<.1: add('on ladder in pose '+x['w']+('' if x['op'] else ' no op'),x)
    if x['op']=='go' and x['v']>.12 and x['w'] not in MOVE: add('goes in pose '+x['w'],x)
    if x['w']=='sleep' and k0!='lie': add('sleep pose out of bed',x)
    if not x['op'] and x['w'] not in('stand','behind','arms','hips','talk','nod','attention','sleep') and k0 not in('lie','seat') and x['w'] not in MOVE: add('work pose, no task: '+x['w'],x)
    b=np.array(x['b']).reshape(21,3); h=x['h']
    q=prev.get(x['i']); prev[x['i']]=x
    if q and 0<x['t']-q['t']<.3 and k0 not in('climb','lie','seat') and x['w'] not in('low',):
        q0=np.array(q['b']).reshape(21,3)
        for s in('nL','nR'):
            j=B[s]; 
            if b[j][1]-x['p'][1]<.13*h and q0[j][1]-q['p'][1]<.13*h: P['slide '+('walk' if x['v']>.1 else 'stand')].append(np.hypot(*(b[j]-q0[j])[[0,2]])/(x['t']-q['t']))
    if k0!='lie':
        for k,l in enumerate('LR'):
            for li,nm,lim in((8,'belly',.055),(9,'torso',.06),(10,'chest',.055),(12,'head',.05)):
                hh=x['c'][13+k]; d=seg(*x['c'][li][:2],*hh[:2]) if nm=='head' else seg(*x['c'][li][:2],hh[0],hh[1])
                if d<lim*h+.02: add(f'hand in own {nm}: {x["w"]}'+(' sit' if k0=='seat' else ''),x)
for t,L in T.items():
    for i in range(len(L)):
        for j in range(i+1,len(L)):
            a,c=L[i],L[j]
            if abs(a['p'][1]-c['p'][1])>1.9 or np.hypot(a['p'][0]-c['p'][0],a['p'][2]-c['p'][2])>1.35: continue
            w=(9,None)
            for u,(p1,q1,r1) in enumerate(a['c']):
                for v,(p2,q2,r2) in enumerate(c['c']):
                    d=seg(p1,q1,p2,q2)/(r1+r2)
                    if d<w[0]: w=(d,NAMES[u]+'/'+NAMES[v])
            if w[0]<.62:
                k='two people '+'+'.join(sorted((a['w']+(':'+a['k'].split(':')[0] if a['k'] else ''),c['w']+(':'+c['k'].split(':')[0] if c['k'] else '')))); C[k]+=1; ex.setdefault(k,(a['i'],c['i'],t,round(w[0],2),w[1],a['p'],c['p']))
print(len(X))
for k,v in C.most_common(90): print(v,k,ex[k])
for k,v in P.items(): print(k,len(v),'mean',round(np.mean(v),3),'p95',round(np.percentile(v,95),3),'max',round(max(v),2))
