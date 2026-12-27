#!/usr/bin/env python3
"""make.py : day/day.json + the takes in the cache -> build/data (sound, day.bin) and day.gen.h. Run after fetch.py."""
import datetime,shutil,random,itertools
from lib import *
D=json.load(open(ROOT+'/day/day.json'));B=ROOT+'/build/data';shutil.rmtree(B,ignore_errors=True);os.makedirs(B);date=D['date'];dt=datetime.date.fromisoformat(date)
PRE=D.get('premade','');MD=['januari','februari','maart','april','mei','juni','juli','augustus','september','oktober','november','december'];WD=['maandag','dinsdag','woensdag','donderdag','vrijdag','zaterdag','zondag']
# ---------- the blob: font, maps, caption cards
blob=bytearray();H=[];IDX={}
def add(b):
    while len(blob)%4:blob.append(0)
    a=len(blob);blob.extend(b);return a
b=bytearray()
for c in range(32,144):
    ch='°' if c==127 else [k for k,v in EX.items() if v==c-128][0] if c>127 else chr(c);im=Image.new('1',(16,20));ImageDraw.Draw(im).fontmode='1';d=ImageDraw.Draw(im);d.fontmode='1';d.text((0,-1),ch,font=F,fill=1);b+=struct.pack('B3x',round(F.getlength(ch)))+np.packbits(np.array(im),axis=1).tobytes()
H.append('#define D_FONT %d'%add(bytes(b)))
for n,f in(('LAND','land'),('NL','nl'),('SUN','sunda')):H.append('#define D_%s %d'%(n,add(open(ROOT+f'/assets/{f}.bin','rb').read())))
def dur(f):return float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',f],capture_output=True,text=True).stdout)
def track(n,caps=None,length=None):
    f=f'{B}/{n}.mp3';IDX[n]={'len':length or (dur(f) if os.path.exists(f) else 0),'t':0,'b':0}
    if caps:
        h,s=caps[:2];IDX[n]['t']=add(h);IDX[n]['b']=add(s);IDX[n]['nt']=len(h);IDX[n]['nb']=len(s)
_s={}
def para(take,i):
    t=take if os.path.exists(CACHE+'/takes/'+take+'.json') and take in json.load(open(ROOT+'/assets/fixed.json'))['takes'] else date+'-'+take
    if t not in _s:_s[t]=split(t)
    return trim(*_s[t][i])
def prepack(k):return open(f'{PRE}/{k}.capt','rb').read(),open(f'{PRE}/{k}.capb','rb').read()
def clip(n,src,pad=.25,af=''):
    """one voice clip with captions: [take, paragraph(s)...], or pre:name from day one"""
    if isinstance(src,str) and src.startswith('pre:'):
        k=src[4:];reenc(f'{PRE}/web/{k}.mp3',f'{B}/{n}.mp3');track(n,prepack(k));return
    V=[np.zeros(int(pad*SR),'f4')];W=[];t=pad
    for i in src[1:]:
        s,w=para(src[0],i);s=fadeio(level(s));W+=[(x,a+t,b+t) for x,a,b in w];V+=[s,np.zeros(int(.35*SR),'f4')];t+=len(s)/SR+.35
    enc(np.concatenate(V),f'{B}/{n}.mp3',af=af);track(n,packcaps(cards(W)))
C=D['clips']
for k,src in enumerate(C['paper']):clip(f'K{k}',src)
if D.get('diary_sound'):pass
clip('D1',C['diary'])
for k in range(2,6): # the older pages keep the voice they got on their own day
    p=f'{CACHE}/prev/D{k-1}'
    if PRE:clip(f'D{k}',f'pre:d{k}')
    elif os.path.exists(p+'.mp3'):shutil.copy(p+'.mp3',f'{B}/D{k}.mp3');track(f'D{k}',(open(p+'.capt','rb').read(),open(p+'.capb','rb').read()))
    else:sys.exit('no sound for diary page %d: run pipe/prev.py first'%k)
