import numpy as np,librosa,soundfile as sf,json,glob,re,warnings,sys;warnings.filterwarnings('ignore')
from scipy.signal import fftconvolve,butter,sosfilt
SR=48000;R='/tmp/vsco/r/Strings/';rng=np.random.default_rng(7)
def bank(pat):
    B={}
    for p in sorted(glob.glob(R+pat)):
        y,sr=sf.read(p);y=y if y.ndim==2 else np.stack([y,y],1);e=np.abs(y).max(1);k=int(np.argmax(e>e.max()*.04));y=y[max(0,k-int(.02*sr)):]
        if sr!=SR:y=np.stack([librosa.resample(y[:,c],orig_sr=sr,target_sr=SR) for c in(0,1)],1)
        m=y[int(.5*SR):int(2.5*SR)].mean(1) if len(y)>3*SR else y.mean(1)
        f0,v,_=librosa.pyin(m.astype('f4'),fmin=28,fmax=700,sr=SR,frame_length=8192);f=np.nanmedian(f0)
        if not f>0:continue
        note=float(librosa.hz_to_midi(f));y=y/np.sqrt((y[int(.4*SR):int(1.6*SR)]**2).mean()+1e-9)*.1;B.setdefault(round(note),(note,y,p.split('/')[-1]))
    return B
CE=bank('Cello Section/susvib/*_v1_*.wav');BA=bank('Solo Contrabass/SusVib/*_v1_*.wav');PZ=bank('Solo Contrabass/Pizz/*_v1_rr1.wav')
for n,b in(('cello',CE),('bass',BA),('pizz',PZ)):print(n,[(k,round(v[0]-k,2),round(len(v[1])/SR,1)) for k,v in sorted(b.items())])
def voice(B,m,dur,vel,att=.11,rel=.45,sus=True):
    k=min(B,key=lambda q:abs(q-m));n,y,_=B[k];r=2**((m-n)/12)*2**(rng.normal(0,1.5)/1200);need=int((dur+rel)*SR);src=np.arange(need)*r
    L=len(y)
    if sus and src[-1]>L-SR*.5: # go back and forth softly in the middle of the bow
        a,b=int(1.0*SR),int(max(2.2*SR,L-1.0*SR));X=int(.35*SR);b=min(b,L-X-2);seg=y[a:b+X].copy();w=np.linspace(0,1,X)[:,None];body=seg[:b-a].copy();body[:X]=seg[:X]*np.sqrt(w)+seg[b-a:b-a+X]*np.sqrt(1-w);y=np.concatenate([y[:b]]+[body]*int(src[-1]/(b-a)+2))
    i=np.minimum(src.astype(int),len(y)-2);f=(src-i)[:,None];f=np.clip(f,0,1);o=y[i]*(1-f)+y[i+1]*f
    e=np.ones(need);A=int(att*SR);e[:A]=np.sin(np.linspace(0,np.pi/2,A))**2;Q=int(rel*SR);e[-Q:]*=np.cos(np.linspace(0,np.pi/2,Q))**2
    if sus:t=np.arange(need)/need;e*=.82+.18*np.sin(np.pi*np.minimum(1,t*1.15))
    return o*(e*vel)[:,None]
def mixd(ev,T,B,pan,**k):
    o=np.zeros((int((T+6)*SR),2))
    for a,d,m,v in ev:
        if d<.12:continue
        x=voice(B,m,d,v,**k);i=int(max(0,a)*SR);x=x[:len(o)-i];o[i:i+len(x)]+=x*np.array([1-pan,1+pan])
    return o
def room(x,wet=.28):
    n=int(2.6*SR);t=np.arange(n)/SR;h=np.stack([rng.normal(size=n),rng.normal(size=n)],1)*np.exp(-t*2.9)[:,None]*np.minimum(1,t/.018)[:,None];h=sosfilt(butter(2,[120,2600],'band',fs=SR,output='sos'),h,axis=0);h/=np.sqrt((h**2).sum(0));w=np.stack([fftconvolve(x[:,c],h[:,c])[:len(x)] for c in(0,1)],1);return x+wet*w
