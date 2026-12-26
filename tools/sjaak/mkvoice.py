"""mkvoice.py <status.json>: ElevenLabs takes (voice Sjaak 9000) -> robot effects, glitches, the 1961 voice, Daisy Bell -> voices.bin (IMA ADPCM 22 kHz) + voices.h.
status.json = creative_get_flow_run_status of the takes (it has the word times).  Needs ffmpeg, espeak-ng, numpy, scipy.  Only when lines.txt changes."""
import json, os, re, subprocess, sys, numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt, lfilter
SR=32000; W='/tmp/sj/'; os.makedirs(W,exist_ok=True)
J=json.load(open(sys.argv[1])); L=[l.strip().split('|') for l in open('lines.txt') if l.strip() and l[0]!='#']
def norm(s): return ''.join(c for c in s.lower() if c.isalnum())
def plain(t): return re.sub(r'\s+',' ',re.sub(r'\[.*?\]','',t)).strip()
def sh(args,inp=None): return np.frombuffer(subprocess.run(args,input=inp,capture_output=True,check=True).stdout,np.float32).astype(float)
def ff(x,af): return sh(['ffmpeg','-v','error','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-af',af,'-ar',str(SR),'-ac','1','-f','f32le','-'],x.astype(np.float32).tobytes())
def res22(x,to=22050): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-ar',str(to),'-ac','1','-f','f32le','-'],input=x.astype(np.float32).tobytes(),capture_output=True,check=True).stdout,np.float32).astype(float)
def bp(x,a,b): return sosfilt(butter(2,[a,b],'band',fs=SR,output='sos'),x)
def env(x,ms=8): return np.maximum(sosfiltfilt(butter(1,1000/ms/6,fs=SR,output='sos'),np.abs(x)),0)
def rms(x):
    y=x[np.abs(x)>.01*np.abs(x).max()+1e-6]; return np.sqrt(np.mean(y**2))+1e-9
def voc(x,f0,edges,noise,rng,ms=8):
    n=len(x); f=np.broadcast_to(f0,(n,)); ph=np.cumsum(f)/SR; c=2*(ph%1)-1+.5*(2*((ph*1.005)%1)-1)+noise*rng.normal(size=n); y=np.zeros(n)
    for a,b in zip(edges[:-1],edges[1:]): q=bp(c,a,b); y+=q/(np.std(q)+1e-9)*env(bp(x,a,b),ms)
    return y*rms(x)/rms(y)
def vox61(x,f0):
    n=len(x); f=np.broadcast_to(f0,(n,)); ph=np.cumsum(f)/SR; bz=2*(ph%1)-1; nz=np.random.default_rng(1).normal(size=n)*.5; y=np.zeros(n); e=np.geomspace(120,6000,19)
    for a,b in zip(e[:-1],e[1:]): c=bp(bz+(nz if a>2800 else .03*nz),a,b); y+=c/(np.std(c)+1e-9)*env(bp(x,a,b),10)
    y=sosfilt(butter(4,[180,3600],'band',fs=SR,output='sos'),y); y=np.repeat(y[::4],4)[:n]; y=y/rms(y)*.11; return np.round(y*40)/40
def robot(x,rng):
    t=np.arange(len(x))/SR; ring=x*np.sin(2*np.pi*48*t); v=voc(x,58,np.geomspace(90,9000,21),.25,rng); d=int(.0075*SR); a=np.zeros(d+1);a[0]=1;a[d]=-.55; comb=lfilter([1],a,x); comb*=rms(x)/rms(comb)
    v=v/rms(v)*rms(x); y=.62*x+.5*v+.55*ring+.3*comb+.35*sosfilt(butter(2,140,fs=SR,output='sos'),x); return y/rms(y)*.11,v/rms(v)*.13