clip('KS',C['treasure']);clip('BR',C['letter'])
# ---------- the radio play: Harmen, with an optional bed of sound under him
pl=C['play'];MARKS0=[]
if isinstance(pl,str):clip('HO',pl)
else:
    s=[];W=[];t=1.2
    for i in pl['paras']:
        a,w=para(pl['take'],i);a=fadeio(level(a,.16));W+=[(x,p+t,q+t) for x,p,q in w];s.append((t,a));t+=len(a)/SR+pl.get('gap',.7)
    N=int((t+1.5)*SR);v=np.zeros(N,'f4')
    for q,a in s:v[int(q*SR):int(q*SR)+len(a)]+=a[:N-int(q*SR)]
    if pl.get('bed'):
        m=loop(load(f'{CACHE}/takes/{date}-{pl["bed"]}.mp3'),N);m*=pl.get('bed_level',.05)/np.sqrt((m**2).mean());m*=1-.5*talkenv(v);f=SR;m[:f]*=np.linspace(0,1,f);m[-2*f:]*=np.linspace(1,0,2*f);v=v+m
    enc(v,f'{B}/HO.mp3');track('HO',packcaps(cards(W)))
    for name,w in pl.get('marks',{}).items(): # {"LICHT":["licht",1]}: the first time that word is heard becomes HO_LICHT
        w,n=w if isinstance(w,list) else (w,1);at=[a for x,a,_ in W if norm(x)==norm(w)];assert len(at)>=n,f'play: mark {name}: no word {w!r} ({n})';MARKS0.append('#define HO_%s %.2ff'%(name,at[n-1]))
# ---------- the sound walk: a loop without a seam
w=C['walk']
if w.startswith('pre:'):reenc(f'{PRE}/web/{w[4:]}.mp3',f'{B}/WALK.mp3')
else:
    m=load(f'{CACHE}/takes/{date}-{w}.mp3');x=int(1.0*SR);y=m[:-x].copy();y[:x]=y[:x]*np.linspace(0,1,x)+m[-x:]*np.linspace(1,0,x);enc(y,f'{B}/WALK.mp3',lufs=-20)
track('WALK')
# ---------- small clips of today that live in one file: the question, its three answers, the greeting
def sprite(items,out):
    o=[np.zeros(int(.2*SR),'f4')];t=.2;A=[];L=[]
    for take,i in items:
        s,_=para(take,i);s=fadeio(level(s,.14));A.append(t);L.append(len(s)/SR);o+=[s,np.zeros(int(.2*SR),'f4')];t+=len(s)/SR+.2
    enc(np.concatenate(o),out,lufs=None);return A,L
A,L=sprite([C['question']]+C['replies']+[C['hello']],f'{B}/dv.mp3')
H.append('static const float DVA[5]={%s},DVL[5]={%s};'%(','.join('%.3ff'%a for a in A),','.join('%.3ff'%a for a in L)))
for f in('vo','vq','rb','kl'):shutil.copy(ROOT+f'/assets/{f}.mp3',f'{B}/{f}.mp3') # remarks, the hundred questions, radio talk: made by vo_fixed.py and vq.py
# ---------- films: time machine (voice apart from the music) and documentary (one mix)
MARKS=MARKS0
def film(key,n,cfg):
    """parts one after another; every part starts with a moment without words. cfg: take, music, parts, lead (seconds of silence before each part's words), tail, fx [[sound, take-word, offset, gain]]"""
    t=0;S=[];place=[];W=[]
    for k,_ in enumerate(cfg['parts']):
        S.append(t);q=t+(cfg.get('lead') or [1.4]+[1.0]*20)[k];ids=(cfg.get('paras') or [[i] for i in range(len(cfg['parts']))])[k]
        for c,i in enumerate(ids):
            s,w=para(cfg['take'],i);q+=c and cfg.get('between',.8);place.append((q,s));W+=[(x,a+q,b+q) for x,a,b in w];q+=len(s)/SR
        t=q+(cfg.get('tail',2.6) if k==len(cfg['parts'])-1 else cfg.get('after',.7))
    N=int(t*SR);v=np.zeros(N,'f4')
    for q,s in place:i=int(q*SR);s=fadeio(level(s));v[i:i+len(s)]+=s[:N-i]
    for name,word,off,gain in cfg.get('fx',[]):
        at=next((a for x,a,_ in W if norm(x)==norm(word)),None);assert at is not None,f'{key}: the word {word!r} for the sound {name} is not in the text'
        s=load(f'{CACHE}/takes/{date}-{name}.mp3');s=s/np.abs(s).max()*gain;i=max(0,int((at+off)*SR));v[i:i+len(s)]+=s[:max(0,N-i)]
    for name,word in cfg.get('marks',{}).items():
        at=next((a for x,a,_ in W if norm(x)==norm(word)),None);assert at is not None,f'{key}: mark {name}: no word {word!r}';MARKS.append('#define %s_%s %.2ff'%(key,name,at))
    return S+[t],v,W