LP=butter(1,3200,'low',fs=SR,output='sos');HP=butter(2,38,'high',fs=SR,output='sos')
def done(x,T,name,rms=-21):
    x=sosfilt(HP,sosfilt(LP,room(x),axis=0),axis=0)[:int(T*SR)];x*=10**(rms/20)/np.sqrt((x**2).mean());p=np.abs(x).max()
    x=np.tanh(x/.8)*.8 if p>.8 else x;x[-int(1.5*SR):]*=(np.linspace(1,0,int(1.5*SR))**1.5)[:,None];sf.write('/tmp/calm/%s.wav'%name,x,SR);print(name,'peak',round(p,2))
def load(n):e,T=json.load(open('/tmp/calm/n_%s.json'%n));return e,T
def clusters(e):
    C=[]
    for a,b,m,v in e:
        if C and a-C[-1][0]<.09:C[-1][1].append((m,v))
        else:C.append([a,[(m,v)]])
    return C
def line(S,T,oct_,vel=1.0,mx=5.0,gap=9):
    # S: (time, midi). tied notes: the same pitch again is held, not struck again
    M=[]
    for a,m in S:
        if M and M[-1][1]==m and a-M[-1][0]<mx:continue
        M.append([a,m])
    ev=[]
    for i,(a,m) in enumerate(M):
        z=M[i+1][0] if i+1<len(M) else T-2;d=min(z-a,mx);ev.append((a-.05,d+.10,m-oct_,vel*(.92+.08*np.sin(i*1.7))))
    return ev
CH={'Dm':(2,5,9),'Bb':(10,2,5),'Gm':(7,10,2),'A':(9,1,4),'F':(5,9,0),'C':(0,4,7),'Am':(9,0,4)}
def chords(e,T,t0,bar):
    out=[];t=t0
    while t<T-2:
        c=np.zeros(12)
        for a,b,m,v in e:
            if t-.06<=a<t+bar-.06:c[m%12]+=v*(1.4 if a<t+.1 else 1)*(.35 if m%12==9 else 1)
        best=max(CH,key=lambda q:sum(c[k] for k in CH[q])+.6*c[CH[q][0]]+(.25 if q=='Dm' else 0)-.8*sum(c[k] for k in range(12) if k not in CH[q]));out.append((t,CH[best][0],best));t+=bar
    return out
def bassline(ch,T,bar,vel,hold=4):
    ev=[];i=0
    while i<len(ch):
        j=i
        while j+1<len(ch) and ch[j+1][1]==ch[i][1] and j-i+1<hold:j+=1
        r=ch[i][1];m=r+36 if r>=2 else r+36  # D2..C#3
        if m>45:m-=12
        ev.append((ch[i][0]-.05,(j-i+1)*bar+.1,m,vel));i=j+1
    return ev
def fill(ch,bar,vel):# inner cello voice: the fifth or third, held
    ev=[]
    for i,(t,r,n) in enumerate(ch):
        k=CH[n][2];m=48+k if k<8 else 36+k
        if ev and ev[-1][2]==m and t-ev[-1][0]<bar*4:ev[-1]=(ev[-1][0],t+bar-ev[-1][0]+.1,m,vel)
        else:ev.append((t-.05,bar+.1,m,vel))
    return ev
