/* story.h - what these two stories have of their own. Birds: a body, two wings that beat, and a path (beak to +z); flying one yourself;
 * the train, its smoke and the light over the line; water, reeds, wind; the gold, the red stone and the tears. As in the browser. */
#define NBIRD 14
typedef struct{int on;char n[6];float x,y,z,yaw,pitch,roll,s,ph,fold,fT,yT,glide,rt;int hv,hp,ho,ext;float v[3],a[3],b[3],t,d,h,end,ox,oy,oz,r,w,oh,oa;}Bird;static Bird BD_[NBIRD];
static struct{float x,z,t;}RIP[6];static int nrip;static struct{int on;float a[3],b[3],t,d;}DRP[6];
static void birds_clear(void){memset(BD_,0,sizeof BD_);memset(RIP,0,sizeof RIP);memset(DRP,0,sizeof DRP);for(int i=0;i<6;i++)RIP[i].t=99;}
static Bird*bfa(const char*n){for(int i=0;i<NBIRD;i++)if(BD_[i].on&&!strcmp(BD_[i].n,n))return &BD_[i];return 0;}
static Bird*bd(const char*n){Bird*b=bfa(n);if(b)return b;for(int i=0;i<NBIRD&&!b;i++)if(!BD_[i].on)b=&BD_[i];if(!b)b=&BD_[NBIRD-1];memset(b,0,sizeof*b);b->on=1;snprintf(b->n,6,"%s",n);b->s=.34f;b->ph=rnd()*6;b->yT=NOV;return b;}
static int bird_at(const char*n,float*p,float*yaw){Bird*b=bfa(n);if(!b)return 0;p[0]=b->x;p[1]=b->y;p[2]=b->z;*yaw=b->yaw;return 1;}
static void ripple(float x,float z){int i=nrip++%6;RIP[i].x=x;RIP[i].z=z;RIP[i].t=0;}
static int story_cmd(const char*c,int n,char**a,int in){
 if(IS("bird")){Bird*b=bd(A(0));b->x=N(1);b->y=N(2);b->z=N(3);b->yaw=N(4);b->hp=b->ho=b->hv=0;b->fT=b->fold=0;b->yT=NOV;if(HAS(5))b->s=N(5);}
 else if(IS("bgo")){Bird*b=bd(A(0));b->ho=0;b->fT=0;float e[3]={N(1),N(2),N(3)};if(in){b->x=e[0];b->y=e[1];b->z=e[2];b->hp=0;if(HAS(5)){b->yaw=N(5);b->fT=b->fold=1;}}else{b->hp=1;b->a[0]=b->x;b->a[1]=b->y;b->a[2]=b->z;memcpy(b->b,e,12);b->t=0;b->d=HAS(4)&&N(4)?N(4):2;b->h=HAS(6)&&N(6)?N(6):.4f;b->end=HAS(5)?N(5):NOV;}}
 else if(IS("borb")){Bird*b=bd(A(0));b->hp=0;b->fT=0;b->ho=1;b->ox=N(1);b->oy=N(2);b->oz=N(3);b->r=N(4);b->w=N(5);b->oh=HAS(6)&&N(6)?N(6):.1f;b->oa=at2(b->x-b->ox,b->z-b->oz);}
 else if(IS("bfold")){Bird*b=bd(A(0));b->fT=N(1);if(in)b->fold=b->fT;}else if(IS("brm")){for(int i=0;i<n;i++){Bird*b=bfa(a[i]);if(b)b->on=0;}}
 else if(IS("byaw")){Bird*b=bd(A(0));b->yT=N(1);if(in)b->yaw=N(1);}else if(IS("btuck")||IS("blook")||IS("still")||IS("dream")){}
 else if(IS("flock")){int k=N(0);for(int i=0;i<k&&i<12;i++){char q[6];snprintf(q,6,"f%d",i);float u=i*2.4f,r=.5f+.55f*sqrtf(i);Bird*b=bd(q);b->x=N(1)+r*sn(u);b->y=N(2)+.4f*sn(i*1.9f);b->z=N(3)+r*cs(u);b->hv=1;for(int j=0;j<3;j++)b->v[j]=N(4+j);b->yaw=at2(b->v[0],b->v[2]);b->s=.32f;b->fT=0;b->hp=b->ho=0;}}
 else if(IS("flockin")){int k=N(0);for(int i=0;i<k&&i<12;i++){char q[6];snprintf(q,6,"f%d",i);Bird*b=bd(q);b->hv=0;b->ho=1;b->ox=N(1);b->oy=N(2)+.35f*sn(i*1.7f);b->oz=N(3);b->r=N(4)*(.6f+.12f*i);b->w=(i%2?-1:1)*(.8f+.1f*(i%4));b->oh=.25f;b->oa=i*2.4f;b->s=.32f;}}
 else if(IS("wind"))B.windT=N(0);else if(IS("drop")){if(!in){for(int i=0;i<6;i++)if(!DRP[i].on){DRP[i].on=1;for(int j=0;j<3;j++){DRP[i].a[j]=N(j);DRP[i].b[j]=N(3+j);}DRP[i].t=0;DRP[i].d=HAS(6)?N(6):1.1f;break;}}}
 else if(IS("tears"))B.tears=N(0);else if(IS("danger"))B.danger=N(0);else if(IS("sunpos")){B.sunon=1;for(int i=0;i<4;i++)B.sunp[i]=N(i);B.sun0=B.sunp[3];}else if(IS("steam"))B.steam=N(0);else if(IS("ghost"))B.ghost=N(0);else if(IS("drip"))B.drip=N(0);
 else if(IS("gild"))actor(A(0))->gold=N(1);else if(IS("moth"))B.moth=N(0);else if(IS("leaves"))B.leaves=N(0);else if(IS("rip"))ripple(N(0),N(1));else return 0;return 1;}
