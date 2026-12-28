# all her poses in the drone, out of her own FunKey drawing (glovia.rgba), in the 28 colours. 8 poses a row
import re
src=open('/home/claude/shots/pixel.py').read()
head=src[:src.index('# far:')]
head=head.replace("open('glovia.rgba'","open('/home/claude/shots/glovia.rgba'").replace("np.fromfile('glovia.rgba'","np.fromfile('/home/claude/shots/glovia.rgba'")
exec(head)
W0,H0=112,104
def drone(k,row):
    a=np.full((H0,W0),-1);cx,cy=56,68
    def R(x,y,w,h,c):a[y:y+h,x:x+w]=c
    def ring(x,y,b):
        w=[13,11,8,4,2,5,9,12][k];R(x-14,y,29,3,V10 if b else B);R(x-14,y,29,1,B if b else S);R(x-w,y-2,2*w+1,1,F);R(x-2,y-3,5,3,YE);R(x-1,y+3,3,3,K);R(x-14,y+2,29,1,N2 if b else N3)
    for s in(-1,1):
        for q in range(18):a[cy-1-q//9:cy+2-q//9,cx+s*(18+q)]=N1
        ring(cx+s*32,cy-9,True)
    g=outline(spr(row,k))
    for y in range(72):
        for x in range(72):
            if g[y,x]>=0 and y+cy-54<cy+4:a[y+cy-54,x+cx-36]=g[y,x]
    for j in range(24):
        w=int(24*math.sqrt(max(0,1-(j/25)**2.2)))
        for x in range(-w,w+1):
            c=C if x<w*.35 else ST if x<w*.75 else V10
            if 4<=j<=9:c=S if x<-w*.55 else B if x<w*.5 else N3
            if j<2:c=YE if x<w*.4 else SA
            if x in(-w,w):c=K
            a[cy+j,cx+x]=c
        if j==23:a[cy+24,cx-w:cx+w+1]=K
    a[cy-1,cx-23:cx+24]=np.where(a[cy-1,cx-23:cx+24]<0,K,a[cy-1,cx-23:cx+24])
    if row!=5: # the lamp, round
        for y,h in((12,2),(13,3),(14,4),(15,4),(16,4),(17,3),(18,2)):a[cy+y,cx-h:cx+h+1]=OR
        for y,h in((13,2),(14,3),(15,3),(16,3),(17,2)):a[cy+y,cx-h:cx+h+1]=YE
        a[cy+14:cy+16,cx-2:cx]=C
    else:
        for y in(13,16):a[cy+y,cx-7:cx+8]=V10
    for s in(-1,1):
        R(cx+s*13-1,cy+21,2,8,K);R(cx+s*13-8,cy+29,17,2,V10);R(cx+s*13-8,cy+31,17,1,K)
        for q in range(18):a[cy+5+q//8:cy+8+q//8,cx+s*(23+q)]=N2;a[cy+5+q//8,cx+s*(23+q)]=N3
        ring(cx+s*38,cy+7,False)
    R(cx-21,cy-17,1,17,ST);R(cx-22,cy-20,3,3,PK if k%4<2 else BR)
    return a
rows=[0,1,2,3,4,5,6,7,8] # front, eyes shut, talking, right, right talking, back, waving, arms up, pointing
im=np.full((H0*len(rows),W0*8),28,'u1')
for r,p in enumerate(rows):
    for k in range(8):
        a=drone(k,p);im[r*H0:(r+1)*H0,k*W0:(k+1)*W0]=np.where(a<0,28,a)
o=Image.fromarray(im,'P');o.putpalette([int(v) for v in pal.flatten()]+[0,0,0]);o.save('atlas.png',transparency=28,optimize=True)
t=Image.new('RGB',(W0*9,H0),(39,49,95));
for r in range(9):
    q=o.crop((0,r*H0,W0,(r+1)*H0)).convert('RGBA');t.paste(q,(r*W0,0),q)
t.resize((W0*18,H0*2),0).save('at.png')
