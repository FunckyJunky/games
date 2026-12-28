# trailer.py <sig|pri>: the website's trailer for the small screen: 240x160, words as subtitles (tcap.h)
import sys,subprocess,importlib.util
g=sys.argv[1];sp=importlib.util.spec_from_file_location('e',f'/home/claude/st/tr/{g}/edit.py');E=importlib.util.module_from_spec(sp);sp.loader.exec_module(E)
S=max((v for v in vars(E).values() if isinstance(v,list) and v and isinstance(v[0],tuple) and isinstance(v[0][1],str) and v is not getattr(E,'V',0)),key=len)
end=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',f'/home/claude/st/tr/{g}/trailer.mp4'],capture_output=True,text=True).stdout)
C=[];L=[]
for i,x in enumerate(S):
    a,b=x[0],(S[i+1][0] if i+1<len(S) else end+1)
    if x[1]=='card':C.append((a,b))
    if x[1]=='logo':L.append((a,b))
en=lambda R:'+'.join(f'gte(t\\,{a-.02:.3f})*lt(t\\,{b-.02:.3f})' for a,b in R) or '0'
f=(f"[0:v]fps=24,split=3[a][b][c];[a]crop=804:536:238:92,scale=240:160:flags=lanczos[A];[b]crop=1160:720:60:0,scale=240:-2:flags=lanczos,pad=240:160:0:(oh-ih)/2:0x050405[B];"
   f"[c]crop=880:500:200:0,scale=240:-2:flags=lanczos,pad=240:160:0:(oh-ih)/2:0x050405[D];[A][B]overlay=enable='{en(C)}'[x];[x][D]overlay=enable='{en(L)}',eq=gamma=1.06[v]")
subprocess.run(['ffmpeg','-v','error','-y','-i',f'/home/claude/st/tr/{g}/trailer.mp4','-filter_complex',f,'-map','[v]','-an','-c:v','mpeg1video','-b:v','420k','-maxrate','800k','-bufsize','500k','-g','24','-bf','2','-r','24',f'{g}/data/trailer.mpg'],check=True)
q=[(a,b,x) for a,b,x in E.CAPS]+[(L[0][0]+3 if L else end-4,end,{'sig':'After Charles Dickens, 1866','pri':'After Oscar Wilde, 1888'}[g])]
t=lambda s:s.replace('“','\\"').replace('”','\\"').replace('’',"'").replace('‘',"'").replace('…','...').replace('—','--')
open(f'{g}/tcap.h','w').write('/* made by trailer.py */\nstatic const struct{float a,b;const char*s;}TCAP[]={\n'+''.join('{%.2ff,%.2ff,"%s"},\n'%(a,b,t(x)) for a,b,x in q)+'};\n')
print(g,len(S),C,L,end)