static void bird_step(float dt){if(dt<1e-5f)return;for(int i=0;i<NBIRD;i++){Bird*b=&BD_[i];if(!b->on)continue;float ox=b->x,oy=b->y,oz=b->z;b->fold+=cl(b->fT-b->fold,-dt*2.2f,dt*2.2f);
  if(b->hv){b->x+=b->v[0]*dt;b->y+=b->v[1]*dt+.12f*sn(T*3+b->ph)*dt;b->z+=b->v[2]*dt;}
  if(b->hp){b->t=mn(1,b->t+dt/b->d);float k=ease(b->t);b->x=mix(b->a[0],b->b[0],k);b->y=mix(b->a[1],b->b[1],k)+b->h*sn(k*PI);b->z=mix(b->a[2],b->b[2],k);if(b->t>=1){b->hp=0;if(b->end>NOV){b->yT=b->end;b->fT=1;}}}
  if(b->ho){b->oa+=b->w*dt;if(b->oa>TAU)b->oa-=TAU;if(b->oa<-TAU)b->oa+=TAU;float k=mn(1,dt*4);b->x+=(b->ox+b->r*sn(b->oa)-b->x)*k;b->z+=(b->oz+b->r*cs(b->oa)-b->z)*k;b->y+=(b->oy+b->oh*sn(b->oa*2+b->ph)-b->y)*k;if(isst("river")&&b->y<.14f&&(b->rt-=dt)<0){b->rt=.5f;ripple(b->x,b->z);}}
  if(!b->ext){float vx=(b->x-ox)/dt,vy=(b->y-oy)/dt,vz=(b->z-oz)/dt,s=hyp(vx,vz);if(s>.12f){float d=wn(at2(vx,vz)-b->yaw);b->yaw+=d*mn(1,dt*7);b->roll+=(cl(-d*2.2f,-1,1)-b->roll)*mn(1,dt*4);b->pitch+=(cl(at2(vy,s),-.9f,.9f)-b->pitch)*mn(1,dt*5);if(!b->hp)b->yT=NOV;}else{b->roll*=1-mn(1,dt*5);b->pitch*=1-mn(1,dt*5);if(b->yT>NOV)b->yaw+=wn(b->yT-b->yaw)*mn(1,dt*3.5f);}b->glide=cl((vy<-.5f?.8f:0)+(b->ho?.35f:0),0,1);}
  b->ph+=dt*(b->fold>.5f?1:mix(19,7,b->glide));if(b->ph>600)b->ph-=600;}
 for(int i=0;i<6;i++){RIP[i].t+=dt;if(DRP[i].on){DRP[i].t+=dt/DRP[i].d;if(DRP[i].t>=1){DRP[i].on=0;if(!FAST)sfx("s_drop",.7f,1);char q[80];snprintf(q,80,"sp %.2f %.2f %.2f 14 .55 glass",DRP[i].b[0],DRP[i].b[1],DRP[i].b[2]);cmd(q);}}}}
