"""levels.py - mirrors, boats and rocks for the light puzzle"""
import random,itertools
W,H=7,6
def trace(g,m,ly):
    x,y,dx,dy=1,ly,1,0;hit=set();used=set();n=0;cells=[]
    while 0<=x<W and 0<=y<H and n<80:
        n+=1;c=g[y][x];cells.append((x,y))
        if c in'#L':break
        if c=='B':hit.add((x,y))
        if c=='M':
            used.add((x,y))
            if m[(x,y)]:dx,dy=-dy,-dx   # /
            else:dx,dy=dy,dx            # \
        x+=dx;y+=dy
    return hit,used,cells
def reach(ms):
    def step(p,d):
        b=None;bs=1e9
        for q in ms:
            a=(q[0]-p[0])*d[0]+(q[1]-p[1])*d[1];s=abs((q[0]-p[0])*d[1])+abs((q[1]-p[1])*d[0])
            if a>0 and a+2*s<bs:bs=a+2*s;b=q
        return b
    for s in ms:
        seen={s};st=[s]
        while st:
            p=st.pop()
            for d in((1,0),(-1,0),(0,1),(0,-1)):
                q=step(p,d)
                if q and q not in seen:seen.add(q);st.append(q)
        if len(seen)<len(ms):return False
    return True
def make(seed,tries=60000):
    """three new mirror puzzles for this date, easy to hard; every one can be solved"""
    random.seed(seed);out=[]
    for nm,nb,nr,mu,flips in((4,2,2,4,3),(6,3,3,5,3),(8,4,4,7,4)):
        best=None
        for n_ in range(tries*12):
            if best and n_>tries:break
            ly=random.randrange(1,5);g=[['.']*W for _ in range(H)];g[ly][0]='L'
            cs=[(x,y) for x in range(1,W) for y in range(H)];random.shuffle(cs)
            ms=cs[:nm]
            for x,y in ms:g[y][x]='M'
            m={p:random.random()<.5 for p in ms};_,u,cells=trace(g,m,ly)
            if len(u)<mu:continue
            path=[p for p in dict.fromkeys(cells) if g[p[1]][p[0]]=='.']
            if len(path)<nb+4:continue
            # boats spread along the path, the last one near its end
            idx=sorted(random.sample(range(1,len(path)),nb-1))+[len(path)-1]
            idx=sorted(set(idx))
            if len(idx)<nb:continue
            for i in idx:g[path[i][1]][path[i][0]]='B'
            free=[p for p in cs[nm:] if g[p[1]][p[0]]=='.' and p not in path]
            for x,y in free[:nr]:g[y][x]='#'
            boats=nb;sol=[]
            for bits in itertools.product((0,1),repeat=nm):
                mm=dict(zip(ms,bits));h,_,_=trace(g,mm,ly)
                if len(h)==boats:sol.append(mm)
            if not sol or len(sol)>2**(nm-mu):continue
            if not reach(ms):continue
            for _ in range(20):
                s0={p:random.randrange(2) for p in ms};d=min(sum(s0[p]!=s[p] for p in ms) for s in sol);h0=len(trace(g,s0,ly)[0])
                if d>=flips and h0==0:break
            else:continue
            sc=len(u)*3+len(cells)-len(sol)
            if best is None or sc>best[0]:best=(sc,g,s0,ly,len(sol),d)
        sc,g,s0,ly,ns,d=best
        rows=[''.join(('/' if s0[(x,y)] else '|') if c=='M' else c for x,c in enumerate(r)) for y,r in enumerate(g)]
        out.append(''.join(rows))
    return out
if __name__=='__main__':
    import sys;print(make(int(sys.argv[1])))
