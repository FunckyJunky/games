"""mkfont.py: Nunito (SIL OFL, npm @fontsource/nunito) -> fonts.h.  The big words are not a font: Nora writes them with a finger (strokes in glass.h)."""
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
def conv(p,o):
    f=TTFont(p); f.flavor=None; f.save(o); return o
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Nunito, SIL OFL */\n')
def mk(name,path,size):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d; data=[];idx=[]
    for c in range(32,127):
        ch=chr(c); w=max(1,int(round(f.getlength(ch))))+2
        im=Image.new('L',(w,H)); ImageDraw.Draw(im).text((1,0),ch,255,font=f)
        idx.append((len(data),w,int(round(f.getlength(ch))))); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H)); print(name,H)
B='/tmp/fonts/x_nunito/package/files/nunito-latin-'
b=conv(B+'700-normal.woff2','/tmp/n7.ttf')
mk('fs',b,15); mk('fb',b,21); mk('fc',b,13)
