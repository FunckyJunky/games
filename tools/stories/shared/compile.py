import json,re,sys
G=sys.argv[1];import os;os.chdir('/home/claude/st/'+G)
FIX={'that-is':'i.e.','et-cetera':'&c.'}
N=lambda w:re.sub(r"[^a-z0-9']",'',w.lower()).strip("'")
W=json.load(open('words.json'));ch=[];cur=None;seg=None;err=0
CAM=('cam','on','trk')
for f in('script.txt',):
    for ln,l in enumerate(open(f)):
        l=l.rstrip('\n')
        if not l.strip():continue
        if l[0]=='#':cur=dict(n=l.split(' ',1)[1].replace(' ','_'),segs=[],id=l[1:4]);ch.append(cur);continue
        if l=='OLD':cur['old']=1;continue
        if l=='ask':cur['ask']=1;continue
        if l[0]=='@':
            k=l[1:];o=W[k];seg=dict(f=k,d=o['d'],w=[w if w[3] else w[:3]+[''] for w in o['w']],ev=[]);cur['segs'].append(seg);tok=[];
            for i,w in enumerate(seg['w']):
                for x in re.split(r'[-—]',w[2]):
                    if N(x):tok.append((N(x),i))
            pos=0;last=0;continue
        ph,cm=l.split(' | ',1);cs=[c.split() for c in cm.split(';') if c.strip()]
        if ph.strip()=='^':t=0
        else:
            q=[N(x) for x in re.split(r'[-—\s]+',ph) if N(x)];i=next((i for i in range(pos,len(tok)) if [t[0] for t in tok[i:i+len(q)]]==q),None)
            if i is None:
                j=next((i for i in range(len(tok)) if [t[0] for t in tok[i:i+len(q)]]==q),None);print(f,ln+1,seg['f'],'NIET GEVONDEN' if j is None else 'VOLGORDE',ph);err+=1;continue
            pos=i+1;t=max(last,seg['w'][tok[i][1]][0]-.15)
        last=t
        for c in cs:seg['ev'].append([round(t,2),c])
for c in ch:
    ev=[(s,i,e) for s,S in enumerate(c['segs']) for i,e in enumerate(S['ev'])]
    for S in c['segs']:
        E=S['ev']
        for i,e in enumerate(E):
            if e[1][0] in CAM:
                n=next((x[0] for x in E[i+1:] if x[1][0] in CAM and x[0]>e[0]),S['d']);e.append(round(max(2,n-e[0]),2))
    c['places']=sorted({(e[1][1]) for _,_,e in ev if e[1][0]=='in'})
    snd=set()
    for _,_,e in ev:
        a=e[1][1:] if e[1][0] in('r:','i:') else e[1]
        if a[0] in('sfx','amb','mus') and a[1]!='-':snd.add(a[1])
        if a[0]=='wait' and a[1] in('hold','tap') and len(a)>5 and a[5]!='-':snd.add(a[5])
    c['snd']=sorted(snd)
B=dict(ch=ch);json.dump(B,open('out/book.json','w'),ensure_ascii=False,separators=(',',':'))
print('hoofdstukken',len(ch),'gebeurtenissen',sum(len(s['ev']) for c in ch for s in c['segs']),'beelden',sum(e[1][0] in CAM for c in ch for s in c['segs'] for e in s['ev']),'speelmomenten',sum('wait' in e[1] or e[1][0]=='keep' for c in ch for s in c['segs'] for e in s['ev']),'fouten',err)
used={s['f'] for c in ch for s in c['segs']};print('ongebruikt',set(W)-used)
P=re.findall(r"(\w+):Z\(",open('/tmp/'+G+'.js').read());
for c in ch:
    for s in c['segs']:
        for t,e,*_ in s['ev']:
            a=e[1:] if e[0] in('r:','i:') else e
            if a[0] in('p','ps') and a[2] not in P:print('houding?',c['id'],e)
            if a[0]=='cam':
                n=len([x for x in a[1:] if x[0]!='@'])
                if n not in(6,7,12,13,14):print('camera?',c['id'],e)
