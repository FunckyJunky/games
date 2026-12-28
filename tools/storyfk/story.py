#!/usr/bin/env python3
# story.py: the script and the spoken words, one small text file per chapter: data/c00.txt ... (chapter 4 comes from s4.txt)
import json,re,os
g=os.environ['G'];S='/home/claude/st/%s/'%g
B=json.load(open(S+'out/book.json'));SPK={'':'-'}
CH=B['ch'];n=0
for i,c in enumerate(CH):
    o=['N '+c['n'],'P '+' '.join(c['places'])]+(['A'] if c.get('ask') else [])
    for s in c['segs']:
        o.append('S %s %.2f'%(s['f'],s['d']))
        for w in s['w']:o.append('W %d %d %s %s'%(max(0,round(w[0]*100)),round(w[1]*100),w[3] or '-',w[2].replace('—','--').replace('“','"').replace('”','"').replace('’',"'").replace('‘',"'").replace('…','...')))
        for e in s['ev']:o.append('E %d %d %s'%(round(e[0]*100),round((e[2] if len(e)>2 else 0)*100),' '.join(e[1])))
    t='\n'.join(o)+'\n';open(g+'/data/c%02d.txt'%i,'w').write(t);n+=len(t)
print(len(CH),'chapters',n,'bytes')
# the home screen
o=['N Home','P '+' '.join({'sig':['cut'],'pri':['square','high','river']}[g])+''];Q=[]
for l in open(g+'/home.txt'):
    l=l.rstrip('\n')
    if not l or l[0]=='#':continue
    if l[0]=='@':Q.append((float(l[1:]),[]));continue
    t,c=l.split(' | ',1);[Q[-1][1].append((float(t),x.split())) for x in c.split(';')]
for d,E in Q:
    o.append('S - %.2f'%d);[o.append('E %d %d %s'%(round(t*100),round(d*100) if c[0]=='cam' else 0,' '.join(c))) for t,c in E]
open(g+'/data/home.txt','w').write('\n'.join(o)+'\n')
