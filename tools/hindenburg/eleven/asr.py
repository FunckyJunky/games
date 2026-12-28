import sherpa_onnx,numpy as np,subprocess
D='/home/claude/tts/asr/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/'
def load(f,sr=16000): return np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(sr),'-f','f32le','-']),np.float32)
def rec(): return sherpa_onnx.OfflineRecognizer.from_transducer(encoder=D+'encoder.int8.onnx',decoder=D+'decoder.int8.onnx',joiner=D+'joiner.int8.onnx',tokens=D+'tokens.txt',num_threads=2,model_type='nemo_transducer')
def hear(r,x):
    s=r.create_stream(); s.accept_waveform(16000,x); r.decode_stream(s); return s.result
def gaps(x,sr=16000,th=-42,mn=.25):
    h=sr//100; n=len(x)//h; e=20*np.log10(np.sqrt((x[:n*h].reshape(n,h)**2).mean(1))+1e-6); e-=np.percentile(e,95); q=e<th+14; o=[];i=0
    while i<n:
        if q[i]:
            j=i
            while j<n and q[j]: j+=1
            if (j-i)/100>=mn: o.append((i/100,j/100))
            i=j
        else: i+=1
    return o
