#!/usr/bin/env python3
"""zinnen.py : public/error.online/zinnen.json, all fixed sentences by the number under which the hut counts them (zt in save.txt, app.c). Run it after a change in the sentences; online.sh does it every day.
[group][number] = [the words, where she says it]. No text: a sound, or a place that is not used."""
from lib import *
FX=json.load(open(ROOT+'/assets/fixed.json'))['takes'];P=lambda t:[plain(x) for x in FX[t]['paras']]
A=open(ROOT+'/app.c').read();H=A[A.index('HT['):];H=H[H.index('={')+2:];L=re.findall(r'\{("(?:[^"\\]|\\.)*"),(?:("(?:[^"\\]|\\.)*")|0)\}',H[:9000])[:24]
E='éëïöüèáóçêàÉ€íúñ';un=lambda s:re.sub(r'\\(2\d\d)',lambda m:E[int(m[1],8)-128],s.strip('"')).replace('\\"','"');HT=[(un(a)+' '+un(b)).strip() for a,b in L]
Q=P('vraag')+P('open')+P('doei');O=['ochtendvragen']*len(FX['vraag']['paras'])+['binnenkomst']*len(FX['open']['paras'])+['afscheid']*len(FX['doei']['paras']);G=[[],[],[],[]]
for n in re.findall(r'"((?:[^"\\]|\\.)*)"',re.search(r'VOX\[VON\]=\{(.*?)\};',open(ROOT+'/voice.h').read())[1]):
    m=re.fullmatch(r'~h(\d+)',n);q=re.fullmatch(r'~q(\d+)',n);w=re.fullmatch(r'~(w\d)(\d+)',n)
    G[0].append([HT[int(m[1])],'in de hut'] if m else [Q[int(q[1])],O[int(q[1])]] if q else [P(w[1])[int(w[2])],{'w5':'een woord','w6':'Clover','w7':'typen','w8':'dichtklappen','w9':'antwoord'}.get(w[1],'in de hut')] if w else ['','geluid'] if n[0]=='~' else [un(n),'losse opmerking'])
G[0][186][0]='Net een broodje.'  # the clip begins later than the take
G[1]=[[x,'honderd vragen'] for t in('v1','v2','v3') for x in P(t)]+[[x,'na een antwoord'] for x in P('vr')]
K=json.load(open(ROOT+'/assets/klets.json'));G[2]=[[plain(q[k][1]),n] for q in K['q'] for k,n in(('v','kletsvraag'),('j','na ja'),('n','na nee'))]+[[plain(x[1]),'kletsen'] for x in K['x']]+[['','Clover']]*3+[[plain(b),'film, '+k] for k,l in json.load(open(ROOT+'/assets/film.json')) for a,b in l]
G[3]=[[x,'radio, Glovia'] for x in P('rg')]+[[x,'radio, Harmen'] for x in P('rh')]
kl=len(re.search(r'KLL\[\]=\{(.*?)\}',open(ROOT+'/klv.h').read())[1].split(','));assert len(G[1])==132 and len(G[2])==kl and max(map(len,G))<=256,[len(x) for x in G]
json.dump(G,open(ROOT+'/../../public/error.online/zinnen.json','w'),ensure_ascii=False,separators=(',',':'));print('sentences:',[len(x) for x in G])
