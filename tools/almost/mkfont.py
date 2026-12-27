"""mkfont.py: Barlow Semi Condensed (body) and Abril Fatface (headings), both SIL OFL, from npm @fontsource -> fonts.h"""
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
B='/tmp/fonts/'
def conv(p,o):
    f=TTFont(B+p); f.flavor=None; f.save(o); return o
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Barlow Semi Condensed and Abril Fatface, SIL OFL */\n')
def mk(name,path,size):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d; data=[];idx=[]
    for c in range(32,127):
        ch=chr(c); w=max(1,int(round(f.getlength(ch))))+2
        im=Image.new('L',(w,H)); ImageDraw.Draw(im).text((1,0),ch,255,font=f)
        idx.append((len(data),w,int(round(f.getlength(ch))))); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H)); print(name,H)
b=conv('x_barlow-semi-condensed/package/files/barlow-semi-condensed-latin-600-normal.woff2','/tmp/b1.ttf'); a=conv('x_abril-fatface/package/files/abril-fatface-latin-400-normal.woff2','/tmp/a1.ttf')
mk('fs',b,15); mk('fb',a,22); mk('fc',b,13); mk('fd',a,46)
