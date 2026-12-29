"""sheet.py OUT.png COLS SCALE files...: puts test pictures side by side"""
import sys
from PIL import Image
o,c,s=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); F=sys.argv[4:]; n=int(240*s); I=Image.new('RGB',(c*(n+4),-(-len(F)//c)*(n+4)),(90,90,90))
for i,f in enumerate(F): I.paste(Image.open(f).convert('RGB').resize((n,n),0),((i%c)*(n+4),(i//c)*(n+4)))
I.save(o)