for key,out in(('tm','TM'),('dc','DC')):
    c=D[key]
    if PRE:
        S={'tm':[0,9.3,20.9,26.7,36,45.5,55],'dc':[0,7.26,16.752,27.184,39.442,52.861,63.278,69.767,82.456]}[key]
        if key=='tm':
            reenc(f'{PRE}/web/tm.mp3',f'{B}/TM.mp3');reenc(f'{PRE}/web/tmm.mp3',f'{B}/TMM.mp3')
            L=[l.split() for l in open(f'{PRE}/tm_cap.txt').read().split('\n')[1:] if l.strip()];h=struct.pack('i',len(L))
            for l in L:z=[float(x) for x in l[3:]]+[0]*20;h+=struct.pack('ffi20f',float(l[0]),float(l[1]),int(l[2]),*z[:20])
            track('TM',(h,open(f'{PRE}/tm_cap.bin','rb').read()))
        else:reenc(f'{PRE}/web/dc.mp3',f'{B}/DC.mp3');track('DC',prepack('dcg'))
    else:
        S,v,W=film(key.upper(),out,c);m=load(f'{CACHE}/takes/{date}-{c["music"]}.mp3');m=loop(m,len(v)) if len(m)<len(v) else m[:len(v)].copy();m*=.10/np.sqrt((m**2).mean());m[:SR]*=np.linspace(0,1,SR);m[-int(2.5*SR):]*=np.linspace(1,0,int(2.5*SR))
        if key=='tm':enc(v,f'{B}/TM.mp3');enc(m*.6,f'{B}/TMM.mp3',lufs=None)
        else:enc(v+m*(1-.62*talkenv(v)),f'{B}/DC.mp3')
        track(out,packcaps(cards(W)))
    a='TS' if key=='tm' else 'DS';H.append('#define %s %d\n#define %s %.3ff\nstatic const float %s[]={%s};\nstatic const char*%s[]=%s;'%('TN_' if key=='tm' else 'DN',len(S)-1,'TTOT' if key=='tm' else 'DTOT',S[-1],a,','.join('%.3ff'%x for x in S),'TNM' if key=='tm' else 'DNM',ar(c['parts'])))
