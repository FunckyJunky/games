#!/usr/bin/env python3
"""stems.py song.mp3 out_music.wav out_voice.wav : split a song into music and vocals (UVR MDX-Net Voc FT, runs on the processor).
The two add up to the song exactly, so they can fade against each other. About 1x real time."""
import sys,os,subprocess,numpy as np
D=os.path.expanduser('~/.cache/erroroffline');os.makedirs(D,exist_ok=True)
M=D+'/voc.onnx'
if not os.path.exists(M):
    subprocess.run(['curl','-fsSL','--retry','3','-o',M+'.part','https://github.com/k2-fsa/sherpa-onnx/releases/download/source-separation-models/UVR-MDX-NET-Voc_FT.onnx'],check=True);os.rename(M+'.part',M)
try:import sherpa_onnx
except ImportError:
    subprocess.run([sys.executable,'-m','pip','install','-q','--break-system-packages','sherpa-onnx'],check=True);import sherpa_onnx
SR=44100
x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',sys.argv[1],'-ac','2','-ar',str(SR),'-f','f32le','-'],capture_output=True,check=True).stdout,'f4').reshape(-1,2).T.copy()
c=sherpa_onnx.OfflineSourceSeparationConfig(model=sherpa_onnx.OfflineSourceSeparationModelConfig(uvr=sherpa_onnx.OfflineSourceSeparationUvrModelConfig(model=M),num_threads=1,provider='cpu'))
S=sherpa_onnx.OfflineSourceSeparation(c)
# pieces of 8 seconds that overlap by 1.5, so it fits in little memory
n=x.shape[1];v=np.zeros_like(x);wt=np.zeros(n,'f4');L=8*SR;O=int(1.5*SR);a=0
while a<n:
    b=min(n,a+L);r=S.process(sample_rate=SR,samples=np.ascontiguousarray(x[:,a:b]));p=np.asarray(r.stems[0].data);k=min(p.shape[1],b-a);w=np.ones(k,'f4')
    if a:w[:O]=np.linspace(0.001,1,O)[:k]
    if b<n:w[-O:]=np.linspace(1,0.001,O)[-k:]
    v[:,a:a+k]+=p[:,:k]*w;wt[a:a+k]+=w;a+=L-O
    if b==n:break
v/=np.maximum(wt,1e-3);m=x-v
rms=lambda a:float(np.sqrt((a**2).mean()))
print('seconds %.1f rate %d vocals rms %.4f music rms %.4f'%(n/SR,SR,rms(v),rms(m)))
for a,p in((m,sys.argv[2]),(v,sys.argv[3])):
    subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','2','-i','-','-c:a','pcm_f32le',p],input=a.T.astype('f4').tobytes(),check=True)