/* a thing with any stand: three columns and a place; fl: mirrored */
static float tint3=1;static void thing3(const char*m,const float*X,float x,float y,float z,float s,int fl){int f=fig_id(m);if(f<0)return;float mo[12];memcpy(mo,X,36);mo[9]=x;mo[10]=y;mo[11]=z;cube_at(pl,x,z,1);Fc q=FC0;q.tint=tint3;flipw=fl;fig_draw(&FG[f],0,mo,s,pl->h->hy,&q);flipw=0;}
static void bird_draw(Bird*b){float dx=b->x-cam.x,dy=b->y-cam.y,dz=b->z-cam.z,d2=dx*dx+dy*dy+dz*dz;if(d2<.0144f)return;float Y[9],Q[9],R[9],X[9];ry_(b->yaw,Y);rx_(b->pitch-b->fold*.42f,Q);rz_(b->roll,R);mm_(Q,R,Q);mm_(Y,Q,X);float y=b->y+.253f*b->s*b->fold;
 tint3=b->ext?1.7f:1;thing3("swb",X,b->x,y,b->z,b->s,0);float w=sn(b->ph)*(1-b->glide*.7f)*.85f+.12f;for(int q=-1;q<=1;q+=2){float M[9];if(b->fold>.6f){memcpy(M,X,36);for(int i=0;i<3;i++)M[i]*=q;thing3("swf",M,b->x,y,b->z,b->s,q<0);}else{rz_(q*w,R);mm_(X,R,M);for(int i=0;i<3;i++)M[i]*=q;thing3("swl",M,b->x,y,b->z,b->s,q<0);}}tint3=1;}
/* the red stone in the hilt */
static void ruby(const Actor*P,float*o){float c=cs(P->yaw),s=sn(P->yaw),x=-.93f,z=.98f;o[0]=P->x+x*c+z*s;o[1]=P->yy+2.03f;o[2]=P->z-x*s+z*c;}
static void things_draw(int m){for(int i=0;i<NBIRD;i++)if(BD_[i].on)bird_draw(&BD_[i]);
#ifdef PRI
 if(isst("river")){float W=B.wnd,g=sn(T*1.3f)+.5f*sn(T*2.9f+1);for(int i=0;i<34;i++){int nr=i<22;if(m&&i%3)continue;float x=nr?-11+1.05f*i+.5f*hsh(i,0):-9+1.6f*(i-22),z=nr?5+1.9f*hsh(i,3)-(i%5==0?1.2f:0):-6.4f-1.3f*hsh(i,4),a=W*(.10f*sn(T*1.5f+x*.8f)+.07f)*1.3f,R[9],Y[9];rz_(-a,R);ry_(i*1.7f,Y);mm_(R,Y,R);thing3(i%2?"reeds":"reeds2",R,x,-.02f,z,.8f+.5f*hsh(i,6),0);}
  float b=pv("bow")*.95f,no=pv("no")*sn(T*5.5f)*.30f,a=W*(.13f*sn(T*1.4f)+.10f),R[9],Y[9],Q[9];rx_(-b+.04f*W*g,Q);rz_(-a,R);mm_(Q,R,Q);ry_(no,Y);mm_(Y,Q,Q);thing3("lady",Q,0,-.04f,2.2f,1,0);
  if(B.moth){float k=T*1.7f,x=3.2f*sn(k*.6f)+.3f*sn(k*4),y=1.5f+.35f*sn(k*1.9f),z=1.2f+2.2f*cs(k*.5f),f=cs(sn(T*26)*.7f);ry_(k,Y);for(int i=0;i<3;i++)Y[i]*=f;thing3("moth",Y,x,y,z,.42f,0);}}
 {Actor*P=fa("prince");if(P&&P->k&&!m){float h[3],Y[9];ruby(P,h);ry_(P->yaw,Y);thing3("sword",Y,h[0],h[1]-1.075f*1.86f,h[2],1.86f,0);}}
#endif
 (void)m;}
