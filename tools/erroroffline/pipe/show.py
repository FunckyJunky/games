"""show.py - builds the radio show and the way Glovia comes in, from takes of two voices."""
from lib import *
def show(D,date,para,song,lyr,cfg):
    """cfg: g,h = names of the takes; seq = [[who, paragraph, seconds before it], ... , ["song",0,.5], ...] where who is g or h;
    starts = the index in seq where each of the 8 parts begins (part 7 = the song); bed = music take; marks {"RADM": word, "REYE": word}"""
    seq=cfg['seq'];t=0;V={'g':[],'h':[]};W=[];P={};song0=0
    for n,(k,i,g) in enumerate(seq):
        t+=g
        if n in cfg['starts']:P[n]=t
        if k=='song':song0=t;t+=len(song)/SR-1.5;continue
        s,w=para(cfg[k],i);V[k].append((t,s));W+=[(x,a+t,b+t,0 if k=='g' else 1) for x,a,b in w];t+=max(w[-1][2]+.08,len(s)/SR-.12)
    T=t+3.6;N=int(T*SR);out0=P[cfg['starts'][-1]]
    def lay(k):
        o=np.zeros(N+3*SR,'f4')
        for q,s in V[k]:i=int(q*SR);o[i:i+len(s)]+=fadeio(s)
        return level(o[:N])
    vg,vh=lay('g'),lay('h');voice=vg+vh;bed=loop(load(f'{CACHE}/takes/{date}-{cfg["bed"]}.mp3'),N);bed*=.1/np.sqrt((bed**2).mean());tt=np.arange(N)/SR
    gate=np.interp(tt,[0,song0-1.2,song0+.3,out0-3,out0-.5,T-3,T-.1],[1,1,0,0,1,1,0]);mix=voice+bed*(.95-.70*talkenv(voice))*gate
    s0=int(song0*SR);S=song*(.13/np.sqrt((song**2).mean()));e=min(N,s0+len(S));S=S[:e-s0].copy();f=int(1.5*SR);S[-f:]*=np.linspace(1,0,f);mix[s0:e]+=S
    L=[(a+song0,b+song0,[x+song0 for x in w],bm,2) for a,b,w,bm,_ in lyr];h,s,who=packcaps(cards(W),extra=L)
    mk={}
    for m,d in(('RADM',1e6),('REYE',1e6)):
        w=(cfg.get('marks') or {}).get(m);mk[m]=next((a for x,a,b,k in W if w and norm(x)==norm(w)),d) if w else d
        assert not w or mk[m]<1e6,f'show: no word {w!r} for {m}'
    pp=[0]+[P[n]-.35 for n in cfg['starts'][1:]]+[T];assert len(pp)==len(cfg['parts'])+1
    print('show %.0f s'%T,[round(p) for p in pp])
    return '#define RTOT %.3ff\n#define RSONG %.3ff\n#define RADM %.3ff\n#define REYE %.3ff\n#define RPN %d\nstatic const float RP[RPN+1]={%s};\nstatic const u8 RWHO[]={%s};\nstatic const char RMO[]="%s";'%(T,song0,mk['RADM'],mk['REYE'],len(pp)-1,','.join('%.3ff'%p for p in pp),','.join(map(str,who)),mouth([vg,vh],T)),(h,s),mix
def arrival(D,date,para,pre):
    """cfg D['way_in']: g, h = takes; hut, outside, landed, answer = paragraphs of Glovia (in the hut; shouting outside; just fallen in; her reply),
    wait, dry, live = paragraphs of Harmen (waiting; his dry remark; 'we zijn live'); fx = sound take of the accident; rush = music take (the bed of the show, played fast)"""
    c=D['way_in'];N=int(28*SR);vo={'g':np.zeros(N,'f4'),'h':np.zeros(N,'f4')};ef=np.zeros(N,'f4');W=[];rng=np.random.default_rng(5)
    def noise(d,k,v,dec):n=int(d*SR);t=np.arange(n)/SR;return (np.convolve(rng.standard_normal(n),np.hanning(k)/(k/2),'same')*v*np.exp(-t*dec)).astype('f4')
    def say(k,i,t,g=1):
        s,w=para(c[k],i);s=fadeio(level(s))*g;a=int(t*SR);vo[k][a:a+len(s)]+=s;W.extend((x,p+t,q+t,0 if k=='g' else 1) for x,p,q in w);return t+len(s)/SR
    def fx(s,t,g=1):a=int(t*SR);b=min(N,a+len(s));ef[a:b]+=s[:b-a]*g
    e=say('g',c['hut'],.35);tb=e+.55
    for q in range(5):fx(noise(.09,40,.5,45),e-.15+q*.13)
    e=say('h',c['wait'],tb+.35,.95);ta=e-.1;f=load(pre+c['fx']+'.mp3');f=f/np.abs(f).max()*.42;fx(f,ta+c.get('fx_at',0))
    e=say('g',c['outside'],ta+.15);tc=min(max(e+.75,ta+len(f)/SR*.92),ta+5.4)
    fx(noise(.7,300,1.6,8),tc+.05)
    for q in range(4):fx(noise(.09,50,.45,40),tc+.12+q*.12)
    e=say('g',c['landed'],tc+.45);th=e+.4;e=say('h',c['dry'],th);tg=e+.25;e=say('g',c['answer'],tg);tl=e+.45;e=say('h',c['live'],tl);T=e+.55;n=int(T*SR)
    x=load(pre+c['rush']+'.mp3');R=np.interp(np.arange(int(len(x)/1.32))*1.32,np.arange(len(x)),x).astype('f4');R=loop(R,n) if len(R)<n else R[:n];R=R*.055/np.sqrt((R**2).mean());tt=np.arange(n)/SR;v=vo['g']+vo['h']
    mix=v[:n]+ef[:n]+R*np.interp(tt,[0,tb-.3,tb,tc,tl-.3,tl+.3],[.3,.6,1.2,1.0,.7,0])*(1-.45*talkenv(v[:n],.36));f=int(.15*SR);mix[-f:]*=np.linspace(1,0,f)
    h,s,who=packcaps(cards(W),tail=.6);print('way in %.1f s, outside %.1f action %.1f studio %.1f'%(T,tb,ta,tc))
    return 'typedef struct{float b,a,c,h,g,l,end;const char*who,*mo;}Intro;\nstatic const Intro IVD={%s,"%s","%s"};'%(','.join('%.3ff'%z for z in(tb,ta,tc,th,tg,tl,T)),''.join('1' if k else '0' for k in who),mouth([vo['g'],vo['h']],T)),(h,s),mix
