// look.js: the colours (28, never more) and the two programs that draw the world straight in big pixels.
/* ---------- colours: the 28 of picture 12, and nothing else ---------- */
export const PAL=['14101f','1b1f3f','27315f','3a4b86','4f78b8','86b8e0','cfe6f0','fff0dc','3b2447','5a3560','7a5a88','a8647a','cbb8b8','ff6fae','4fe0e8','f6d080','d2603a','9c3f3a','1f4038','3a7048','6fa858','d8c078','6e3420','9a4a2c','ffb0b8','c98a68','f2bd98','e08a96'].map(h=>[0,2,4].map(i=>parseInt(h.slice(i,i+2),16)));
export const [K,N1,N2,N3,B,S,F,C,V8,V9,V10,DD,ST,PK,CY,YE,OR,BR,G1,G2,G3,SA,H1,H2,DL,K1,K2,DR]=PAL.map((_,i)=>i);
const M={urb:0,grass:1,wood:2,sand:3,wet:4,rock:5,pitch:6,plaza:7,tuft:8,mortar:9,big:10,minor:11,serv:12,path:13,bike:14,rail:15,line:16,pool:17,water:20,pier:21,glint:22,deep:23,redL:24,redD:25,lamp:26,shipL:27,shipD:28,white:29,glass:40,lit:41,litP:42,litC:43,door:45,blue:46,ink:47,shade:48,yel:49,flat:54,rim:55,chim:56,treeL:60,treeM:61,treeD:62,trunk:63,carR:64,carW:65,carB:66,head:67,tail:68,urb2:69,sand2:70,mast:71,field:72,field2:73,ice:74};
const NIGHT={0:V8,69:V9,1:G1,8:G2,2:G1,3:DD,70:K1,4:G1,5:V10,6:G2,7:V9,9:V8,10:N2,11:V9,12:V9,13:DD,14:BR,15:V10,16:ST,17:SA,20:N1,22:N2,23:N1,21:H1,24:OR,25:BR,26:C,27:B,28:N3,29:ST,30:V10,31:V9,32:BR,33:H1,34:N3,35:N2,36:DD,37:V9,40:N1,41:YE,42:PK,43:CY,45:K,46:N2,47:K,48:K,49:SA,50:DD,51:BR,52:N3,53:N2,54:V10,55:DD,56:H1,60:G2,61:G2,62:G1,63:K,64:BR,65:ST,66:N3,67:C,68:PK,71:ST,72:G1,73:H1,74:B};
const DAY={0:ST,69:SA,1:G3,8:G2,2:G2,3:SA,70:YE,4:G2,5:ST,6:G2,7:ST,9:DD,10:V10,11:DD,12:ST,13:SA,14:OR,15:V10,16:C,17:ST,20:B,22:S,23:B,21:H2,24:OR,25:BR,26:YE,27:ST,28:V10,29:C,30:K1,31:H2,32:OR,33:BR,34:C,35:ST,36:SA,37:K1,40:N3,41:S,42:S,43:F,45:G1,46:N3,47:K,48:G1,49:YE,50:OR,51:BR,52:B,53:N3,54:ST,55:C,56:BR,60:G3,61:G2,62:G1,63:H1,64:BR,65:C,66:N3,67:F,68:BR,71:C,72:SA,73:G3,74:F};
const near=(c,only)=>{let b=0,bd=1e9;for(const i of only||PAL.keys()){const p=PAL[i],d=(p[0]-c[0])**2*.3+(p[1]-c[1])**2*.59+(p[2]-c[2])**2*.11;if(d<bd){bd=d;b=i}}return b};
const mixc=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t);
/* snow lies on what lies open: ground, roofs, trees */
const SNOWN={0:N3,69:N2,1:N3,8:N2,2:N2,3:N3,70:B,4:N3,6:N3,7:N3,11:N2,12:N3,13:N3,50:B,51:N3,52:B,53:N3,54:B,55:S,60:S,61:B,62:N3,72:N3,73:N2},SNOWD={0:C,69:F,1:C,8:F,2:F,3:C,70:F,4:C,6:C,7:C,11:ST,12:F,13:F,50:C,51:F,52:C,53:F,54:C,55:F,60:C,61:F,62:S,72:C,73:F};
/* rows of a set: 0 as it is, 1 and 2 far away, 3 outline, 4 lit, 5 soft edge, 6 in mist, 7 all mist. Sets: night, day, night with snow, day with snow. The last row holds the palette */
/* in mist only the pale (night: the dark) colours are left, so nothing turns brown */
const mist=(c,n)=>{let b=0,bd=1e9;for(const i of n?[C,F,ST,V10,S]:[N1,N2,N3,V8,B,YE]){const q=PAL[i],d=(q[0]-c[0])**2+(q[1]-c[1])**2+(q[2]-c[2])**2;if(d<bd){bd=d;b=i}}return b};
function lut(){const o=new Uint8Array(128*33*4);[[NIGHT,0],[DAY,1],[{...NIGHT,...SNOWN},0],[{...DAY,...SNOWD},1]].forEach(([T,n],S_)=>{const far=n?PAL[S]:PAL[N2],fog=n?PAL[ST]:PAL[N3];for(let m=0;m<128;m++){const c=PAL[T[m]??K],glow=!n&&(m>=41&&m<=43||m==26||m==17||m==67);
  const rows=[T[m]??K,near(mixc(c,far,glow?.0:.32)),near(mixc(c,far,glow?.25:.62)),near(c.map(v=>v*.55)),near(mixc(c,PAL[YE],.42)),near(c.map(v=>v*.72)),mist(mixc(c,fog,glow?.2:.5),n),n?ST:N3];rows.forEach((p,r)=>{const i=((S_*8+r)*128+m)*4;o.set(PAL[p],i);o[i+3]=255})}});for(let i=0;i<28;i++)o.set([...PAL[i],255],(32*128+i)*4);return o}