def beep(f,ms): n=int(SR*ms/1000); return .07*np.sign(np.sin(2*np.pi*f*np.arange(n)/SR))*np.minimum(1,np.minimum(np.arange(n),n-np.arange(n))/60)
def zap(ms,rng): n=int(SR*ms/1000); return bp(rng.normal(size=n),500,7000)*.12*(rng.random(n//200+1)>.4).repeat(200)[:n]
PITCH=2**(-3/12); TEMPO=.97
segs={}
for m in J['media']:
    f=W+m['generation_id']+'.mp3'
    if not os.path.exists(f): subprocess.run(['curl','-sSf','-m','60','-o',f,m['url']],check=True)
    x=sh(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(SR),'-f','f32le','-']); cur=[]; tag=False; out=[]
    for w in m['words']:
        t=w['text']
        if t.startswith('['): tag=True; br='long' in t
        if tag:
            br=br or 'long' in t
            if ']' in t:
                tag=False
                if br and cur: out.append(cur); cur=[]
            continue
        if norm(t): cur.append(w)
    if cur: out.append(cur)
    pend=[(l[0],norm(re.sub('[{}]','',plain(l[3])))) for l in L]
    for s in out:
        k=norm(''.join(w['text'] for w in s)); hit=[i for i,q in pend if q==k]
        if not hit: print('??',k); continue
        segs[next((i for i in hit if i not in segs),hit[0])]=(x,s)      # two lines with the same words: first come, first served
for l in L:
    if l[3][0]=='=':
        k,t=l[3][1:].split(':',1); l[3]=t; x,s=segs[k]; n=norm(t); hit=[(a,b) for a in range(len(s)) for b in range(a+1,len(s)+1) if norm(''.join(w['text'] for w in s[a:b]))==n][0]; segs[l[0]]=(x,s[hit[0]:hit[1]])
print('missing:',[l[0] for l in L if l[0] not in segs])
clips={}
for n,(i,pool,gag,t) in enumerate(L):
    x,s=segs[i]; rng=np.random.default_rng(n+7); toks=plain(t).split(' '); old=[]; on=False
    for q in toks:
        if '{' in q: on=True
        old.append(on)
        if '}' in q: on=False
    toks=[re.sub('[{}]','',q) for q in toks]
    # recorded words -> our tokens (a token can hold several recorded pieces)
    st=[];en=[];k=0
    for q in toks:
        a=''; b0=s[k]['start']
        while k<len(s) and len(a)<len(norm(q)): a+=norm(s[k]['text']); e=s[k]['end']; k+=1
        st.append(b0); en.append(e)
    a=max(0,int((st[0]-.3)*SR)); b=min(len(x),int((en[-1]+.45)*SR)); y=x[a:b].copy(); off=a/SR
    e=np.convolve(np.abs(y),np.ones(640)/640,'same'); act=np.where(e>.008)[0]; lo=max(0,min(act[0],int((st[0]-off)*SR))-500); hi=min(len(y),act[-1]+1600); y=y[lo:hi]; off+=lo/SR
    whisper=rms(y)<.02
    y=y/rms(y)*.1; y[:200]*=np.linspace(0,1,200); y[-600:]*=np.linspace(1,0,600)
    y=ff(y,f"aresample=48000,asetrate={int(48000*PITCH)},aresample=48000,atempo={TEMPO/PITCH:.4f},aresample={SR}")
    pos=lambda T:int(max(0,min(len(y)-1,(T-off)/TEMPO*SR)))
    r,v=robot(y,rng); ws=[pos(T) for T in st]; ws[0]=0                                  # no glitches in here: audio.h makes them while he talks
    j=0
    while j<len(toks):
        if not old[j]: j+=1; continue
        k=j
        while k+1<len(toks) and old[k+1]: k+=1
        e1=ws[k+1] if k+1<len(ws) else len(y); r[ws[j]:e1]=vox61(y[ws[j]:e1],92); j=k+1
    clips[i]=(r,toks,old,[q/SR for q in ws],y)
# ---- Daisy Bell (Harry Dacre, 1892, public domain) in the crude voice, slower and lower to the end ----
def speak(w):
    subprocess.run(['espeak-ng','-v','en-us','-s','150','-p','25','-w',W+'t.wav',w],check=True); q=sh(['ffmpeg','-v','error','-i',W+'t.wav','-ar',str(SR),'-ac','1','-f','f32le','-']); k=np.flatnonzero(np.abs(q)>.01); return q[k[0]:k[-1]+1]
S=[("day",67,3,"Dai-"),("zee",64,3,"sy,"),("day",60,3,"Dai-"),("zee",55,3,"sy,"),("give",57,1,"give"),("me",59,1,"me"),("your",60,1,"your"),("ann",57,2,"an-"),("sir",60,1,"swer,"),("doo",55,5,"do."),(None,0,1,""),
   ("I'm",62,3,"I'm"),("haff",67,3,"half"),("cray",64,3,"cra-"),("zee",60,3,"zy,"),("all",57,1,"all"),("for",59,1,"for"),("the",60,1,"the"),("love",62,2,"love"),("of",64,1,"of"),("you",62,6,"you.")]
o=[np.zeros(int(.3*SR))]; tk=[];tm=[];P=len(o[0])
for i,(w,m,b,sy) in enumerate(S):
    u=max(0,i/(len(S)-1)-.25)**1.5; l=int(SR*.29*b*(1+2*u))
    if w is None: o.append(np.zeros(l)); P+=l; continue
    q=speak(w); D=int(l*.94); r=len(q)/D; c=[]
    while r<.5: c.append('atempo=0.5'); r/=.5
    while r>2: c.append('atempo=2'); r/=2
    q=ff(q,','.join(c+[f'atempo={r:.4f}'])); q=np.pad(q,(0,max(0,D-len(q))))[:D]; f=np.full(D,440*2**((m-14-12*u-69)/12))
    if i==len(S)-1: f=f*np.geomspace(1,.35,D)
    tk.append(sy); tm.append(P/SR); o+=[vox61(q,f),np.zeros(l-D)]; P+=l
clips['zz']=(np.concatenate(o),tk,[True]*len(tk),tm,None); L.append(['zz','SONG','SONG',''])
ST=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IX=[-1,-1,-1,-1,2,4,6,8]
import ctypes
open(W+'enc.c','w').write('static const int ST[]={%s},IX[]={%s};void enc(const int*y,int n,unsigned char*o){int p=0,i=0,k;for(k=0;k<n;k++){int s=ST[i],d=y[k]-p,c=d<0?8:0,q,e;d=d<0?-d:d;q=d*4/s;if(q>7)q=7;c|=q;e=(s>>3)+(q&4?s:0)+(q&2?s>>1:0)+(q&1?s>>2:0);p+=c&8?-e:e;p=p>32767?32767:p<-32768?-32768:p;i+=IX[q];i=i<0?0:i>88?88:i;if(k&1)o[k>>1]|=c<<4;else o[k>>1]=c;}}'%(','.join(map(str,ST)),','.join(map(str,IX))))
subprocess.run(['gcc','-O2','-shared','-fPIC','-o',W+'enc.so',W+'enc.c'],check=True); C_=ctypes.CDLL(W+'enc.so')
def enc(y):
    q=(y*32000).astype(np.int32); o=np.zeros((len(q)+1)//2,np.uint8); C_.enc(q.ctypes.data_as(ctypes.c_void_p),len(q),o.ctypes.data_as(ctypes.c_void_p)); return o.tobytes()
def finish(y,drive):
    y=sosfilt(butter(2,55,'high',fs=SR,output='sos'),y); y=np.tanh(y/rms(y)*.1*drive)*1.05; return y*min(1.9,.97/np.abs(y).max())
MAP=str.maketrans({'\u00e9':'\x7f','\u00e8':'\x80','\u00eb':'\x81','\u20ac':'\x82'})
def cstr(s): return ''.join(c if 32<=ord(c)<127 and c not in '"\\' else '\\%03o'%ord(c) for c in s.translate(MAP))
blob=bytearray(); rows=[]; WT=[]; full=[]; tot=0
for i,pool,gag,t in L:
    y,tk,old,wt,dry=clips[i]; y=finish(y,2.6); b=enc(res22(y)); o2=len(blob)
    if dry is not None: d=finish(dry,1.5); d=d*min(rms(y)/rms(d),.98/np.abs(d).max()); blob+=enc(res22(d,11025))[:len(b)//2+1].ljust(len(b)//2+1,b'\0')      # his voice without the robot, same clock, half the rate
    y=res22(y); rows.append((len(blob),o2,len(b)*2,'P_'+pool,'G_'+gag,len(WT),len(tk),' '.join(('~' if q else '')+w for w,q in zip(tk,old)))); WT+=[int(T*100) for T in wt]; blob+=b; tot+=len(y)/22050; full.append(y); full.append(np.zeros(8000)); print(i,round(len(y)/22050,1),end='  ')
open('voices.bin','wb').write(blob)
pools=list(dict.fromkeys(l[1] for l in L)); gags=list(dict.fromkeys(l[2] for l in L))
open('voices.h','w').write('/* made by mkvoice.py */\nenum { '+', '.join('P_'+p for p in pools)+', NPOOL };\nenum { '+', '.join('G_'+g for g in gags)+', NGAG };\nenum { '+', '.join('V_'+l[0] for l in L)+', NVOICE };\nstatic const struct { int off, dry, len, pool, gag, w0, nw; const char *t; } VO[NVOICE] = {\n'+''.join('  { %d, %d, %d, %s, %s, %d, %d, "%s" },\n'%(r[:7]+(cstr(r[7]),)) for r in rows)+'};\nstatic const uint16_t WT[] = { '+','.join(map(str,WT))+' };\nstatic const int ima_st[89] = { '+','.join(map(str,ST))+' };\n')
np.concatenate(full).astype(np.float32).tofile(W+'all.raw'); print('\n',len(L),len(blob),round(tot),'s')
