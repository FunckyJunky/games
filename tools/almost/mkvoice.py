"""mkvoice.py <status.json> ... : cuts the ElevenLabs takes into lines -> voices.bin (IMA ADPCM, 16 kHz) + voices.h.  Only needed when lines.txt changes."""
import json, subprocess, sys, numpy as np, os
SR=16000; W='/tmp/voxa/'; os.makedirs(W,exist_ok=True)
M={}
for a in sys.argv[1:]:
    for m in json.load(open(a))['media']:
        if m.get('words') or m['generation_id'] not in M: M[m['generation_id']]=m
J={'media':list(M.values())}; L=[l.strip().split('|') for l in open('lines.txt') if l.strip() and l[0]!='#']
def norm(s): return ''.join(c for c in s.lower() if c.isalnum())
clips={}
for n,m in enumerate(J['media']):
    f=W+m['generation_id']+'.mp3'
    if not os.path.exists(f): subprocess.run(['curl','-sSf','-m','60','-o',f,m['url']],check=True)
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(SR),'-af','highpass=f=140','-f','s16le','-'],capture_output=True,check=True).stdout,dtype=np.int16).astype(np.float32)/32768
    if not m.get('words'): segs=None
    if not m.get('words'):                                                        # no word times: cut at the longest silences, in the order of the prompt
        import re
        P=[norm(re.sub(r'\[[^\]]*\]','',q)) for q in m['prompt'].split('[long pause]')]; e=np.convolve(np.abs(x),np.ones(400)/400,'same'); on=np.where(e>.010)[0]; gaps=sorted([(b-a,a,b) for a,b in zip(on[:-1],on[1:]) if b-a>1600],reverse=True)
        cut=sorted(gaps[:len(P)-1],key=lambda g:g[1]); print('gaps',[round(g[0]/SR,2) for g in gaps[:len(P)+3]]); st=[on[0]]+[g[2] for g in cut]; en=[g[1] for g in cut]+[on[-1]]
        for q,a,b in zip(P,st,en):
            hit=[l for l in L if norm(l[2])==q]; y=x[max(0,a-600):b+1400].copy(); r=np.sqrt((y[np.abs(y)>.02]**2).mean()); y=np.tanh(y/r*.27)*.95; y[-600:]*=np.linspace(1,0,600)
            if hit: clips[hit[0][0]]=y
            else: print('??',q)
        continue
    segs=[]; cur=[]; tag=False
    for w in m['words']:
        t=w['text']
        if t.startswith('['): tag=True; br='long' in t
        if tag:
            if t.endswith(']') or ']' in t:
                tag=False
                if br and cur: segs.append(cur); cur=[]
            continue
        cur.append(w)
    if cur: segs.append(cur)
    for n_,s in enumerate(segs):
        lo=segs[n_-1][-1]['end']+.04 if n_ else 0; hi=segs[n_+1][0]['start']-.04 if n_+1<len(segs) else 1e9
        key=norm(''.join(w['text'] for w in s)); hit=[l for l in L if norm(l[2])==key]
        if not hit: print('??',key); continue
        if hit[0][0] in clips and n!=len(J['media'])-1: continue
        a=int(max(lo,s[0]['start']-.35)*SR); b=min(len(x),int(min(hi,s[-1]['end']+.5)*SR)); y=x[a:b].copy()
        # tidy the ends on real silence
        e=np.convolve(np.abs(y),np.ones(320)/320,'same'); on=np.where(e>.012)[0]
        y=y[max(0,on[0]-500):on[-1]+1400]; r=np.sqrt((y[np.abs(y)>.02]**2).mean()); y=np.tanh(y/r*.27)*.95
        y[-600:]*=np.linspace(1,0,600); clips[hit[0][0]]=y
ST=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IX=[-1,-1,-1,-1,2,4,6,8]
def enc(y):
    p=0;i=0;o=bytearray();nib=[]
    for v in (y*32000).astype(int):
        st=ST[i]; d=int(v)-p; c=8 if d<0 else 0; d=abs(d); q=min(7,d*4//st); c|=q
        dq=(st>>3)+(st if q&4 else 0)+((st>>1) if q&2 else 0)+((st>>2) if q&1 else 0)
        p=max(-32768,min(32767,p-dq if c&8 else p+dq)); i=max(0,min(88,i+IX[q])); nib.append(c)
    if len(nib)&1: nib.append(0)
    for k in range(0,len(nib),2): o.append(nib[k]|nib[k+1]<<4)
    return bytes(o)
blob=bytearray(); rows=[]
for i,s,t in L:
    y=clips[i]; b=enc(y); rows.append((len(blob),len(b)*2,'VIATY'.index(s),t)); blob+=b; print(i,round(len(y)/SR,2),end='  ')
    with open(W+i+'.raw','wb') as f: f.write((y*32000).astype(np.int16).tobytes())
open('voices.bin','wb').write(blob)
open('voices.h','w').write('/* made by mkvoice.py */\nenum { '+', '.join('V_'+l[0] for l in L)+', NVOICE };\nstatic const struct { int off, len, who; const char *t; } VO[NVOICE] = {\n'+''.join('  { %d, %d, %d, "%s" },\n'%r for r in rows)+'};\nstatic const int ima_st[89] = { '+','.join(map(str,ST))+' };\n')
print('\n',len(L),len(blob))
