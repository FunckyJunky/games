#!/usr/bin/env python3
"""regen.py : day.gen.h and build/data again out of the OPK that is on the site, for a change in the engine only (app.c and the .h files) when the takes of this day are not in the cache.
The sound stays as it is, byte for byte, but vo.mp3 (the fixed remarks) is taken fresh from assets/. The words and numbers come from day/day.json, the times from the caption cards in day.bin
and from the tables in the program itself. day/day.json has to be of the same day as the OPK. Then: build.sh, pub.sh <version>. The phone: pipe/online.sh keeps the songs that are there."""
import shutil,glob,array
from lib import *
B=ROOT+'/build/data';X=ROOT+'/build/opk';shutil.rmtree(X,ignore_errors=True);shutil.rmtree(B,ignore_errors=True);os.makedirs(B)
subprocess.run(['unsquashfs','-q','-n','-d',X,ROOT+'/../../public/funkey/opk/erroroffline.opk'],check=True,stdout=subprocess.DEVNULL)
D=json.load(open(ROOT+'/day/day.json'));date=D['date'];J=json.load(open(X+'/tracks.json'));assert J['date']==date,f'the OPK is of {J["date"]}, day.json of {date}'
for f in glob.glob(X+'/*.mp3')+[X+'/day.bin']:shutil.copy(f,B)
for f in('vo','kl'):shutil.copy(ROOT+f'/assets/{f}.mp3',B+f'/{f}.mp3')
blob=bytearray(open(X+'/day.bin','rb').read());IDX=J['tracks'];H=[];elf=open(X+'/erroroffline','rb').read();FL=array.array('f',elf[:len(elf)//4*4])
H.append('#define D_FONT 0');a=112*44
for n,f in(('LAND','land'),('NL','nl'),('SUN','sunda')):
    b=open(ROOT+f'/assets/{f}.bin','rb').read()
    while blob[a:a+len(b)]!=b:a+=1
    H.append('#define D_%s %d'%(n,a));a+=len(b)
def cardsof(n):
    t=IDX[n]['t'];c=struct.unpack_from('i',blob,t)[0];return [(lambda e:(e[0],e[1],list(e[3:3+e[2]])))(struct.unpack_from('ffi20f',blob,t+4+92*k)) for k in range(c)]
def words(take,ids):return [w for i in ids for w in plain(D['takes'][take]['paras'][i]).split()]
def times(n):return [x for c in cardsof(n) for x in c[2]]
def table(want,tol,least=None):
    """the row of floats in the program that looks like want"""
    n=len(want);best=None
    for i in range(len(FL)-n):
        if FL[i]==want[0] or (want[0] and abs(FL[i]-want[0])<tol):
            r=FL[i:i+n]
            if all(abs(x-y)<tol for x,y in zip(r,want)) and all(x<y for x,y in zip(r,r[1:])):
                e=sum(abs(x-y) for x,y in zip(r,want))
                if best is None or e<best[0]:best=(e,list(r))
    assert best,'a table is not in the program: %s'%want[:4];return best[1]
MARKS=[]
def mark(pre,marks,W,T):
    for name,w in marks.items():
        w,n=w if isinstance(w,list) else (w,1);at=[t for x,t in zip(W,T) if norm(x)==norm(w)];MARKS.append('#define %s_%s %.2ff'%(pre,name,at[n-1]))
pl=D['clips']['play'];W=words(pl['take'],pl['paras']);T=times('HO');assert len(W)==len(T);mark('HO',pl.get('marks',{}),W,T)
# the question, its answers and the greeting: their place in dv.mp3, asked of the engine of the phone, which is of the same day (eo.wasm says it itself)
js="""const fs=require('fs');(async()=>{const m=await WebAssembly.compile(fs.readFileSync(process.argv[1])),im={};let X;for(const i of WebAssembly.Module.imports(m))(im[i.module]??={})[i.name]=()=>0;
X=(await WebAssembly.instantiate(m,im)).exports;X._initialize?.();new Uint8Array(X.memory.buffer).set(fs.readFileSync(process.argv[2]),X.blobp());X.init();const n=X.vfixed();console.log(JSON.stringify([[0,1,2,3,4].map(i=>X.chata(n+i)),[0,1,2,3,4].map(i=>X.chatl(n+i))]))})()"""
A,L=json.loads(subprocess.run(['node','-e',js,ROOT+'/../../public/error.online/eo.wasm',X+'/day.bin'],capture_output=True,text=True,check=True).stdout)
assert abs(A[0]-.2)<.001 and all(abs(A[k]+L[k]+.2-A[k+1])<.004 for k in range(4)),'eo.wasm is not of this day'
H.append('static const float DVA[5]={%s},DVL[5]={%s};'%(','.join('%.3ff'%a for a in A),','.join('%.3ff'%a for a in L)))
for key,out in(('tm','TM'),('dc','DC')):
    c=D[key];n=len(c['parts']);ids=c.get('paras') or [[i] for i in range(n)];W=words(c['take'],[i for q in ids for i in q]);T=times(out);assert len(W)==len(T),out;mark(out,c.get('marks',{}),W,T)
    lead=c.get('lead') or [1.4]+[1.0]*20;k=0;want=[]
    for j,q in enumerate(ids):want.append(T[k]-lead[j]-.08 if j else 0.);k+=len(words(c['take'],q))
    s=table(want+[IDX[out]['len']-.05],.9);H.append('#define %s %d\n#define %s %.3ff\nstatic const float %s[]={%s};\nstatic const char*%s[]=%s;'%('TN_' if key=='tm' else 'DN',n,'TTOT' if key=='tm' else 'DTOT',s[-1],'TS' if key=='tm' else 'DS',','.join('%.3ff'%x for x in s),'TNM' if key=='tm' else 'DNM',ar(c['parts'])))
SOLEN=J['song']['len'];LY=J['song']['lines'];H.append('#define SOLEN %.3ff\ntypedef struct{float a,b;const char*s;}Ly;static const Ly LY[]={%s};\n#define NLY %d'%(SOLEN,','.join('{%.2ff,%.2ff,%s}'%(a,b,cs_(t)) for a,b,t in LY),len(LY)))
LIB=J['lib'];ll=[];off=[0]
for x in LIB:ll+=x['lines'];off.append(len(ll))
H.append('#define NLIB %d\ntypedef struct{const char*n;float len;int a,b;}Rec;static const Rec LIBR[NLIB+1]={%s,{0,0,0,0}};\nstatic const Ly LIBY[]={%s};\n#define DAY_SONG %s'%(len(LIB),','.join('{%s,%.2ff,%d,%d}'%(cs_(x['name']),x['len'],off[i],off[i+1]) for i,x in enumerate(LIB)),','.join('{%.2ff,%.2ff,%s}'%(a,b,cs_(s)) for a,b,s in ll),cs_(D['song']['name'])))
def mo(T):return max(re.findall(rb'[0-3]{%d,}'%(int(T*12)),elf),key=lambda s:-abs(len(s)-int(T*12))).decode()
# the show
c=D['show'];seq=c['seq'];CS=cardsof('SH');W=[];first={}
for n,(k,i,g) in enumerate(seq):
    first[n]=len(W)
    if k!='song':W+=[(x,0 if k=='g' else 1) for x in words(c[k],[i])]
s1=next(n for n,q in enumerate(seq) if q[0]=='song');nb=first[s1];cnt=0;song=[];who=[];TT=[]
for k,(a,e,t) in enumerate(CS): # the cards of the song come right after the last word before it
    if cnt==nb and len(song)<len(LY):song.append(k);who.append(2);continue
    who.append(W[cnt][1]);cnt+=len(t);TT+=t
assert cnt==len(W),'show: %d words, %d times'%(len(W),cnt);song0=CS[song[0]][0]-LY[0][0]
want=[0.]+[(song0 if n==s1 else TT[first[n]]-.08)-.35 for n in c['starts'][1:]]+[IDX['SH']['len']-.05];rp=table(want,.6);RS=rp[c['starts'].index(s1)]+.35 if s1 in c['starts'] else song0
mk={m:next((t for (x,_),t in zip(W,TT) if (c.get('marks') or {}).get(m) and norm(x)==norm(c['marks'][m])),1e6) for m in('RADM','REYE')}
H.append('#define RTOT %.3ff\n#define RSONG %.3ff\n#define RADM %.3ff\n#define REYE %.3ff\n#define RPN %d\nstatic const float RP[RPN+1]={%s};\nstatic const u8 RWHO[]={%s};\nstatic const char RMO[]="%s";'%(rp[-1],RS,mk['RADM'],mk['REYE'],len(rp)-1,','.join('%.3ff'%p for p in rp),','.join(map(str,who)),mo(rp[-1])))
# the way in
if D['arrival']<5:H.append('typedef struct{float b,a,c,h,g,l,end;const char*who,*mo;}Intro;\nstatic const Intro IVD='+json.load(open(ROOT+f'/assets/arrivals/{D["arrival"]}.json'))['row']+'};')
else:
    c=D['way_in'];o=[('g',c['hut']),('h',c['wait']),('g',c['outside']),('g',c['landed']),('h',c['dry']),('g',c['answer']),('h',c['live'])];T=times('IA');at=[];k=0;w0=[]
    for q,i in o:at.append(T[k]);n=len(words(c[q],[i]));w0+=[0 if q=='g' else 1]*n;k+=n
    assert k==len(T);end=IDX['IA']['len'];best=None
    for i in range(len(FL)-7):
        r=FL[i:i+7]
        if 0<r[0]<r[1]<r[2]<r[3]<r[4]<r[5]<r[6] and abs(r[6]-end)<.3 and abs(r[3]+.08-at[4])<.4 and abs(r[4]+.08-at[5])<.4 and abs(r[5]+.08-at[6])<.4 and abs(r[2]+.53-at[3])<.5:best=list(r);break
    assert best,'the times of the way in are not in the program';wh='';k=0
    for _,_,t in cardsof('IA'):wh+=str(w0[k]);k+=len(t)
    H.append('typedef struct{float b,a,c,h,g,l,end;const char*who,*mo;}Intro;\nstatic const Intro IVD={%s,"%s","%s"};'%(','.join('%.3ff'%z for z in best),wh,mo(best[6])))
H.append('#define DAY_IV %d'%D['arrival'])
# all the words: the same lines as in make.py
import datetime
dt=datetime.date.fromisoformat(date);m=open(HERE+'/make.py').read();LYC=[(a,b) for a,b,_ in LY];LT_=[t for _,_,t in LY];LIB=[{k:v for k,v in x.items()} for x in LIB]
exec(next(l for l in m.split('\n') if l.startswith('PRE=')))
tr=open(X+'/tracks.json').read();exec(m[m.index('# ---------- words and numbers of the day'):]);open(B+'/tracks.json','w').write(tr)