/* ---------- drawing ---------- */
export const $=i=>document.getElementById(i),cv=$('c'),gl=cv.getContext('webgl2',{antialias:false,alpha:false,preserveDrawingBuffer:true}),ov=$('o'),ox=ov.getContext('2d');
const sh=(t,s)=>{const o=gl.createShader(t);gl.shaderSource(o,'#version 300 es\nprecision highp float;precision highp int;\n'+s);gl.compileShader(o);if(!gl.getShaderParameter(o,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(o));return o};
const prog=(v,f)=>{const p=gl.createProgram();gl.attachShader(p,sh(gl.VERTEX_SHADER,v));gl.attachShader(p,sh(gl.FRAGMENT_SHADER,f));gl.bindAttribLocation(p,0,'p');gl.bindAttribLocation(p,1,'d');gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));const u={};for(let i=0,n=gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i<n;i++){const a=gl.getActiveUniform(p,i).name;u[a]=gl.getUniformLocation(p,a)}return{p,u}};
const HS=`float h(vec2 p){uvec2 q=uvec2(ivec2(p)+100000);uint n=q.x*1597334677u^q.y*3812015801u;n=(n^(n>>15))*2246822519u;n^=n>>13;return float(n&0xffffffu)/16777215.;}`;
let W=234,H=400,SC=5,P1,P2,fb,tx,LT,EMPTY;
export function init(){
  P1=prog(`in vec3 p;in vec4 d;uniform mat4 m;uniform vec4 o;uniform vec3 e;flat out vec2 k;out vec2 u;out vec3 w;void main(){float c=cos(o.w),s=sin(o.w);w=vec3(p.x*c-p.z*s,p.y,p.x*s+p.z*c)+o.xyz;k=vec2(d.x,d.w);u=d.yz;gl_Position=m*vec4(w-e,1.);}`,
  HS+`flat in vec2 k;in vec2 u;in vec3 w;uniform vec3 e;uniform float t,day,cy,hid;uniform vec4 ct;uniform int hn;uniform vec2 hp[32];out vec4 c;
  // on the ground: the house they stand in opens like a dolls' house, and so does what stands between them and us
  bool open(float M){if(w.y<=cy||M<30.||M>63.||M>56.&&M<60.)return false;vec2 q=w.xz-ct.xy;float a=dot(q,ct.zw),b=abs(q.x*ct.w-q.y*ct.z);if(a>1.5&&a<40.&&b<8.)return true;if(hn<3||M>56.||abs(k.y-hid)>.5)return false;bool in_=false;float m=99.;for(int i=0;i<hn;i++){vec2 A=hp[i],B=hp[(i+1)%hn],d=B-A,p=w.xz-A;m=min(m,length(p-d*clamp(dot(p,d)/dot(d,d),0.,1.)));if((A.y>w.z)!=(B.y>w.z)&&w.x<(B.x-A.x)*(w.z-A.y)/(B.y-A.y)+A.x)in_=!in_;}return in_||m<.5;}
  void main(){float M=floor(k.x+.5),D=length(w-e);if(open(M))discard;vec2 g=w.xz;float px=D/260.;
   if(M==0.){if(D<260.&&h(floor(g*.5))>.86)M=69.;}
   else if(M==1.||M==4.){if(D<300.&&h(floor(g*vec2(.7,1.4)))>.955)M=8.;}
   else if(M==72.){if(D<700.&&mod(floor(g.y/7.)+floor(g.x/240.),2.)<.5)M=73.;}
   else if(M==2.){if(D<400.&&h(floor(g*.4))>.7)M=8.;}
   else if(M==3.){if(D<320.&&h(floor(g*vec2(.35,.8)))>.85)M=70.;}
   else if(M==11.){if(D<75.){float r=floor(u.y/1.05);if(fract(u.y/1.05)<.17||fract(u.x/2.1+mod(r,2.)*.5)<.09)M=9.;}}
   else if(M==16.){if(fract(u.x/9.)>.45||D>330.)M=10.;}
   else if(M==15.){if(D<200.&&fract(u.x/1.6)<.4)M=63.;}
   else if(M==21.){if(D<110.&&fract(u.x/1.2)<.2)M=63.;}
   else if(M==20.){float z=exp2(max(0.,floor(log2(max(D,60.)/60.))));vec2 q=vec2(g.x*.22,g.y*.7)/z;float r=floor(q.y);q.x+=h(vec2(r,3.))*9.+t*.12*(h(vec2(r,5.))-.5);float f=h(vec2(floor(q.x),r)+floor(t*.7+h(vec2(r,floor(q.x)))*4.)*17.);if(f>.945)M=22.;else if(h(floor(vec2(g.x*.018+.4*sin(g.y*.02),g.y*.05)))>.62)M=23.;}
   else if(M>=30.&&M<=37.&&u.y>0.){float fl=floor(u.y/2.9),ce=floor(u.x/2.5);vec2 f=vec2(fract(u.x/2.5),fract(u.y/2.9));float r=h(vec2(ce+k.y*7.,fl+k.y*13.));bool sh=M>35.;
     if(sh){}else if(D<340.){if(fl==0.&&r<.2&&f.x>.3&&f.x<.72&&f.y<.74)M=45.;else if(f.x>.22&&f.x<.78&&f.y>.28&&f.y<.78){float q=h(vec2(ce*3.+k.y,fl*5.+k.y*3.));M=q<.40?41.:q<.45?42.:q<.50?43.:40.;}}
     else if(D<900.){float q=h(vec2(floor(u.x/5.)+k.y,floor(u.y/3.)+k.y*3.));if(q<.24&&f.y>.2)M=41.;}}
   else if(M>=50.&&M<=53.){if(D<120.&&fract(u.y/1.1)<.24)M=mod(M,2.)<.5?M+1.:M;}
   else if(M==54.){if(D<200.&&(h(floor(g*.35))>.9))M=55.;}
   if(M==17.&&day>.5)discard;
   float d=min(D*16.,65535.);c=vec4(M,k.y,floor(d/256.),mod(d,256.))/255.;}`);
  P2=prog(`in vec3 p;void main(){gl_Position=vec4(p.xy,0.,1.);}`,HS+`uniform sampler2D a,l;uniform vec2 r;uniform float t,day,f,pit,yaw,alt,fg,oc,cc,sn,fl,wi;uniform vec3 e,bd,lp,jp;out vec4 c;
  vec3 P(int n){return texelFetch(l,ivec2(n,32),0).rgb;}
  void main(){ivec2 q=ivec2(gl_FragCoord.xy);vec4 s=floor(texelFetch(a,q,0)*255.+.5);float D=(s.z*256.+s.w)/16.;int M=int(s.x),T=(day>.5?8:0)+(sn>.5?16:0);vec2 v=gl_FragCoord.xy-r*.5;
   vec3 d=normalize(vec3(v.x/f,v.y/f*cos(pit)-sin(pit),0.));float cx=v.x/f,cy=v.y/f;vec3 ld=normalize(vec3(cx,cy*cos(pit)-sin(pit),-(cos(pit)+cy*sin(pit))));vec3 wd=vec3(ld.x*cos(yaw)-ld.z*sin(yaw),ld.y,ld.x*sin(yaw)+ld.z*cos(yaw));
   bool sky=M==127;int R=0;
   if(sky){float hy=floor(gl_FragCoord.y-(r.y*.5+f*tan(pit)));float az=atan(wd.x,-wd.z);vec2 S=vec2(floor(az*f),hy);int b[5];float hh[5];
     if(day>.5){b=int[5](7,6,5,5,4);hh=float[5](0.,12.,40.,90.,170.);}else{b=int[5](16,11,9,2,1);hh=float[5](0.,9.,26.,58.,120.);}
     if(oc>.5){if(day>.5)b=int[5](6,12,12,12,10);else b=int[5](9,8,8,1,1);}if(fl>.5)b=int[5](7,6,6,5,5);if(fg>.55){int q=day>.5?12:3;b=int[5](q,q,q,day>.5?6:2,day>.5?6:2);hh=float[5](0.,30.,60.,100.,170.);}
     int I=0;for(int i=0;i<5;i++)if(hy>=hh[i])I=i;int C=b[I];if(I<4){float u=(hy-hh[I])/(hh[I+1]-hh[I]);vec2 z=mod(S,2.);if(u>.78&&mod(S.x+S.y,2.)<.5)C=b[I+1];else if(u>.52&&z.y<.5&&mod(S.x+floor(S.y*.5),2.)<.5)C=b[I+1];}
     if(day<.5&&hy>36.&&oc<.5&&fg<.5){float w=h(S);if(w>.9975)C=w>.9992?7:w>.9984?14:5;vec2 mo=S-vec2(floor(.75*f),96.);if(length(mo)<12.){C=7;if(length(mo-vec2(-5.,-4.))>13.)C=15;if(length(mo-vec2(-3.,3.))<2.3)C=21;}}
     if(fg<.5){float dr=t*wi*.35;S.x-=floor(dr);float w=floor(S.x/64.),k=h(vec2(w,3.));if(k>cc){vec2 m=vec2((w+.5)*64.+k*10.,46.+k*70.);vec2 z=(S-m)*vec2(1.,1.7);float A=min(length(z)-9.,min(length(z-vec2(12.,-3.))-7.,length(z-vec2(-13.,-4.))-6.));if(A<0.&&S.y>m.y-6.){float E=min(length(z-vec2(-1.,-4.))-9.,min(length(z-vec2(11.,-7.))-7.,length(z-vec2(-14.,-8.))-6.));C=day>.5?(E<0.?6:7):(E<0.?3:4);}}}
     c=vec4(P(C),1.);D=5000.;}
   else{float z1=mix(day>.5?620.:560.,80.,fg);R=D>mix(1500.,230.,fg)?2:D>z1?1:0;if(fg>.55)R=D>mix(1200.,420.,fg)?7:D>z1*2.?6:R>0?1:0;
     if(D<420.){float me=s.y;bool ed=false;for(int i=0;i<4;i++){ivec2 o=i==0?ivec2(1,0):i==1?ivec2(-1,0):i==2?ivec2(0,1):ivec2(0,-1);vec4 n=floor(texelFetch(a,clamp(q+o,ivec2(0),ivec2(r)-1),0)*255.+.5);float N=(n.z*256.+n.w)/16.;if(me>.5&&n.y!=me&&N>D+1.2+D*.012)ed=true;}if(ed&&D<300.&&R==0)R=M>=60&&M<64?3:5;if(ed&&D<130.&&R==0)R=3;}
     if(day<.5&&lp.z>0.){vec3 w=e+wd*D;float q=length(w.xz-lp.xy);if(q<lp.z&&w.y<lp.z&&R<6)R=4;else if(q<lp.z*1.22&&w.y<lp.z&&mod(gl_FragCoord.x+gl_FragCoord.y,2.)<0.)R=4;}c=vec4(texelFetch(l,ivec2(M,T+R),0).rgb,1.);}
   if(day<.5&&jp.z>.5){vec3 L=vec3(jp.x,56.,jp.y)-e;for(int i=0;i<2;i++){vec3 b=bd*(i==0?1.:-1.);float B_=dot(wd,b),de=1.-B_*B_;float w1=dot(wd,L),w2=dot(b,L);float tv=(w1-B_*w2)/de,tb=(B_*w1-w2)/de;if(tb>0.&&tb<2600.&&tv>0.&&tv<D){float g=length(wd*tv-L-b*tb);float wq=(1.2+tb*.028)*(1.-smoothstep(500.,2600.,tb));if(g<wq){if(sky){vec3 o=c.rgb;c.rgb=g<wq*.45?P(21):P(11);}else c=vec4(texelFetch(l,ivec2(M,4),0).rgb,1.);}}}}
  }`);
  const L=lut();LT=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,LT);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,128,33,0,gl.RGBA,gl.UNSIGNED_BYTE,L);for(const k of[gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,k,gl.NEAREST);
  tx=gl.createTexture();fb=gl.createFramebuffer();EMPTY=buf({v:[-1,-1,0,0,0,0,0,3,-1,0,0,0,0,0,-1,3,0,0,0,0,0],i:[0,1,2]})}
