import json,math
t=json.load(open('/tmp/wa/package/land-50m.json')); s,tr=t['transform']['scale'],t['transform']['translate']
A=[]
for a in t['arcs']:
    x=y=0; o=[]
    for d in a: x+=d[0]; y+=d[1]; o.append((x*s[0]+tr[0],y*s[1]+tr[1]))
    A.append(o)
def ring(r):
    o=[]
    for i in r:
        p=A[i] if i>=0 else A[~i][::-1]; o+=p[1:] if o else p
    return o
polys=[]
def geo(g):
    if g['type']=='GeometryCollection': [geo(q) for q in g['geometries']]
    elif g['type']=='Polygon': polys.append(g['arcs'])
    elif g['type']=='MultiPolygon': polys.extend(g['arcs'])
geo(t['objects']['land'])
def dp(p,e):
    if len(p)<3: return p
    st=[(0,len(p)-1)]; k={0,len(p)-1}
    while st:
        a,b=st.pop(); m=0;i0=-1; ax,ay=p[a];bx,by=p[b]; L=math.hypot(bx-ax,by-ay)
        for i in range(a+1,b):
            x,y=p[i]; d=abs((bx-ax)*(ay-y)-(ax-x)*(by-ay))/L if L else math.hypot(x-ax,y-ay)
            if d>m: m=d;i0=i
        if m>e: k.add(i0); st+= [(a,i0),(i0,b)]
    return [p[i] for i in sorted(k)]
out=[];n=0
for P in polys:
    for r in P:
        q=ring(r); u=[q[0]]; off=0
        for (a,b),(c,d) in zip(q,q[1:]):
            if c-a>180: off-=360
            elif c-a<-180: off+=360
            u.append((c+off,d))
        if abs(off)>1: u+=[(u[-1][0],-90),(u[0][0],-90)]
        mx=(max(a for a,b in u)+min(a for a,b in u))/2; k=round(mx/360)*360; q=[(a-k,b) for a,b in u]; xs=[a for a,b in q]; ys=[b for a,b in q]
        if (max(xs)-min(xs))*(max(ys)-min(ys))<.12: continue
        m=len(q)//2; q=dp(q[:m+1],.07)[:-1]+dp(q[m:],.07)
        o=[];px=py=0;l=None
        for x,y in q:
            X,Y=round(x*20),round(y*20)
            if (X,Y)==l: continue
            o+=[X-px,Y-py]; px,py=X,Y; l=(X,Y)
        if len(o)>=8: out.append(o); n+=len(o)//2
s='// Coastlines of the whole world for the owner’s map and for telling land from sea: Natural Earth 1:50m (public domain), made simpler. Twentieths of a degree, each point as the step from the one before.\nexport default '+json.dumps(out,separators=(',',':'))+';\n'
open('/home/claude/games/public/hindenburg/js/land.js','w').write(s); print(len(out),n,len(s))
