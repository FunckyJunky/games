"""mkfont2.py: a face per system -> fonts2.h.  DejaVu Sans Mono (DOS), DejaVu Sans Condensed (XP), Inter (Vista, Mac).  Same box and middle as the two house fonts, so every layout still fits."""
from PIL import Image, ImageDraw, ImageFont
D='/usr/share/fonts/truetype/dejavu/'; I='/usr/share/fonts/opentype/inter/'
out=open('fonts2.h','w'); out.write('/* made by mkfont2.py: DejaVu (free licence) and Inter (OFL) */\n')
base={}
for n,p,s in (('s','/tmp/fonts/jersey-10.ttf',18.6667),('c','/tmp/fonts/silkscreen.ttf',8)):
    f=ImageFont.truetype(p,s); a,d=f.getmetrics(); im=Image.new('L',(40,a+d)); ImageDraw.Draw(im).text((2,0),'H',255,font=f); b=im.getbbox(); base[n]=(a+d,(b[1]+b[3])/2)
def mk(name,path,size,like,mono=0,gain=1.25):
    f=ImageFont.truetype(path,size); H,mid=base[like]; H+=3 if like=='c' else 2; b=f.getbbox('H',anchor='ls'); y=round(mid-(b[1]+b[3])/2); data=[]; idx=[]
    for ch in [chr(c) for c in range(32,127)]+list('\u00e9\u00e8\u00eb\u20ac'):
        adv=mono or max(1,round(f.getlength(ch)+.15)); w=adv+2; im=Image.new('L',(w,H)); ImageDraw.Draw(im).text((1,y),ch,255,font=f,anchor='ls'); idx.append((len(data),w,adv)); data+=[min(255,int(v*gain)) for v in im.getdata()]
    out.write('static const unsigned char %s_d[]={%s};\nstatic const struct{int o;unsigned char w,a;} %s_i[]={%s};\n#define %s_H %d\n'%(name,','.join(map(str,data)),name,','.join('{%d,%d,%d}'%t for t in idx),name,H))
    print(name,H,sum(idx[ord(c)-32][2] for c in 'SPELLETJES MIJNENVEGER'))
mk('fda',D+'DejaVuSansMono.ttf',10,'c',6); mk('fdb',D+'DejaVuSansMono-Bold.ttf',13,'s',8)
mk('fxa',D+'DejaVuSansCondensed.ttf',9,'c'); mk('fxb',D+'DejaVuSansCondensed-Bold.ttf',11.5,'s')
mk('fva',I+'Inter-Medium.otf',9,'c'); mk('fvb',I+'Inter-SemiBold.otf',11.8,'s')