export function buf(g){const a=gl.createVertexArray();gl.bindVertexArray(a);const vb=gl.createBuffer(),eb=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vb);gl.bufferData(gl.ARRAY_BUFFER,g.v instanceof Float32Array?g.v:new Float32Array(g.v),gl.STATIC_DRAW);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,28,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,4,gl.FLOAT,false,28,12);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,eb);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,g.i instanceof Uint32Array?g.i:new Uint32Array(g.i),gl.STATIC_DRAW);gl.bindVertexArray(null);return{a,n:g.i.length,vb,eb}}
export const drop=b=>{if(b){gl.deleteVertexArray(b.a);gl.deleteBuffer(b.vb);gl.deleteBuffer(b.eb)}};
let rb;export function size(w0,h0,sc){const dpr=devicePixelRatio||1,r=$('stage').getBoundingClientRect(),dw=w0||Math.round(r.width*dpr),dh=h0||Math.round(r.height*dpr);SC=sc||(document.documentElement.classList.contains('one')?Math.max(1,Math.round(dw/240)):Math.max(1,Math.floor(Math.min(dw/216,dh/300))));W=Math.ceil(dw/SC);H=Math.ceil(dh/SC);for(const c of[cv,ov]){c.width=W;c.height=H;c.style.width=W*SC/dpr+'px';c.style.height=H*SC/dpr+'px'}
  gl.bindTexture(gl.TEXTURE_2D,tx);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,W,H,0,gl.RGBA,gl.UNSIGNED_BYTE,null);for(const k of[gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,k,gl.NEAREST);for(const k of[gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,k,gl.CLAMP_TO_EDGE);
  rb&&gl.deleteRenderbuffer(rb);rb=gl.createRenderbuffer();gl.bindRenderbuffer(gl.RENDERBUFFER,rb);gl.renderbufferStorage(gl.RENDERBUFFER,gl.DEPTH_COMPONENT24,W,H);gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,tx,0);gl.framebufferRenderbuffer(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,gl.RENDERBUFFER,rb)}

export const LIVE=()=>({P1,P2,fb,tx,LT,EMPTY,W,H});