# ---------- the song, in two tracks that run side by side: music (SOM) and singing (SOV); SO is the whole song, for its own screen
import hashlib
if PRE:song=f'{PRE}/song.mp3'
else:song=f'{CACHE}/takes/{date}-{C["song"]}.mp3'
hs=hashlib.md5(open(song,'rb').read()).hexdigest()[:10];m,v=f'{CACHE}/{hs}-m.wav',f'{CACHE}/{hs}-v.wav'
if not os.path.exists(v):subprocess.run([sys.executable,HERE+'/stems.py',song,m,v],check=True)
sm,sv=load(m),load(v);g=.13/np.sqrt(((sm+sv)**2).mean());enc((sm+sv)*g*1.15,f'{B}/SO.mp3',lufs=None);enc(sm*g,f'{B}/SOM.mp3',lufs=None);enc(sv*g,f'{B}/SOV.mp3',lufs=None);SOLEN=len(sm)/SR
if PRE:
    LY=[l.split() for l in open(f'{PRE}/lyr.txt').read().split('\n') if l.strip()];BM=np.fromfile(f'{PRE}/lyr.bin','u1').reshape(-1,38,240);LYC=[(float(l[0]),float(l[1]),[float(x) for x in l[3:]],bm,2) for l,bm in zip(LY,BM)]
    LT_=["Zaterdag, de lucht is grijs","de wind neemt alle meeuwen mee op reis","tweede kerstdag, niemand hoeft op tijd","de haven slaapt, de zee is wijd","Wind boven Den Helder","en ik loop langzaam mee","tien graden en een wolkendek","en al die ruimte van de zee"]
else:
    j=json.load(open(f'{CACHE}/takes/{date}-{C["song"]}.json'));raw=[(w['text'].strip(),w['start'],w['end']) for w in j['words'] if w.get('type','word')=='word' and w['text'].strip() and w['text'].strip()[0] not in '[(']
    ps=[(a+' '+b).strip() for a,b in j['lyrics']];out,ok=retext(raw,ps);assert ok>.5,f'only {ok:.0%} of the lyrics were sung as written';LYC=[];LT_=ps
    for (a,b),w in zip(j['lyrics'],out):LYC.append((w[0][1]-.3,w[-1][2]+.8,[x[1] for x in w],sheet([a.split()]+([b.split()] if b else [])),2))
track('SO',packcaps([],extra=LYC),SOLEN);H.append('#define SOLEN %.3ff\ntypedef struct{float a,b;const char*s;}Ly;static const Ly LY[]={%s};\n#define NLY %d'%(SOLEN,','.join('{%.2ff,%.2ff,%s}'%(c[0],c[1],cs_(t)) for c,t in zip(LYC,LT_)),len(LYC)))
# ---------- the record box of the radio: songs of earlier mornings (cache/lib, filled by prev.py), newest first; the song of today comes on top by itself
LIB=json.load(open(f'{CACHE}/lib/lib.json')) if os.path.exists(f'{CACHE}/lib/lib.json') else []
if len(LIB)<4: # the very first records
    fx=json.load(open(ROOT+'/assets/fixed.json'))['takes'];os.makedirs(CACHE+'/lib',exist_ok=True)
    for k in('koffie','bus','meeuw','sneeuw'):
        t=fx['lied-'+k];j=json.load(open(f'{CACHE}/takes/lied-{k}.json'));raw=[(w['text'].strip(),w['start'],w['end']) for w in j['words'] if w.get('type','word')=='word' and w['text'].strip()];ps=[a+' '+b for a,b in t['lyrics']];out,ok=retext(raw,ps);assert ok>.6
        s=load(f'{CACHE}/takes/lied-{k}.mp3');s=s*.13*1.15/np.sqrt((s**2).mean());enc(s,f'{CACHE}/lib/{k}.mp3',32,lufs=None);LIB.append({'f':k+'.mp3','name':t['name'],'date':'','len':len(s)/SR,'lines':[[round(w[0][1]-.3,2),round(w[-1][2]+.8,2),x] for w,x in zip(out,[a+' '+b for a,b in t['lyrics']])]})
    json.dump(LIB,open(f'{CACHE}/lib/lib.json','w'),ensure_ascii=False)
