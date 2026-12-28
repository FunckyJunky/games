import numpy as np
exec(open('atlas.py').read().split('W0,H0=')[0].split('exec(head)')[0]+'exec(head)')
a=np.fromfile('h/harmen.rgba','u1').reshape(3,8,72,72,4).astype(float);im=np.full((72*3,72*8),28,'u1')
use=[K,N1,N2,N3,C,F,ST,V10,YE,SA,OR,BR,K1,K2,H1,DR,S]
for r in range(3):
    for k in range(8):
        q=a[r,k];d=((q[:,:,None,:3]-pal[use][None,None])**2*np.array([.3,.59,.11])).sum(-1);o=np.array(use)[d.argmin(-1)];o[q[...,3]==0]=-1;o=outline(o);im[r*72:r*72+72,k*72:k*72+72]=np.where(o<0,28,o)
o=Image.fromarray(im,'P');o.putpalette([int(v) for v in pal.flatten()]+[0,0,0]);o.save('harmen.png',transparency=28,optimize=True)
t=Image.new('RGB',(576,216),(39,49,95));q=o.convert('RGBA');t.paste(q,(0,0),q);t.resize((1152,432),0).save('at.png')
