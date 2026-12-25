from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
import glob
B='/home/claude/fonts/'
def conv(p,o):
    f=TTFont(glob.glob(B+p)[0]); f.flavor=None; f.save(o); return o
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Alegreya Sans and Marcellus, SIL OFL */\n')
def mk(name,path,size):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d
    data=[];idx=[]
    for c in range(32,127):
        ch=chr(c); w=max(1,int(round(f.getlength(ch))))+2
        im=Image.new('L',(w,H)); ImageDraw.Draw(im).text((1,0),ch,255,font=f)
        idx.append((len(data),w,int(round(f.getlength(ch))))); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H))
mk('fs',conv('*alegreya*/package/files/alegreya-sans-latin-500-normal.woff','/tmp/a.ttf'),14)
mk('fb',conv('*marcellus*/package/files/marcellus-latin-400-normal.woff','/tmp/m.ttf'),24)
mk('fc',conv('*alegreya*/package/files/alegreya-sans-latin-700-normal.woff','/tmp/b.ttf'),12)