LIB=LIB[:14];ll=[]
for i,x in enumerate(LIB):shutil.copy(f'{CACHE}/lib/{x["f"]}',f'{B}/L{i}.mp3')
off=[0]
for x in LIB:ll+=x['lines'];off.append(len(ll))
H.append('#define NLIB %d\ntypedef struct{const char*n;float len;int a,b;}Rec;static const Rec LIBR[NLIB+1]={%s,{0,0,0,0}};\nstatic const Ly LIBY[]={%s};\n#define DAY_SONG %s'%(len(LIB),','.join('{%s,%.2ff,%d,%d}'%(cs_(x['name']),x['len'],off[i],off[i+1]) for i,x in enumerate(LIB)),','.join('{%.2ff,%.2ff,%s}'%(a,b,cs_(s)) for a,b,s in ll),cs_(D['song']['name'])))
# ---------- the radio show: two voices, a bed of music, the song inside it
if PRE:
    reenc(f'{PRE}/web/sh.mp3',f'{B}/SH.mp3',40);track('SH',prepack('sh'));H.append(open(f'{PRE}/show.h').read().strip())
else:
    import show;h,caps,v=show.show(D,date,para,sm*g+sv*g,LYC,D['show']);enc(v,f'{B}/SH.mp3',40);track('SH',caps);H.append(h)
# ---------- the way in
if PRE:
    reenc(f'{PRE}/web/i{D["arrival"]}.mp3',f'{B}/IA.mp3');track('IA',prepack(f'i{D["arrival"]}'));s=open(f'{PRE}/intro.h').read();row=s[s.index('IV[5]={\n')+8:].split('},\n')[D['arrival']].rstrip('};\n');H.append('typedef struct{float b,a,c,h,g,l,end;const char*who,*mo;}Intro;\nstatic const Intro IVD='+row+'};')
elif D['arrival']<5: # one of the ready-made ways in: only when a new one could not be made
    import gzip;k=D['arrival'];shutil.copy(ROOT+f'/assets/arrivals/{k}.mp3',f'{B}/IA.mp3');z=gzip.decompress(open(ROOT+f'/assets/arrivals/{k}.cap.gz','rb').read());n=struct.unpack('i',z[:4])[0];track('IA',(z[4:4+n],z[4+n:]))
    H.append('typedef struct{float b,a,c,h,g,l,end;const char*who,*mo;}Intro;\nstatic const Intro IVD='+json.load(open(ROOT+f'/assets/arrivals/{k}.json'))['row']+'};')
else:
    import show;h,caps,v=show.arrival(D,date,para,f'{CACHE}/takes/{date}-');enc(v,f'{B}/IA.mp3');track('IA',caps);H.append(h)
