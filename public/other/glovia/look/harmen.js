// Harmen the fisherman, sculpted in 3D and shown as dots.
// Pass 1 traces a solid 3D figure (one small picture, a few samples per dot).
// Pass 2 turns that picture into round dots. He is solid, so nothing behind him shines through.
// const h = Harmen(canvas); h.size(); h.draw(seconds, {talk, storm, flash, blink, yaw, pitch, sun, dusk, moon, rain, snow, wind, cloud, fog, beam, hd, pan, suna, moona, ferry})   hd: the way the phone looks, in degrees
(() => {
const VS = `#version 300 es
in vec2 a;void main(){gl_Position=vec4(a,0.,1.);}`;

const SCENE = `#version 300 es
precision highp float;out vec4 o;
uniform vec3 uB,uC,uH;uniform vec2 R;uniform float T,talk,storm,flash,blink,yaw,pitch,sun,dusk,moon,rain,snow,wind,cloud,fog,beam,view,brow,smirk,gturn,gtilt,ruff;uniform vec2 gaze,sway;uniform vec4 cam;uniform sampler2D town,boat;uniform float hd,pan,suna,moona,ferry,lampb;
#define sat(x) clamp(x,0.,1.)
float h1(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float ns(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h1(i),h1(i+vec2(1,0)),f.x),mix(h1(i+vec2(0,1)),h1(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){return ns(p)*.5+ns(p*2.03+7.)*.27+ns(p*4.1+3.)*.15+ns(p*8.3)*.08;}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,-s,s,c);}
float el(vec3 p,vec3 r){float k=length(p/r),q=length(p/(r*r));return k*(k-1.)/max(q,1e-4);}
float cp(vec3 p,vec3 a,vec3 b,float r,float s){vec3 d=b-a;float h=sat(dot(p-a,d)/dot(d,d));return length(p-a-d*h)-mix(r,s,h);}
float sn(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return min(a,b)-h*h*k*.25;}
float sx(float a,float b,float k){return -sn(-a,-b,k);}
vec2 U(vec2 a,vec2 b){return a.x<b.x?a:b;}
vec3 toHead(vec3 p){p-=vec3(sway.x*.8,-.34+sway.y,-.04);p.xy=rot(sway.x*1.6)*p.xy;p.xz=rot(yaw)*p.xz;p.yz=rot(pitch)*p.yz;return p-vec3(0,.34,.04);}
// ---- the head -------------------------------------------------------------
float bst(vec3 b){float an=atan(b.x,b.z+.06),wv=an+.10*sin(b.y*13.+an*5.)+.05*sin(b.y*31.-an*9.);return .7*sin(wv*23.+2.*ns(vec2(an*3.,b.y*5.)))+.5*sin(wv*47.+b.y*9.)+.5*(ns(vec2(wv*26.,b.y*9.))*2.-1.);}
vec2 head(vec3 p){
  vec3 q=vec3(abs(p.x),p.yz);
  float jaw=talk*.05,low=smoothstep(-.165,-.235,p.y);
  vec3 b=p;b.y+=jaw*low;vec3 c=vec3(abs(b.x),b.yz);
  // skin
  float s=el(p-vec3(0,.05,-.01),vec3(.235,.3,.262));
  s=sn(s,el(b-vec3(0,-.16,.05),vec3(.185,.19,.19)),.1);
  s=sn(s,length(q-vec3(.128,-.035,.178))-.066,.07);              // cheekbones
  s=sn(s,cp(q,vec3(0,.082,.236),vec3(.15,.082,.186),.034,.03),.045); // brow
  s=sx(s,-(length(q-vec3(.098,.022,.282))-.052),.05);             // sockets
  s=sn(s,cp(q,vec3(.055,-.018,.226),vec3(.145,-.004,.192),.014,.011),.022); // bags
  float n=cp(p,vec3(0,.065,.244),vec3(0,-.055,.318),.024,.036);
  n=sn(n,length(p-vec3(.006,-.068,.318))-.05,.03);
  n=sn(n,length(q-vec3(.043,-.08,.281))-.029,.025);
  s=sn(s,n,.03);
  float fold=abs(q.x-(.075+(-.06-q.y)*.42));s+=.009*smoothstep(.022,.0,fold)*smoothstep(-.03,-.07,p.y)*smoothstep(.12,.2,p.z);
  s+=.0045*smoothstep(.4,1.,sin((q.y-.03)*150.-q.x*32.))*smoothstep(.165,.2,q.x)*smoothstep(.1,.03,abs(q.y-.02));
  s=min(s,sx(el(q-vec3(.25,-.02,-.02),vec3(.034,.08,.052)),-(el(q-vec3(.272,-.015,.012),vec3(.02,.05,.028))),.02));
  s=min(s,cp(p,vec3(0,-.1,-.05),vec3(0,-.45,-.07),.13,.15));
  vec2 r=vec2(s,1.);
  // eyes: a ball, and lids that close over it
  vec3 e=q-vec3(.096,.026,.198);float eb=length(e)-.047;
  float lid=length(e)-.0535,up=mix(.0195,-.028,blink)-e.x*.12-storm*.003;
  lid=max(lid,-max(max(e.y-up,-(e.y+.02+e.x*.1)),-.01+0.*e.z));
  r=U(r,vec2(eb,5.));r=U(r,vec2(lid,1.));
  // eyebrows, bushy
  float eb2=cp(q,vec3(.036,.088-storm*.02+brow*.014,.283),vec3(.165,.092+brow*(p.x>0.?.03:.012),.205),.027,.019);
  eb2+=.004*sin(q.x*190.+p.y*110.);r=U(r,vec2(eb2*.8,2.));
  // beard
  float be=el(b-vec3(0,-.27,.085),vec3(.225,.2,.19));
  be=sn(be,cp(c,vec3(.225,.03,.02),vec3(.17,-.23,.1),.034,.075),.07);
  be=sn(be,el(b-vec3(.012*sin(T*.9)*(1.+wind*2.),-.45,.125),vec3(.165,.2,.125)),.09);
  be=sn(be,cp(b,vec3(0,-.5,.14),vec3(.02+.03*wind*sin(T*1.3),-.69,.16),.075,.018),.08);
  be-=.007*bst(b)*smoothstep(.06,.0,be);
  float mw=.062+.012*talk,mo=el(p-vec3(0,-.193-jaw*.5,.27),vec3(mw,.007+jaw*.62,.085));
  be=sx(be,-mo,.012);
  vec2 bb=vec2(be*.78,2.);
  r=U(r,bb);
  r=U(r,vec2(cp(c,vec3(0,-.222,.262),vec3(.045,-.214,.246),.014,.007),1.5)); // lip
  // moustache
  float mu=cp(q,vec3(.012,-.128,.31),vec3(.1,-.158+smirk*(p.x>0.?.018:.004),.27),.036,.034);
  mu=sn(mu,cp(q,vec3(.1,-.158,.27),vec3(.185,-.235,.2),.034,.012),.03);
  mu+=.0055*(ns(vec2(q.x*70.-q.y*60.,q.x*14.+q.y*20.+7.))-.5);r=U(r,vec2(mu*.8,2.));
  // hair under the hat
  float ha=el(p-vec3(0,-.02,-.09),vec3(.262,.24,.22));ha-=.005*sin(atan(p.x,p.z)*34.);ha=max(ha,p.z-.05);r=U(r,vec2(ha*.85,2.));
  // sou'wester: crown and a brim that is short in front and long at the back
  vec3 k=p-vec3(0,.13,-.02);k.yz=rot(-.1)*k.yz;
  float ca=atan(k.x,k.z),cr=el(k,vec3(.268,.262,.298));
  cr=max(cr,-k.y-.01);cr+=.0035*smoothstep(.93,1.,cos(ca*6.));
  float bk=smoothstep(.12,-.3,k.z),hy=.012+.05*smoothstep(.1,.42,k.z)-.21*bk*bk-.2*k.x*k.x*(1.+bk);
  float rr=length(k.xz/vec2(.415,k.z>0.?.43:.55)),br=max(abs(k.y-hy)-.0105,(rr-1.)*.38);
  br=min(br,length(vec2((rr-1.)*.4,k.y-hy))-.0145);
  float hat=sn(cr,br*.72,.045);hat=min(hat,max(abs(k.y-.05)-.02,el(k,vec3(.277,.271,.307))));
  hat+=.003*sin(ca*5.+k.y*20.)*sin(k.y*31.);
  r=U(r,vec2(hat,4.));
  r=U(r,vec2(max(cp(q,vec3(.255,.12,.02),vec3(.215,-.2,.07),.008,.008),-.5),4.));
  return r;}
// ---- the gull on his shoulder ----------------------------------------------
vec3 gb(vec3 p){p-=vec3(.545+sway.x*.7,-.215,.0);p/=1.12;p.y-=.004*sin(T*2.1);p.xz=rot(-.75)*p.xz;return p;}      // body space, beak towards -x
vec3 gh(vec3 p){p-=vec3(-.128,.158+.004*sin(T*1.7),0.);p.xz=rot(gturn)*p.xz;p.xy=rot(gtilt)*p.xy;return p;}  // head space
vec2 gull(vec3 p){
  p=gb(p);vec3 g=p;g.xy=rot(-.42)*g.xy;
  float b=el(g-vec3(-.015,0,0),vec3(.165,.088+.01*ruff,.082+.01*ruff));
  b=sn(b,length(g-vec3(-.09,.0,0))-.078,.05);                       // full breast
  vec3 h=gh(p);
  b=sn(b,cp(p,vec3(-.085,.03,0),vec3(-.125,.135,0),.066,.042),.05);     // neck
  float hd=el(h,vec3(.057,.047,.044));hd=sn(hd,length(h-vec3(-.03,-.008,0))-.034,.03);b=sn(b,hd,.025);
  b=sn(b,cp(p,vec3(.0,-.05,0),vec3(.01,-.1,0),.05,.022),.04);           // thighs
  b+=.003*ruff*sin(p.x*120.+sin(p.y*90.)*2.);
  vec2 r=vec2(b*.9,7.);
  // folded wings: grey back, layered feathers, long black tips crossing over the tail
  vec3 w=vec3(g.xy,abs(g.z)-.01*ruff)-vec3(.03,.018,.062);w.xz=rot(-.16)*w.xz;w.xy=rot(-.05)*w.xy;
  float wi=el(w,vec3(.165,.06,.03));wi=sn(wi,cp(w,vec3(.08,-.004,-.004),vec3(.255,-.012,-.045),.036,.007),.03);
  wi+=.0035*smoothstep(-.2,1.,sin((w.y+w.x*.22)*165.))*smoothstep(-.06,.03,w.x)*step(w.x,.12);
  r=U(r,vec2(wi*.8,8.));
  float tl=el(g-vec3(.19,-.018,0),vec3(.085,.014,.042));r=U(r,vec2(tl*.8,7.));
  // beak: strong, with a hooked tip
  float up=cp(h,vec3(-.045,-.004,0),vec3(-.112,-.008,0),.0175,.0125);up=sn(up,cp(h,vec3(-.112,-.008,0),vec3(-.124,-.026,0),.0118,.005),.008);
  float lo=cp(h,vec3(-.045,-.016,0),vec3(-.108,-.02-.012*ruff,0),.0125,.008);
  r=U(r,vec2(min(up,lo),9.));
  // legs, and one bent foot
  float lg=cp(p,vec3(-.012,-.1,.032),vec3(-.018,-.2,.036),.0095,.008);
  lg=min(lg,cp(p,vec3(-.018,-.2,.036),vec3(-.075,-.212,.05),.01,.006));lg=min(lg,cp(p,vec3(-.018,-.2,.036),vec3(-.06,-.214,.012),.01,.006));
  lg=min(lg,cp(p,vec3(.03,-.1,-.03),vec3(.062,-.15,-.02),.0095,.008));lg=min(lg,cp(p,vec3(.062,-.15,-.02),vec3(.035,-.205,-.01),.0085,.008));lg=min(lg,cp(p,vec3(.035,-.205,-.01),vec3(.06,-.215,.02),.009,.006));
  return U(r,vec2(lg,9.5));}
// ---- the oilskin coat --------------------------------------------------------
vec2 body(vec3 p){
  p.x-=sway.x*.7*smoothstep(-1.5,-.4,p.y);
  float br=.006*sin(T*1.1);p.y-=br*smoothstep(-1.3,-.5,p.y);
  vec3 q=vec3(abs(p.x),p.yz);
  float c=el(p-vec3(0,-1.0,-.05),vec3(.47,.52,.3));
  c=sn(c,cp(q,vec3(.07,-.4,-.1),vec3(.43,-.565,-.07),.125,.145),.13);      // trapezius to shoulder
  c=sn(c,length(q-vec3(.475,-.6,-.055))-.158,.09);                            // shoulder cap
  c=sn(c,el(q-vec3(.2,-.8,.13),vec3(.23,.2,.15)),.13);                       // chest
  float arm=cp(q,vec3(.5,-.62,-.05),vec3(.6,-1.12,-.01),.146,.122);arm=sn(arm,cp(q,vec3(.6,-1.12,-.01),vec3(.44,-1.42,.2),.122,.1),.05);
  arm+=.011*sin(q.y*34.+q.x*20.+sin(q.z*13.)*1.3)*smoothstep(-.66,-.95,q.y);
  c=sn(c,arm,.045);
  c+=.008*sin(q.x*24.-q.y*17.+2.5*ns(p.xy*5.))*smoothstep(-.58,-.8,p.y);
  c+=.007*smoothstep(.013,.0,abs(q.x-.385-.06*(q.y+.6)))*step(-1.1,q.y);        // sleeve seam
  float yk=abs(p.y+.735+.05*cos(p.x*5.));c-=.012*smoothstep(.0,.02,p.y+.735+.05*cos(p.x*5.))*step(q.x,.42);
  vec2 r=vec2(c*.82,3.);
  // button strip
  float z=el(p-vec3(0,-.99,-.03),vec3(.45,.56,.335));
  r=U(r,vec2(max(max(abs(z)-.02,abs(p.x-.03)-.062),p.y+.5)*.8,3.4));
  vec3 u=p;float id=clamp(floor((p.y+1.5)/.17),0.,5.);u.y=p.y+1.5-(id+.5)*.17;
  r=U(r,vec2(max(length(vec2(p.x-.03,u.y))-.021,abs(z-.026)-.01)*.8,10.));
  // knitted roll-neck and stand-up collar
  vec3 t=p-vec3(0,-.4,-.055);float rn=length(t.xz/vec2(1.,.95));
  float ro=length(vec2(rn-.155,t.y*.62))-.052;ro-=.005*sin(atan(t.x,t.z)*38.);r=U(r,vec2(ro*.8,11.));
  float an=atan(t.x,t.z),op=smoothstep(.25,.75,abs(an));
  float cr=.25+.05*(t.y+.05)+.03*smoothstep(.0,.1,t.y),co=max(abs(rn-cr)-.013,abs(t.y+.055)-mix(.03,.155,op));
  r=U(r,vec2(co*.75,3.2));
  return r;}
vec2 map(vec3 p){
  vec2 r=vec2(9.);
  vec3 h=toHead(p);
  float dh=length(h-vec3(0,-.06,0))-.66;r=dh>.12?vec2(dh,0.):head(h);
  float dg=length(p-vec3(.55,-.18,0.))-.36;r=U(r,dg>.1?vec2(dg,0.):gull(p));
  if(p.y<-.1)r=U(r,body(p));else r=U(r,vec2(p.y+.24,0.));
  return r;}
vec3 nrm(vec3 p){vec2 e=vec2(.0022,-.0022);return normalize(e.xyy*map(p+e.xyy).x+e.yyx*map(p+e.yyx).x+e.yxy*map(p+e.yxy).x+e.xxx*map(p+e.xxx).x);}
float shd(vec3 p,vec3 l){float t=.025,r=1.;for(int i=0;i<15;i++){float d=map(p+l*t).x;r=min(r,9.*d/t);t+=clamp(d,.02,.12);if(r<.02||t>1.1)break;}return smoothstep(0.,1.,r);}
// ---- everything behind him ---------------------------------------------------
vec3 skyc(float y){ // y 0 horizon .. 1 top
  vec3 nt=mix(vec3(.045,.062,.082),vec3(.012,.017,.026),y),dy=mix(vec3(.60,.70,.76),vec3(.25,.38,.49),y),gr=mix(vec3(.44,.49,.52),vec3(.27,.31,.345),y);
  vec3 c=mix(nt,mix(dy,gr,cloud),sun);
  c+=dusk*(1.-.75*cloud)*mix(vec3(.55,.24,.08),vec3(.10,.05,.10),sqrt(y));return c;}
// Den Helder stands around him: a picture of 360 degrees, 43 degrees to one unit. rel(b): how far to the side a compass bearing is
float rel(float b){return (mod(b-hd+180.,360.)-180.)/43.;}
vec4 twn(float x,float y){return texture(town,vec2((hd+x*43.)/360.,clamp(y/.8496,.001,.999)))*step(y,.846);}
vec3 back(vec2 u,float asp){
  float hz=.05;vec3 c;float ang=T*.62,px0=pan/43.;vec2 L=vec2(rel(lampb),hz+.80);vec2 uw=u+vec2(px0,0.);
  vec3 fogc=skyc(.0);
  if(u.y>hz){
    float y=sat((u.y-hz)/1.15);c=skyc(y);
    vec2 g=floor(uw*62.);float sr=h1(g);c+=step(.984,sr)*(.35+.65*h1(g+3.))*(.6+.4*sin(T*1.5+sr*900.))*(1.-sun)*(1.-.75*dusk)*(1.-cloud)*smoothstep(.1,.35,y)*step(.1,length(u-vec2(rel(moona),.80)));
    vec2 mp=vec2(rel(moona),.80);float md=length(u-mp);
    float disc=smoothstep(.088,.08,md)*(1.-.35*fb(u*22.));
    float ph=smoothstep(-.012,.012,length(u-mp-vec2(.17*(moon*2.-1.)*sign(.5-moon+.001),.0))-.09);
    c+=(1.-sun)*(1.-dusk)*(1.-cloud*.85)*(disc*mix(ph,1.,smoothstep(.2,.8,moon))*vec3(.85,.9,.95)+.10*moon*exp(-md*4.));
    vec2 sp=vec2(rel(suna),.16+.75*sun);float sd=length(u-sp);c+=sat(sun+dusk)*(1.-cloud*.9)*(smoothstep(.1,.085,sd)*vec3(.9,.82,.62)+.22*exp(-sd*3.5)*vec3(1.,.8,.55));
    float n=fb(vec2(uw.x*1.3+T*(.02+.09*wind),u.y*3.2+1.)),m=smoothstep(.75-.55*cloud,.98-.45*cloud,n+.12);
    vec3 cc=mix(vec3(.075,.092,.11),mix(vec3(.86,.89,.9),vec3(.36,.40,.43),sat(cloud*.55+rain*.4+storm*.4)),sun)*(.55+.75*fb(uw*4.+vec2(T*.03,3.)));
    c=mix(c,cc+flash*.5,m*(.35+.6*cloud));
    // lighthouse: beam first, then the tower over it
    float bx=cos(ang),tw=sin(ang);vec2 d=u-L;float sd2=d.x*sign(bx),len=abs(bx)*2.6;
    float wd=.012+sd2*(.055+.10*abs(tw));
    float bm=smoothstep(wd,wd*.25,abs(d.y+.02*sd2))*step(0.,sd2)*exp(-sd2*.85)*smoothstep(len,len*.4,sd2)*abs(bx);
    c+=beam*bm*(.42+.3*(rain+fog)*fb(vec2(u.x*5.-T*.6,u.y*9.)))*vec3(.92,.97,1.);
    float gl=pow(max(0.,tw),6.);
    // the town: walls in the light of the hour, windows and lamps when it is dark, everything far away a little lost in the haze
    float lamps=1.-smoothstep(.25,.75,sun);vec4 w4=twn(u.x,u.y-hz);
    float gust=.75+.25*sin(T*3.+u.x*30.);
    float tb=mod(hd+u.x*43.,360.),glow=lamps*smoothstep(112.,150.,tb)*smoothstep(262.,222.,tb)*exp(-(u.y-hz)*4.2);c+=glow*vec3(.115,.10,.078)*(1.+.8*(cloud+fog));
    vec3 wall=mix(vec3(.05,.062,.078)+vec3(.46,.52,.58)*w4.r*(.66+.34*moon*(1.-cloud)),vec3(.07,.085,.095)+vec3(.64,.67,.67)*w4.r*mix(1.,.72,cloud),sun)+dusk*(1.-cloud)*vec3(.20,.09,.03)*w4.r;
    wall=mix(wall,skyc(.06),.10+.16*rain+.2*snow);
    vec3 lit=w4.g*lamps*vec3(1.08,.93,.66)*(.92+.08*gust)+w4.b*(.12+1.3*step(.72,fract(T*.42+floor((hd+u.x*43.)/9.)*.37)))*vec3(1.,.62,.5);
    c=mix(c,wall+lit*1.05,smoothstep(.35,.65,w4.a));
    c+=lamps*(1.-w4.a)*.10*(twn(u.x+.012,u.y-hz-.012).g+twn(u.x-.012,u.y-hz-.012).g+twn(u.x,u.y-hz+.016).g)*vec3(1.,.86,.6);
    // the ferry goes to Texel and back
    vec2 fq=vec2((u.x-rel(ferry))/.50+.5,(u.y-hz+.016)/.1875);if(fq.x>0.&&fq.x<1.&&fq.y<1.){vec4 f4=texture(boat,vec2(fq.x,clamp(fq.y,0.,1.)));vec3 fc=mix(vec3(.05,.06,.075)+vec3(.40,.44,.47)*f4.r,vec3(.08)+vec3(.92,.94,.95)*f4.r,sun)+f4.g*lamps*vec3(1.1,.96,.7);c=mix(c,fc,smoothstep(.35,.65,f4.a));}
    c+=beam*(smoothstep(.028,.012,length(d*vec2(1.,.8)))*(.6+.7*gl)+(.09+.75*gl)*exp(-length(d)*(13.-7.*gl)));
  }else{
    float z=1./(hz-u.y+.045),x=uw.x*z;float am=.5+wind*.5+storm*.7;
    float w=sin(z*2.6-T*(1.+wind)+1.5*ns(vec2(x*.7,z*.5+T*.15)))*.5+.5;w=mix(w,ns(vec2(x*2.2+T*.3,z*3.-T*.9)),.45);
    vec3 sc=skyc(.25);c=sc*(.34+.55*w*w*(.55+.6*am));
    c+=smoothstep(.72-.1*am,.95,w)*(.08+.5*am)*mix(vec3(.12,.14,.16),vec3(.72,.76,.78),sun*.9+dusk*.2)*(.4+.9*ns(vec2(x*7.,z*5.)));
    float px=(1.-sun)*moon*(1.-cloud)*exp(-pow((u.x-rel(moona))*5.,2.))+sat(sun+dusk)*(1.-cloud)*.8*exp(-pow((u.x-rel(suna))*4.,2.));
    c+=px*smoothstep(.45,.9,w)*.6;
    c+=beam*max(0.,sin(ang))*exp(-pow((u.x-L.x)*7.,2.))*smoothstep(.4,.9,w)*.5;
    // the town upside down in the water, broken by the waves
    float dy=hz-u.y,wb=(ns(vec2(uw.x*16.,dy*60.-T*1.7))-.5)*(.02+dy*.12);vec4 m4=twn(u.x+wb,dy*1.35+abs(wb));float lm=1.-smoothstep(.25,.75,sun);
    c=mix(c,c*.55+.10*m4.r,m4.a*exp(-dy*5.)*.75*(1.-.5*wind));
    float str=0.;for(int i=0;i<4;i++)str+=twn(u.x+wb*1.6,dy*.35+.035+float(i)*.035).g;c+=lm*str*.17*exp(-dy*4.5)*(.35+.9*w)*vec3(1.,.86,.6);
    c=mix(fogc,c,sat(dy*9.+.45));
  }
  c+=flash*vec3(.35,.4,.45);
  return mix(c,fogc*1.05+.02,fog*.72);}
float drops(vec2 u,float k,float sp){vec2 q=u;q.x+=q.y*(.1+.5*wind);q*=vec2(26.,2.3)*k;q.y+=T*sp;vec2 i=floor(q);q.y+=h1(vec2(i.x,k))*9.;i=floor(q);vec2 f=fract(q);float r=h1(i+k);
  return step(1.-.34*rain,r)*smoothstep(.5,.2,abs(f.x-.5))*smoothstep(.0,.12,f.y)*smoothstep(.34,.12,f.y);}
float flakes(vec2 u,float k,float sp){vec2 q=u*k;q.y+=T*sp;q.x+=T*wind*.9+.35*sin(T*.8+floor(q.y)*2.);vec2 i=floor(q),f=fract(q)-.5;vec2 o2=vec2(h1(i),h1(i+9.))-.5;return step(1.-.42*snow,h1(i+4.))*smoothstep(.2,.1,length(f-o2*.55));}
void main(){
  vec2 u=(gl_FragCoord.xy*2.-R)/R.y;float asp=R.x/R.y;
  vec2 v=rot(cam.z)*u;vec3 ro=vec3(cam.xy*1.6+vec2(.03,-.235+max(0.,view-1.13)*.9),0.),rd;ro.z=5.2;ro=ro.xyz;rd=normalize(vec3(v*view*(1.-cam.w),-5.2)-vec3(cam.xy*1.15,0.));
  vec3 col=back(v+cam.xy*.35,asp);
  float dn=sun*(1.-.45*cloud);
  col+=(drops(u*.8+3.,1.7,7.)*.16)*(.5+sun)+flakes(u+2.,13.,.9)*(.25+.35*sun);
  // march
  float t=4.35,hit=0.;vec2 m=vec2(0);
  for(int i=0;i<64;i++){m=map(ro+rd*t);if(m.x<.0012*t*.35){hit=1.;break;}t+=m.x*.9;if(t>6.1)break;}
  if(hit>.5&&m.y>.5){
    vec3 p=ro+rd*t,n=nrm(p);float id=m.y;vec3 hp=toHead(p);
    float ao=1.;for(int i=1;i<4;i++){float d=.045*float(i*i);ao-=(d-map(p+n*d).x)*(i==1?3.2:i==2?1.1:.42);}ao=sat(ao);
    float al=.34,sp=.1,gl=14.;
    if(id<1.2){al=.60;sp=.18;al*=.86+.28*ns(hp.xy*48.);
      vec3 q=vec3(abs(hp.x),hp.yz);al*=1.-.16*smoothstep(.09,.0,length(q.xy-vec2(.1,.0)));al+=.05*smoothstep(.06,.0,length(hp-vec3(0,-.075,.345)));}
    else if(id<1.8){al=.40;}
    else if(id<2.5){al=1.0;sp=.05;al*=.84+.15*bst(hp);
      if(hp.y>.0&&abs(hp.x)>.2)al*=.8;}
    else if(id<3.1){al=.235;sp=.55;gl=22.;}
    else if(id<3.3){al=.28;sp=.5;}
    else if(id<3.6){al=.27;sp=.5;}
    else if(id<4.5){al=.33;sp=.6;gl=26.;}
    else if(id<5.5){vec3 e=vec3(abs(hp.x),hp.yz)-vec3(.096,.026,.198);float gx=(hp.x>0.?1.:-1.);vec2 iv=e.xy-vec2(gx*gaze.x,gaze.y);float r=length(iv);al=r<.0105?.02:r<.024?.3:.86;sp=1.1;gl=60.;}
    else if(id<7.5){al=.98;vec3 h=gh(gb(p));float r=length((h.xy-vec2(-.016,.01)));if(abs(h.z)>.015&&h.y>-.03){if(r<.0125)al=r<.0075?.0:.5;}}
    else if(id<8.5){vec3 g=gb(p);g.xy=rot(-.42)*g.xy;vec3 w=vec3(g.xy,abs(g.z))-vec3(.03,.018,.062);al=w.x>.115?.05:.40;if(abs(w.x-.105)<.012)al=.95;if(w.x>.19&&w.x<.21)al=.9;al*=.85+.2*sin((w.y+w.x*.22)*165.);}
    else if(id<9.2){vec3 h=gh(gb(p));al=(h.x<-.088&&h.x>-.108&&h.y<-.012)?.22:.70;sp=.5;}else if(id<9.7)al=.5;else if(id<10.5){al=.75;sp=.8;}else{al=.30*(.75+.35*sin(p.y*150.));sp=.0;}
    // lights
    vec3 kd=normalize(mix(vec3(-.62,.62,.62),vec3(.45,.75,.62),sat(sun+dusk*.4)));
    float nk=max(0.,dot(n,kd)),sh=nk>0.?shd(p+n*.006,kd):0.;if(id>6.5&&id<9.8)sh=max(sh,.62);if(id<3.)sh=max(sh,.34);
    float ks=(.72+.25*moon*(1.-cloud))*(1.-sun)+sun*mix(1.35,.72,cloud);
    vec3 kc=mix(vec3(.80,.91,1.),vec3(1.,.96,.89),sun);kc=mix(kc,vec3(1.,.72,.46),dusk*(1.-cloud)*.6);
    vec3 amb=mix(vec3(.055,.068,.08),vec3(.34,.39,.43),sun)*(.6+.4*n.y)+dusk*vec3(.09,.05,.03);
    vec3 lt=kc*nk*sh*ks+amb*ao+vec3(.10,.115,.13)*(1.-sun)*max(0.,dot(n,normalize(vec3(.6,-.12,.8))))*ao*(id<3.?2.1:id>6.5&&id<9.8?2.6:1.3);
    lt*=.42+.58*ao;
    // the lighthouse only ever reaches him from behind: an edge of light
    float ang=T*.62,tw=sin(ang);float la=(lampb-hd)*.0174533;vec3 bl=normalize(vec3(sin(la),.16,-cos(la)*.7));float fr=pow(1.-max(0.,dot(n,-rd)),2.2);
    float rm=max(0.,dot(n,bl)+.12)*fr*beam*(.35+2.6*pow(max(0.,tw),3.));
    vec3 skyr=skyc(.35)*fr*(.55+1.1*sun)*ao;
    vec3 hv=normalize(kd-rd);float wet=1.+rain*1.4+storm*.4;
    float spc=pow(max(0.,dot(n,hv)),gl)*sp*wet*sh*ks;
    vec3 tn=id>1.7&&id<2.6?uB:id>2.8&&id<3.7?uC:id>3.7&&id<4.6?uH:vec3(1.);vec3 c=al*lt*tn*1.18+kc*spc*.55+rm*vec3(.9,.96,1.)*.95+skyr*(.25+sp*.5)+flash*vec3(.6,.66,.7)*(.25+al*max(0.,n.y*.6+.4));
    float line=pow(max(0.,dot(n,normalize(vec3(.8,.35,-.35)))),2.)*fr*.55;c+=line*mix(vec3(.45,.53,.6),vec3(.8),sun)*.55;
    if(snow>0.)c=mix(c,vec3(.75,.8,.84)*(.25+.75*sun+.25*(1.-sun)),snow*smoothstep(.62,.9,n.y)*step(2.8,id)*step(id,4.5)*smoothstep(.3,.6,ns(p.xz*24.+p.y*9.)));
    col=mix(c,skyc(0.),fog*.14);
  }
  col+=(drops(u,1.,5.5)*.30)*(.45+.55*sun)+flakes(u,9.5,.75)*(.36+.4*sun);
  col*=1.-.22*dot(u*vec2(.6/asp,.62),u*vec2(.6/asp,.62));
  col=col*(1.+col*.12)/(1.+col*.32);
  o=vec4(pow(max(col,0.),vec3(1./1.7)),hit*step(.5,m.y));
}`;

const DOTS = `#version 300 es
precision highp float;out vec4 o;uniform sampler2D S;uniform vec2 G;uniform vec2 V;uniform float sun;
float h1(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
void main(){vec2 g=gl_FragCoord.xy/V*G,i=floor(g);vec4 c=texture(S,(i+.5)/G);
  vec2 f=g-i-.5-(vec2(h1(i),h1(i+17.))-.5)*.16;float l=dot(c.rgb,vec3(.3,.59,.11));
  float r=mix(.16,.56,sqrt(clamp(l*1.15,0.,1.))),px=G.x/V.x,d=smoothstep(r+px*.7,r-px*.7,length(f));
  vec3 under=c.rgb*mix(.16,.42,sun)*mix(1.,.8,c.a);
  o=vec4(mix(under,c.rgb*1.08,d),1.);}`;

window.Harmen = cv => {
  const gl = cv.getContext('webgl2', { antialias: false, alpha: false, preserveDrawingBuffer: !!window.__keep });
  if (!gl) return null;
  const mk = src => { const p = gl.createProgram(); [[gl.VERTEX_SHADER, VS], [gl.FRAGMENT_SHADER, src]].forEach(([t, s]) => { const h = gl.createShader(t); gl.shaderSource(h, s); gl.compileShader(h); if (!gl.getShaderParameter(h, gl.COMPILE_STATUS)) console.error(gl.getShaderInfoLog(h)); gl.attachShader(p, h) }); gl.bindAttribLocation(p, 0, 'a'); gl.linkProgram(p); const u = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name; u[n] = gl.getUniformLocation(p, n) } return { p, u } };
  const A = mk(SCENE), B = mk(DOTS), tx = gl.createTexture(), pics = [1, 2].map(() => gl.createTexture()), fb = gl.createFramebuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW); gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
  let gw, gh, ss = 2, slow = 0; let tint = { b: [1, 1, 1], c: [1, 1, 1], h: [1, 1, 1], cell: 1 };
  // the pictures around him: the town (goes round) and the ferry. Empty until they are drawn
  const put = (i, c) => { gl.activeTexture(gl.TEXTURE1 + i); gl.bindTexture(gl.TEXTURE_2D, pics[i]); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true); if (c) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, c); else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(4)); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); if (c) gl.generateMipmap(gl.TEXTURE_2D); for (const [a, b] of [[gl.TEXTURE_MIN_FILTER, c ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, i ? gl.CLAMP_TO_EDGE : gl.REPEAT], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, a, b); gl.activeTexture(gl.TEXTURE0); }; put(0); put(1);
  const me = {
    /** his own colours: { coat, hat, beard: '#rrggbb', cell, light }. What is left out stays the grey that he always was */
    look(o) { const f = (h, k) => { if (!h) return [1, 1, 1]; const c = [1, 3, 5].map(i => (parseInt(h.slice(i, i + 2), 16) / 255) ** 1.7); return c.map(v => v / k); }; tint = { b: f(o.beard, .75), c: f(o.coat, .17), h: f(o.hat, .23), cell: o.cell || 1 }; cv.style.filter = o.light && o.light != 1 ? `brightness(${o.light})` : ''; },
    town(c, ferry) { put(0, c); put(1, ferry); },
    size() { const w = cv.clientWidth, h = cv.clientHeight, d = Math.min(3, devicePixelRatio || 1); cv.width = w * d; cv.height = h * d; let cell = Math.max(2.7, Math.sqrt(w * h / 42000)) * (tint.cell || 1); if (me.px) { cv.width = cv.height = me.px * 2; cell = w / me.px; } gw = Math.round(w / cell); gh = Math.round(h / cell); me.asp = w / h; gl.bindTexture(gl.TEXTURE_2D, tx); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gw * ss, gh * ss, 0, gl.RGBA, gl.UNSIGNED_BYTE, null); for (const [a, b] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, a, b); gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, tx, 0) },
    // a phone that cannot keep up gets one sample per dot instead of four
    pace(ms) { slow = ms > 55 ? slow + 1 : Math.max(0, slow - 1); if (slow > 20 && ss > 1) { ss = 1; slow = 0; me.size() } },
    // what he does when he does nothing: breathing, shifting his weight, looking about, blinking, a twitch of the brow; and a hand-held camera
    life(t, o = {}) {
      const S = Math.sin, n = (a, b) => .6 * S(t * a + b) + .4 * S(t * a * 2.37 + b * 3.1);
      const slot = (len, k) => { const i = Math.floor(t / len), f = t / len - i, r = Math.abs(S((i + 1) * 91.7 + k * 13.3) * 43758.5) % 1; return [r, f, i] };
      const hold = (len, k, sp) => { const i = Math.floor(t / len), f = Math.min(1, (t / len - i) * len * sp), e = f * f * (3 - 2 * f), r = j => Math.abs(S((j + 1) * 91.7 + k * 13.3) * 43758.5) % 1 * 2 - 1; return r(i - 1) + (r(i) - r(i - 1)) * e };
      const lookx = hold(3.7, 1, 2), looky = hold(5.3, 2, 2), [r, f] = slot(3.1, 5), b = Math.abs((f - r * .8) * 3.1), twice = r > .72 ? Math.abs((f - r * .8) * 3.1 - .32) : 9;
      const bl = q => Math.max(0, 1 - Math.max(0, q - .05) / .09), sh = o.wind || 0, st = o.storm || 0;
      return {
        yaw: lookx * .17 + n(.43, 1) * .035, pitch: looky * .05 + n(.6, 4) * .02 - st * .05,
        gaze: [hold(1.9, 7, 7) * .011, hold(2.7, 8, 7) * .005 - .002], blink: Math.max(bl(b), bl(twice), .12 + .1 * n(.31, 2)),
        brow: Math.max(0, hold(4.1, 9, 4)) * .9 + (o.talk || 0) * .5, smirk: Math.max(0, hold(6.3, 10, 1.5)), mumble: Math.max(0, S(t * 7) * hold(5.9, 11, 2) - .35) * .22,
        sway: [n(.52, 0) * .011 + st * n(1.4, 2) * .01, S(t * 1.1) * .004],
        cam: [(n(.71, 3) * .012 + n(1.9, 8) * .003) * (1 + sh * .6 + st * 2.2), (n(.63, 6) * .010 + n(2.3, 2) * .003) * (1 + sh * .6 + st * 2.2), n(.47, 9) * .006 * (1 + st * 2), n(.23, 5) * .012],
        gturn: hold(2.3, 12, 6) * .75, gtilt: hold(3.3, 13, 6) * .22, ruff: Math.max(0, hold(7.7, 14, 2)) ** 2
      }
    },
    draw(t, v) {
      gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.viewport(0, 0, gw * ss, gh * ss); gl.useProgram(A.p); gl.uniform2f(A.u.R, gw * ss, gh * ss); gl.uniform1f(A.u.T, t); gl.uniform3f(A.u.uB, ...tint.b); gl.uniform3f(A.u.uC, ...tint.c); gl.uniform3f(A.u.uH, ...tint.h); gl.uniform1f(A.u.view, Math.max(1.0, .66 / me.asp));
      for (const k of ['talk', 'storm', 'flash', 'blink', 'yaw', 'pitch', 'sun', 'dusk', 'moon', 'rain', 'snow', 'wind', 'cloud', 'fog', 'beam', 'brow', 'smirk', 'gturn', 'gtilt', 'ruff', 'hd', 'pan', 'suna', 'moona', 'ferry']) gl.uniform1f(A.u[k], v[k] || 0); gl.uniform1f(A.u.lampb, 243); gl.uniform1i(A.u.town, 1); gl.uniform1i(A.u.boat, 2);
      gl.uniform2f(A.u.gaze, ...(v.gaze || [0, 0])); gl.uniform2f(A.u.sway, ...(v.sway || [0, 0])); gl.uniform4f(A.u.cam, ...(v.cam || [0, 0, 0, 0]));
      gl.drawArrays(gl.TRIANGLES, 0, 3);
      gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, cv.width, cv.height); gl.useProgram(B.p); gl.uniform2f(B.u.G, gw, gh); gl.uniform2f(B.u.V, cv.width, cv.height); gl.uniform1f(B.u.sun, v.sun || 0); gl.drawArrays(gl.TRIANGLES, 0, 3)
    }
  };
  return me
};
})();
// Sky for a moment in time (sun height at 52.5 N, moon phase) and a kind of weather. Values glide, so changes are gradual.
window.HarmenSky = () => {
  const W = { clear: { cloud: .15, wind: .15 }, cloudy: { cloud: .85, wind: .3 }, rain: { cloud: 1, rain: .9, wind: .55 }, storm: { cloud: 1, rain: 1, wind: 1, storm: .75 }, snow: { cloud: .85, snow: 1, wind: .2 }, fog: { cloud: .7, fog: .85, wind: .05 } };
  const cur = { sun: null, dusk: 0, moon: .5, cloud: .15, rain: 0, snow: 0, wind: .15, storm: 0, fog: 0, beam: 1 }, sm = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x) };
  // when: 'now' or 'day', 'dusk', 'night'. weather: a name out of W, or its own numbers. up: how high the sun stands, in degrees, if the app knows it
  return (when, weather, dt, up) => {
    const d = new Date(), doy = (d - new Date(d.getFullYear(), 0, 0)) / 864e5, rad = Math.PI / 180, hr = d.getUTCHours() + d.getUTCMinutes() / 60 + .35;
    const dec = -23.44 * rad * Math.cos(2 * Math.PI * (doy + 10) / 365), el = Math.asin(Math.sin(52.5 * rad) * Math.sin(dec) + Math.cos(52.5 * rad) * Math.cos(dec) * Math.cos((hr - 12) * 15 * rad)) / rad;
    const e = when == 'day' ? 30 : when == 'dusk' ? -1 : when == 'night' ? -30 : up ?? el, w = typeof weather == 'object' ? weather : W[weather] || W.clear, age = ((d / 864e5 - 10962.76) / 29.53059) % 1;
    const to = { sun: sm(-7, 9, e) * (1 - .3 * (w.storm || 0)), dusk: sm(-11, -2, e) * (1 - sm(1, 11, e)), moon: (1 - Math.cos(age * 2 * Math.PI)) / 2, cloud: w.cloud || 0, rain: w.rain || 0, snow: w.snow || 0, wind: w.wind || 0, storm: w.storm || 0, fog: w.fog || 0, beam: Math.max(1 - sm(-2, 8, e), .8 * (w.fog || 0), .5 * (w.storm || 0)) };
    // where the sun and the moon stand on the compass
    const ha = (hr - 12) * 15 * rad, saz = Math.atan2(-Math.sin(ha) * Math.cos(dec), Math.sin(dec) * Math.cos(52.96 * rad) - Math.cos(ha) * Math.cos(dec) * Math.sin(52.96 * rad)) / rad; cur.suna = (saz + 360) % 360; cur.moona = (hr * 15 - age * 360 + 720) % 360;
    const k = cur.sun === null ? 1 : 1 - Math.exp(-dt * 1.4); for (const q in to) cur[q] = (cur[q] || 0) + (to[q] - (cur[q] || 0)) * k; return cur
  }
};
