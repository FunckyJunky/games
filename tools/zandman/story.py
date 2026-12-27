#!/usr/bin/env python3
# story.py: the script and the spoken words, one small text file per chapter: data/c00.txt ... (chapter 4 comes from s4.txt)
import json,re,os
S=os.environ.get('BOOK','/home/claude/book/');Z='/home/claude/sandman/'
B=json.load(open(S+'out/book.json'));SPK={'':'-'}
G=json.load(open(Z+'segs.json'))
def old():
    segs=[];cur=None
    for l in open('s4.txt'):
        l=l.rstrip('\n')
        if not l or l[0]=='#':continue
        if l[0]=='@':
            i=int(l[2:]);q=G[i];w=[]
            for k,(t,s) in enumerate(q['c']):
                e=q['c'][k+1][0] if k+1<len(q['c']) else q['d']-.4;x=s.split();n=sum(len(a)+2 for a in x);u=t
                for a in x:d=(e-t)*(len(a)+2)/n;w.append([round(u,2),round(u+d,2),a,'']);u+=d
            cur=dict(f=l[1:],d=q['d']+.25,w=w,ev=[]);segs.append(cur);continue
        t,c=l.split(' | ',1);[cur['ev'].append([float(t),x.split()]) for x in c.split(';')]
    C=dict(n='Behind_the_curtain|Achter_het_gordijn',segs=segs,places=['home'])
    ev=[(s,e) for s,q in enumerate(segs) for e in q['ev']]
    for q in segs:
        E=q['ev']
        for i,e in enumerate(E):
            if e[1][0] in('cam','on','trk'):e.append(round(max(2,next((x[0] for x in E[i+1:] if x[1][0] in('cam','on','trk') and x[0]>e[0]),q['d'])-e[0]),2))
    return C
CH=[old() if c.get('old') else c for c in B['ch']];n=0
for i,c in enumerate(CH):
    o=['N '+c['n'],'P '+' '.join(c['places'])]+(['A'] if c.get('ask') else [])
    for s in c['segs']:
        o.append('S %s %.2f'%(s['f'],s['d']))
        for w in s['w']:o.append('W %d %d %s %s'%(max(0,round(w[0]*100)),round(w[1]*100),w[3] or '-',w[2].replace('—','--')))
        for e in s['ev']:o.append('E %d %d %s'%(round(e[0]*100),round((e[2] if len(e)>2 else 0)*100),' '.join(e[1])))
    t='\n'.join(o)+'\n';open('data/c%02d.txt'%i,'w').write(t);n+=len(t)
print(len(CH),'chapters',n,'bytes')
# the home screen
o=['N Home','P room home street ball garden clara'];Q=[]
for l in open('home.txt'):
    l=l.rstrip('\n')
    if not l or l[0]=='#':continue
    if l[0]=='@':Q.append((float(l[1:]),[]));continue
    t,c=l.split(' | ',1);[Q[-1][1].append((float(t),x.split())) for x in c.split(';')]
for d,E in Q:
    o.append('S - %.2f'%d);[o.append('E %d %d %s'%(round(t*100),round(d*100) if c[0]=='cam' else 0,' '.join(c))) for t,c in E]
open('data/home.txt','w').write('\n'.join(o)+'\n')
