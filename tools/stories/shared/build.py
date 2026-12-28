import re,json,sys,os,base64,glob,shutil,subprocess
g=sys.argv[1];R_='/home/claude/st/';S='/home/claude/site/';B='/home/claude/book/'
cfg=json.load(open(R_+g+'/story.json'))
def R(s,a,b,n=1):
    assert a in s,('NIET GEVONDEN: '+a[:90]);return s.replace(a,b) if n==0 else s.replace(a,b,n)
def cut(s,a,b):i=s.index(a);j=s.index(b,i);return s[:i]+s[j:]
G=open(S+'gl.js').read()
G=cut(G,"// flat faces with baked light","// glowing points")
G=R(cut(G,"let LMT=[],ALT","const bind=(i,t"),"const bind=(i,t","""let DV,DB,dN=0;const DD=new Float32Array(7*1400);
function vb(data,use=gl.STATIC_DRAW){const b=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,b);gl.bufferData(gl.ARRAY_BUFFER,data,use);return b}
const attr=(i,n,st,of,t=gl.FLOAT,nm=false)=>{gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,n,t,nm,st,of)};
DV=gl.createVertexArray();gl.bindVertexArray(DV);DB=vb(DD.byteLength,gl.DYNAMIC_DRAW);attr(0,4,28,0);attr(1,3,28,16);gl.bindVertexArray(null);
const bind=(i,t""")
G=R(G,"if(dN>=900)return","if(dN>=1400)return")
G=cut(G,"function motes(room","// what stands where")
G=R(cut(G,"function world(){if(BKV())","const quad=(b,w,h)"),"const quad=(b,w,h)","function world(){WS={sets:[],ms:[],room:false,rw:0,cc:0};dN=0;if(BKV())bookWorld()}\nfunction drawWorld(w,h,foc,mir,refT){if(BKV())return bookDraw(w,h,foc,mir,refT);gl.clearColor(0,0,0,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT)}\nconst quad=(b,w,h)")
i=G.index("function cloth(e)");G=G[:i]
G=R(G,"vec3(10.+v*(236.-c*2.),9.+v*(230.-c*52.),11.+v*(212.-c*150.))",cfg['pal'])
P=open(B+'place.js').read()
P=R(P,"void main(){P=uM*(p-uPv)+uPv+uMv;N=uM*n;","uniform float uBend;void main(){P=uM*(p-uPv)+uPv+uMv;N=uM*n;if(uBend>.5){float e=max(0.,P.z-13.);P.x+=e*e*.075;}")
P=R(P,"uniform float uMir,uIm,uT,uEm,uRe,uFog;","uniform float uMir,uIm,uT,uEm,uRe,uFog,uDang,uGl;uniform vec4 uRip[6];")
P=R(P," A=mix(A,A*(.9+.0*far),far);","""
 else if(M==27){float n=ns(a*2.3+sd)*.6+ns(a*7.1+sd*2.)*.35+ns(a*21.)*.2;float cr=smoothstep(.0,.09,abs(ns(a*vec2(1.7,3.1)+sd*3.)-.5));A=.30*(.35+.95*n)*mix(.72,1.,cr);float wt=1.-smoothstep(1.,7.5,P.y);A*=1.-.42*wt;sh=.25+1.5*wt*smoothstep(.45,.8,ns(vec2(a.x*2.2+sd,a.y*.5-uT*.02)));}
 else if(M==29){vec2 c=floor(a*11.),f=fract(a*11.)-.5;A=.21*(.45+.9*hs(c+sd))*(1.25-1.5*dot(f,f))*mix(1.,.8,far);sh=.2;}
 else if(M==30){A=.11*(.8+.4*ns(a*9.));sh=1.7;}
 else if(M==31){A=.30*(.5+.6*ns(a*3.+sd)+.4*hs(floor(a*17.)));sh=.35;}
 else if(M==32){ew=uGl*.95*(.55+.6*q.y)*(.9+.1*sin(uT*9.+sd));A=.07;sh=1.2*(1.-uGl);}
 else if(M==33){ew=uDang*(1.2+.12*sin(uT*7.)*sin(uT*3.1));A=.05;}
 else if(M==34){A=.55*(.8+.25*ns(a*7.));sh=1.4;}
 else if(M==35){A=.33*(.7+.5*hs(floor(a/.45)+sd))*mix(.5,1.,smoothstep(0.,.05,min(fract(a.x/.45),fract(a.y/.45))));}
 else if(M==37){A=.03;}
 else if(M==38){A=.04;sh=.5*smoothstep(.5,.8,ns(a*vec2(5.,1.2)+uT*.1));}
 else if(M==36){A=.045;sh=2.2;for(int i=0;i<6;i++){vec4 r=uRip[i];if(r.w<=0.)continue;float d=length(P.xz-r.xy),k=(d-r.z*1.15);ec+=r.w*.30*exp(-k*k*90.)+r.w*.16*exp(-(k+.35)*(k+.35)*120.);}}
 A=mix(A,A*(.9+.0*far),far);""")
