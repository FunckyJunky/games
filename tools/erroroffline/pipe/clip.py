#!/usr/bin/env python3
"""clip.py film.raw|film.mp4 song words.srt "Title" out.eoclip : a music clip for the radio of the hut (clip.h). film.raw = rgb24, 240x160, 25 pictures a second; another film is made to fit.
Clips are his own: never put one in this repository, in the OPK or on the site."""
import sys,subprocess,struct,re,os,tempfile,unicodedata
film,song,srt,title,out=sys.argv[1:6];T=tempfile.mkdtemp();GOP=25;FPS=25;Q=os.environ.get('Q','5')
src=['-f','rawvideo','-pix_fmt','rgb24','-s','240x160','-r','25','-i',film] if film.endswith('.raw') else ['-i',film,'-vf','fps=25,scale=240:160:force_original_aspect_ratio=increase:flags=area,crop=240:160']
subprocess.run(['ffmpeg','-v','error','-y',*src,'-an','-c:v','mpeg1video','-bf','0','-g',str(GOP),'-sc_threshold','1000000000','-q:v',Q,'-pix_fmt','yuv420p','-f','mpeg1video',T+'/v'],check=True)
subprocess.run(['ffmpeg','-v','error','-y','-i',song,'-vn','-map_metadata','-1','-ac','1','-ar','44100','-b:a',os.environ.get('A','112k'),'-write_xing','0','-id3v2_version','0','-f','mp3',T+'/a'],check=True)
v=open(T+'/v','rb').read();a=open(T+'/a','rb').read()
I=[m.start() for m in re.finditer(b'\x00\x00\x01\xb3',v)];n=len(re.findall(b'\x00\x00\x01\x00',v));assert len(I)==(n+GOP-1)//GOP,(len(I),n);I.append(len(v))
while len(I)<n//GOP+2:I.append(len(v))
sec=lambda s:sum(float(x)*k for x,k in zip(s.replace(',','.').split(':'),(3600,60,1)));L=[]
for b in re.split(r'\n\s*\n',open(srt,encoding='utf-8').read().strip()):
    l=b.split('\n');i=next((i for i,x in enumerate(l) if '-->' in x),None)
    if i is None:continue
    p,q=[x.strip().split(' ')[0] for x in l[i].split('-->')];s=re.sub(r'\[.*?\]|<.*?>','',' '.join(l[i+1:])).replace('\u2019',"'").replace('\u2014','-').strip()
    s=unicodedata.normalize('NFKD',s).encode('ascii','ignore')[:87]
    if s:L.append(struct.pack('<ff88s',sec(p)-.1,sec(q),s))
offl=120;offi=offl+len(L)*96;offv=offi+len(I)*4;offa=offv+len(v)
d=b'EOCL'+struct.pack('<12If64s',1,FPS,n,GOP,240,160,len(L),offl,offi,offv,offa,len(a),n/FPS,title.encode('ascii','ignore')[:63])+b''.join(L)+struct.pack('<%dI'%len(I),*I)+v+a
open(out,'wb').write(d);print(out,'%.1f MB'%(len(d)/1e6),'%.1f s'%(n/FPS),len(L),'lines')
