import json,hashlib,os
from cast import C
SAY=[('{TOWN}, by the chart','Right where the chart puts it'),('’',"'"),('Shh.','Shush.'),('Shh!','Shush!')]
L=json.load(open('/tmp/vt/lines.json')); J=[]
CROWD=['Brandt','Huber','Voss','Reich','Dorn','Carstens','Weiß','Hein']; ALL=[l for l in L if l['who']=='All']
for w,(v,how) in C.items():
    M=[dict(id=l['id'],t=l['text']) for l in L if l['who']==w]+([dict(id=f"{l['id']}~{w}",t=l['text']) for l in ALL] if w in CROWD else [])
    for m in M:
        for a,b in SAY: m['t']=m['t'].replace(a,b)
    n=max(1,round(sum(len(m['t']) for m in M)/2700)); size=sum(len(m['t']) for m in M)/n; P=[[]]; c=0
    for m in M:
        if c>=size*len(P) and len(P)<n: P.append([])
        P[-1].append(m); c+=len(m['t'])
    for k,p in enumerate(P):
        ex=sorted(p,key=lambda m:len(m['t'])); c0=len(f'[{how}] ')+sum(len(m['t']) for m in p)+11*(len(p)-1)
        if 1000<c0<2010:
            for m in ex:
                p.append(dict(m)); c0+=len(m['t'])+11
                if c0>2010: break
        t=f'[{how}] '+'\n\n[pause]\n\n'.join(m['t'] for m in p); f=f'/home/claude/el/txt/{w}{k}.txt'; open(f,'w').write(t); J.append(dict(who=w,k=k,voice=v,file=f,sha=hashlib.sha256(t.encode()).hexdigest(),lines=p,n=len(t)))
json.dump(J,open('jobs.json','w'),ensure_ascii=False)
print(len(J),'recordings',sum(j['n'] for j in J),'characters')
for j in J: print(j['who'],j['k'],j['voice'],j['n'],f"sha256:{j['sha']}:{j['file']}")
