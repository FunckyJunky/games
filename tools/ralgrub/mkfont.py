"""mkfont.py: Rubik and Bowlby One (both SIL OFL, npm @fontsource/...) -> fonts.h"""
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
def conv(p,o):
    f=TTFont(p); f.flavor=None; f.save(o); return o
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Rubik and Bowlby One, SIL OFL */\n')
def mk(name,path,size,only=None):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d; data=[];idx=[]
    for c in range(32,127):
        ch=chr(c)
        if only and ch not in only: idx.append((0,0,0)); continue
        w=max(1,int(round(f.getlength(ch))))+2
        im=Image.new('L',(w,H)); ImageDraw.Draw(im).text((1,0),ch,255,font=f)
        idx.append((len(data),w,int(round(f.getlength(ch))))); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H)); print(name,H)
b=conv('/tmp/fonts/x_rubik/package/files/rubik-latin-600-normal.woff2','/tmp/n7.ttf'); l=conv('/tmp/fonts/x_bowlby-one/package/files/bowlby-one-latin-400-normal.woff2','/tmp/l4.ttf')
mk('fs',b,15); mk('fb',l,17); mk('fc',b,12); mk('fh',l,38,' ABCDEFGHIJKLMNOPQRSTUVWXYZ&!?.,0123456789')
