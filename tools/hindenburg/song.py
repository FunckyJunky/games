# Makes public/hindenburg/voice/song/0..7.mp3: the crew singing "Roll, Grey Lady" (words in js/plans.js, tune below). The speech model says each line in several voices, and Praat lays them on the notes of a waltz: 100 beats a minute, six beats a line.
import os,re,subprocess,sys,numpy as np,soundfile as sf,sherpa_onnx,parselmouth; from parselmouth.praat import call
H=os.path.dirname(os.path.abspath(__file__)); P=H+'/../../public/hindenburg/'; OUT=P+'voice/song/'; os.makedirs(OUT,exist_ok=True); D=os.environ.get('KOKORO','/home/claude/tts/kokoro-multi-lang-v1_0')+'/'
W=re.findall(r"'([^']+)'",re.search(r"SONG = .*?words: \[(.*?)\]",open(P+'js/plans.js',encoding='utf8').read(),re.S).group(1)); assert len(W)==8
BEAT=.64; M=[[(0,1),(4,1),(7,1),(7,2),(4,1)],[(0,1),(4,1),(7,1),(9,2),(7,1)],[(9,1),(9,1),(7,1),(5,2),(9,1)],[(7,1),(6,1),(7,1),(11,2),(7,1)],[(12,2),(7,1),(12,2),(7,1)],[(9,2),(5,1),(9,2),(5,1)],[(11,1),(9,1),(7,1),(9,1),(7,1),(5,1)],[(4,2),(2,1),(0,3)]]
VO=[(14,98,1),(27,98,.9),(24,196,.8),(16,196,1),(12,196,.7),(23,196,.75),(18,98,.7)] # voice, G it sings from, loudness
tts=sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(model=sherpa_onnx.OfflineTtsModelConfig(kokoro=sherpa_onnx.OfflineTtsKokoroModelConfig(model=D+'model.onnx',voices=D+'voices.bin',tokens=D+'tokens.txt',data_dir=D+'espeak-ng-data',dict_dir=D+'dict',lexicon=D+'lexicon-us-en.txt,'+D+'lexicon-zh.txt'),num_threads=2,provider='cpu')))
def trim(a,sr):
    i=np.flatnonzero(np.abs(a)>.012); return a[max(0,i[0]-int(.02*sr)):i[-1]+int(.06*sr)]
rng=np.random.default_rng(4)
for k,(t,mel) in enumerate(zip(W,M)):
    L=BEAT*6; mix=np.zeros(int(24000*(L+.5)))
    for sid,g,vol in VO:
        a=tts.generate(re.sub(r'[,.]',' ',t).strip()+'.',sid=sid,speed=.82); sr=a.sample_rate; x=trim(np.array(a.samples),sr); S=parselmouth.Sound(x.astype(np.float64),sampling_frequency=sr); T=L-.18; f=T/S.duration
        m=call(S,'To Manipulation',.01,65,450); dt=call('Create DurationTier','d',0,S.duration); call(dt,'Add point',S.duration/2,float(np.clip(f,.5,2.6))); call([m,dt],'Replace duration tier'); p=call('Create PitchTier','p',0,S.duration); s=0
        for n,b in mel:
            a0,a1=s/6*S.duration,(s+b)/6*S.duration; fr=g*2**(n/12); fr=fr/2 if fr>400 else fr; det=1+rng.uniform(-.007,.007)
            for q in np.arange(a0+.012,a1-.004,.02): call(p,'Add point',float(q),float(fr*det*(1+.011*np.sin(q*f*2*np.pi*5.2)*min(1,(q-a0)*f/.25))))
            s+=b
        call([m,p],'Replace pitch tier'); y=call(m,'Get resynthesis (overlap-add)').values[0]; y=y/max(np.sqrt((y**2).mean()),1e-6)*.09*vol; o=int(rng.uniform(.0,.05)*sr); y=y[:len(mix)-o]; mix[o:o+len(y)]+=y
    e=mix.copy()
    for d,v in ((.031,.28),(.053,.2),(.087,.12)): n=int(d*24000); e[n:]+=mix[:-n]*v   # the room
    e=np.tanh(e*1.6)/1.6; e/=np.abs(e).max()/.9; sf.write('/tmp/song.wav',e,24000); subprocess.run(['ffmpeg','-loglevel','error','-y','-i','/tmp/song.wav','-af','highpass=f=80,equalizer=f=2800:t=q:w=1.2:g=2','-ac','1','-b:a','56k',OUT+f'{k}.mp3'],check=True); print(k,t,round(len(e)/24000,2),flush=True)
