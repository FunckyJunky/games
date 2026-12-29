"""lib.py - sound and word helpers for error.offline. All work happens at 44100 Hz mono float; the app gets 22050 Hz mono mp3."""
import json,os,re,struct,subprocess,sys,difflib,numpy as np
from PIL import Image,ImageDraw,ImageFont
SR=44100;HERE=os.path.dirname(os.path.abspath(__file__));ROOT=os.path.dirname(HERE)
CACHE=os.path.expanduser('~/.cache/erroroffline')
F=ImageFont.truetype(ROOT+'/assets/jersey-10.ttf',1400/75)
def site_opk():
    """the OPK that is on the site now. Over 25 MiB it is only there in parts (public/funkey/opkparts): then they are joined in the cache first"""
    P=os.path.join(ROOT,'../../public/funkey');f=P+'/opk/erroroffline.opk'
    if os.path.exists(f):return f
    a=next(p for p in json.load(open(P+'/catalog.json'))['programs'] if p['id']=='erroroffline');os.makedirs(CACHE,exist_ok=True);o=CACHE+'/site.opk';b=b''.join(open(f'{P}/{x["path"]}','rb').read() for x in a['parts'])
    import hashlib;assert hashlib.sha256(b).hexdigest()==a['sha256'],'the parts of the OPK do not fit together';open(o,'wb').write(b);return o
def load(f):
    v=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout,'f4').copy()
    assert len(v),'no sound in '+f
    return v
def enc(v,out,kb=48,lufs=-16,af=''):
    """constant bitrate, no bit reservoir, no header frame: the app can jump to any moment"""
    a=(af+',' if af else '')+(f'loudnorm=I={lufs}:TP=-1.5:LRA=11' if lufs is not None else 'anull')
    subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-af',a,'-ar','22050','-ac','1','-c:a','libmp3lame','-b:a',f'{kb}k','-reservoir','0','-write_xing','0','-id3v2_version','0','-map_metadata','-1',out],input=np.asarray(v,'f4').tobytes(),check=True)
def reenc(src,out,kb=48):
    subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-ar','22050','-ac','1','-c:a','libmp3lame','-b:a',f'{kb}k','-reservoir','0','-write_xing','0','-id3v2_version','0','-map_metadata','-1',out],check=True)
def rms(s):
    z=s[np.abs(s)>.01];return float(np.sqrt((z**2).mean())) if len(z) else 1.
def level(s,to=.16):return s*(to/rms(s))
def plain(t):return re.sub(r'\s+',' ',re.sub(r'\[[^\]]*\]','',t)).strip()
def norm(t):return re.sub(r'[^\w]','',t.lower())
def sheet(rows):
    """one caption card: 240x38, every word its own number"""
    a=np.zeros((38,240),'u1');n=1;ys=[11] if len(rows)==1 else [1,18]
    for r,y in zip(rows,ys):
        x=(240-F.getlength(' '.join(r)))//2
        for w in r:
            im=Image.new('1',(240,38));d=ImageDraw.Draw(im);d.fontmode='1';d.text((int(x),y-1),w,font=F,fill=1);a[np.array(im)]=n;n+=1;x+=round(F.getlength(w+' '))
    return a
def cards(W,tail=.7):
    """W: (word, start, end[, who]) -> cards [(rows, times, who)] of at most two lines, one speaker each"""
    C=[];cur=[[]];ts=[];who=None;last=0
    def fl():
        nonlocal cur,ts
        if ts:C.append((cur,ts,who))
        cur=[[]];ts=[]
    for q in W:
        x,a,b=q[:3];k=q[3] if len(q)>3 else 0
        if ts and (k!=who or a-last>.75 or len(ts)>=19):fl()
        who=k;last=b
        if F.getlength(' '.join(cur[-1]+[x]))>222:
            if len(cur)==2:fl()
            else:cur.append([])
        cur[-1].append(x);ts.append((a,b))
        if x[-1] in '.?!' and len(ts)>3 and not x.endswith('...'):fl()
    fl();return C
def packcaps(C,tail=.7,extra=()):
    """-> bytes: count, then per card start, end, words, 20 times; then the bitmaps. extra: ready cards (start,end,times,bitmap,who)"""
    R=[]
    for r,t,k in C:R.append((t[0][0]-.05,t[-1][1]+tail,[a for a,_ in t],sheet(r),k))
    R+=list(extra);R.sort(key=lambda r:r[0]);assert len(R)<=96,'more than 96 caption cards: %d'%len(R)
    h=struct.pack('i',len(R));s=b'';who=[]
    for q,(a,e,w,bm,k) in enumerate(R):
        if q+1<len(R):e=min(e,R[q+1][0]-.02)
        h+=struct.pack('ffi20f',a,e,len(w),*(list(w)+[0]*(20-len(w))));s+=bm.tobytes();who.append(k)
    return h,s,who
