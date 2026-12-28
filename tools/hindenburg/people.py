# Packs the people of the airship: python3 people.py <humanforge>/assets/human   (git clone https://github.com/abdulrehman043/humanforge)
# Everything in it is CC0: MakeHuman base mesh, shapes, skins, hair, clothes, eyes, teeth (makehumancommunity.org), clothes and a hairstyle by MargaretToigo, culturalibre, RehmanPolanski.
# Out: public/hindenburg/people/people.bin (gzip: a JSON head, then plain arrays) and the pictures. Read by js/humans.js.
import sys,json,gzip,struct,os,numpy as np,cv2
D=sys.argv[1]+'/'; O=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../public/hindenburg/people/'); m=json.load(open(D+'manifest.json')); N=m['vertexCount']; S=gzip.open(D+'shapes.bin.gz').read(); sh=m['shapes']
u8=np.frombuffer(S,np.uint8)
def p16(at,n,sg=False): v=np.cumsum((u8[at:at+n].astype(np.int64)|(u8[at+n:at+2*n].astype(np.int64)<<8)))&0xffff; return v.astype(np.uint16).astype(np.int16) if sg else v.astype(np.uint16)
def p8(at,n): return (np.cumsum(u8[at:at+n].astype(np.int64))&0xff).astype(np.uint8).astype(np.int8).astype(np.int16)
def glb(f):
    b=gzip.open(D+f).read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); B=b[20+n+8:]; P=j['meshes'][0]['primitives'][0]; T={5120:np.int8,5121:np.uint8,5122:np.int16,5123:np.uint16,5125:np.uint32,5126:np.float32}; K={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
    def ac(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; t=T[a['componentType']]; k=K[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); st=v.get('byteStride') or np.dtype(t).itemsize*k; raw=np.frombuffer(B,np.uint8)[o:o+st*(a['count']-1)+np.dtype(t).itemsize*k]
        return np.lib.stride_tricks.as_strided(raw,(a['count'],np.dtype(t).itemsize*k),(st,1)).copy().view(t).reshape(-1,k)
    return {k:ac(v) for k,v in P['attributes'].items()}|{'idx':ac(P['indices']).ravel()}
OUT=[];H={'A':{}};pos=0
def put(name,a,dt):
    global pos; a=np.ascontiguousarray(a,dtype=dt); b=a.tobytes(); b+=b'\0'*(-len(b)%4); H['A'][name]=[pos,a.size,np.dtype(dt).name]; OUT.append(b); pos+=len(b)
# base and shapes
base=np.stack([sh['baseMin'][k]+p16(sh['baseOffset']+k*N*2,N).astype(np.float64)*sh['baseScale'][k] for k in range(3)],1); put('base',base,np.float32)
SKIP=('african','asian','cup','firm','bust','pregnant','buttocks','epicanthus','neck-platysma','mouth-eversion','mouth-part-later','mouth-parling','nose-left','nose-right','nose-comp','nose-dep','mouth-retr','mouth-upward','mouth-protusion','mouth-depression','mouth-elevation','mouth-compression','opened-up','slit','lobe','pointed')
H['M']={}
for q in sh['morphs']:
    if any(s in q['name'] for s in SKIP): continue
    n=q['count']; i=p16(q['offset'],n); at=q['offset']+2*n; w=1 if q['bits']==8 else 2; d=np.stack([(p8 if w==1 else lambda a,c:p16(a,c,True))(at+k*n*w,n) for k in range(3)],1); H['M'][q['name']]=q['scale']; put('mi:'+q['name'],i,np.uint16); put('md:'+q['name'],d,np.int8 if w==1 else np.int16)
H['J']={b['name'][10:]:b['head'] for b in m['bones']}; H['JT']={b['name'][10:]:b['tail'] for b in m['bones']}
# 52 bones -> the 24 of folk.js
R=dict(hips=0,spine=1,chest=2,neck=3,head=4,aL=7,fL=8,hL=9,gL=10,aR=11,fR=12,hR=13,gR=14,tL=15,kL=16,nL=17,tR=18,kR=19,nR=20); mp=[]
for b in m['bones']:
    n=b['name'][10:]; s='L' if n.startswith('Left') else 'R'; k=n.replace('Left','').replace('Right','')
    r={'Hips':'hips','Spine':'spine','Spine1':'chest','Spine2':'chest','Neck':'neck','Head':'head','Shoulder':'chest','Arm':'a'+s,'ForeArm':'f'+s,'Hand':'h'+s,'UpLeg':'t'+s,'Leg':'k'+s,'Foot':'n'+s,'ToeBase':'n'+s}.get(k)
    if r is None: r=('h' if k.startswith('HandThumb1') else 'g')+s
    mp.append(R[r])
mp=np.array(mp)
def skin(J,W):
    W=W.astype(np.float64); W/=np.maximum(W.sum(1,keepdims=True),1e-9); n=len(J); F=np.zeros((n,24)); np.add.at(F,(np.repeat(np.arange(n),4),mp[J].ravel()),W.ravel()); o=np.argsort(-F,1)[:,:4]; w=np.take_along_axis(F,o,1); w/=w.sum(1,keepdims=True); q=np.round(w*255).astype(int); q[:,0]+=255-q.sum(1); return o.astype(np.uint8),q.astype(np.uint8)
def uv(a): return a.astype(np.float32)/65535 if a.dtype==np.uint16 else a.astype(np.float32)
b=glb('body.glb.gz'); si,sw=skin(b['JOINTS_0'],b['WEIGHTS_0']); put('b:mh',b['_MH'],np.uint16); put('b:uv',np.round(uv(b['TEXCOORD_0'])*65535),np.uint16); put('b:si',si,np.uint8); put('b:sw',sw,np.uint8); put('b:i',b['idx'],np.uint16)
PX={p['id']:p for p in m['proxies']}; H['P']={}
CL={'suit':'toigo_male_double-breasted_suit','dinner':'toigo_suit_with_dinner_jacket','shirt':'male_casualsuit01','jacket':'male_casualsuit05','work':'male_worksuit01','fsuit':'toigo_female_suit','fdress':'dress_knee01','shoes':'shoes03','eyes':'high-poly','teeth':'teeth_base','lash':'eyelashes01'}|{f'brow{i}':f'eyebrow0{i:02d}' for i in (1,2,6,9,12)}|{'short1':'short01','short2':'short02','short4':'short04','part':'culturalibre_hair_02','bun':'rehmanpolanski_hair_bun_brown','bob':'toigo_curled_under_bob'}
UVR={}
for k,i in CL.items():
    p=PX[i]; g=glb(p['file']); si,sw=skin(g['_JOINTS'],g['_WEIGHTS']); u=uv(g['TEXCOORD_0']); UVR[k]=(u.min(0),u.max(0)); H['P'][k]={'s':p['scale'],'del':p.get('deleteVerts',[]),'n':len(u)}
    put(k+':r',g['_REFS'],np.uint16); put(k+':w',g['_REFW'],np.float32); put(k+':o',g['_OFFS'],np.float32); put(k+':uv',u,np.float32); put(k+':si',si,np.uint8); put(k+':sw',sw,np.uint8); put(k+':i',g['idx'],np.uint16); print(k,len(u),len(g['idx'])//3,p.get('texture'),UVR[k])
json.dump(None,open(os.devnull,'w'))
# pictures: one sheet for all hair, one for eyes, teeth and shoes
def rd(f,s=None):
    a=cv2.imread(D+f,-1); a=a if a.shape[2]==4 else np.dstack([a,np.full(a.shape[:2],255,np.uint8)]); return cv2.resize(a,(s,s) if isinstance(s,int) else s,interpolation=cv2.INTER_AREA) if s else a
def bleed(a,n=24): # the colour of the hair runs on under the transparent part, so that no light seam shows
    c=a[:,:,:3].astype(np.float32)*(a[:,:,3:]>40); w=(a[:,:,3]>40).astype(np.float32); C=c.copy(); W=w.copy()
    for s in (3,7,15,31,63): B=cv2.blur(c,(s,s)); V=cv2.blur(w,(s,s)); k=(W<=0)&(V>0); C[k]=(B[k]/V[k][:,None]); W[k]=1
    o=a.copy(); o[:,:,:3]=np.clip(C,0,255); return o
H['T']={}
hs=np.zeros((2048,2048,4),np.uint8); L=[('short1',0,0,768),('short2',768,0,768),('short4',0,768,768),('part',768,768,768),('bun',0,1536,512),('bob',512,1536,512),('lash',1536,0,512)]+[(f'brow{i}',1536,512+k*256,256) for k,i in enumerate((1,2,6,9,12))]
for k,x,y,s in L:
    a=bleed(rd(PX[CL[k]]['texture'],s)); g=cv2.cvtColor(a[:,:,:3],cv2.COLOR_BGR2GRAY).astype(np.float32); t=a[:,:,3]>90; mean=g[t].mean() if t.any() else 128
    if k!='lash': g=np.clip(g/max(mean,1)*150,0,255)
    else: g*=0
    hs[y:y+s,x:x+s]=np.dstack([g,g,g,a[:,:,3]]).astype(np.uint8); H['T'][k]=[x/2048,y/2048,s/2048]
cv2.imwrite(O+'hair.webp',hs,[cv2.IMWRITE_WEBP_QUALITY,86])
fs=np.full((1024,1024,3),255,np.uint8)
for j,c in enumerate(('blue','grey','green','brown','brownlight')): fs[(j//2)*256:(j//2)*256+256,(j%2)*256:(j%2)*256+256]=rd(f'eyes/{c}.webp',256)[:,:,:3]; H['T']['eye'+str(j)]=[(j%2)/4,(j//2)/4,.25]
fs[0:512,512:1024]=rd(PX['shoes03']['texture'],512)[:,:,:3]; H['T']['shoes']=[.5,0,.5]; fs[768:1024,0:256]=rd(PX['teeth_base']['texture'],256)[:,:,:3]; H['T']['teeth']=[0,.75,.25]; H['T']['white']=[.8,.8,0]
cv2.imwrite(O+'face.webp',fs,[cv2.IMWRITE_WEBP_QUALITY,90])
for k,f in dict(ym='young_caucasian_male',ym2='young_caucasian_male2',mm='middleage_caucasian_male',om='old_caucasian_male',yf='young_caucasian_female',mf='middleage_caucasian_female').items():
    a=cv2.imread(D+f'skins/{f}_2k.webp'); cv2.imwrite(O+f'skin-{k}.webp',a,[cv2.IMWRITE_WEBP_QUALITY,88]); g=a[1000:1100,1850:1950]; H.setdefault('skin',{})[k]=[float(x) for x in cv2.mean(a[int(2048*.45):int(2048*.56),int(2048*.93):int(2048*.955)])[:3][::-1]]
def dye(k,a): # the cloth of 1936: navy with white shirt, black tie and brass buttons; grey where js/humans.js gives the colour
    f=a.astype(np.float32); g=cv2.cvtColor(a,cv2.COLOR_BGR2GRAY).astype(np.float32); B,G,R=f[:,:,0],f[:,:,1],f[:,:,2]; Y,X=np.mgrid[0:1024,0:1024]/1024.; col=lambda h,k: np.array([int(h[i:i+2],16) for i in (5,3,1)],np.float32)*k[:,:,None]
    def norm(m,t=158,c=.75): mu=g[m].mean() if m.any() else 128; return np.clip(t*(g/max(mu,1))**c,0,255)
    if k=='suit':
        o=col('#232b42',np.clip((g/62.)**.35,.6,1.5)); sh=(G>150)&(X>.42)&(X<.78)&(Y<.2); o[sh]=(col('#efece2',g/210.))[sh]; tie=(X>.485)&(X<.56)&(Y>.18)&(Y<.31); o[tie]=col('#12141a',.7+g/400.)[tie]; bt=(X>.81)&(X<.955)&(Y>.04)&(Y<.2); o[bt]=col('#d8ab42',np.clip(g/42.,.35,1.5))[bt]; return np.clip(o,0,255).astype(np.uint8)
    if k=='dinner': w=cv2.GaussianBlur((g>170).astype(np.float32),(0,0),1.2)[:,:,None]; return np.clip(f*(1-w)+w*np.array([222,232,236],np.float32),0,255).astype(np.uint8)
    if k=='shirt':
        tr=(X>.34)&(X<.715); sh=((X<.31)&(Y<.27))|((X>.7)&(Y<.2)); r=np.where(tr,norm(tr&(g>30)),np.where(sh,norm(sh,140),norm(~tr&~sh))); return np.dstack([r]*3).astype(np.uint8)
    if k=='work': t=(X>.31)&(X<.69)&(Y<.36); r=np.where(t,g*.92,norm(~t&(g>40))); return np.dstack([r]*3).astype(np.uint8)
    if k=='jacket': st=((R>G+18)&(R>B+12))|((abs(R-G)<14)&(g>110)&(Y<.62)); jn=(Y>.555)&(X<.62)&~st; o=col('#4a3424',np.clip((g/66.)**1.1,.3,1.6)); o[jn]=col('#465059',np.clip((g/105.)**.6,.4,1.4))[jn]; q=(X>.575)&(Y<.305)&(X<.69)|(X>.83)&(Y>.25)&(Y<.56)|(Y<.22)&(X<.2)&(Y>.12)|(X>.6)&(X<.8)&(Y>.55)&(Y<.63); o[q]=col('#d8d2c2',np.clip(.72+g/420.,0,1.05))[q]; return np.clip(o,0,255).astype(np.uint8)
    if k=='fdress': return np.dstack([np.clip(158*(g/g.mean()),0,255)]*3).astype(np.uint8)
    return a
for k in ('suit','dinner','shirt','jacket','work','fsuit','fdress'):
    p=PX[CL[k]]; a=dye(k,rd(p['texture'],1024)[:,:,:3]); cv2.imwrite(O+f'cloth-{k}.webp',a,[cv2.IMWRITE_WEBP_QUALITY,86])
    if p.get('normalTexture'): cv2.imwrite(O+f'cloth-{k}-n.webp',rd(p['normalTexture'],1024)[:,:,:3],[cv2.IMWRITE_WEBP_QUALITY,84]); H['P'][k]['nm']=1
h=json.dumps(H,separators=(',',':')).encode(); h+=b' '*(-len(h)%4); z=gzip.compress(struct.pack('<I',len(h))+h+b''.join(OUT),9,mtime=0); open(O+'people.bin','wb').write(z); print(len(z)/1e6,'MB'); print(H.get('skin'))
