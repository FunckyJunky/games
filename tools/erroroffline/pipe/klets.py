#!/usr/bin/env python3
"""klets.py : assets/kl.mp3 (her yes and no questions in the hut, and what she says to each answer) and klv.h. Only needed when assets/klets.json changes. The takes k1, k2 .. in assets/fixed.json hold
all sentences in order, three to a question, then the four of "x"; fetch.py --fixed first."""
from lib import *
K=json.load(open(ROOT+'/assets/klets.json'));Q=K['q'];P=[x for q in Q for x in(q['v'],q['j'],q['n'])]+K['x']
FX=json.load(open(ROOT+'/assets/fixed.json'))['takes'];T=sorted(k for k in FX if re.fullmatch(r'k\d+',k));want=[f'[{a}] {b}' for a,b in P];assert sum((FX[k]['paras'] for k in T),[])==want,'the takes are not what klets.json says'
o=[np.zeros(int(.3*SR),'f4')];t=.3;A=[];L=[]
for s,w in sum((split(k) for k in T),[]):
    s,w=trim(s,w);s=fadeio(level(s,.13));A.append(t);L.append(len(s)/SR);z=np.zeros(int(.3*SR),'f4');o+=[s,z];t+=(len(s)+len(z))/SR
for k in('miauw','mrrp','prrr'): # the cat (kat.h), behind her
    s=load(ROOT+f'/assets/kat/{k}.mp3');z=np.flatnonzero(np.abs(s)>.02*np.abs(s).max());s=fadeio(level(s[max(0,z[0]-400):z[-1]+800],.07 if k=='prrr' else .11),900);A.append(t);L.append(len(s)/SR);z=np.zeros(int(.3*SR),'f4');o+=[s,z];t+=(len(s)+len(z))/SR
M=[x for _,l in json.load(open(ROOT+'/assets/film.json')) for x in l] # the film of his week (film.h): four to begin, four to end, three for each kind of moment
assert FX['f1']['paras']+FX['f2']['paras']==[f'[{a}] {b}' for a,b in M],'film.json is not what was spoken'
for s,w in split('f1')+split('f2'):
    s,w=trim(s,w);s=fadeio(level(s,.13));A.append(t);L.append(len(s)/SR);z=np.zeros(int(.3*SR),'f4');o+=[s,z];t+=(len(s)+len(z))/SR
enc(np.concatenate(o),ROOT+'/assets/kl.mp3',40,lufs=None)
def rows(s,w=226):
    s=plain(s)
    if F.getlength(s)<=w:return [s,None]
    q=s.split();b=min(range(1,len(q)),key=lambda i:max(F.getlength(' '.join(q[:i])),F.getlength(' '.join(q[i:]))));r=[' '.join(q[:b]),' '.join(q[b:])];assert max(map(F.getlength,r))<=w,s;return r
ALS=['','VUUR','STIL','LICHT','DONKER','KRANT','HELDER','DRUK','WINTER','BOOM'];ACT=['','HOOG','LIED','UIT','AAN','DANS','KRANT','RAAM','THEE','STIL','MEER','PAUZE','BANK','DRAAI'];fl=lambda l:','.join('%.3ff'%x for x in l)
open(ROOT+'/klv.h','w').write('/* made by pipe/klets.py from assets/klets.json */\n#define NKL %d\nenum{%s};\nenum{%s};\ntypedef struct{const char*t[3][2];u8 s,als,a[2];signed char na[2];short rust;u8 doe,licht;}Kl;\nstatic const Kl KLQ[NKL]={\n%s};\nstatic const char*KLX[%d][2]={%s};\nstatic const char*FT_[%d][2]={%s};\nstatic const float KLA[]={%s},KLL[]={%s};\n'%(
 len(Q),','.join('KC_'+(x or 'NIET') for x in ALS),','.join('KD_'+(x or 'NIET') for x in ACT),
 ',\n'.join('{{%s,%s,%s},%d,%d,{%d,%d},{%d,%d},%d,%d,%d}'%(ar(rows(q['v'][1])),ar(rows(q['j'][1])),ar(rows(q['n'][1])),q['s'],ALS.index(q['als']),ACT.index(q.get('an','')),ACT.index(q.get('aj','')),q.get('na_n',-1),q.get('na_j',-1),q['rust'],q.get('doe',0),q.get('licht',0)) for q in Q),
 len(K['x']),','.join(ar(rows(x[1])) for x in K['x']),len(M),','.join(ar(rows(x[1],212)) for x in M),fl(A),fl(L)))
print(len(Q),'questions, %.0f s'%t)