def retext(raw,paras):
    """put the written words on the heard times: the script decides the spelling, the recording decides the moments"""
    want=[w for p in paras for w in plain(p).split()];have=[norm(w[0]) for w in raw];sm=difflib.SequenceMatcher(None,[norm(w) for w in want],have,autojunk=False);T=[None]*len(want)
    for i,j,n in sm.get_matching_blocks():
        for k in range(n):T[i+k]=(raw[j+k][1],raw[j+k][2])
    ok=sum(t is not None for t in T)/max(1,len(T));i=0
    while i<len(T):
        if T[i] is None:
            j=i
            while j<len(T) and T[j] is None:j+=1
            a=T[i-1][1] if i else (T[j][0]-.3*(j-i) if j<len(T) else 0);b=T[j][0] if j<len(T) else a+.3*(j-i);st=max(.04,(b-a)/(j-i))
            for k in range(i,j):T[k]=(a+st*(k-i),a+st*(k-i+1))
            i=j
        else:i+=1
    out=[];i=0
    for p in paras:
        n=len(plain(p).split());out.append([(w,)+T[i+k] for k,w in enumerate(plain(p).split())]);i+=n
    return out,ok
def split(take):
    """a take (dir entry made by fetch.py) -> per paragraph (sound, words with times from its own start)"""
    p=CACHE+'/takes/'+take;m=json.load(open(p+'.json'));v=load(p+'.mp3');raw=[];tag=0
    for w in m['words']:
        t=w['text'].strip()
        if w.get('type','word')!='word' or not t:continue
        if t.startswith('[') or tag:tag=0 if t.endswith(']') else 1;continue
        raw.append((t,w['start'],w['end']))
    out,ok=retext(raw,m['paras']);assert ok>.7,f'{take}: only {ok:.0%} of the words were heard as written; listen or record again'
    e=np.convolve(v**2,np.ones(900)/900,'same');cut=[0]
    for a,b in zip(out,out[1:]):
        lo=max(0,int((a[-1][2]-.05)*SR));hi=max(int((b[0][1]+.02)*SR),lo+800);cut.append(lo+int(e[lo:hi].argmin()))
    cut.append(len(v));res=[]
    for k,o in enumerate(out):
        s=v[cut[k]:cut[k+1]].copy();f=200;s[:f]*=np.linspace(0,1,f);s[-f:]*=np.linspace(1,0,f);res.append((s,[(t,a-cut[k]/SR,b-cut[k]/SR) for t,a,b in o]))
    return res
def trim(s,w,pre=.08,post=.22):
    z=np.flatnonzero(np.abs(s)>.012);a=max(0,min(w[0][1]-pre,z[0]/SR-.04));b=min(len(s)/SR,max(w[-1][2]+post,z[-1]/SR+.09));return s[int(a*SR):int(b*SR)].copy(),[(x,p-a,q-a) for x,p,q in w]
def fadeio(s,f=300):
    s=s.copy();f=min(f,len(s)//2);s[:f]*=np.linspace(0,1,f);s[-f:]*=np.linspace(1,0,f);return s
def loop(m,N,x=1.5):
    """repeat music to N samples with soft joins"""
    x=int(x*SR);m=m[:max(len(m)-int(2*SR),x*3)];B=m.copy()
    while len(B)<N:
        n=m.copy();n[:x]*=np.linspace(0,1,x);B[-x:]*=np.linspace(1,0,x);z=np.zeros(len(B)+len(n)-x,'f4');z[:len(B)]+=B;z[-len(n):]+=n;B=z
    return B[:N].copy()
def talkenv(v,sec=.5):
    k=int(sec*SR);c=np.cumsum(np.concatenate([np.zeros(k),np.clip(np.abs(v)*20,0,1),np.zeros(k)]));return np.clip(((c[k:]-c[:-k])/k)[k//2:k//2+len(v)]*2,0,1)
def mouth(tracks,T):
    m=SR//12;n=int(T*12);o=''
    for i in range(n):
        q=0
        for b,v in enumerate(tracks):
            s=v[i*m:(i+1)*m]
            if len(s) and np.sqrt((s**2).mean())>.05:q|=1<<b
        o+=chr(48+q)
    return o
# ---------- text for the screen: only letters that the font has
EX={'é':0,'ë':1,'ï':2,'ö':3,'ü':4,'è':5,'á':6,'ó':7,'ç':8,'ê':9,'à':10,'É':11,'€':12,'í':13,'ú':14,'ñ':15}
def cs_(s):
    if s is None:return '0'
    o=''
    for c in s.replace('’',"'").replace('‘',"'").replace('“','"').replace('”','"').replace('–','-').replace('—','-').replace('…','...').replace('°','\x7f'):
        if c in EX:o+='\\%03o'%(128+EX[c])
        elif c in '"\\':o+='\\'+c
        elif 32<=ord(c)<127:o+=c
        elif c=='\x7f':o+='\\177'
        else:sys.exit(f'the screen font has no {c!r} (in {s!r})')
    return '"'+o+'"'
ar=lambda l:'{'+','.join(cs_(x) for x in l)+'}'
