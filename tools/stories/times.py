# legt de verstane woorden naast het boek; elk boekwoord krijgt zijn tijd, en afwijkingen worden gemeld
import json,sys,re,difflib
from prompts import runs
nm=lambda w:re.sub(r"[^a-z0-9]",'',w.lower())
def strip(t):return [w for x in re.sub(r'\[[^\]]*\]','',t).split() for w in re.split(r'(?<=—)(?=\w)',x) if nm(w)]
A=json.load(open(sys.argv[1]));B=json.load(open(sys.argv[2]))
TT=[]
for g in('sig','pri'):
    R={}
    for seg,s,t in runs(g):
        k=(seg.split('_')[0]+'_n') if s=='n' else s
        if g=='sig' and s=='n':k=seg
        R.setdefault(k,[]).extend(strip(t))
    TT+=[(g,k,v) for k,v in R.items()]
out=[]
for m in A['media']:
    if m.get('words'):
        W=[];br=0
        for q in m['words']:
            t=q['text']
            if '[' in t:br=1
            if br:
                br=0 if ']' in t else 1;continue
            if nm(t):W.append((q['start'],q['end'],t))
        src=W
    else:
        pr=[nm(x) for x in strip(m['prompt'])]
        T=max(B['transcripts'],key=lambda t:difflib.SequenceMatcher(None,pr,[nm(w['text']) for w in t['words'] if nm(w['text'])],autojunk=False).ratio())
        W=[(w['start'],w['end'],w['text']) for w in T['words'] if nm(w['text']) and w.get('type','word')=='word']
    a=[nm(w[2]) for w in W];g,k,v=max(TT,key=lambda q:difflib.SequenceMatcher(None,[nm(x) for x in q[2]],a,autojunk=False).ratio());b=[nm(x) for x in v]
    S=difflib.SequenceMatcher(None,b,a,autojunk=False);tm=[None]*len(b)
    for op,i1,i2,j1,j2 in S.get_opcodes():
        if op=='equal':
            for i,j in zip(range(i1,i2),range(j1,j2)):tm[i]=W[j][:2]
        else:
            print('  ',g,k,op,v[i1:i2],[w[2] for w in W[j1:j2]],W[j1][0] if j1<len(W) else '')
            if i2>i1:
                x0=W[j1][0] if j2>j1 else (tm[i1-1][1] if i1 else 0);x1=W[j2-1][1] if j2>j1 else (W[j2][0] if j2<len(W) else x0+.3);n=i2-i1
                for q in range(n):tm[i1+q]=(x0+(x1-x0)*q/n,x0+(x1-x0)*(q+1)/n)
    print(g,k,len(b),round(S.ratio(),3));out.append(dict(g=g,k=k,id=m['generation_id'],url=m['url'],W=[[*t,w] for t,w in zip(tm,v)]))
json.dump(out,open('takes.json','w'),ensure_ascii=False)
