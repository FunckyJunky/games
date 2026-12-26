"""mkfont.py: Jersey 10 and Silkscreen (SIL OFL, npm @fontsource) -> fonts.h.  32..126, then e-acute, e-grave, e-diaeresis, euro as 127..130"""
from PIL import Image, ImageDraw, ImageFont
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Jersey 10 and Silkscreen, SIL OFL */\n')
def mk(name,path,size):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d; data=[];idx=[]
    for ch in [chr(c) for c in range(32,127)]+list('\u00e9\u00e8\u00eb\u20ac'):
        w=max(1,int(round(f.getlength(ch))))+2; im=Image.new('L',(w,H)); D=ImageDraw.Draw(im); D.fontmode='1'; D.text((1,0),ch,255,font=f)
        idx.append((len(data),w,w-2)); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H)); print(name,H)
mk('fs','/tmp/fonts/jersey-10.ttf',18.6667); mk('fb','/tmp/fonts/jersey-10.ttf',37.3333); mk('fc','/tmp/fonts/silkscreen.ttf',8)