static void story_dots(void){
 for(int i=0;i<6;i++)if(DRP[i].on){float t=DRP[i].t,q=t*t,x=mix(DRP[i].a[0],DRP[i].b[0],t),z=mix(DRP[i].a[2],DRP[i].b[2],t),y=mix(DRP[i].a[1],DRP[i].b[1],q);for(int k=0;k<4;k++)dot(x,y+k*.022f*(1+t),z,.034f-.007f*k,.05f,.03f,1.5f);}
 for(int i=0;i<6;i++)if(RIP[i].t<2.6f){float r=.05f+RIP[i].t*1.15f,k=1-RIP[i].t/2.6f;int n=r*60;if(n>90)n=90;for(int j=0;j<n;j++){float a=j*TAU/n;dot(RIP[i].x+r*sn(a),.012f,RIP[i].z+r*cs(a),.018f,0,.01f,.30f*k*mx(GC[0],.2f));}}
#ifdef SIG
 if(!isst("cut"))return;float cold=GC[2];if(B.sunon)B.sunp[3]=B.sun0*(1-.62f*pv("shade"));
 {float k=B.danger*GW[1];dot(2.75f,3.57f,-17.05f,.10f,1.5f*k,.1f,1.2f*k);dot(2.75f,3.57f,-17.03f,.052f,.9f*k,.1f,1.2f*k);}
 for(int i=0;i<70;i++){float u=hsh(i,3),v=hsh(i,50),q=T*(.35f+.3f*u)+v*7;q-=(int)q;int s=i%2?1:-1;float z=-19+28*hsh(i,90),x=s*(3.6f-.35f*u),h=5.5f*u+1.2f;if(hyp(x-cam.x,z-cam.z)>11||(z>-7&&s>0))continue;dot(x,h*(1-q*q),z,.007f,0,.02f,.55f*cold+.1f);}
 if(im>.3f&&B.ghost>0){float q=.5f+.5f*sn(T*.7f);for(int i=0;i<90;i++){float v=hsh(i,0),w=hsh(i,9),y=v*1.75f,r=(y>1.45f?.10f:.2f-.03f*y)*(w-.5f)*2;dot(2.05f+r+.01f*sn(T*3+i),y,-16.6f+.06f*sn(i),.045f,0,0,.10f*im*B.ghost*q);}}
#else
 float cold=mx(GC[0],mx(GC[1],GC[2]));Actor*P=fa("prince");if(P&&P->k){for(int s=-1;s<=1;s+=2){float l[3]={s*.031f,1.613f,.080f},t[3],v[3];at_(&P->head,l,t);a_w(P,t,v);dot(v[0],v[1],v[2],.011f,.05f,.03f,.8f);}
  float h[3];ruby(P,h);dot(h[0],h[1],h[2],.062f,1.5f+.4f*sn(T*2),.05f,.1f);dot(h[0]+.02f,h[1]+.02f,h[2]+.03f,.018f,1,.05f,1.2f);
  if(B.tears>0)for(int s=-1;s<=1;s+=2)for(int i=0;i<7;i++){float q=T*.16f+i/7.f+(s>0?.07f:0);q-=(int)q;float l[3]={s*(.033f+.012f*mn(1,q*2.4f)),1.600f-.085f*q,.083f-.030f*mx(0,q-.35f)},t[3],v[3];at_(&P->head,l,t);a_w(P,t,v);dot(v[0],v[1],v[2],.0085f*(1+.5f*sn(q*3.1f)),0,.03f,1.2f*B.tears*mn(1,q*8)*mn(1,(1-q)*6));}
  if(im>.3f)for(int i=0;i<60;i++){float u=hsh(i,0)+T*.05f*(.5f+hsh(i,5)),a=i*2.4f+T*.3f,r=.6f+.8f*hsh(i,9);u-=(int)u;dot(P->x+r*sn(a),P->yy+3.9f*u,P->z+r*cs(a),.014f,.9f*im*(1-u)*mn(1,u*5),.05f,.05f);}}
 if(isst("sans"))for(int i=0;i<120;i++){float u=T*.75f+hsh(i,0),a=i*2.4f;u-=(int)u;float r=.75f*u*(.5f+.5f*hsh(i,3));dot(3.8f+r*sn(a),1.7f+1.5f*u-2*u*u,1.5f+r*cs(a),.017f,0,.02f,.8f*cold);}
 if(isst("river"))for(int i=0;i<70;i++){float x=hsh(i,0)*24+T*.12f*(.5f+hsh(i,2)),y=.25f+1.8f*hsh(i,7)+.15f*sn(T*.8f+i);x=x-24*(int)(x/24)-12;dot(x,y,-6+15*hsh(i,13),.010f,.30f*GW[1]*(.6f+.4f*sn(T*2+i)),.05f,.16f*GC[0]);}
 if(B.leaves)for(int i=0;i<50;i++){float u=hsh(i,0)+T*.07f*(.6f+hsh(i,4)),v=hsh(i,8)+T*.05f;u-=(int)u;v-=(int)v;dot(-9+18*v,3.6f*(1-u),-4+11*hsh(i,15),.028f,.35f*GW[1]+.05f,.05f,.25f*GC[0]);}
#endif
}
static void story_air(void){
#ifdef SIG
 float k=pv("train"),cold=GC[2],warm=GW[0],W=GW[1];if(k>-.6f&&k<1.5f)for(int i=0;i<26;i++){float a=i/26.f+T*.31f;a-=(int)a;float z=3.5f+60*k-a*30;if(z<-20)continue;float w=.3f+a*2.2f,f=mn(1,a*9)*(1-a);halo(bend(z)+w*(hsh(i,0)-.5f)*1.3f,3.9f+a*6*(.55f+.6f*hsh(i,20)),z+w*(hsh(i,40)-.5f),.7f+2.4f*a,.24f*f*W+(a>.55f?.45f*f*warm:0),.95f*f*(cold+.25f),0,0,0);}
 if(B.steam>0)for(int i=0;i<18;i++){float a=i/18.f+T*.045f;a-=(int)a;float f=(1-a)*mn(1,a*4)*B.steam;halo(-2+12*hsh(i,0)+a*2.5f,6+a*7,-19+27*hsh(i,30),1.9f+3.4f*a,.13f*f*warm,.14f*f*cold,0,0,0);}
#else
 Actor*P=fa("prince");if(!P||!P->k)return;float n=cl(mx(GC[1],GW[2])*.6f,0,1)*(1+im);if(n>0)halo(P->x,P->yy+2.4f,P->z-.4f,4.2f,.16f*n,0,0,0,0);float r[3];ruby(P,r);halo(r[0],r[1],r[2],.42f,.35f,0,0,0,0);
#endif
}
/* ---- you fly: the arrows steer, A beats the wings; let go, and the wings find the way by themselves */
static struct{float x,y,z,yaw,pitch,v,turn,c[3],d,t2;int cs;}FL;
static const float SOLID[][6]={{-1.7f,-99,-1.7f,1.7f,.05f,1.7f},{-8.4f,-99,-32,8.4f,7.9f,-12.2f},{-14.5f,-99,-24,14.5f,-5.6f,-13},{-26,-99,-20,-12.6f,-5.2f,22},{12.6f,-99,-20,26,-5.2f,22},{-22,-99,13.2f,22,-5.0f,24}};
static void fly_start(void){Bird*b=bd("sw");char**a=B.w.a;int n=B.w.n;b->hp=b->ho=0;b->fT=b->fold=0;b->ext=1;memset(&FL,0,sizeof FL);FL.x=b->x;FL.y=b->y;FL.z=b->z;FL.v=6;FL.d=99;FL.yaw=b->yaw=at2(N(1)-b->x,N(3)-b->z)+.5f;}
static void fly_step(float dt,int act){Bird*b=bd("sw");char**a=B.w.a;int n=B.w.n;float sx=key.right-key.left+key.r-key.l,sy=key.up-key.down,dx=N(1)-FL.x,dy=N(2)-FL.y,dz=N(3)-FL.z,H=hyp(dx,dz),rad=N(4);act=sx||sy;if(sx>1)sx=1;if(sx<-1)sx=-1;FL.t2=act?0:FL.t2+dt;FL.d=sqrtf(H*H+dy*dy);
 int near_=FL.d<7;float help=B.w.autoo||near_?1:FL.t2>4?.75f:FL.t2>1.5f?.25f:0,Y=at2(dx,dz),e=wn(Y-FL.yaw),turn=-sx*1.9f+cl(e*1.6f,-1.5f,1.5f)*help*(near_&&act?.6f:1);FL.turn+=(turn-FL.turn)*mn(1,dt*5);FL.yaw+=FL.turn*dt;
 float pt=sy*.75f+cl(at2(dy+(H>9?1.5f:0),H),-.8f,.8f)*help*(sy?.35f:1);FL.pitch+=(pt-FL.pitch)*mn(1,dt*3);if(hit.a){FL.v=mn(11,FL.v+3.2f);b->ph=0;if(!FAST)sfx("s_flap",.5f,1);B.w.pop=1;}FL.v+=((near_?mix(2.4f,5,cl(FL.d/7,0,1)):5.6f)-FL.v)*mn(1,dt*.9f);
 float c=cs(FL.pitch),x=FL.x+sn(FL.yaw)*c*FL.v*dt,y=FL.y+sn(FL.pitch)*FL.v*dt,z=FL.z+cs(FL.yaw)*c*FL.v*dt;y=cl(y,-14.6f,15);float R=hyp(x,z);if(R>58){x*=58/R;z*=58/R;FL.yaw+=wn(Y-FL.yaw)*mn(1,dt*2);}
 for(int i=0;i<6;i++){const float*q=SOLID[i];if(x>q[0]-.4f&&x<q[3]+.4f&&z>q[2]-.4f&&z<q[5]+.4f&&y<q[4]+.4f&&y>q[1]){float o[5]={x-q[0]+.4f,q[3]+.4f-x,z-q[2]+.4f,q[5]+.4f-z,q[4]+.4f-y};int j=0;for(int k=1;k<5;k++)if(o[k]<o[j])j=k;if(j==0)x=q[0]-.4f;else if(j==1)x=q[3]+.4f;else if(j==2)z=q[2]-.4f;else if(j==3)z=q[5]+.4f;else y=q[4]+.4f;FL.pitch=mx(FL.pitch,.35f);}}
 if(R>24&&y<-4.2f){y+=dt*4;FL.pitch=mx(FL.pitch,.2f);}FL.x=b->x=x;FL.y=b->y=y;FL.z=b->z=z;b->yaw=FL.yaw;b->pitch=FL.pitch;b->roll+=(cl(FL.turn*.75f,-1.05f,1.05f)-b->roll)*mn(1,dt*5);b->glide=sy<-.2f?.8f:.15f;
 float g[3]={x-sn(FL.yaw)*c*1.7f,y+.42f-sn(FL.pitch)*1.36f,z-cs(FL.yaw)*c*1.7f};if(!FL.cs){FL.cs=1;FL.c[0]=x-sn(FL.yaw)*2;FL.c[1]=y+.6f;FL.c[2]=z-cs(FL.yaw)*2;}for(int i=0;i<3;i++)FL.c[i]+=(g[i]-FL.c[i])*mn(1,dt*6);cam.x=FL.c[0];cam.y=FL.c[1];cam.z=FL.c[2];
 float lx=x+sn(FL.yaw)*1.6f-cam.x,ly=y+.10f+sn(FL.pitch)*1.2f-cam.y,lz=z+cs(FL.yaw)*1.6f-cam.z;cam.yaw=at2(lx,lz);cam.pitch=at2(ly,hyp(lx,lz));ZOOM=.92f-.05f*cl((FL.v-6)/5,0,1);B.w.v=cl(1-FL.d/45,0,1);if(FL.d<rad){b->ext=0;done();}}
