"""mkvoice.py <take.json> <transcript.json> ...: cuts the ElevenLabs takes into lines -> voices.bin (IMA ADPCM, 16 kHz) + voices.h.
A take is the status of a creative_generate_speech run, the transcript the status of creative_transcribe_audio on it: its word times say where to cut,
and its words are checked against lines.txt, so a wrong or missing word is seen here.  Only needed when lines.txt changes."""
import json, subprocess, sys, re, numpy as np, os
SR=16000; W='/tmp/voxw/'; os.makedirs(W,exist_ok=True)
L=[l.strip().split('|') for l in open('lines.txt') if l.strip() and l[0]!='#']
norm=lambda s:''.join(c for c in s.lower() if c.isalnum())
clips={}
for ta,tr in zip(sys.argv[1::2],sys.argv[2::2]):
    m=json.load(open(ta))['media'][0]; w=[]; tag=False
    for q in json.load(open(tr))['transcripts'][0]['words']:                           # the times come with the directions, as [softly]: leave those out
        t=q['text']; tag=tag or t.startswith('[')
        if not tag and norm(t): w.append((norm(t),q['start'],q['end']))
        if t.endswith(']'): tag=False
    f=W+m['generation_id']+'.mp3'
    if not os.path.exists(f): subprocess.run(['curl','-sSf','-m','60','-o',f,m['url']],check=True)
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(SR),'-af','highpass=f=140','-f','s16le','-'],capture_output=True,check=True).stdout,dtype=np.int16).astype(np.float32)/32768
    who={'Lauren':'N','Alistair':'C','Nicholas':'K'}[m['voice']['name'].split()[0]]; P=[re.sub(r'\[[^\]]*\]','',q).strip() for q in re.split(r'\[long pause\]',m['prompt'])]; k=0
    for q in P:
        n=len([1 for z in q.split() if norm(z)]); s=w[k:k+n]; got=''.join(z[0] for z in s); hit=[l for l in L if norm(l[2])==norm(q) and l[1]==who]
        if got!=norm(q): print('HEARD',got,'WANTED',norm(q))
        lo=w[k-1][2]+.03 if k else 0; hi=w[k+n][1]-.03 if k+n<len(w) else 1e9; k+=n
        a=int(max(lo,s[0][1]-.25)*SR); b=min(len(x),int(min(hi,s[-1][2]+.9)*SR)); y=x[a:b].copy(); e=np.convolve(np.abs(y),np.ones(320)/320,'same'); on=np.where(e>.010)[0]
        y=y[max(0,on[0]-500):on[-1]+1600]; r=np.sqrt((y[np.abs(y)>.02]**2).mean()); y=np.tanh(y/r*.27)*.95; y[-700:]*=np.linspace(1,0,700); y[:80]*=np.linspace(0,1,80); clips[hit[0][0]]=y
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
    y=clips[i]; b=enc(y); rows.append((len(blob),len(b)*2,'NCK'.index(s),t)); blob+=b; print(i,round(len(y)/SR,2),end='  ')
    with open(W+i+'.raw','wb') as f: f.write((y*32000).astype(np.int16).tobytes())
open('voices.bin','wb').write(blob)
open('voices.h','w').write('/* made by mkvoice.py */\nenum { '+', '.join('V_'+l[0] for l in L)+', NVOICE };\nstatic const struct { int off, len, who; const char *t; } VO[NVOICE] = {\n'+''.join('  { %d, %d, %d, "%s" },\n'%r for r in rows)+'};\nstatic const int ima_st[89] = { '+','.join(map(str,ST))+' };\n')
print('\n',len(L),len(blob))