H.append('#define DAY_IV %d'%D['arrival'])
# ---------- words and numbers of the day
NUM=(dt-datetime.date(2000,1,1)).days;c=D['code'];q=D['question'];T=D['treasure'];R=D['riddle'];Y=D.get('riddle_yesterday')
H+=['#define DAY_DATE %s'%cs_(date),'#define DAY_NUM %d'%NUM,'#define DAY_DOW %d'%((dt.weekday()+1)%7),'#define DAY_SHORT %s'%cs_('%d %s'%(dt.day,MD[dt.month-1][:3])),'#define DAY_SHORTY %s'%cs_('%s %d %s'%(WD[dt.weekday()][:2],dt.day,MD[dt.month-1])),
 '#define CODE "%s-%s-%s"\n#define CODE_A %s\n#define CODE_B %s\n#define CODE_C %s'%(*c,*c),'#define DAY_HI0 %s\n#define DAY_HI1 %s'%(cs_(D['hello'][0]),cs_(D['hello'][1])),
 'typedef struct{const char*h[2];int pic;const char*b[8];}Page;\nstatic const Page PG[]={%s};\n#define NP %d'%(','.join('{%s,%d,%s}'%(ar(p['head']),-1 if p['pic'] is None else p['pic'],ar(p['body'])) for p in D['paper']),len(D['paper'])),
 '#define DAY_STARTIP %s'%cs_(D['star_tip']),'static const char*LT[8]=%s;static const float LTT[8]={%s};'%(ar(D['letter']['lines']),','.join('%.2ff'%x for x in D['letter']['at'])),
 '#define DAY_PLAY %s\n#define DAY_PLAYSUB %s'%(cs_(D['play']['title']),cs_(D['play']['sub'])),
 'static const char*RID[4]=%s,*RIDA[3]=%s;\n#define RIDG %d\n#define RIDY %s\n#define RIDYG %d'%(ar((R['lines']+['','',''])[:3]+[R['ask']]),ar(R['answers']),R['good'],cs_(Y['solution']) if Y else '""',Y['good'] if Y else -2),
 '#define DAY_PUZ %d\n#define DAY_SLIDE %s'%(D['puzzle'],cs_(D['slide_done'])),'#define TRN %d'%(T['n']-1),
 'static const char*BN[7]=%s,*BD[7]=%s;'%(ar([(T['all']+[['','']]*7)[i][0] for i in range(7)]),ar([(T['all']+[['','']]*7)[i][1] for i in range(7)])),
 '#define DAY_SET %d'%T['set'],'#define DAY_PLACE %s\n#define DAY_PLACELINE %s'%(cs_(D['walk']['place']),cs_(D['walk']['line'])),
 'static const char*DAY_TODAY[2]=%s;'%ar(D['diary']['today']),'static const char*DT[6]={%s};'%','.join(cs_('%s %d %s'%(WD[z.weekday()],z.day,MD[z.month-1])) for z in [dt]+[datetime.date.fromisoformat(b[0]) for b in D['diary']['before']]),
 'static const char*DX[6][3]={{"","",""},%s};'%','.join(ar(b[1]) for b in D['diary']['before']),'#define DAY_DD %s'%','.join('dd_'+b[0].replace('-','') for b in D['diary']['before']),
 'static const char*DAY_Q[2]=%s,*DAY_QA[3]=%s,*DAY_QR[3][2]={%s};\n#define DAY_QTAG %s'%(ar(q['ask']),ar(q['answers']),','.join(ar(x) for x in q['reply']),cs_(q['tag'])),
 'static const char*RNM[]=%s,*DAY_TAG[4]=%s,*DAY_SRC[4]=%s;'%(ar(D['show']['parts']),ar(D['show']['tags']),ar(D['show']['sources'])),
 'typedef struct{int day;signed char d,n,hi,lo;}Sky;static const Sky SKYF[]={%s};\n#define NSKY %d'%(','.join('{%d,%s}'%((datetime.date.fromisoformat(k)-datetime.date(2000,1,1)).days,','.join(map(str,v))) for k,v in D['weather'].items()),len(D['weather']))]+MARKS
import levels
H.append('static const char*LV[3]={%s};'%','.join('"%s"'%l for l in (D.get('levels') or levels.make(NUM))))
names=['K0','K1','K2','K3','K4','D1','D2','D3','D4','D5','KS','BR','HO','TM','DC','SH','IA','SO','WALK','POD']
H.append('enum{S_NONE,%s,S_NTRK};\ntypedef struct{const char*f;int t,b;float len;}Trk;\nstatic const Trk TR_[]={{0,0,0,0},%s};'%(','.join('S_'+n for n in names),','.join('{"%s",%d,%d,%.3ff}'%(n+'.mp3',IDX[n]['t'],IDX[n]['b'],IDX[n]['len']) if n in IDX else '{0,0,0,0}' for n in names)))
H.append('#define D_LEN %d'%len(blob));open(B+'/day.bin','wb').write(blob);json.dump({'date':date,'tracks':IDX,'song':{'name':D['song']['name'],'date':date,'len':SOLEN,'lines':[[round(c[0],2),round(c[1],2),t] for c,t in zip(LYC,LT_)]},'lib':[dict(x,f=f'L{i}.mp3') for i,x in enumerate(LIB)]},open(B+'/tracks.json','w'))
open(ROOT+'/day.gen.h','w').write('/* made by pipe/make.py: do not edit */\n'+'\n'.join(H)+'\n')
print('data %.2f MB, sound %.0f s'%(sum(os.path.getsize(B+'/'+f) for f in os.listdir(B))/1e6,sum(v['len'] for v in IDX.values())))
