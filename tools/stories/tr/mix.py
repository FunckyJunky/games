import sys,subprocess,numpy as np,importlib.util,wave
from scipy.signal import fftconvolve,butter,sosfilt
g=sys.argv[1];sp=importlib.util.spec_from_file_location('e',f'/home/claude/st/tr/{g}/edit.py');E=importlib.util.module_from_spec(sp);sp.loader.exec_module(E)
R=48000;n=int(E.DUR*R);S=f'/home/claude/st/{g}/snd/';b=E.b
def load(p):return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',p,'-ac','2','-ar',str(R),'-f','f32le','-'],capture_output=True).stdout,'<f4').reshape(-1,2).astype('f8')
voice,mus,fx,wet=[np.zeros((n,2)) for _ in range(4)]
def put(bus,a,t,k=1,fi=.004,fo=.02):
    a=a.copy()*k;L=len(a);q=min(L,int(fi*R));a[:q]*=np.linspace(0,1,q)[:,None];q=min(L,int(fo*R));a[-q:]*=np.linspace(1,0,q)[:,None];i=int(t*R);m=min(L,n-i)
    if m>0:bus[i:i+m]+=a[:m]
seg=lambda a,x,y:a[int(x*R):int(y*R)]
rng=np.random.default_rng(1);ir=rng.normal(size=(int(2.4*R),2))*np.exp(-np.linspace(0,7.5,int(2.4*R)))[:,None];ir=sosfilt(butter(2,[180,4500],'band',fs=R,output='sos'),ir,axis=0);ir/=np.sqrt((ir**2).sum(0))
C={}
for t,s,x,y in E.V:
    a=C.setdefault(s,load(f'/home/claude/st/{g}/voice/{s}.mp3'));c=seg(a,x,y);v=c[np.abs(c).max(1)>.01];c=c*(10**(-19/20)/np.sqrt((v**2).mean()));put(voice,c,t,1,.02,.06);put(wet,c,t,.22 if g=='sig' else .12)
sc=load(f'tr/{g}/score.mp3');q=np.arange(int(1.8*R))/R
def boom(f=44,d=2.6,k=.8):
    x=np.sin(6.2832*(f*q+22*(1-np.exp(-q*9))/9))*np.exp(-q*d)+.25*np.random.default_rng(2).normal(size=len(q))*np.exp(-q*26);return np.stack([x,x],1)*k
if g=='sig':
    put(mus,seg(sc,0,71),0,1,.3,2);put(fx,load(S+'s_field.mp3'),0,.5,1.5,2);put(fx,seg(load(S+'s_cutting.mp3'),0,14),5.5,.7,1.5,2);put(fx,seg(load(S+'s_cutting.mp3'),0,14),19.6,.7,1.5,2);put(fx,seg(load(S+'s_cutting.mp3'),0,12),32.5,.9,1.5,.4)
    tr=load(S+'s_train.mp3');put(fx,seg(tr,4.6,13),b(0)-3.9,.9,3.2,3);put(fx,seg(tr,5.5,12),b(22),.9,1.2,.05)
    for t,k in((b(0),1),(b(3),.5),(b(7),.5),(b(11),.7),(b(28.6),1.1)):put(fx,boom(),t,k*.8);put(wet,boom(),t,k*.25)
    end=load(S+'m_calm.mp3');put(mus,seg(end,0,10.5),69.0,.9,1.2,3)
    gain=[(0,1.5),(42,1.5),(44,1.4),(67,1.4),(68,1.3),(E.DUR,1.3)]
else:
    put(mus,seg(sc,0,b(19)-.03),0,1,.4,.05);put(fx,seg(load(S+'s_square.mp3'),0,14),0,.35,1.5,2);put(fx,seg(load(S+'s_square.mp3'),0,14),18,.35,1.5,2);put(fx,seg(load(S+'s_river.mp3'),0,8),40,.6,.5,.6)
    fl=load(S+'s_flap.mp3');put(fx,fl,45.9,.8);put(fx,fl,b(0),.9);put(fx,load(S+'s_flock.mp3'),b(12),.45);put(fx,fl,b(14),.8);put(fx,load(S+'s_high.mp3'),35.4,.35,.6,1.5);put(fx,load(S+'s_high.mp3'),61.4,.8,.8,2)
    dr=load(S+'s_drop.mp3');put(fx,dr,67.0,1.3);put(wet,dr,67.0,1.0);put(fx,dr,77.6,1.3);put(wet,dr,77.6,.9)
    for t,k in((b(0),.9),(b(4),.4),(b(8),.4),(b(13),.5)):put(fx,boom(48,3.2),t,k*.6)
    end=load(S+'m_calm.mp3');put(mus,seg(end,0,25),62.0,.8,2,3.5)
    gain=[(0,.8),(35,.8),(47.7,.85),(47.86,2.1),(61.4,2.1),(61.9,1.1),(76,1.1),(78,1.6),(E.DUR,1.6)]
mus*=np.interp(np.arange(n)/R,*zip(*gain))[:,None]
W=np.stack([fftconvolve(wet[:,c],ir[:,c])[:n] for c in(0,1)],1)
e=np.abs(voice).max(1);k=int(.12*R);e=np.convolve(e,np.ones(k)/k,'same');k=int(.4*R);d=np.convolve((e>.012).astype(float),np.ones(k)/k,'same');mus*=(1-.72*d)[:,None]
bp=butter(3,[300,4000],'band',fs=R,output='sos');vb,rb=sosfilt(bp,voice,axis=0),sosfilt(bp,mus+fx+W,axis=0);G=np.ones(n)
for t,s,x,y in E.V:
    z=slice(int(t*R),int((t+y-x)*R));r=20*np.log10(vb[z].std()/(rb[z].std()+1e-9));up=float(np.clip(10-r,-2,7));G[int(max(0,t-.15)*R):int((t+y-x+.2)*R)]=10**(up/20);print('%.1f: %.1f dB, +%.1f'%(t,r,up))
G=np.convolve(G,np.ones(2400)/2400,'same');x=mus+voice*G[:,None]+fx+W;a=int((E.DUR-1.5)*R);x[a:]*=np.linspace(1,0,n-a)[:,None]
x/=np.sqrt((x**2).mean())/.155
x=np.tanh(x*.9)*.93
w=wave.open(f'tr/{g}/mix.wav','wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(R);w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes());w.close()
print(' '.join('%d:%d'%(i//R,20*np.log10(np.sqrt((x[i:i+R]**2).mean())+1e-6)) for i in range(0,n,R)))
