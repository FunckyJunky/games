import json,sys,numpy as np,cv2
S1,S2,O=json.load(open('/home/claude/test/map.json')); S2=set(S2)
def dec(k): l=k%128; r=(k-l)//128; a=r//8192; return int(a),int(l),int(r-a*8192-4096)
D={}
for k in S1: D[dec(int(k))]=0 if k not in S2 else 1
O={dec(int(k)):n for k,n in O}
# args: name x0 x1 z0 z1 l0 l1
def draw(x0,x1,z0,z1,l0,l1,sc=9):
    G=.07;w=int((x1-x0)/G)+1;h=int((z1-z0)/G)+1;im=np.full((h*sc,w*sc,3),40,np.uint8);cnt={}
    for (a,l,c),v in D.items():
        x=a*G;z=c*G
        if l0<=l<=l1 and x0<=x<=x1 and z0<=z<=z1:
            n=O.get((a,l,c)); i=int((x-x0)/G+.5);j=int((z-z0)/G+.5)
            if n:
                hs=hash(n); col=[(60,60,230),(230,80,60),(200,60,200),(0,140,255),(120,120,120),(0,220,220),(180,180,60),(90,60,140)]; idx=cnt.setdefault(n,len(cnt)); cc=col[idx%8]
            else: cc=(80,200,80) if v else (255,255,255)
            im[j*sc:j*sc+sc-1,i*sc:i*sc+sc-1]=cc
    print({n:['red','blue','purple','orange','grey','yellow','teal','plum'][i%8] for n,i in cnt.items()}); return im
if __name__=='__main__':
    a=list(map(float,sys.argv[1:7])); cv2.imwrite('m.png',draw(*a,int(sys.argv[7]) if len(sys.argv)>7 else 9))
