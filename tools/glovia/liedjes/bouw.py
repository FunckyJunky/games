# the library of free songs for Glovia on the FM-1: every melody to one form, with chords, land, mood, theme and genre
import re,json,glob,zipfile,sys,os,unicodedata,collections
import xml.etree.ElementTree as ET
SC={0:[0,2,4,5,7,9,11],1:[0,2,3,5,7,9,10],3:[0,2,3,5,7,8,10]}; PC={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def tri(mood,d,f):
    s=SC[mood]; g=lambda i:s[i%7]+12*(i//7); r=g(d); t=g(d+2); q=g(d+4)
    if q-r==6: r2=g(d+5)-(12 if d+5>=7 else 0); return {g(d+5)%12,g(d+7)%12,g(d+9)%12} if f==0 else {r%12,(r+4)%12,(r+7)%12}
    if f: t=r+(3 if t-r==4 else 4)
    return {r%12,t%12,(r+7)%12}
def code(mood,key,root,minor,seven):          # a chord -> '0'+deg+7*flag
    want={(root-key)%12,(root-key+(3 if minor else 4))%12,(root-key+7)%12}; best=None
    for d in range(7):
        for f in (0,1):
            T=tri(mood,d,f); s=len(T&want)*2+((SC[mood][d]==(root-key)%12)*1.5)-f*.1
            if best is None or s>best[0]: best=(s,d,f)
    _,d,f=best; return d+7*(1 if f else 3 if seven and not f else 0)
W={0:{(0,0):.5,(3,0):.3,(4,0):.35,(5,0):.15,(1,0):.12,(2,0):-.1},3:{(0,0):.5,(3,0):.3,(4,1):.36,(5,0):.15,(2,0):.12,(6,0):.15,(4,0):-.2},1:{(0,0):.5,(3,0):.25,(6,0):.3,(4,0):.05,(2,0):.15}}
def harm(mel,key,mood,bar,slots,nb):          # mel in ticks (24 a quarter); chords that fit it
    L=bar//slots; N=nb*slots; C=list(W[mood]); E=[]
    for i in range(N):
        w=collections.Counter()
        for p,t,l in mel:
            a=max(t,i*L); b=min(t+l,(i+1)*L)
            if b>a: w[(p-key)%12]+=(b-a)*(1.6 if t==i*L else 1)
        tot=sum(w.values()) or 1; row=[]
        for c in C:
            T=tri(mood,*c); r=SC[mood][c[0]]; row.append(sum(v*(1 if q in T else -.8) for q,v in w.items())/tot+(w[r]/tot)*.15+W[mood][c]*.6)
        E.append(row)
    D=[E[0][j]+(1.2 if C[j]==(0,0) else 0) for j in range(len(C))]; bk=[]
    for i in range(1,N):
        nd=[];b=[]
        for j,c in enumerate(C):
            best=max(range(len(C)),key=lambda k:D[k]+(0 if k!=j else (.12 if i%slots else -.18))+(.18 if C[k][0]==4 and c[0]==0 else 0)); s=D[best]+(0 if best!=j else (.12 if i%slots else -.18))+(.18 if C[best][0]==4 and c[0]==0 else 0)
            nd.append(s+E[i][j]); b.append(best)
        D=nd; bk.append(b)
    D=[D[j]+(1.5 if C[j]==(0,0) else 0) for j in range(len(C))]; s=[max(range(len(C)),key=lambda j:D[j])]
    for b in bk[::-1]: s.append(b[s[-1]])
    return [C[j][0]+7*C[j][1] for j in s[::-1]]
STEP={'9/8':(9,12),'12/8':(12,12),'6/4':(12,12),'3/2':(12,12),'5/4':(10,12),'5/8':(10,6),'4/2':(16,12)}
def meter(m):
    a,b=map(int,m.split('/')); 
    if m in STEP: return STEP[m]
    n=a*16//b; return (n,6) if 6<=n<=16 else None
CH=lambda v:chr(48+v)
def pack(mel,st):
    o='';last=0
    for p,t,l in mel:
        t=round(t*6/st); l=max(1,round(l*6/st)); d=t-last
        while d>78: o+='0'+CH(78)+'0'; d-=78
        while p-33<1: p+=12
        o+=CH(p-33)+CH(d)+CH(min(l,78)); last=t
    return o
OUT=[]
def add(id,title,alias,land,tags,genre,bpm,m,key,mood,mel,ch,slots,src,x=0):
    n,st=m; bar=n*st; end=max(t+l for p,t,l in mel); nb=-(-end//bar); lo=min(p for p,_,_ in mel); hi=max(p for p,_,_ in mel); sh=0
    while (lo+hi)/2+sh<62: sh+=12
    while (lo+hi)/2+sh>76 or hi+sh>88: sh-=12
    mel=[(p+sh,t,l) for p,t,l in mel]
    if ch is None: slots=2 if n==16 else 1; ch=harm(mel,key,mood,bar,slots,nb)
    ch=(ch+[ch[-1]]*999)[:nb*slots]
    b=round(bpm*6/st)                          # the tempo as the FM-1 counts it: a step is a sixteenth
    OUT.append(dict(i=id,t=title,a=alias,c=land,h=tags,g=genre,n=n,x=x or (4 if st==6 else 3 if n in(9,12) else 4),b=max(30,min(230,b)),k=key,o=mood,q=slots,C=''.join(CH(c) for c in ch),M=pack(mel,st),s=src))
# ---- abc
KS={'maj':0,'':0,'m':3,'min':3,'dor':1,'mix':0,'aeo':3}
FIF={'C':0,'G':1,'D':2,'A':3,'E':4,'B':5,'F#':6,'C#':7,'F':-1,'Bb':-2,'Eb':-3,'Ab':-4,'Db':-5,'Gb':-6}
def ksig(k):
    m=re.match(r'([A-G][b#]?)\s*(\w*)',k); t=m[1]; md=m[2].lower()[:3]; md='m' if md in('m','min','aeo') else md if md in('dor','mix') else ''
    f=FIF[t]+{'':0,'m':-3,'dor':-2,'mix':-1}[md]; acc={}
    for i in range(abs(f)): acc['FCGDAEB'[i] if f>0 else 'BEADGCF'[i]]=1 if f>0 else -1
    return (PC[t[0]]+(1 if '#' in t else -1 if 'b' in t[1:] else 0))%12,KS[md],acc
NOTE=re.compile(r'(\^\^|\^|__|_|=)?([A-Ga-gzx])([,\']*)(\d*)(/*)(\d*)(-?)')
def abc(body,M,Lu,K):
    key,mood,acc=ksig(K); n,st=meter(M); bar=n*st; body=re.sub(r'%.*','',body); body=re.sub(r'\\?\n','',body); body=re.sub(r'!.*?!|\{.*?\}|[~HTuv.]','',body)
    # repeats and first and second endings written out
    toks=re.findall(r'"[^"]*"|\|:|:\||::|\[\||\|\]|\|\||\|\s*[12]\b|:\|\s*2|\[[12]|\||[^"|:\[\]]+|\[|\]|:',body); seq=[];start=0;i=0;first=None;done=False
    items=[]
    for x in toks:
        x=x.strip()
        if not x: continue
        if x in('::',): items+=[':|','|:']
        elif x.startswith(':|') and x.endswith('2'): items+=[':|','[2']
        elif re.match(r'\|\s*[12]$',x): items+=['|','['+x[-1]]
        else: items.append(x)
    out=[];beg=0;k=0;one=None
    while k<len(items):
        x=items[k]
        if x=='|:': beg=len(out); one=None
        elif x=='[1': one=len(out)
        elif x=='[2': pass
        elif x==':|':
            seg=out[beg:one] if one is not None else out[beg:]
            out.append('|'); out+=seg
            if not(k+1<len(items) and items[k+1]=='[2'): beg=len(out)
            one=None; 
        elif x in('||','|]','[|'): out.append('|')
        else: out.append(x)
        k+=1
    bars=[[]]
    for x in out:
        if x=='|':
            if bars[-1]: bars.append([])
        else: bars[-1].append(x)
    bars=[b for b in bars if b]; mel=[];chords=[];t0=0;res=[];bad=0
    for bi,b in enumerate(bars):
        t=0;ev=[];cs=[];a=dict(acc);trip=0;tr=1;brk=0
        for x in b:
            if x[0]=='"': cs.append((t,x[1:-1])); continue
            pos=0
            while pos<len(x):
                if x[pos]=='(' and pos+1<len(x) and x[pos+1].isdigit(): trip={'3':3,'2':2,'4':4,'6':6}.get(x[pos+1],0); tr={3:2/3,2:3/2,4:3/4,6:1/3}.get(trip,1); pos+=2; continue
                if x[pos] in '<>' and ev: 
                    s=1.5 if x[pos]=='>' else .5; e=ev[-1]; d=e[2]*(s-1); e[2]+=d; t+=d; brk=2-s; pos+=1; continue
                m=NOTE.match(x,pos)
                if not m or not m[2]: pos+=1; continue
                pos=m.end(); num=int(m[4]) if m[4] else 1; den=int(m[6]) if m[6] else 2**len(m[5]); l=Lu*num/den
                if trip: l*=tr; trip-=1
                if brk: l*=brk; brk=0
                c=m[2]
                if c in 'zx': ev.append([0,t,l,'']); t+=l; continue
                if m[1]: a[c.upper()]={'^':1,'^^':2,'_':-1,'__':-2,'=':0}[m[1]]
                p=60+PC[c.upper()]+a.get(c.upper(),0)+(12 if c.islower() else 0)+12*m[3].count("'")-12*m[3].count(','); ev.append([p,t,l,m[7]]); t+=l
        res.append((t,ev,cs))
    # a short first bar is a pickup; short bars in the middle join up
    t=0; grid=0
    for i,(l,ev,cs) in enumerate(res):
        if abs(l-bar)>.6:
            if i==0: off=bar-l; 
            elif l<bar and i+1<len(res) and abs(l+res[i+1][0]-bar)<.6: off=0
            elif l<bar and grid%bar>.6: off=0
            else:
                bad+=abs(l-bar)>.6 and i<len(res)-1; off=0; fixb=1
        else: off=0
        if i==0: grid=off
        for p,a_,d,tie in ev:
            if p:
                q=(p,round(grid+a_),max(1,round(d)))
                if mel and mel[-1][3] and mel[-1][0]==p: mel[-1]=(p,mel[-1][1],mel[-1][2]+q[2],tie)
                else: mel.append(q+(tie,))
        for a_,c in cs: chords.append((round(grid+a_),c))
        grid+=l
        if i and i<len(res)-1 and l>bar*.6 and abs(l-bar)>.6: grid=round(grid/bar)*bar
        if abs(grid/bar-round(grid/bar))*bar<1: grid=round(grid/bar)*bar
    return key,mood,(n,st),[x[:3] for x in mel],chords,bad
def slotch(chords,key,mood,m,nb):
    n,st=m; bar=n*st; q=1
    if any(t%bar for t,_ in chords): q=2 if n in(8,16) or(n==12 and st==6 and all((t%bar)%(bar//2)==0 for t,_ in chords)) else 3 if n in(12,9,6) else 2
    if n==16 and any((t%bar)%(bar//2) for t,_ in chords): q=4
    o=[];cur=None;L=bar/q
    P=[]
    for t,c in chords:
        x=re.match(r'([A-G])([b#]?)(m(?!aj))?(.*)',c)
        if x: P.append((t,code(mood,key,(PC[x[1]]+(x[2]=='#')-(x[2]=='b'))%12,bool(x[3]),x[4][:1]=='7')))
    for i in range(nb*q):
        c=[k for t,k in P if t<=i*L+L*.34 ]; o.append(c[-1] if c else (P[0][1] if P else 0))
    return o,q
def play(id,title,alias,land,tags,genre,bpm,M,Lu,K,body,src):
    key,mood,m,mel,chs,bad=abc(body,M,Lu,K); n,st=m; nb=-(-max(t+l for _,t,l in mel)//(n*st))
    if bad>(2 if id[0]=='n' else 0): return bad
    ch,q=slotch(chs,key,mood,m,nb) if len(chs)>2 else (None,1); add(id,title,alias,land,tags,genre,bpm,m,key,mood,mel,ch,q,src,6 if M in('6/8','3/8') else 0); return 0
def eigen():
    # 1: our own 127 (LEARN)
    G=[l.rstrip('\n') for l in open('oekr.txt')]
    for x,g in zip(json.load(open('../learn/server/lied.json')),G):
        h,a,ge=g.split(' ',1)[1].split('|'); t=0; mel=[]; n=x['n']; m=x['m']; s=x['s']; pu=(ord(s[1])-48)%m if len(s)>1 else 0
        for i in range(0,len(n),3): t+=ord(n[i+1])-48; mel.append((ord(n[i])-48+33,(t+(m-pu if pu else 0))*6,(ord(n[i+2])-48)*6))
        pc=collections.Counter()
        for p,_,l in mel: pc[p%12]+=l
        f=x['k']; maj=(f*7)%12; mi=(maj+9)%12; lead=(mi+11)%12; last=mel[-1][0]%12; first=mel[0][0]%12
        minor=(last==mi)*3+(first==mi)+(pc[lead]>0)*1.5+(pc[mi]>pc[maj])*1 > (last==maj)*3+(first==maj)+(pc[maj]>pc[mi])*1+(last==(maj+4)%12)*1
        key,mood=(mi,3) if minor else (maj,0); nm=int(x['id'][1:]); inn=lambda k,q:sum(v for p,v in pc.items() if (p-k)%12 in SC[q]+([11] if q==3 else []))/sum(pc.values())
        if inn(key,mood)<.85: key,mood=max(((k,q) for k in range(12) for q in (0,3)),key=lambda z:inn(*z)+(.12 if last==z[0] else 0)+(.05 if first in(z[0],(z[0]+7)%12) else 0)); print('andere toonsoort',x['t'],key,mood,round(inn(key,mood),2))
        land='UA' if nm not in(2,3,4,5,6,7,8,9,10,11,12) else {2:'DE',3:'FR',4:'FR',5:'AT',6:'US',7:'SC',8:'GB',9:'DE',10:'GB',11:'US',12:'DE'}[nm]
        x6=6 if m==6 or nm in(10,) and 0 else 0
        add('u%03d'%nm,x['t'],(x['l']+' '+x['a']+(' ластівка lastivka swallow zwaluw carol of the bells' if nm==1 else '')).strip(),land,h+'|'+a,ge,x['b'],(m,6),key,mood,mel,None,1,'',x6)
    # 2: the world
    for i,l in enumerate(open('wereld.txt')):
        t,al,c,h,a,g,b,M,K,body=l.rstrip('\n').split('|',9); r=play('w%03d'%i,t,al,c,h+'|'+a,g,int(b),M,12,K,body,'')
        if r: print('MAAT FOUT',t,r)
    print(len(OUT))
def nott():
    W_={}
    for l in open('nott.txt'):
        f=l.rstrip('\n').split('|')
        if len(f)>3: W_[f[0].lower().strip()]=f
    seen=set(); no=set(W_); bad=0
    for fn in sorted(glob.glob('/tmp/lib/nottingham-dataset/ABC_cleaned/*.abc')):
        for blk in re.split(r'\n(?=X:)',open(fn,encoding='latin1').read()):
            H={};body=[]
            for l in blk.split('\n'):
                m=re.match(r'([A-Za-z]):\s*(.*)',l)
                if m and m[1]!='|' and not body or m and m[1] in 'PKMLNSQ' : 
                    if m[1] in 'PQNS': continue
                    if body: body.append('\x00'); continue
                    H.setdefault(m[1],m[2].split('%')[0].strip())
                elif l.strip() and not l.startswith('%'): body.append(l)
            t=H.get('T','').lower(); f=W_.get(t)
            if not f or t in seen or 'K' not in H or '\x00' in body: continue
            M={'C':'4/4','C|':'4/4'}.get(H.get('M','4/4'),H.get('M','4/4')); Lu=96/eval(H.get('L','1/8').replace('1/','')) if 'L' in H else 12
            if not meter(M): continue
            g=f[4]; bpm={'jig':165,'polka':112,'waltz':112,'kozak':120,'march':104,'hymn':104,'ballad':72,'folk':96}[g]
            if g=='jig' and M in('9/8',): bpm=165
            if g=='polka' and M=='4/4': bpm=176 if 'lively' in f[2] else 140
            if g=='waltz' and M=='6/8': bpm=126
            try: r=play('n%03d'%len(seen),f[0].replace("Fishers's","Fisher's"),(f[5] if len(f)>5 else ''),f[1],f[2]+'|'+f[3],g,bpm,M,Lu,H['K'],'\n'.join(body),'Nottingham Music Database, E. Foxley')
            except Exception as e: print('fout',t,repr(e)); continue
            if r: bad+=1; print('maat',f[0],M,r); 
            else: seen.add(t); no.discard(t)
    print('nottingham',len(seen),'niet gevonden:',sorted(no))

import multiprocessing as mp
LAND={'Tosti':'IT','Verdi':'IT','Rossini':'IT','Leoncavallo':'IT','Donaudy':'IT','Schubert':'AT','Mozart':'AT','Haydn':'AT','Wolf':'AT','Mahler':'AT','Zemlinsky':'AT','Berg':'AT','Paradis':'AT','Kralik':'AT','Webern':'AT','Schoenberg':'AT','Faltis':'CZ','Chopin':'PL','Poldowski':'PL','Liszt':'HU','Munktell':'SE','Netzel':'SE','Tegnér':'SE','Obradors':'ES','Viardot':'FR','Gonzaga':'BR','Liliuokalani':'HI'}
FR_='Berlioz Bizet Bonis Boulanger Chabrier Chaminade Chausson Debussy Duchambge Farrenc Fauré Ferrari Flégier Gail Gounod Grandval Hahn Hardelot Holmès Jaëll Massenet Paladilhe Puget Satie Thys'.split()
DE_='Beethoven Brahms Cornelius Faisst Franz Greger Hensel Kinkel Lang Le_Beau Mayer Mendelssohn Reichardt Schröter Schumann Strauss Wagner Zumsteeg'.split()
US_='Abbott Beach Browne Burleigh Freer Hodges Ives Jacobs-Bond Joplin'.split(); SC_='Mackenzie Hopekirk'.split()
for q in FR_: LAND[q]='FR'
for q in DE_: LAND[q]='DE'
for q in US_: LAND[q]='US'
for q in SC_: LAND[q]='SC'
TH={'love':r'lieb|love|amour|amor|aim|herz|heart|c(o|œ)ur|cuor|kuss|küss|kiss|bais|baci|darling|sweetheart|braut|bride|hjärt|kärlek|коха','night':r'nacht|night|nuit|notte|mond|moon|lune|luna|stern|star|étoile|stell|abend|evening|soir|sera|dusk|twilight|traum|dream|rêve|sogn','spring':r'frühling|lenz|spring|printemps|primavera|\bmai\b|\bmay\b|april|avril|vår','flowers':r'blum|blüm|rose|flower|fleur|fior|lily|lilie|veilchen|violet|lilas|lilac|daisy|garden|garten|jardin','sea':r'meer|\bsee\b|\bsea\b|mer\b|mare|schiff|boat|barca|bateau|barque|ship|wave|welle|vague|fischer|sailor|gondol','water':r'bach\b|bächlein|river|rivière|strom|fluss|quelle|brook|fontaine|rain|regen|pluie|tear|tränen|thränen|larme|lagrim','loss':r'\btod|death|\bmort|\bgrab|\bgrave\b|tomb|\bdead\b|sterb|\bweep|\bwein(en|t|e)\b|pleur|piang|klage|elegie|élégie|requies|lament|trauer|t(h)?ränen|farewell|adieu|addio|abschied|lebewohl','christmas':r'christmas|weihnacht|noël|natal|jesus|krippe|manger','faith':r'\bgott|\bgod\b|dieu|\bdio\b|prayer|gebet|prière|ave maria|engel|angel|ange\b|heaven|himmel|ciel|psalm|geistlich|lord','nature':r'wald|forest|forêt|bois|baum|tree|linde|feld|field|wiese|meadow|berg|mountain|wind|vent|nature|sommer|summer|herbst|autumn|automne','birds':r'vogel|vög|bird|oiseau|nachtigall|nightingale|rossignol|lerche|lark|schwalbe|swallow|hirondelle|cuckoo|kuckuck|taube|dove|colomb','winter':r'winter|schnee|snow|neige|hiver','travel':r'wander|reise|travel|voyage|road|weg\b|journey','lullaby':r'wiegenlied|lullaby|berceuse|schlaf|slumber|cradle|sleep|dodo|ninna','war':r'soldat|soldier|krieg|war\b|guerre|battle|trommel|drum|husar|grenadier|sword|schwert','drinking':r'wein\b|wine|trink|drink|\bvin\b|vino','children':r'kind|child|enfant|bambin|baby|mother|mutter|mère|mamma','dance':r'tanz|dance|danse|valse|waltz|walzer|tarantell|bolero|boléro|habanera','music':r'\blute|laute|harp|harfe|guitar|mandolin|serenad|ständchen|sérénad'}
def tagsof(title,ly,mood,qb,dens):
    x=(title+' ')*6+ly; x=x.lower(); L=len(x)/900+1; sc={k:len(re.findall(v,x)) for k,v in TH.items()}; th=[k for k,v in sorted(sc.items(),key=lambda q:-q[1]) if v>=1.5*L][:4]
    t=title.lower(); val=(1 if mood==0 else -1)+(.8 if qb>=112 else -.4 if qb<66 else 0)+(.6 if dens>3.2 else 0)-(1.2 if sc['loss']>2.5*L or re.search(TH['loss'],t) else 0)+(.5 if 'spring' in th or 'dance' in th or 'drinking' in th else 0)
    h=[]
    if val>=1.2: h.append('happy')
    if val<=-1: h.append('sad')
    if qb>=126 and dens>2.6: h.append('lively')
    if qb<76 and dens<2.8 or 'lullaby' in th: h.append('calm')
    if 'love' in th: h.append('romantic')
    if 'faith' in th and qb<92: h.append('solemn')
    if not h: h.append('calm' if qb<96 else 'happy' if mood==0 else 'dramatic')
    return ' '.join(h)+'|'+' '.join(th)
KP=[[6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88],[6.33,2.68,3.52,5.38,2.6,3.53,2.54,4.75,3.98,2.69,3.34,3.17]]
def lied(fn):
    try:
        z=zipfile.ZipFile(fn); n=[x for x in z.namelist() if x.endswith('.xml') and 'META' not in x][0]; R=ET.fromstring(z.read(n))
        parts=R.findall('part'); names=fn.split('/scores/')[1].split('/'); comp=names[0].replace('_',' ').split(',')[0]; title=(R.findtext('movement-title') or R.findtext('work/work-title') or names[2].replace('_',' ')).strip()
        setn=names[1].replace('_',' ').strip()
        def rd(P,voice):
            div=1; t=0; notes=[]; bars=[]; tie={}; ly=[]; tempo=[]; fif=[]
            for ms in P.findall('measure'):
                cur=t; mx=t; mt=None
                for e in ms:
                    if e.tag=='attributes':
                        if e.findtext('divisions'): div=int(e.findtext('divisions'))
                        if e.find('time') is not None: mt=e.findtext('time/beats')+'/'+e.findtext('time/beat-type')
                        if e.findtext('key/fifths'): fif.append((t,int(e.findtext('key/fifths'))))
                    elif e.tag in('direction','sound'):
                        for s in ([e] if e.tag=='sound' else e.findall('sound')):
                            if s.get('tempo'): tempo.append((cur,float(s.get('tempo'))))
                    elif e.tag=='backup': cur-=int(e.findtext('duration'))*24/div
                    elif e.tag=='forward': cur+=int(e.findtext('duration'))*24/div; mx=max(mx,cur)
                    elif e.tag=='note':
                        if e.find('grace') is not None or e.find('cue') is not None: continue
                        d=int(e.findtext('duration') or 0)*24/div; ch=e.find('chord') is not None
                        if ch: cur-=pd
                        p=e.find('pitch')
                        if p is not None and not(voice and (e.findtext('voice') not in(None,'1') or ch)):
                            pp=PC[p.findtext('step')]+int(float(p.findtext('alter') or 0))+12*(int(p.findtext('octave'))+1); ts=[q.get('type') for q in e.findall('tie')]
                            if 'stop' in ts and pp in tie: k=tie[pp]; notes[k][2]=cur+d-notes[k][1]
                            else: notes.append([pp,cur,d]); k=len(notes)-1
                            if 'start' in ts: tie[pp]=k
                            else: tie.pop(pp,None)
                            if voice:
                                for l in e.findall('lyric'):
                                    if l.get('number','1')=='1' and l.findtext('text'): ly.append(l.findtext('text')+('' if l.findtext('syllabic') in('begin','middle') else ' '))
                        pd=d; cur+=d; mx=max(mx,cur)
                bars.append((t,mx,mt)); t=mx
            return notes,bars,''.join(ly),tempo,fif
        vi=[i for i,P in enumerate(parts) if P.find('.//lyric') is not None]
        if not vi: return 'geen zang'
        V,bars,ly,tempo,fif=rd(parts[vi[0]],True)
        if len(V)<16: return 'kort'
        # the first long run of bars in one meter from the first sung note on; a bar in two halves (a repeat in the middle) is one bar
        cur=None; B=[]
        for a,b,m in bars:
            cur=m or cur; L_=int(cur.split('/')[0])*96/int(cur.split('/')[1])
            if B and B[-1][2]==cur and B[-1][1]-B[-1][0]<L_-.5 and abs(b-B[-1][0]-L_)<.5: B[-1]=(B[-1][0],b,cur)
            else: B.append((a,b,cur))
        f0=next(i for i,(a,b,m) in enumerate(B) if b>V[0][1]); runs=[]
        while f0<len(B):
            m=B[f0][2]; num,den=map(int,m.split('/')); bar=num*96/den; e=f0
            while e<len(B) and B[e][2]==m and abs(B[e][1]-B[e][0]-bar)<.5: e+=1
            if e-f0>=8 and meter(m): runs.append((e-f0,f0,e,m)); 
            if e-f0>=16 and meter(m): break
            f0=max(e,f0+1)
        if not runs: return 'te kort in een maat'
        k=runs[-1] if runs[-1][0]>=16 else max(runs); _,f0,e,m=k; num,den=map(int,m.split('/')); bar=num*96/den
        while f0<e-8 and not any(B[f0][0]<=n[1]<B[f0][1] for n in V): f0+=1
        a0=B[f0][0]; allt=[x for q in ([tempo]+[]) for x in q]
        others=[];
        for i,P in enumerate(parts):
            if i!=vi[0]:
                o=rd(P,False); others+=o[0]; allt+=o[3]
        T=[q for t,q in sorted(allt) if t<=a0+bar] ; qb=T[-1] if T else 88
        qb=max(44,min(200,qb))
        secs=lambda k:k*bar/24*60/qb
        lim=e-f0
        while lim>8 and secs(lim)>125: lim-=1
        # end after a phrase: the last note before the longest breath in the last part
        W=[n for n in V if a0<=n[1]<a0+lim*bar]
        if len(W)<14: return 'weinig noten'
        if f0+lim<len(B):
            cand=[i for i in range(len(W)) if i>len(W)*.6]; g=lambda i:(W[i+1][1] if i+1<len(W) else W[i][1]+W[i][2])-W[i][1]
            k=max(cand,key=lambda i:g(i)*(1+.4*i/len(W))); W=W[:k+1]
        mel=[(p,round(t-a0),max(2,round(min(d,(W[i+1][1]-t) if i+1<len(W) else d)))) for i,(p,t,d) in enumerate(W)]
        mel=[x for x in mel if x[2]>0]; nb=int(-(-(mel[-1][1]+mel[-1][2])//bar)); A=[x for x in others if a0<=x[1]<a0+nb*bar]
        h=[0]*12
        for p,t,d in W: h[p%12]+=d*2
        for p,t,d in A: h[p%12]+=d
        import statistics as st
        def cor(x,y): mxx,my=sum(x)/12,sum(y)/12; return sum((a-mxx)*(b-my) for a,b in zip(x,y))/((sum((a-mxx)**2 for a in x)*sum((b-my)**2 for b in y))**.5+1e-9)
        fs=[f for t,f in fif if t<=a0]; f=fs[-1] if fs else 0; best=max(((cor([h[(k+i)%12] for i in range(12)],KP[q])+(.12 if (k-(0 if q==0 else 9))%12==(f*7)%12 else 0),k,q) for k in range(12) for q in(0,1)))
        key,mood=best[1],3 if best[2] else 0
        nst,stp=meter(m); sl={16:2,8:1,6:1,9:1,10:1,12:2 if m in('6/8','12/8','6/4') else 1}.get(nst,1); L=bar/sl; C=[(d,q) for d in range(7) for q in(0,1)]; E=[];fit=0
        for i in range(nb*sl):
            w=[0]*12; bs=(200,0)
            for p,t,d in A+[(p,t+a0,d*1.0) for p,t,d in mel]:
                x=min(t+d,a0+(i+1)*L)-max(t,a0+i*L)
                if x>0:
                    w[p%12]+=x*(1.5 if t<=a0+i*L+1 else 1)
                    if t<a0+i*L+L*.3 and p<bs[0]: bs=(p,x)
            s=sum(w) or 1; row=[]
            for d,q in C:
                TT=tri(mood,d,q); r=(SC[mood][d]+key)%12; row.append(sum(v*(1 if (j-key)%12 in TT else -.55) for j,v in enumerate(w))/s+(.28 if bs[0]%12==r else 0)-.10*q+(.05 if d in(0,3,4) else 0))
            E.append(row); fit+=max(row)
        fit/=len(E); tw=sum(d for p,t,d in mel); ins=sum(d for p,t,d in mel if (p-key)%12 in SC[mood]+([11] if mood==3 else []))/tw
        if ins<.82: return 'gaat te veel door andere toonsoorten'
        if fit<.62: return 'akkoorden passen niet %.2f'%fit
        D=E[0][:]; bk=[]
        for i in range(1,len(E)):
            pen=.10 if i%sl==0 else .22; mx=max(D); j0=D.index(mx); nd=[];b=[]
            for j in range(len(C)):
                if D[j]>=mx-pen: nd.append(D[j]+E[i][j]); b.append(j)
                else: nd.append(mx-pen+E[i][j]); b.append(j0)
            D=nd; bk.append(b)
        s=[D.index(max(D))]
        for b in bk[::-1]: s.append(b[s[-1]])
        ch=[C[j][0]+7*C[j][1] for j in s[::-1]]
        dens=len(mel)/(nb*bar/24*60/qb); full=R.find('.//creator[@type="composer"]'); full_=(full.text if full is not None and full.text else comp).strip(); land=LAND.get(comp.replace(' ','_'),LAND.get(comp.split(' ')[0],'GB')); al=full_
        lang='it' if len(re.findall(r'\b(che|non|il|mio|sei|amore|della|più)\b',ly))>4 else 'fr' if len(re.findall(r'\b(les|des|est|vous|dans|une|qui|je)\b',ly.lower()))>5 else 'de' if len(re.findall(r'\b(und|der|die|ich|nicht|das|ist)\b',ly))>5 else 'es' if len(re.findall(r'\b(el|los|que|mi|yo|del|las)\b',ly))>6 else ''
        if land in('GB','US') and lang=='it': land='IT'
        tg=tagsof(title,ly,mood,qb,dens); th=tg.split('|')[1]
        t=title.lower(); g='lullaby' if 'lullaby' in th and qb<110 else 'tarantella' if m in('6/8','3/8') and qb>150 or 'tarantel' in t else 'latin' if re.search('bolero|boléro|habanera|sevill|madrid',t) else 'waltz' if num==3 and qb>=96 else 'march' if 'war' in th and num in(2,4) and 84<=qb<=132 else 'jig' if m=='6/8' and qb>135 else 'polka' if m=='2/4' and dens>3.4 and mood==0 and qb>88 else 'hymn' if 'faith' in th and qb<92 and num in(4,3) else 'ballad' if qb<72 else 'lied'
        return (title,al+(' '+setn if setn not in('','_') else '')+(' '+lang if lang else ''),land,tg,g,qb,(nst,stp),key,mood,mel,ch,sl,6 if m in('6/8','3/8','6/4') else 0,full_)
    except Exception as e:
        return 'FOUT '+repr(e)[:80]
def main():
    eigen(); nott(); fs=sorted(glob.glob('/tmp/lib2/Lieder/scores/**/*.mxl',recursive=True)); 
    DEAD={'Obradors'}
    with mp.Pool() as p: R=p.map(lied,fs,chunksize=8)
    why=collections.Counter(r if isinstance(r,str) and r[:3]!='akk' else 'akkoorden' for r in R if isinstance(r,str)); print(why)
    seen=collections.Counter(); k=0
    for r in R:
        if isinstance(r,str): continue
        t,al,land,tg,g,qb,m,key,mood,mel,ch,sl,fit,who=r
        AL={'Die Forelle':'the trout schubert de forel','Der Erlkönig':'erlking elf king elfenkoning goethe','Der Lindenbaum':'the linden tree am brunnen vor dem tore winterreise','Ellens Gesang III':'ave maria schubert','Aloha':'aloha oe hawaii farewell to thee','Heidenröslein':'wild rose little rose on the heath','Après un rêve':'after a dream','Plaisir':'joy of love','Mondnacht':'moonlit night','Gute Nacht':'good night','Der Leiermann':'hurdy gurdy man'}
        for q,z in AL.items():
            if t.startswith(q): al+=' '+z
        if t=='Ständchen' and 'Schwanengesang' in al: al+=' schubert serenade'
        if t=='Mattinata': tg,g='happy romantic|morning love','waltz' if m[0]==12 else g
        add('o%04d'%k,t,al,land,tg,g,qb,m,key,mood,mel,ch,sl,'OpenScore Lieder (CC0)',fit); OUT[-1]['y']=who; k+=1
    for i,x in enumerate(json.load(open('boek.json'))): add('b%02d'%i,x['t'],x['a'],x['c'],x['h'],x['g'],x['b'],(x['bar']*2,6),x['k'],x['o'],[tuple(q) for q in x['L']],None,1,'',x['x'])
    d=json.load(open('/tmp/song/song.json') if os.path.exists('/tmp/song/song.json') else open('ons.json')); json.dump(d,open('ons.json','w'))
    c=[q for q in d['c']][4:]; mm=[(p,round((t-96)*3),max(6,round(l*3))) for p,t,l in d['m'] if t>=96 and (p-1)%12 in SC[0]]
    add('ons','Learning Life From You','our song ons lied glovia','','romantic happy|love home','ourtune',162,(12,6),1,0,mm,c,1,'')
    print(len(OUT),collections.Counter(o['c'] for o in OUT),collections.Counter(o['g'] for o in OUT)); T=collections.Counter(w for o in OUT for w in o['h'].split('|')[0].split()); print(T); print(collections.Counter(w for o in OUT for w in o['h'].split('|')[1].split()))
    print([ (o['t'],o['a'],o['h'],o['g'],o['b']) for o in OUT if o['c']=='IT'])
    D='/home/claude/funckyjunky/games/public/glovia/liedjes'; os.makedirs(D,exist_ok=True)
    for f in glob.glob(D+'/*.json'): os.remove(f)
    F=['t','a','c','h','g']; json.dump([[o['i']]+[o[q] for q in F]+([o['y']] if 'y' in o else []) for o in OUT],open(D+'/index.json','w'),ensure_ascii=False,separators=(',',':'))
    for i in range(0,len(OUT),50): json.dump([{q:o[q] for q in 'i n x b k o q C M'.split()} for o in OUT[i:i+50]],open(D+'/%d.json'%(i//50),'w'),ensure_ascii=False,separators=(',',':'))
    json.dump(OUT,open('alles.json','w'),ensure_ascii=False,separators=(',',':')); print(os.path.getsize('alles.json'))
if __name__=='__main__': main()
