"""mkfont.py: Jersey 10 (body, 1 bit) and Limelight (headings), both SIL OFL, from npm @fontsource -> fonts.h"""
from PIL import Image, ImageDraw, ImageFont
B='/tmp/fonts/'
out=open('fonts.h','w'); out.write('/* made by mkfont.py: Jersey 10 and Limelight, SIL OFL */\n')
def mk(name,path,size,mono):
    f=ImageFont.truetype(path,size); a,d=f.getmetrics(); H=a+d; data=[];idx=[]
    for c in range(32,127):
        ch=chr(c); w=max(1,int(round(f.getlength(ch))))+2
        im=Image.new('L',(w,H)); D=ImageDraw.Draw(im); D.fontmode='1' if mono else 'L'; D.text((1,0),ch,255,font=f)
        idx.append((len(data),w,int(round(f.getlength(ch))))); data+=list(im.getdata())
    out.write('static const unsigned char %s_d[]={%s};\n'%(name,','.join(map(str,data))))
    out.write('static const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join('{%d,%d,%d}'%t for t in idx),name,H)); print(name,H)
import glob
J=glob.glob(B+'*jersey-10*.ttf')[0]; L=glob.glob(B+'*limelight*.ttf')[0]
mk('fs',J,18.6667,1); mk('fb',L,20,0); mk('fc',L,34,0)
