import sys,signal,collections; signal.signal(signal.SIGPIPE,signal.SIG_DFL)
from run import *
# sum.py file limbs... : grouped by place
X=load([sys.argv[1]]); H=hits(X); 
J=json.load(open('tri.json'))
DOOR={i for i,q in enumerate(J) if q[0].startswith('luik') and q[3]==2 or q[0]=='decks'}
big=('head','chest','shoulders','torso','belly','thigh','shin'); arms=('uparm','forearm')
which=sys.argv[2]
C=collections.defaultdict(list)
for i,l,m,d,p,c in H:
    L=l.rstrip('LR')
    if c in DOOR: continue
    x=X[i]
    if which=='big' and (L not in big or d>.5) or which=='arms' and (L not in arms or d>.45) or which=='hand' and (L!='hand' or d>.3) or which=='foot' and (L!='foot' or d>.5): continue
    if x['k']=='lie' : continue
    C[(x['w'],x['k'] or x['op'],x['sp'] if x['op']!='go' or x['k'] else 'x%d z%.0f y%.0f'%(round(p[0]/2)*2,p[2],p[1]))].append((L,m.split('/')[-1],d,x['i'],x['t'],p,i))
def n(v): return len({q[6] for q in v})
for k,v in sorted(C.items(),key=lambda q:-n(q[1])):
    c=collections.Counter((q[0],q[1]) for q in v); print(n(v),*k,'|',', '.join(f'{a} {b} {q}' for (a,b),q in c.most_common(5)),'|',v[0][3],v[0][4],v[0][5])