if __name__=='__main__':
    # ---- walking
    e,T=load('walk');bar=.3955*3;C=clusters(e);S=[]
    for a,N in C:
        m,v=max(N);  # the tune is the top note, struck harder than the figure around it
        if m>=77 and (v>.58 or m>81):S.append((a,m))
    S=[p for i,p in enumerate(S) if not(0<i<len(S)-1 and S[i-1][1]-p[1]>=11 and S[i+1][1]-p[1]>=9)]
    ch=chords(e,T,.16,bar);print('walk',[c[2] for c in ch]);print([librosa.midi_to_note(m-24,unicode=False) for a,m in S][:40])
    mel=line(S,T,24,.95);x=mixd(mel,T,CE,-.12)+mixd(bassline(ch,T,bar,.62),T,BA,.1,att=.25,rel=.7)+mixd([(t,1.5,(r+36 if r+36<=45 else r+24),.34) for t,r,n in ch[::2]],T,PZ,.12,att=.004,rel=.5,sus=False)+.3*mixd(fill(ch,bar,.8),T,CE,.25,att=.4,rel=.8);done(x,T,'m_walkc');json.dump(mel,open('/tmp/calm/mel_walk.json','w'))
    # ---- the doll
    e,T=load('doll');q=.3967*2;C=clusters(e);S=[]
    for a,N in C:
        N=[n for n in N if n[0]!=81 and n[0]>=76];
        if N and abs((a/q)-round(a/q))<.2:
            c=[n for n in N if n[1]>.45] or N;S.append((a,max(c)[0] if max(c)[0]<=93 else (sorted(c)[-2][0] if len(c)>1 else max(c)[0]-12)))
    ch=chords(e,T,0,q*3);print('doll',[c[2] for c in ch]);print([librosa.midi_to_note(m-36,unicode=False) for a,m in S][:48])
    mel=line(S,T,36,.95,mx=q*3.1);x=mixd(mel,T,CE,-.1)+mixd(bassline(ch,T,q*3,.55,hold=2),T,BA,.1,att=.3,rel=.8)+.26*mixd(fill(ch,q*3,.8),T,CE,.25,att=.5,rel=.9);done(x,T,'m_dollc');json.dump(mel,open('/tmp/calm/mel_doll.json','w'))
    # ---- the theme, in step with the singing
    V,_=librosa.load('/tmp/calm/m_vox.wav',sr=16000);f0,vo,_=librosa.pyin(V,fmin=208,fmax=900,sr=16000,frame_length=1024,hop_length=160);rm=librosa.feature.rms(y=V,frame_length=1024,hop_length=160)[0];n=min(len(f0),len(rm));mm=librosa.hz_to_midi(f0[:n]);ok=~np.isnan(mm)&(rm[:n]>.012)
    N=[];i=0
    from scipy.ndimage import median_filter
    mm2=np.where(ok,mm,-1);g=np.where(ok,median_filter(np.where(ok,mm,0),25),-1);g=np.where(g>40,np.round(g),-1)
    SC={2,4,5,7,9,10,0,1}
    while i<n:
        if g[i]<0:i+=1;continue
        j=i
        while j<n and g[j]==g[i]:j+=1
        if j-i>=11:N.append([i*.01,j*.01,int(g[i])])
        i=j
    # join pieces of one note, drop slides
    M=[]
    for a,b,m in N:
        if M and M[-1][2]==m and a-M[-1][1]<.30:M[-1][1]=b
        elif m%12 in SC:M.append([a,b,m])
        elif M and a-M[-1][1]<.15:M[-1][1]=b
    M=[x for x in M if x[1]-x[0]>.16];print('sung',len(M),[(round(a,1),librosa.midi_to_note(m,unicode=False)) for a,b,m in M][:40])
    mel=[]
    for i,(a,b,m) in enumerate(M):z=M[i+1][0] if i+1<len(M) else b+1.5;d=min(z-a,b-a+.9);mel.append((a-.04,d+.08,m-12,.95))
    e,T=load('thi')
    # before and between the singing: the slow figure of the music box, three octaves down
    C=clusters([x for x in e if x[2]>=74]);free=lambda t:all(not(a-1.0<t<b+1.2) for a,b,m in M);S=[(a,max(N_)[0]) for a,N_ in C if free(a)]
    S=[(a,m if m<=89 else m-12) for a,m in S];inter=[]
    for i,(a,m) in enumerate(S):
        z=S[i+1][0] if i+1<len(S) else T-1.5;z=min([z]+[x[0] for x in M if x[0]>a]);
        if inter and inter[-1][2]==m-36 and a-inter[-1][0]<3.2:inter[-1]=(inter[-1][0],z-inter[-1][0]+.1,m-36,.7)
        else:inter.append((a-.05,min(z-a,3.2)+.1,m-36,.7))
    low={}
    for a,b,m,v in e:
        if m<=46:low.setdefault(int(a/1.565),[]).append((m,v,a))
    bl=[];last=None
    for t in np.arange(0,T-3,1.565):
        c=low.get(int(t/1.565+.001));m=min(c)[0] if c else (last or 38);m=m if m%12 in SC else (last or 38);m=m+12 if m<33 else m;m=m-12 if m>45 else m
        if last==m and t-bl[-1][0]<6:bl[-1]=(bl[-1][0],t+1.565-bl[-1][0]+.1,m,.6)
        else:bl.append((t-.05,1.665,m,.6))
        last=m
    print('bass',[librosa.midi_to_note(x[2],unicode=False) for x in bl])
    x=mixd(mel,T,CE,-.1)+mixd(inter,T,CE,-.1,att=.2,rel=.8)+mixd(bl,T,BA,.1,att=.3,rel=.8);done(x,T,'m_thic');json.dump(mel,open('/tmp/calm/mel_thi.json','w'))
