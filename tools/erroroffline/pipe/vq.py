#!/usr/bin/env python3
"""vq.py : assets/vq.mp3 (the hundred questions and her answers), assets/rb.mp3 (talk between the records of the radio) and bank.h. Only needed when
assets/vragen.json or the takes v1-v3, vr, rg, rh in assets/fixed.json change. The page public/funkey/a/ reads the same questions."""
from lib import *
V=json.load(open(ROOT+'/assets/vragen.json'));FX=json.load(open(ROOT+'/assets/fixed.json'))
def sprite(L,out,lv,kb):
    o=[np.zeros(int(.3*SR),'f4')];t=.3;A=[];N=[]
    for s,w in L:
        s,w=trim(s,w);s=fadeio(level(s,lv));A.append(t);N.append(len(s)/SR);z=np.zeros(int(.3*SR),'f4');o+=[s,z];t+=(len(s)+len(z))/SR
    enc(np.concatenate(o),out,kb,lufs=None);return A,N
def rows(s,w):
    """two rows, the first as long as it may be while the second is not longer"""
    if F.getlength(s)<=w:return [s,None]
    q=s.split();b=min(range(1,len(q)),key=lambda i:max(F.getlength(' '.join(q[:i])),F.getlength(' '.join(q[i:]))));r=[' '.join(q[:b]),' '.join(q[b:])];assert max(map(F.getlength,r))<=w,s;return r
Q=V['questions'];A,N=sprite(split('v1')+split('v2')+split('v3')+split('vr'),ROOT+'/assets/vq.mp3',.13,40)
assert len(Q)==100 and len(A)==132 and sum((FX['takes'][k]['paras'] for k in('v1','v2','v3')),[])and all(norm(plain(p))==norm(q['q']) for p,q in zip(sum((FX['takes'][k]['paras'] for k in('v1','v2','v3')),[]),Q))
RA,RN=sprite(split('rg')+split('rh'),ROOT+'/assets/rb.mp3',.16,40);ng=len(FX['takes']['rg']['paras']);txt=[plain(p) for p in FX['takes']['rg']['paras']+FX['takes']['rh']['paras']]
M='+zgnt';R=[r for k in M for r in V['replies'][k]];CAT='LHPMWEBKTFVZ';TT='xoma';fl=lambda l:','.join('%.3ff'%x for x in l);B=[[(0 if w=='g' else ng)+i for w,i in g] for g in FX['banter']]
assert max(F.getlength(a[1]) for q in Q for a in q['a'])<=150
open(ROOT+'/bank.h','w').write('/* made by pipe/vq.py */\n#define NBQ 100\ntypedef struct{u8 c,t;const char*q[2],*a[4];u8 m[4];}Bq;\nstatic const Bq BQ[NBQ]={\n%s};\nstatic const char*BR[30][2]={%s};\nstatic const float VQA[132]={%s},VQL[132]={%s};\n#define NRB %d\n#define RBH %d\nstatic const float RBA[NRB]={%s},RBL[NRB]={%s};\nstatic const char*RBT[NRB]={%s};\n#define NBN %d\nstatic const signed char BAN[NBN][5]={%s};\n'%(
 ',\n'.join('{%d,%d,%s,%s,{%s}}'%(CAT.index(q['c']),TT.index(q['t']),ar(rows(q['q'],204)),ar(a[1] for a in q['a']),','.join(str(M.index(a[0])) for a in q['a'])) for q in Q),
 ','.join(ar(rows(r,204)) for r in R),fl(A),fl(N),len(RA),ng,fl(RA),fl(RN),','.join(cs_(x) for x in txt),len(B),','.join('{%s}'%','.join(map(str,(b+[-1]*5)[:5])) for b in B)))
print('questions %.0f s, radio talk %.0f s'%(A[-1]+N[-1],RA[-1]+RN[-1]))
