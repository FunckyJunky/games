# Speaks every line of public/hindenburg/js/script.js that has no sound file yet -> public/hindenburg/voice/<id>.mp3, and removes files of lines that are gone.
# Needs: pip install sherpa-onnx soundfile numpy espeakng-loader phonemizer-fork; ffmpeg; node; the open speech model Kokoro (Apache 2.0):
#   https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/kokoro-multi-lang-v1_0.tar.bz2 unpacked in $KOKORO (default /home/claude/tts/kokoro-multi-lang-v1_0)
import json,os,subprocess,sys,re,numpy as np,soundfile as sf,sherpa_onnx,tempfile,parselmouth; from parselmouth.praat import call
H=os.path.dirname(os.path.abspath(__file__)); P=H+'/../../public/hindenburg/'; OUT=P+'voice/'; os.makedirs(OUT,exist_ok=True); D=os.environ.get('KOKORO','/home/claude/tts/kokoro-multi-lang-v1_0')+'/'
js="import('"+os.path.abspath(P+'js/script.js')+"').then(m=>console.log(JSON.stringify(m.allLines().map(l=>({...l,v:m.VOICE[l.who]||null,acc:m.accentOf(l.who),st:m.STYLE[l.who]||null,say:m.SAY.reduce((t,[a,b])=>t.replace(a,b),l.text)})))))"
with tempfile.TemporaryDirectory() as t:
    open(t+'/package.json','w').write('{"type":"module"}'); [open(t+'/'+f,'w').write(open(P+'js/'+f).read()) for f in ('script.js','journey.js','talk.js','chief.js','routine.js','duties.js','plans.js','tasks.js','weather.js','ranks.js','serve-say.js','owner-say.js')]; js=js.replace(os.path.abspath(P+'js/script.js'),t+'/script.js'); L=json.loads(subprocess.check_output(['node','--input-type=module','-e',js]))
want={l['id'] for l in L}; miss=[l['who'] for l in L if not l['v']]; assert not miss,('no voice for',miss)
for f in os.listdir(OUT):
    if f!='song' and f[:-4] not in want: os.remove(OUT+f)