P=R(P,"float wb=(ns(a*20.)-.5)*.012;","float wb=(ns(a*20.)-.5)*.012;if(M==36)wb=(ns(P.xz*vec2(1.6,5.)+vec2(uT*.5,uT*.3))-.5)*.05+(ns(P.xz*vec2(4.,13.)-uT*.6)-.5)*.02;")
P=R(P,"uniform float uMir,uFace,","uniform float uGold,uLampY;uniform float uMir,uFace,")
P=R(P,"c.x+=uEm;","if(uGold>0.){float s_=pow(max(0.,1.-abs(dot(n,V))),2.)*.8+pow(max(0.,dot(normalize(vec3(.35,.5,.8)),n)),6.)*.9;float t_=(c.x+c.y)*(1.15+1.1*s_);c=mix(c,vec2(t_,t_*.04),uGold);}c.x+=uEm;")
P=R(P,"uniform float uT,uCl;","uniform float uT,uCl;uniform vec4 uSun;")
P=R(P,"if(uSk.w>0.){","if(uSun.w>0.){float a=max(0.,dot(d,normalize(uSun.xyz)));w+=uSun.w*(1.5*smoothstep(.9975,.9985,a)+.75*pow(a,24.)+.35*pow(a,5.))*(.55+.7*cl);w+=uSun.w*.5*smoothstep(.42,.8,cl)*pow(a,2.)*smoothstep(0.,.05,d.y);}if(uSk.w>0.){")
i=P.index("const FI={");j=P.index("const HIP=[0")
P=P[:i]+"const FI="+cfg['fi']+";\n"+P[j:]
P=R(P,"const POSE={","const POSE={"+cfg.get('poses',''))
K=open(B+'book.js').read()
K=R(K,"mode=='film'&&OV>=0||mode=='wake')","mode=='poster'&&BK.demo)")
K=R(K,"store.set('reach',Math.max(store.get('reach')||0,ch));","setTimeout(()=>{if(BK===B&&!B.demo)store.set('reach',Math.max(store.get('reach')||0,ch))},50);")
K=R(K,"async function vPlay(f,at=0){if(FAST())return;","async function vPlay(f,at=0){if(FAST()||BK.demo)return;")
K=R(K,"if(FAST())B.t+=dt*FAST();","if(B.demo)B.t+=dt;else if(FAST())B.t+=dt*FAST();")
K=R(K,"wait(a){const k=a[0];if(BK.inst){","wait(a){const k=a[0];if(BK.inst||BK.demo||BK.boot){")
K=re.sub(r"const standAt=.*?;\nconst headOf","const standAt=(P,x,z)=>floorAt(P,x,z)??0;\nconst headOf",K,count=1,flags=re.S)
K=R(K,"if(Math.abs(y)>.3&&BK.pn!='tstair')continue;","")
K=R(K,"big=['garden','street'].includes(B.pn)?2.1:1.25;","big=B.pn=='high'?.75:B.pn=='cut'?2.3:1.9;")
K=R(K,"big=['garden','street','tower'].includes(B.pn);","big=true;")
K=R(K,"if(!/cop","if(!/cop") if "if(!/cop" in K else K
i=K.index("const CELLO=");j=K.index("const bufP={}");K=K[:i]+"const fileOf=n=>n=='m_theme'?'m_thi':n;\n"+K[j:]
K=re.sub(r"const MUSB=\[.*?\];","const MUSB=['m_theme'];",K,count=1)
K=re.sub(r"const SUNG=\[.*?\];","const SUNG="+json.dumps(cfg['sung'])+";",K,count=1)
K=re.sub(r"const ALI=\{.*?\};","const ALI="+cfg.get('ali','{}')+";",K,count=1)
K=re.sub(r"const PICS=\{.*?\n blank:","const PICS={\n blank:",K,count=1,flags=re.S)
K=re.sub(r"function pics0\(\)\{.*?\}\n","function pics0(){}\n",K,count=1)
K=R(K,"function endBook(){SD.on=false;BK=null;mode='end';revT=1;hole=0;ui();","function endBook(){SD.on=false;store.set('auto',null);BK=null;mode='end';endT=0;ui();")
K=R(K,"function nextChapter(){const n=BK.ch+1;","function nextChapter(){if(BK.demo){BK.t=0;return}const n=BK.ch+1;")
K=R(K,"if(B.snow)","storyDots(B);if(B.snow)")
P=R(P,"float fg=1.-exp(-z*uFog);c=mix(c,(uGc","float fg=1.-exp(-z*uFog);if(M==37)fg*=.12;c=mix(c,(uGc")
K=R(K," if(!mir&&B.smoke){"," if(!mir)storyAir(U,w,h);\n if(!mir&&B.smoke){")
K=R(K,"// things that stand still, then people","// things that stand still, then people")
K=R(K,"const thing=(m,x,y,z,yaw,s,t=1)=>","const thingM=(m,o,X,s,fl)=>{const M=FG[m];if(!M)return;cubeAt(P,o[0],o[2],GW,GC);gl.useProgram(P_fig.p);gl.uniform2fv(P_fig.u.uAC[0],AC_);drawFig(U,M,{uMx:X[0],uMy:X[1],uMz:X[2],uMo:o,uSc:s,uTint:1})};const thing=(m,x,y,z,yaw,s,t=1)=>")
K=R(K," for(const n in B.A){const a=B.A[n],M=FG[a.m];"," birdDraw(thingM,U,mir);storyDraw(thingM,U,mir);\n for(const n in B.A){const a=B.A[n],M=FG[a.m];")
K=R(K,"uTint:(a.tint??1)*a.fadeV,","uTint:(a.tint??1)*a.fadeV,uGold:a.gold??(a.f.gold||0),")
K=R(K,"for(let i=0;i<36;i++)AC_[i]*=.74;","for(let i=0;i<36;i++)AC_[i]*=.74;if(a.yy>5&&B.pn=='square')for(let i=0;i<18;i++){AC_[i*2]=0;AC_[i*2+1]=[.62,.22,.80,.16,.62,.24][i%6]*GC[0]}")
K=R(K,"if(mir&&q[0]!='chand')continue;","if(mir&&q[0]!='chand'&&B.pn!='river')continue;")
K=R(K,"uFace:0,uTalk:0,uBlink:0,","uFace:0,uGold:0,uTalk:0,uBlink:0,")
K=R(K,"P_place.set({uM:M,uPv:pv,uMv:v});","P_place.set({uM:M,uPv:pv,uMv:v,uBend:i&&P.J.parts[i-1].n=='train'?1:0});")
K=R(K,"P_place.set({...U,uLM:0,","{const r=new Float32Array(24);RIP.forEach((q,i)=>r.set([q.x,q.z,q.t,Math.max(0,1-q.t/2.6)],i*4));gl.useProgram(P_place.p);if(P_place.u.uRip)gl.uniform4fv(P_place.u.uRip[0],r)}P_place.set({...U,uDang:B.danger??1,uGl:B.pn=='cut'?1:B.em??1,uLM:0,")
K=R(K,"uSk:[B.sky[0]*.7,","uSun:B.sunp?[...B.sunp].concat(1).slice(0,4):[0,1,0,0],uSk:[B.sky[0]*.7,")
K=R(K,"else if(c.tr&&B.A[c.tr])","else if(c.tr&&B.Bd&&B.Bd[c.tr]){const a=B.Bd[c.tr];l=[a.x+l[0],a.y+l[1],a.z+l[2]]}else if(c.tr&&B.A[c.tr])")
K=R(K,"if(c.tk&&B.A[c.tk]){","if(c.tk&&B.Bd&&B.Bd[c.tk]){const a=B.Bd[c.tk],w=c.yw=c.yw==null?a.yaw:c.yw+wn(a.yaw-c.yw)*Math.min(1,dt*2.2),s=Math.sin(w),o=Math.cos(w);p=[a.x+s*c.off[0]+o*c.off[2],a.y+c.off[1],a.z+o*c.off[0]-s*c.off[2]];l=[a.x,a.y,a.z]}else if(c.tk&&B.A[c.tk]){")
K=R(K," // people who turn, pull, carry and run"," if(B.wait&&B.wait.k=='fly')flyStep(dt);birdStep(dt);\n // people who turn, pull, carry and run")
K=R(K,"if(w.k=='go'||k=='find')","if(k=='go'||k=='find')") if "if(w.k=='go'||k=='find')" in K else K
K=R(K,"if(k=='go'||k=='find')BK.wait.l=a.slice(4).join(' ');","if(k=='go'||k=='find')BK.wait.l=a.slice(4).join(' ');if(k=='fly'){BK.wait.l=a.slice(5).join(' ');flyStart()}")
K=R(K,"else if(w.k=='find'){","else if(w.k=='fly'){if(w.d<+w.a[4]){done()}}\n else if(w.k=='find'){")
K=R(K,"['draw','find','first','beat'].includes(B.wait.k)","['draw','find','first','beat','fly'].includes(B.wait.k)")
K=R(K,"const auto=FAST()?1.2:","const auto=FAST()?1.2:w.k=='fly'?60:")
K=R(K,"return w.k=='hold'?t_('v_hold')","return w.k=='fly'?t_('v_flap'):w.k=='hold'?t_('v_hold')")
K=R(K,"w&&w.k=='go'?[+w.a[2],1,+w.a[3]]:w&&w.k=='find'?","w&&w.k=='go'?[+w.a[1],(BK.fp?BK.fp.y:0)+1,+w.a[2]]:w&&w.k=='fly'?[+w.a[1],+w.a[2],+w.a[3]]:w&&w.k=='find'?")
K=R(K,"w&&w.k=='find'?[+w.a[2],+w.a[3],+w.a[4]]","w&&w.k=='find'?[+w.a[1],+w.a[2],+w.a[3]]")
K=R(K,"function bookSnap(){const B=BK;return{b:1,ch:B.ch,","function bookSnap(){const B=BK;return{b:1,ch:B.ch||0,")
K=R(K,"old:B.on?null:snapOld(),","old:null,")
K=R(K,"const d=Math.hypot(cam.x-w.a[2],cam.z-w.a[3]);if(d<(+w.a[4]||.7)||w.auto)done()","const d=Math.hypot(cam.x-w.a[1],cam.z-w.a[2]);if(d<(+w.a[3]||.7)||w.auto)done()")
K=R(K,"const v=[w.a[2]-cam.x,w.a[3]-cam.y,w.a[4]-cam.z]","const v=[w.a[1]-cam.x,w.a[2]-cam.y,w.a[3]-cam.z]")
K=R(K,"if(s>.996||w.auto)","if(s>.982||w.auto)")
K=R(K,"cam.pitch=clamp(cam.pitch+lk*dt*1.1+dragY,-.8,.8)","cam.pitch=clamp(cam.pitch+(lk+(B.wait&&B.wait.k=='find'?fw:0))*dt*1.1+dragY,-.8,B.pn=='high'?1.35:.8)")
K=R(K,"cam.pitch=clamp(cam.pitch+((key.up||0)-(key.down||0))*dt*sp,-.8,.8)","cam.pitch=clamp(cam.pitch+((key.up||0)-(key.down||0))*dt*sp,-.8,1.35)")
U_=open(S+'ui.js').read()
U_=R(U_,"['oc',()=>{SET.cel^=1;setCello()},()=>t_(SET.cel?'occ':'ocb')],","");U_=R(U_,"'zandman.'","'"+cfg['id']+".'",0)
U_=re.sub(r"title:'[^']*'","title:"+json.dumps(cfg['title']),U_)
U_=R(U_,"v_open:'open',v_hide","v_flap:'flap',more:"+json.dumps(cfg['more'][0])+",v_open:'open',v_hide");U_=R(U_,"v_open:'open',v_hide:'verstop'","v_flap:'klapwiek',more:"+json.dumps(cfg['more'][1])+",v_open:'open',v_hide:'verstop'")
U_=R(U_,"const fl=","const fl=") if 0 else U_
U_=U_.replace("const calm=matchMedia","const calm=matchMedia")
for a_,b_ in(("hhold:'Hold the eye:'","hhold:'Hold:'"),("htap:'Tap the eye:'","htap:'Tap:'"),("hhold:'Houd het oog vast:'","hhold:'Houd vast:'"),("htap:'Tik op het oog:'","htap:'Tik:'")):U_=R(U_,a_,b_)
U_=re.sub(r"'On the FunKey S:[^']*'","''",U_);U_=re.sub(r"'Op de FunKey S:[^']*'","''",U_)
# the gilded clothes: quilted cloth, a collar, buttons, a hem
P=R(P,"if(uGold>0.){float s_","if(uGold>0.&&uFace>.5&&R.y<1.475&&R.y>.60&&!(abs(R.x)>.215&&R.y<.905)){float yy=R.y;vec2 u_=vec2(abs(R.x)>.17?R.z*1.2:R.x,yy)*15.;float q_=min(abs(fract(u_.x+u_.y)-.5),abs(fract(u_.x-u_.y)-.5));float k_=yy>1.06?mix(.50,1.,smoothstep(.0,.10,q_)):1.;if(yy>1.425)k_=.55+.45*step(.5,fract(atan(R.x,R.z)*7.));if(yy>1.408&&yy<1.425)k_=.25;if(yy<.665&&yy>.62)k_=.35;if(yy>1.075&&yy<1.41&&R.z>.02&&abs(R.x)<.030){k_=.62;if(length(vec2(R.x,(fract(yy*17.)-.5)/17.))<.0125)k_=1.7;}if(abs(R.x)>.215&&yy<.94)k_=1.3;c*=k_;}if(uGold>0.){float s_")
M=open(S+'main.js').read();i=M.index("function foldSub(on)");j=M.index("let hold=false,slowN");fold=M[i:j].replace("EL.cap","$('cap')").replace("mode=='play'&&BKV()?bookSub():''","bookSub()")
SA=open(S+'sand.js').read()
SA=R(SA,"[['#efe8d6','#cfc6b0','#fff8e6'],['#e8b441','#c99428','#f6cf72'],['#a8853c','#86692c','#c29a48']]",json.dumps(cfg['grains']))
rd=lambda f:open(R_+f).read()
js='\n'.join([rd('shared/core.js'),rd('shared/letters.js'),rd(g+'/logo.js'),G,U_,'const FILM_END=1;',SA,P,K,rd('shared/birds.js'),rd(g+'/story.js'),fold,rd('shared/main.js')])
js=js.replace("#e8b441",cfg['amb']).replace("rgba(232,180,65,.25)",cfg['ambq'])
F=lambda p:base64.b64encode(open(glob.glob('/home/claude/sandman/'+p)[0],'rb').read()).decode()
js=js.replace("const gl=cv.getContext('webgl2'","if(!document.createElement('canvas').getContext('webgl2')){$('load').innerHTML='This browser cannot draw this story in 3D. Try Safari, Chrome or Firefox on a phone or computer.<br>Deze browser kan dit verhaal niet in 3D tekenen. Probeer Safari, Chrome of Firefox.';$('bPlay').hidden=true}\nconst gl=cv.getContext('webgl2'",1)
p=rd('shared/page.html')
p=R(p,'/*FONTS*/',''.join('@font-face{font-family:"%s";src:url(data:font/woff2;base64,%s) format("woff2")}\n'%(n,F(f)) for n,f in [('VT323','f1/package/files/*latin-400-normal.woff2'),('IM Fell English','f2/package/files/*latin-400-normal.woff2')]))
for a,b in(('/*TITLE*/',cfg['title']),('/*DESC*/',cfg['desc']),('/*AMB*/',cfg['amb']),('/*ON*/',cfg['on'])):p=p.replace(a,b)
D=R_+g+'/dist/';os.makedirs(D,exist_ok=True);open(D+'index.html','w').write(p.replace('/*JS*/',js));open('/tmp/%s.js'%g,'w').write(js)
for f in glob.glob(R_+g+'/out/*')+glob.glob(R_+g+'/snd/*.mp3'):shutil.copy(f,D)
for f in glob.glob(R_+g+'/voice/*.mp3'):shutil.copy(f,D+'n_'+os.path.basename(f))
r=subprocess.run(['node','--check','/tmp/%s.js'%g],capture_output=True,text=True);print(r.stderr[:600] or 'pagina goed',len(js))
