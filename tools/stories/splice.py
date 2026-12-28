# knipt de opnamen per spreker en zet ze in de volgorde van het boek, met de tijd van elk woord
import json,sys,re,subprocess,os,numpy as np,soundfile as sf
from prompts import runs
SR=44100
nm=lambda w:re.sub(r"[^a-z0-9]",'',w.lower().replace('’',"'"))
T=[]
for m in json.load(open('takes.json')):
    f='raw/%s.mp3'%m['id'];w=f[:-3]+'wav'
    if not os.path.exists(f):subprocess.run(['curl','-sS','--fail','-o',f,m['url']],check=True)
    if not os.path.exists(w):subprocess.run(['ffmpeg','-v','error','-y','-i',f,'-ac','1','-ar',str(SR),w],check=True)
    T.append((m,m['W'],sf.read(w)[0]))
def strip(t):return [w for x in re.sub(r'\[[^\]]*\]','',t).split() for w in re.split(r'(?<=—)(?=\w)',x)]
out={'sig':{},'pri':{}}
cur={}
for g in('sig','pri'):
    segs={}
    for seg,s,t in runs(g):
        # one book run can hold inner brackets; find the take whose words continue with it
        ws=[w for w in strip(t) if nm(w)];k=[nm(w) for w in ws];hit=None
        for i,(m,W,a) in enumerate(T):
            p=cur.get(i,0)
            if [nm(x[2]) for x in W[p:p+len(k)]]==k and m['g']==g and (('_n' in m['k'] or m['k'][0]=='c' and m['k'][1]=='0')==(s=='n')) :hit=i;break
        if hit is None:
            print('??',g,seg,s,ws[:8]);
            for i,(m,W,a) in enumerate(T):
                p=cur.get(i,0);print('   ',m['k'],[x[2] for x in W[p:p+8]])
            sys.exit(1)
        m,W,a=T[hit];p=cur.get(hit,0);P=W[p:p+len(k)];cur[hit]=p+len(k)
        lo=W[p-1][1] if p else 0;hi=W[p+len(k)][0] if p+len(k)<len(W) else len(a)/SR
        # cut in the quietest place round the words
        env=lambda t:np.abs(a[int(max(0,t-.02)*SR):int((t+.02)*SR)]).mean() if t>=0 else 9
        def quiet(x,y):
            if y<=x:return x
            ts=np.arange(x,y,.01);return ts[int(np.argmin([env(t) for t in ts]))] if len(ts) else x
        A=max(0,quiet(max(lo,P[0][0]-.35),max(lo+.01,P[0][0]-.0)));B=quiet(min(P[-1][1]-.02,hi),min(hi,P[-1][1]+.6));B=max(B,P[-1][1]-.05) if hi>P[-1][1] else P[-1][1]
        segs.setdefault(seg,[]).append((s,ws,P,A,B,a))
    for seg,L in segs.items():
        y=[np.zeros(int(.35*SR))];t=.35;W=[];prev=None
        LV={}
        for s,ws,P,A,B,a in L:LV.setdefault(s,[]).append(a[int(A*SR):int(B*SR)])
        rms={s:np.sqrt(np.mean(np.concatenate(v)**2))+1e-6 for s,v in LV.items()}
        for i,(s,ws,P,A,B,a) in enumerate(L):
            x=a[int(A*SR):int(B*SR)].copy();x*=min(6,.085/rms[s]) if 'yes' not in ws[0].lower()[:5] or len(ws)>1 else min(4,.05/np.sqrt(np.mean(x**2)));n=int(.012*SR);x[:n]*=np.linspace(0,1,n);x[-n:]*=np.linspace(1,0,n)
            gap=0 if prev is None else (.5 if s==prev else .16 if re.search(r'^[a-z(]',ws[0].lstrip('“')) else .38)
            if prev is not None:
                y.append(np.zeros(int(gap*SR)));t+=int(gap*SR)/SR
            for w,q in zip(ws,P):W.append([round(q[0]-A+t,2),round(q[1]-A+t,2),w,s])
            y.append(x);t+=len(x)/SR;prev=s
        y.append(np.zeros(int(.8*SR)));y=np.clip(np.concatenate(y),-.97,.97);sf.write('/tmp/s.wav',y,SR)
        subprocess.run(['ffmpeg','-v','error','-y','-i','/tmp/s.wav','-af','alimiter=limit=0.89:level=0','-b:a','96k',f'{g}/voice/{seg}.mp3'],check=True)
        out[g][seg]=dict(d=round(len(y)/SR,2),w=W);print(g,seg,round(len(y)/SR,1),'s',len(W),'woorden')
    json.dump(out[g],open(g+'/words.json','w'),ensure_ascii=False)
