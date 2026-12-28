import sys,json,re,difflib,os,time; from asr import *
J={(j['who'],j['k']):j for j in json.load(open('jobs.json'))}
nm=lambda t:re.sub(r'[^a-z0-9]','',t.lower().translate(str.maketrans('äöüßéáúóñ','aousea'+'uon')).replace("hundred and","hundred"))
NUM={'0':'zero','1':'one','2':'two','3':'three','4':'four','5':'five','6':'six','7':'seven','8':'eight','9':'nine','10':'ten','11':'eleven','12':'twelve'}
T10=dict(zip('20 30 40 50 60 70 80 90'.split(),'twenty thirty forty fifty sixty seventy eighty ninety'.split())); T1=dict(zip(map(str,range(13,20)),'thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split()))
def say(s):
    n=int(s); s=str(n)
    if s in NUM: return NUM[s]
    if s in T1: return T1[s]
    if n<100: return T10[str(n//10*10)]+(NUM[str(n%10)] if n%10 else '')
    if 1100<=n<2000: return say(str(n//100))+(say(str(n%100)) if n%100 else 'hundred')
    if n<1000: return NUM[str(n//100)]+'hundred'+(say(str(n%100)) if n%100 else '')
    if n<10**6: return say(str(n//1000))+'thousand'+(say(str(n%1000)) if n%1000 else '')
    return s
def norm(t): return nm(re.sub(r'\d+',lambda m:say(m[0]),re.sub(r'(?<=\d),(?=\d)','',t)))
def do(who,k,gen,R):
    j=J[who,k]; x=load(f'raw/{gen}.mp3'); G=gaps(x,mn=.33); D=len(x)/16000
    I=[];a=0
    for s,e in G+[(D,D)]:
        if s-a>.08: I.append((a,s))
        a=e
    T=[norm(hear(R,np.concatenate([np.zeros(3200,np.float32),x[int(max(0,a-.08)*16000):int((b+.12)*16000)],np.zeros(4800,np.float32)])).text) for a,b in I]
    L=[norm(l['t']) for l in j['lines']]; n,m=len(L),len(I)
    INF=1e9; C=np.full((n+1,m+1),INF); C[0,0]=0; B={}
    def dist(a,b): return (1-difflib.SequenceMatcher(None,a,b,autojunk=False).ratio())*(4+len(b)**.8)
    for i in range(n):
        for q in range(m+1):
            if C[i,q]>=INF: continue
            for w in range(1,min(14,m-q)+1):
                g=max([I[z+1][0]-I[z][1] for z in range(q,q+w-1)]+[0]); before=(I[q][0]-I[q-1][1]) if q else 2
                c=C[i,q]+dist(''.join(T[q:q+w]),L[i])+max(0,g-.7)*3+max(0,.7-before)*3
                if c<C[i+1,q+w]: C[i+1,q+w]=c; B[i+1,q+w]=q
    if C[n,m]>=INF: print(who,k,'NO FIT',n,m); return
    q=m; O=[]
    for i in range(n,0,-1):
        p=B[i,q]; h=''.join(T[p:q]); r=difflib.SequenceMatcher(None,h,L[i-1],autojunk=False).ratio(); O.append(dict(id=j['lines'][i-1]['id'],t=j['lines'][i-1]['t'],h=h,r=round(r,3),a=I[p][0],b=I[q-1][1],who=who,gen=gen)); q=p
    O.reverse(); json.dump(O,open(f'cut/{who}{k}.json','w'),ensure_ascii=False,indent=0); bad=[o for o in O if o['r']<.8]
    print(f"{who}{k}: {D:.0f}s, {n} lines, {m} pieces, mean {np.mean([o['r'] for o in O]):.3f}, low {len(bad)}",flush=True)
    for o in bad: print('   ',o['r'],o['t'],'|',o['h'],round(o['b']-o['a'],1))
if __name__=='__main__':
    R=None
    for l in open('gens.txt'):
        w,k,g=l.split()
        if not os.path.exists(f'cut/{w}{k}.json') and os.path.exists(f'raw/{g}.mp3'): R=R or rec(); do(w,int(k),g,R)
