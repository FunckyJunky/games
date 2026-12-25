import sys,glob
from PIL import Image
out,cols,*f=sys.argv[1:]; cols=int(cols); f=[g for p in f for g in sorted(glob.glob(p))]
n=len(f); im=Image.new('RGB',(cols*244,((n+cols-1)//cols)*244))
for i,p in enumerate(f): im.paste(Image.open(p),((i%cols)*244,(i//cols)*244))
im.save(out)