L=list({l['id']:l for l in L}.values()); FIRST=os.environ.get('ONLY','').split(','); new=[l for l in L if not os.path.exists(OUT+l['id']+'.mp3') and (FIRST==[''] or l['id'] in FIRST)]; print(len(L),'lines,',len(new),'new',flush=True)
if new:
    # words the model's word list does not have: names by hand, the rest by rule. (Without this it leaves such words out without saying so.)
    N=dict(brandt='b ɹ ˈ ɑ n t',albers='ˈ ɑ l b ə ɹ s',ostertag='ˈ O s t ə ɹ t ɑ k',voss='f ˈ ɔ s',lang='l ˈ ɑ ŋ',huber='h ˈ u b ə ɹ',zahn='t s ˈ ɑ n',engel='ˈ ɛ ŋ ə l',stamm='ʃ t ˈ ɑ m',elfriede='ɛ l f ɹ ˈ i d ə',teich='t ˈ I k',ritter='ɹ ˈ ɪ t ə ɹ',wiegand='v ˈ i ɡ ɑ n t',herr='h ˈ ɛ ɹ',berta='b ˈ ɛ ɹ t ə',tann='t ˈ ɑ n',nolte='n ˈ ɔ l t ə',walter='v ˈ ɑ l t ə ɹ',carstens='k ˈ ɑ ɹ s t ə n s',lina='l ˈ i n ə',joachim='j ˈ O ɑ k ɪ m',loos='l ˈ O s',mai='m ˈ I',hedwig='h ˈ ɛ d v ɪ ɡ',säntis='z ˈ ɛ n t ɪ s',kühn='k ˈ u n',ulrich='ˈ ʊ l ɹ ɪ k',ohl='ˈ O l',maria='m ə ɹ ˈ i ə',trude='t ɹ ˈ u d ə',klara='k l ˈ ɑ ɹ ə',harder='h ˈ ɑ ɹ d ə ɹ',thiede='t ˈ i d ə',stolz='ʃ t ˈ ɔ l t s',raab='ɹ ˈ ɑ p',sauer='z ˈ W ə ɹ',rudi='ɹ ˈ u d i',alois='ˈ ɑ l O i s',bernd='b ˈ ɛ ɹ n t',cuxhaven='k ˈ ʊ k s h ˌ ɑ f ə n',passau='p ˈ ɑ s W',bochum='b ˈ O k ʊ m',suhl='z ˈ u l',celle='t s ˈ ɛ l ə',chemnitz='k ˈ ɛ m n ɪ t s',krone='k ɹ ˈ O n ə',fräulein='f ɹ ˈ Y l I n',frau='f ɹ ˈ W',riesling='ɹ ˈ i s l ɪ ŋ',viktoria='v ɪ k t ˈ ɔ ɹ i ə',luise='l u ˈ i z ə',marrón='m ə ɹ ˈ O n',sebastiana='s ə b ˌ æ s t i ˈ ɑ n ə',edgar='ˈ ɛ d ɡ ə ɹ',ja='j ˈ ɑ',nein='n ˈ I n',danke='d ˈ ɑ ŋ k ə',guten='ɡ ˈ u t ə n',morgen='m ˈ ɔ ɹ ɡ ə n',kapitän='k ɑ p i t ˈ ɛ n',ach='ˈ ɑ x',na='n ˈ ɑ',und='ʊ n t',nicht='n ɪ ç t',wahr='v ˈ ɑ ɹ',auf='W f',wiedersehen='v ˈ i d ə ɹ z ˌ A ə n',natürlich='n ɑ t ˈ y ɹ l ɪ ç',ruhe='ɹ ˈ u ə',immer='ˈ ɪ m ə ɹ',mit='m ɪ t',der='d ɛ ɹ',mutti='m ˈ ʊ t i',donnerwetter='d ˈ ɔ n ə ɹ v ˌ ɛ t ə ɹ',herrgott='h ˈ ɛ ɹ ɡ ɔ t',gott='ɡ ˈ ɔ t',mein='m I n',schwester='ʃ v ˈ ɛ s t ə ɹ',gut='ɡ ˈ u t',seán='ʃ ˈ ɔ n',rory='ɹ ˈ ɔ ɹ i',doyle='d ˈ Y l',oskar='ˈ ɔ s k ɑ ɹ',oswin='ˈ ɔ s v i n',ringsend='ɹ ˈ ɪ ŋ z ɛ n d',servus='z ˈ ɛ ɹ v ʊ s',grüß='ɡ ɹ ˈ y s',genau='ɡ ə n ˈ W',babby='b ˈ a b i',goulash='ɡ ˈ u l ɑ ʃ',mam='m ˈ a m',lisbon='l ˈ ɪ z b ə n')
    import re,espeakng_loader; from phonemizer.backend.espeak.wrapper import EspeakWrapper as E; E.set_library(espeakng_loader.get_library_path()); E.set_data_path(espeakng_loader.get_data_path()); from phonemizer import phonemize
    lex={}
    for x in open(D+'lexicon-us-en.txt',encoding='utf8'):
        w,_,q=x.rstrip('\n').partition(' '); lex.setdefault(w,q)
    words=sorted({w for l in new for w in re.findall(r"[a-zäöüßéóñ']+",l['say'].lower())}); odd=[w for w in words if w not in lex and w not in N and w.strip("'")]; tok={x.rsplit(' ',1)[0] for x in open(D+'tokens.txt',encoding='utf8').read().split('\n') if x}
    def kk(i):
        for a,b in (('ː',''),('tʃ','ʧ'),('dʒ','ʤ'),('eɪ','A'),('oʊ','O'),('aɪ','I'),('aʊ','W'),('ɔɪ','Y'),('ɚ','əɹ'),('ɝ','ɜɹ'),('ɐ','ə'),('n̩','ən'),('l̩','əl'),('̩',''),('r','ɹ'),('g','ɡ')): i=i.replace(a,b)
        assert all(c in tok for c in i.strip()),i; return ' '.join(i.strip())
    N.update({w:kk(i) for w,i in zip(odd,phonemize(odd,language='en-us',with_stress=True) if odd else [])}); print(len(odd),'words by rule:',' '.join(odd),flush=True)
    # accents: the same words, other sounds. 1 and 2 light, 3 strong German; ie Irish
    V=set('aeiouæɑɔəɛɜɪʊʌAIOWYQɚɐ'); DEV=dict(zip(['b','d','ɡ','v','z','ʤ','ð'],['p','t','k','f','s','ʧ','s']))
    def german(q,k):
        p=q.split(' '); o=[]
        for i,c in enumerate(p):
            nx=next((x for x in p[i+1:] if x not in 'ˈˌ'),'')
            if c=='w': c='v'
            elif c=='ð': c='z' if k>1 else 'd'
            elif c=='θ': c='s'
            elif c=='ʤ' and k>1: c='ʧ'
            elif c=='æ': c='ɛ'
            elif c=='ʌ' and k>1: c='a'
            elif c=='ɹ' and k>2 and nx in V: c='ʁ'
            elif c=='ŋ' and k>2 and not nx: c='ŋ k'
            if not nx and c in DEV and len(p)>1: c=DEV[c]
            o.append(c)
        return ' '.join(o)
    def irish(q):
        M={'θ':'t','ð':'d','ʌ':'ʊ','æ':'a','O':'o ː','A':'e ː','ɜ':'ɛ','ɑ':'a'}; return ' '.join(M.get(c,c) for c in q.split(' '))
    W2={**lex,**N}; FOREIGN=set('ja nein danke guten morgen kapitän ach na und nicht wahr auf wiedersehen natürlich ruhe immer mit der mutti donnerwetter herrgott gott mein schwester gut herr frau fräulein servus grüß genau'.split())
    def lexicon(a):
        f=f'/tmp/lexicon_{a}.txt'; g=(lambda w,q:q) if a==0 else (lambda w,q:irish(q)) if a=='ie' else (lambda w,q:q if w in FOREIGN else german(q,a)); open(f,'w',encoding='utf8').write('\n'.join(f'{w} {g(w,q)}' for w,q in W2.items() if not re.search(r'\s',w))+'\n'); return f
    # every person a voice of his own: two voices of the model mixed. The mixes go into the places of the first voices of a copy of voices.bin.
    VB=np.fromfile(D+'voices.bin',np.float32); NV=53 if len(VB)%(53*510*256)==0 else len(VB)//(510*256); VB=VB.reshape(NV,510,256); SLOT={}
    def model(a):
        SLOT.clear(); B=VB.copy(); P=sorted({l['who'] for l in new if l['acc']==a and l['who']!='All'})
        for k,w in enumerate(P):
            l=next(l for l in new if l['who']==w); s1=l['v'][0]; s2=l['st'][4] if l['st'] else s1; B[k]=.62*VB[s1]+.38*VB[s2]; SLOT[w]=k
        if a!=2: pass
        B.tofile('/tmp/voices_mix.bin') if P else VB.tofile('/tmp/voices_mix.bin')
        return sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(model=sherpa_onnx.OfflineTtsModelConfig(kokoro=sherpa_onnx.OfflineTtsKokoroModelConfig(model=D+'model.onnx',voices='/tmp/voices_mix.bin',tokens=D+'tokens.txt',data_dir=D+'espeak-ng-data',dict_dir=D+'dict',lexicon=lexicon(a)+','+D+'lexicon-zh.txt'),num_threads=int(os.environ.get('THREADS','2')),provider='cpu')))
    # intonation: the melody is made wider or flatter, shouted higher, and ends the way the speaker's country ends a sentence
    def sing(x,sr,mel,size,lift,kind,acc,fem):
        lo,hi=(110,420) if fem else (60,320); S=parselmouth.Sound(x.astype(np.float64),sampling_frequency=sr)
        try:
            if abs(size-1)>.012: S=call(S,'Change gender',lo,hi,size,0,1,1)
            M=call(S,'To Manipulation',.01,lo,hi); T=call(M,'Extract pitch tier'); n=call(T,'Get number of points')
            if n>3:
                t=np.array([call(T,'Get time from index',i+1) for i in range(n)]); f=np.array([call(T,'Get value at index',i+1) for i in range(n)]); m=np.exp(np.log(f).mean()); g=m*(f/m)**mel*lift; d=S.duration; e=np.clip((t-(t[-1]-.34))/.34,0,1)
                if kind=='?': g*=1+.16*e
                elif acc=='ie': g*=1+.11*e+.045*np.sin(t*5.2)      # the lilt: up at the end of a plain statement
                elif acc!=0: g*=1-.12*e; g*=1+.05*(1-t/d)           # German: starts high, falls firmly
                if kind=='!': g*=1+.06*np.sin(np.clip(t/d,0,1)*np.pi)
                g=np.clip(g,lo*.9,hi*1.15); call(T,'Remove points between',0,d)
                for a1,b1 in zip(t,g): call(T,'Add point',float(a1),float(b1))
                call([M,T],'Replace pitch tier'); S=call(M,'Get resynthesis (overlap-add)')
        except Exception as ex: print('left as it was:',ex)
        return S.values[0]
    def person(l,sr):
        sid=SLOT[l['who']]; _,pitch,pace=l['v']; mel,size,gap,loud,_2=l['st']; fem=l['who'] in ('Kampmann','Weiß','Kühn','Frost'); out=[]
        parts=[p for p in re.findall(r"[^.!?]+[.!?]+['\"]?|[^.!?]+$",l['say']) if re.search(r'\w',p)]; m=[]
        for p in parts: # very short pieces stay with their neighbour, unless the man speaks in telegrams
            if m and gap<.45 and len(m[-1].split())<3 and p.strip()[-1:]==m[-1].strip()[-1:]: m[-1]+=p
            else: m.append(p)
        for k,p in enumerate(m):
            kind='!' if p.strip().endswith('!') else '?' if p.strip().endswith('?') else '.'; words=len(p.split()); sp=pace*(1.07 if kind=='!' else 1)*(.96 if words<4 and kind=='.' else 1)
            x=trim(np.array(tts.generate(p.strip(),sid=sid,speed=float(sp)).samples),sr); x=sing(x,sr,mel*(1.2 if kind=='!' else 1.08 if kind=='?' else 1),size,pitch*(1.13 if kind=='!' else 1),kind,l['acc'],fem)
            x=x/max(np.sqrt((x**2).mean())*5.6,1e-6)*(1.18 if kind=='!' else 1); out.append(x); out.append(np.zeros(int(sr*gap*(.75 if kind=='!' else 1)*(1 if k<len(m)-1 else 0))))
        y=np.concatenate(out); return y,loud
    new.sort(key=lambda l:str(l['acc'])); cur=None; tts=None
    def trim(a,sr):
        e=np.abs(a)>.012; i=np.flatnonzero(e); return a[max(0,i[0]-int(.03*sr)):i[-1]+int(.12*sr)] if len(i) else a
    for n,l in enumerate(new):
        if l['acc']!=cur: tts=None; cur=l['acc']; tts=model(cur); print('accent',cur,flush=True)
        sr=tts.sample_rate
        if l['who']=='All': # many throats
            mix=np.zeros(sr*4); r=np.random.default_rng(3)
            for k,s in enumerate([11,12,13,14,15,16,17,18,24,25,26,27,29,21,22,11,14,17]):
                a=trim(np.array(tts.generate(l['say'],sid=s,speed=float(r.uniform(.95,1.08))).samples),sr); o=int(r.uniform(0,.16)*sr); p=r.uniform(.92,1.07); a=np.interp(np.arange(0,len(a),p),np.arange(len(a)),a); mix[o:o+len(a)]+=a*r.uniform(.5,1)
            a=trim(mix/np.abs(mix).max()*.9,sr); pitch=1
        else:
            a,loud=person(l,sr); a=a*.8*loud**.55; a=np.tanh(a*1.1)/1.1; pitch=1
        sf.write('/tmp/v.wav',a,sr); subprocess.run(['ffmpeg','-loglevel','error','-y','-i','/tmp/v.wav','-af',f'asetrate={int(sr*pitch)},aresample=24000,highpass=f=70,equalizer=f=3000:t=q:w=1.2:g=2.5,acompressor=threshold=0.2:ratio=2.4:attack=8:release=140:makeup=1.35,alimiter=limit=0.95','-ac','1','-b:a','40k',OUT+l['id']+'.mp3'],check=True)
        if n%25==0: print(n,l['who'],l['text'][:50],flush=True)
print('done',sum(os.path.getsize(OUT+f) for f in os.listdir(OUT))//1024,'KB')
