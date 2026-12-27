/* book.h - the director: chapters that run on the spoken words. The same script as the browser game. */
#include "poses.h"
#include "chalk.h"
#define NPOSE (int)(sizeof POSES/sizeof POSES[0])
#define NWHO (int)(sizeof WHO/sizeof WHO[0])
#define NOV -999.f
#define FOCK .9f
typedef struct{float t,nd;int n;char**a;}Ev;typedef struct{float a,b;char*s;int sp;}Wd;typedef struct{float a,b;int i0,i1;}Sub;
typedef struct{char f[12];float d;Wd*w;int nw;Ev*e;int ne;Sub*sb;int ns;}Seg;
static struct{char*txt;char*name;Seg s[10];int ns,ask;char place[6][12];int np;}CP;static char spk_[16][14];static int nspk;
static char*chname[23];
typedef struct{float v,dv,to,hh,a;}Dummy;
typedef struct{int on;char n[12];int fig,who;float x,y,z,yaw,yy;int yset,yyset;Pose cur,tgt,from;const char*pn;float pt,ps,ty,sc,ph,look[3],lk[2],talk,tint,gl,ey,shut,spin,px,pz,sp,end,wk,w1,hh;int path,lookk;char lookn[12],endp[10],hold[2][10],fade[10];float fadev;int me;/* this moment */M34 B[11];M34 hand[2],head;float X[3],Zz[3];int k;}Actor;
static Actor AT[28];typedef struct{int on;char id[8],m[10];float x,y,z,yaw,s,t,v[3],w;int fly;}Obj;static Obj OB[20];
typedef struct{char k[10];float v,a,b,t,d;int run;}Par;static Par PM[40];
typedef struct{float x,y,z,vx,vy,vz,t,d;int k;}Spark;static Spark SPK[220];
static struct{int on,ch,seg,ei,inst,ask,done,title_on;float t,title,idle;float Lg[3][2],La[3][2],Lb[3][2],Lt[3],Ld[3];int Lr[3];float sky[5],fog,win[2],pane[2],em,dark,darkT,darkS;
 int cam;/*1 path 2 portrait 3 follow*/char camn[12];float ca[12],cz0,cz1,ct,cd,cr,cg,ch_,cyw,cH[3];int cHs;float coff[3];int hasfree;float fr[3],eye;int fmT;float fm;float need;float fx,fz,fy_,fyaw[2],fst,fbob,fv[2];int fset;int fturn;float fturny;char pn[12],fpn[12];
 char mus[14];float musg;float img;int sc;float imo;char keep[80];int keepon;float keepv,keepover;int lens_;float lens;int lkset;float bpm;
 char Lk[10];int Lkg;float Lk0,Lk1;int specs,eyesOn,eyeb,rr,dance,waltz,tug,hollow,snow,climb;float eb,cyc;int cyset;char carry[2][12];int carryon;float fire[5];int fireon;float smoke[6];int smokeon;
 char drn[10];int drid;float drt,drd;int dron,drk;int curt;float pulse;
 struct{int on;char k[8];char*l;char**a;int n;float t,v,idle,cx,cy,ink,ph,s;int cnt,autoo,pen,ready;float pop;}w;}B;
static float T,im,shake_,flash_,ZOOM=1,breath_;static Place PL[6];static Place*pl;static int took=1;static float FAST=0;static int lang=0,opt_sub=1;
static struct{float up,down,left,right,l,r,a,b,x,y;}key;static struct{int a,b,x,y,l,r,up,down,left,right,start,menu,any;}hit;
static float mine[700][2];static u8 minen[700];static int nmine; /* the drawing the player made: points, and where a new line begins */
static int reach_=0;
/* ---- the small dictionary */
static Par*par(const char*k,int mk){for(int i=0;i<40;i++)if(PM[i].k[0]&&!strcmp(PM[i].k,k))return &PM[i];if(!mk)return 0;for(int i=0;i<40;i++)if(!PM[i].k[0]){memset(&PM[i],0,sizeof(Par));snprintf(PM[i].k,10,"%s",k);return &PM[i];}return &PM[39];}
static float pv(const char*k){Par*p=par(k,0);return p?p->v:0;}static void pset(const char*k,float v){Par*p=par(k,1);p->v=v;p->run=0;}
/* ---- pictures in the picture */
static u8*picd;static int npicd;static void pics_load(void){picd=slurp("data/pics.bin",0);npicd=*(u32*)picd;}
static const u8*pic_src(const char*n){for(int i=0;i<npicd;i++){u8*p=picd+4+i*(12+49152);if(!strncmp((char*)p,n,12))return p+12;}return 0;}
static void brush(u8*p,float x0,float y0,float x1,float y1,float r,int cr,int cg,float al){float dx=x1-x0,dy=y1-y0,L=dx*dx+dy*dy;int a=mx(0,mn(x0,x1)-r-1),b=mn(127,mx(x0,x1)+r+1),c=mx(0,mn(y0,y1)-r-1),d=mn(127,mx(y0,y1)+r+1);for(int y=c;y<=d;y++)for(int x=a;x<=b;x++){float px=x+.5f-x0,py=y+.5f-y0,t=L>1e-6f?cl((px*dx+py*dy)/L,0,1):0;px-=dx*t;py-=dy*t;float q=r+.5f-sqrtf(px*px+py*py);if(q<=0)continue;q=mn(q,1)*al;u8*o=p+(y*128+x)*3;o[0]+=(cr-o[0])*q;o[1]+=(cg-o[1])*q;}}
static void chalk(u8*p,const short**S,int n,float pr){memcpy(p,pic_src("slate"),49152);int tot=0;for(int i=0;i<n;i++)for(const short*c=S[i];*c!=-2;){int k=0;while(*c>=0){c+=2;k++;}c++;tot+=k>1?k-1:1;}float q=pr*tot;for(int i=0;i<n;i++)for(const short*c=S[i];*c!=-2&&q>0;){const short*l=c;int k=0;while(*c>=0){c+=2;k++;}c++;int m=k>1?k-1:1;float u=mn(q,m);q-=m;for(int r=0;r<3;r++){float ox=0,oy=0;for(int j=0;j<=(int)(u+.999f);j++){int a=j?j-1:0,b=j<k?j:k-1;float f=j?mn(1,u-j+1):0,x=l[a*2]+(l[b*2]-l[a*2])*f,y=l[a*2+1]+(l[b*2+1]-l[a*2+1])*f;x=x*1.28f+sn(j*3+r*4)*.8f*r;y=y*1.705f+cs(j*5+r*2)*.8f*r;if(j)brush(p,ox,oy,x,y,r?1.35f-r*.4f:.8f,r?190:240,r?150:205,r?.55f:.95f);ox=x;oy=y;}}}}
static void pic_strokes(u8*p){if(!nmine){const short*s[1]={CK_sand};chalk(p,s,1,1);return;}memcpy(p,pic_src("slate"),49152);for(int i=0;i<nmine;i++){int f=minen[i]||!i;brush(p,mine[f?i:i-1][0]*128,mine[f?i:i-1][1]*128,mine[i][0]*128,mine[i][1]*128,1.3f,240,205,.95f);}}
static void pic(int id,const char*n,float p){if(id<1||id>12)return;u8*o=pics[id-1];
 #define CK(...) {const short*s[]={__VA_ARGS__};chalk(o,s,sizeof s/sizeof*s,q);return;}
 float q=p;if(!strcmp(n,"sand"))CK(CK_child,CK_sand);if(!strcmp(n,"dust")){q=.75f+.25f*p;CK(CK_child,CK_sand,CK_dust);}if(!strcmp(n,"sack"))CK(CK_sack);if(!strcmp(n,"moon"))CK(CK_moon,CK_nest,CK_owl);if(!strcmp(n,"owl")){q=.6f+.4f*p;CK(CK_moon,CK_nest,CK_owl,CK_sack);}
 if(!strcmp(n,"mine")){pic_strokes(o);return;}
 if(!strcmp(n,"clock")){for(int i=0;i<16384;i++){o[i*3]=184;o[i*3+1]=o[i*3+2]=0;}for(int i=0;i<12;i++){float a=i*PI/6;brush(o,64+54*sn(a),64-54*cs(a),64+45*sn(a),64-45*cs(a),1.5f,32,0,1);}float t=8.75f+p*.25f,a=t/12*TAU,b=(t-(int)t)*TAU;if(p>=1)b=0;brush(o,64-6*sn(a),64+6*cs(a),64+29*sn(a),64-29*cs(a),2.7f,32,0,1);brush(o,64-6*sn(b),64+6*cs(b),64+44*sn(b),64-44*cs(b),1.7f,32,0,1);return;}
 if(!strcmp(n,"canvas")){const u8*s=pic_src("canvas");static u8 m[16384*3];memset(m,0,sizeof m);float ox=0,oy=0;for(int i=0;i<=(int)(60*p);i++){float u=i/60.f,x=64+56*sn(u*40),y=10+108*u;if(i)brush(m,ox,oy,x,y,12.5f,255,0,1);ox=x;oy=y;}for(int i=0;i<16384;i++){int a=p<=0?0:m[i*3];for(int k=0;k<3;k++)o[i*3+k]=((k?0:152)*(255-a)+s[i*3+k]*a)/255;}return;}
 if(!strcmp(n,"poem")){memset(o,0,49152);for(int i=0;i<16384;i++)o[i*3]=8;for(int i=0;i<(int)(70*p);i++){float a=i*.42f+T*2,r=15+i*.6f,x=64+r*cs(a)*.9f,y=64+r*sn(a)*.9f,R=2.5f+1.5f*sn(i);float al=.9f-i*.01f,bl=.5f*(1-i/70.f);for(int Y=mx(0,y-R);Y<=mn(127,y+R);Y++)for(int X=mx(0,x-R);X<=mn(127,x+R);X++)if((X-x)*(X-x)+(Y-y)*(Y-y)<R*R){u8*z=o+(Y*128+X)*3;z[0]+=(255-z[0])*al;z[1]+=(120+i-z[1])*al;z[2]=z[2]*(1-al)+255*bl;}}return;}
 const u8*s=pic_src(n);if(s)memcpy(o,s,49152);}
/* ---- bones */
static void rx_(float a,float*m){float c=cs(a),s=sn(a);float q[9]={1,0,0,0,c,-s,0,s,c};memcpy(m,q,36);}static void ry_(float a,float*m){float c=cs(a),s=sn(a);float q[9]={c,0,-s,0,1,0,s,0,c};memcpy(m,q,36);}static void rz_(float a,float*m){float c=cs(a),s=sn(a);float q[9]={c,s,0,-s,c,0,0,0,1};memcpy(m,q,36);}
static void mv_(const float*M,const float*v,float*o){float a=v[0],b=v[1],c=v[2];for(int i=0;i<3;i++)o[i]=M[i]*a+M[3+i]*b+M[6+i]*c;}
static void mm_(const float*A,const float*C,float*o){float t[9];for(int i=0;i<3;i++)mv_(A,C+i*3,t+i*3);memcpy(o,t,36);}
static void joint(M34*o,const float*R,const float*c,const float*w){float n[3]={-c[0],-c[1],-c[2]},t[3];mv_(R,n,t);memcpy(o->m,R,36);for(int i=0;i<3;i++)o->m[9+i]=w[i]+t[i];}
static void at_(const M34*b,const float*v,float*o){float t[3];mv_(b->m,v,t);for(int i=0;i<3;i++)o[i]=b->m[9+i]+t[i];}
static void bones(const Pose*p,M34*B,M34*hand,M34*head){const float HIP[3]={0,.95f,0},CH[3]={0,1.1f,0},NK[3]={0,1.48f,0};float pr[9],a[9],b[9],c[9],R[9],w[3];rx_(p->r,pr);float h0[3]={0,.95f+p->h,0};joint(&B[0],pr,HIP,h0);ry_(p->c[1],a);rx_(-p->c[0],b);rz_(p->c[2],c);mm_(b,c,b);mm_(a,b,a);mm_(pr,a,R);at_(&B[0],CH,w);joint(&B[1],R,CH,w);
 ry_(p->n[1],a);rx_(-p->n[0],b);rz_(p->n[2],c);mm_(b,c,b);mm_(a,b,a);mm_(B[1].m,a,R);at_(&B[1],NK,w);joint(&B[2],R,NK,w);*head=B[2];
 for(int k=0;k<2;k++){int s=k?-1:1,i=k?5:3;const float*q=k?p->R:p->L;float S[3]={.175f*s,1.4f,-.01f},E[3]={.235f*s,1.13f,-.02f};ry_(-s*q[3]*.7f,a);rx_(q[0],b);rz_(s*q[1],c);mm_(b,c,b);mm_(a,b,a);mm_(B[1].m,a,R);at_(&B[1],S,w);joint(&B[i],R,S,w);ry_(-s*q[3],a);rx_(q[2],b);mm_(a,b,a);mm_(B[i].m,a,R);at_(&B[i],E,w);joint(&B[i+1],R,E,w);hand[k]=B[i+1];}
 for(int k=0;k<2;k++){int s=k?-1:1,i=k?9:7;const float*q=k?p->k:p->l;float H[3]={.09f*s,.92f,0},K[3]={.095f*s,.5f,0};rx_(q[0],a);rz_(s*q[2],b);mm_(a,b,a);mm_(pr,a,R);at_(&B[0],H,w);joint(&B[i],R,H,w);rx_(-q[1],a);mm_(B[i].m,a,R);at_(&B[i],K,w);joint(&B[i+1],R,K,w);}}
static void plerp(Pose*o,const Pose*a,const Pose*b,float t){const float*x=(float*)a,*y=(float*)b;float*z=(float*)o;for(int i=0;i<(int)(sizeof(Pose)/4);i++)z[i]=x[i]+(y[i]-x[i])*t;}
static int pose_(const char*n){for(int i=0;i<NPOSE;i++)if(!strcmp(POSES[i].n,n))return i;return 0;}
/* ---- people */
static Actor*fa(const char*n){for(int i=0;i<28;i++)if(AT[i].on&&!strcmp(AT[i].n,n))return &AT[i];return 0;}
static const char*ALI[][2]={{"g1","guestw"},{"g2","guestm"},{"g3","guestw"},{"g4","siegmund"},{"g5","guestm"},{"g6","maid"},{"d1","guestm"},{"d2","guestw"},{"d3","siegmund"},{"d4","maid"},{"d5","townsman"},{"d6","guestw"}};
static Actor*actor(const char*n){Actor*a=fa(n);if(a)return a;for(int i=0;i<28;i++)if(!AT[i].on){a=&AT[i];break;}if(!a)a=&AT[27];memset(a,0,sizeof*a);a->on=1;snprintf(a->n,12,"%s",n);char m[12];snprintf(m,12,"%s",n);char*h=strchr(m,'#');if(h)*h=0;for(int i=0;i<12;i++)if(!strcmp(ALI[i][0],n))strcpy(m,ALI[i][1]);a->fig=fig_id(m);a->who=0;for(int i=0;i<NWHO;i++)if(!strcmp(WHO[i].n,m))a->who=i;a->cur=a->tgt=POSES[0].p;a->pn="stand";a->sc=WHO[a->who].h;a->ph=rnd()*9;a->ty=NOV;a->shut=NOV;a->tint=1;a->pt=1;a->end=NOV;a->hh=1.5f*a->sc;return a;}
static int isst(const char*n){return !strcmp(B.pn,n);}
static float stand_at(Place*P,float x,float z){float y;int sp=isst("spal"),ts=isst("tstair");if(!floor_at(P,x,z,&y))return 0;if(ab(y)>.35f&&!ts&&!sp)return 0;if(y>.35f&&sp)return 0;return y;}
static void a_w(const Actor*a,const float*v,float*o){float c=a->X[0],s=a->Zz[0];o[0]=a->x+(v[0]*c+v[2]*s)*a->sc;o[1]=a->yy+v[1]*a->sc;o[2]=a->z+(-v[0]*s+v[2]*c)*a->sc;}
static void head_of(Actor*a,float*o){M34 b[11],h[2],hd;bones(a->pt<1?&a->tgt:&a->cur,b,h,&hd);float p[3]={0,1.6f,.02f},v[3];at_(&hd,p,v);float c=cs(a->yaw),s=sn(a->yaw),y=a->yset?a->y:stand_at(pl,a->x,a->z);o[0]=a->x+(v[0]*c+v[2]*s)*a->sc;o[1]=y+v[1]*a->sc;o[2]=a->z+(-v[0]*s+v[2]*c)*a->sc;}
/* ---- commands */
#define A(i) ((i)<n?a[i]:"0")
#define N(i) ((i)<n?strtof(a[i],0):0.f)
#define HAS(i) ((i)<n)
static void run_(int n,char**a);
static void cmd(const char*f){static char buf[8][120];static int bi;char*b=buf[bi++&7];snprintf(b,120,"%s",f);char*v[16];int n=0;for(char*p=strtok(b," ");p&&n<16;p=strtok(0," "))v[n++]=p;run_(n,v);}
static void ps_(Actor*o,const char*p){int i=pose_(p);o->from=o->cur;o->tgt=POSES[i].p;o->pn=POSES[i].n;o->pt=0;o->ps=.7f;}
static void p_(Actor*o,const char*p,float x,float z,float yaw){int i=pose_(p);o->cur=o->tgt=POSES[i].p;o->pn=POSES[i].n;o->pt=1;o->x=x;o->z=z;o->yaw=yaw;o->yset=0;o->yyset=0;o->path=0;o->lookk=0;o->ty=NOV;}
static void cam0(int k){B.cam=k;B.ct=0;B.cHs=0;B.cz0=B.cz1=1;}
static void done(void);
static void run_(int n,char**a){if(n<1)return;if(!strcmp(a[0],"r:")||!strcmp(a[0],"i:")){if((a[0][0]=='i')!=(B.sc>0))return;a++;n--;}const char*c=a[0];a++;n--;int in=B.inst;
 #define IS(s) (!strcmp(c,s))
 if(IS("on")){Actor*o=actor(A(0));cam0(2);strcpy(B.camn,o->n);B.cr=N(1);B.cg=N(2)*PI/180;B.ch_=N(3);B.cyw=o->path&&o->end>NOV?o->end:o->ty>NOV?o->ty:o->yaw;}
 else if(IS("cam")){float v[14];int k=0;for(int i=0;i<n&&k<14;i++)if(a[i][0]!='@')v[k++]=strtof(a[i],0);cam0(1);for(int i=0;i<6;i++){B.ca[i]=v[i];B.ca[6+i]=k>=12?v[6+i]:v[i];}int z=k>=12?12:6;B.cz0=k>z?v[z]:1;B.cz1=k>z+1?v[z+1]:B.cz0;if(B.cz0==0)B.cz0=1;}
 else if(IS("trk")){cam0(3);snprintf(B.camn,12,"%s",A(0));for(int i=0;i<3;i++)B.coff[i]=N(1+i);B.cz1=1.08f;}
 else if(IS("L")){int g=atoi(A(0))%3;if(in||!HAS(3)){B.Lg[g][0]=N(1);B.Lg[g][1]=N(2);B.Lr[g]=0;}else{B.La[g][0]=B.Lg[g][0];B.La[g][1]=B.Lg[g][1];B.Lb[g][0]=N(1);B.Lb[g][1]=N(2);B.Lt[g]=0;B.Ld[g]=N(3);B.Lr[g]=1;}}
 else if(IS("p")){p_(actor(A(0)),A(1),N(2),N(3),N(4));if(HAS(5)){Actor*o=fa(a[0]);o->yset=1;o->y=N(5);}}
 else if(IS("ps")){Actor*o=actor(A(0));ps_(o,A(1));if(HAS(3))o->ps=N(3);if(HAS(2)&&strcmp(a[2],"-"))o->ty=N(2);if(in){o->cur=o->tgt;o->pt=1;}}
 else if(IS("lk")){Actor*o=actor(A(0));char*e;strtof(A(1),&e);if(!strcmp(A(1),"-"))o->lookk=0;else if(!strcmp(A(1),"cam"))o->lookk=1;else if(*e){o->lookk=2;snprintf(o->lookn,12,"%s",a[1]);}else{o->lookk=3;for(int i=0;i<3;i++)o->look[i]=N(1+i);}}
 else if(IS("dark")){B.darkT=N(0);B.darkS=HAS(1)?N(1):.6f;if(in)B.dark=B.darkT;}
 else if(IS("sfx")){if(!in&&!FAST)sfx(A(0),HAS(1)?N(1):.8f,HAS(2)?N(2):1);}
 else if(IS("amb")){if(!FAST)amb_(A(0),N(1)*(strcmp(A(0),"s_pen")?.8f:.3f));}
 else if(IS("mus")){snprintf(B.mus,14,"%s",A(0));B.musg=HAS(1)?N(1):.35f;if(!FAST){if(A(0)[0]=='-')music(0,0,1.6f,0);else music(a[0],B.musg*.95f,2.4f,strcmp(a[0],"m_aria"));}}
 else if(IS("rm")){for(int i=0;i<n;i++){Actor*o=fa(a[i]);if(o)o->on=0;}}
 else if(IS("hd")){Actor*o=actor(A(0));char*h=o->hold[HAS(2)&&a[2][0]=='L'?0:1];if(A(1)[0]=='-')h[0]=0;else snprintf(h,10,"%s",a[1]);}
 else if(IS("go")){Actor*o=actor(A(0));o->path=1;o->px=N(1);o->pz=N(2);o->sp=HAS(3)?N(3):.9f;if(o->sp<=0)o->sp=.9f;snprintf(o->endp,10,"%s",HAS(4)?a[4]:"");o->end=HAS(5)?N(5):NOV;if(in){o->x=o->px;o->z=o->pz;o->path=0;if(o->end>NOV)o->yaw=o->end;if(o->endp[0]){int i=pose_(o->endp);o->cur=o->tgt=POSES[i].p;o->pn=POSES[i].n;}}}
 else if(IS("in")){if(strcmp(B.pn,A(0))){memset(AT,0,sizeof AT);memset(OB,0,sizeof OB);B.specs=B.eyesOn=B.eyeb=B.hollow=B.tug=B.dance=B.waltz=B.rr=0;B.carryon=B.fireon=B.smokeon=B.climb=B.keepon=0;B.fset=0;B.fmT=0;B.fm=0;B.curt=0;}for(int i=0;i<6;i++)if(!strcmp(PL[i].n,A(0)))pl=&PL[i];snprintf(B.pn,12,"%s",A(0));}
 else if(IS("pic")){int id=atoi(A(0));if(in||!HAS(2))pic(id,A(1),1);else{B.dron=1;B.drid=id;snprintf(B.drn,10,"%s",a[1]);B.drt=0;B.drd=N(2);B.drk=0;}if(!HAS(2)&&B.dron&&B.drid==id)B.dron=0;}
 else if(IS("sky")){for(int i=0;i<5;i++)B.sky[i]=N(i);}
 else if(IS("free")){if(A(0)[0]=='-')B.hasfree=0;else{B.hasfree=1;for(int i=0;i<3;i++)B.fr[i]=N(i);if(HAS(3))B.eye=N(3);}}
 else if(IS("eye"))B.eye=N(0);
 else if(IS("set")){Par*p=par(A(0),1);if(in||!HAS(2)){p->v=N(1);p->run=0;}else{p->a=p->v;p->b=N(1);p->t=0;p->d=mx(N(2),.01f);p->run=1;}}
 else if(IS("shake")){if(!in)shake_=N(0);}else if(IS("flash")){if(!in)flash_=N(0);}
 else if(IS("th")){Obj*o=0;for(int i=0;i<20;i++)if(OB[i].on&&!strcmp(OB[i].id,A(0)))o=&OB[i];if(!o)for(int i=0;i<20;i++)if(!OB[i].on){o=&OB[i];break;}if(o){memset(o,0,sizeof*o);o->on=1;snprintf(o->id,8,"%s",A(0));snprintf(o->m,10,"%s",A(1));o->x=N(2);o->y=N(3);o->z=N(4);o->yaw=N(5);o->s=HAS(6)&&N(6)?N(6):1;o->t=HAS(7)&&N(7)?N(7):1;}}
 else if(IS("rt")){for(int i=0;i<n;i++)for(int j=0;j<20;j++)if(OB[j].on&&!strcmp(OB[j].id,a[i]))OB[j].on=0;}
 else if(IS("fly")){for(int j=0;j<20;j++)if(OB[j].on&&!strcmp(OB[j].id,A(0))){if(in)OB[j].on=0;else{OB[j].fly=1;for(int i=0;i<3;i++)OB[j].v[i]=N(1+i);OB[j].w=N(4);}}}
 else if(IS("ring")){B.fireon=A(0)[0]!='-'||A(0)[1];if(B.fireon){for(int i=0;i<5;i++)B.fire[i]=N(i);if(!HAS(4)||!B.fire[4])B.fire[4]=3;}}
 else if(IS("smoke")){B.smokeon=A(0)[0]!='-'||A(0)[1];if(B.smokeon)for(int i=0;i<6;i++)B.smoke[i]=N(i);}
 else if(IS("em"))B.em=N(0);else if(IS("win")){B.win[0]=N(0);B.win[1]=N(1);}else if(IS("pane")){B.pane[0]=N(0);B.pane[1]=N(1);}else if(IS("fog"))B.fog=N(0);
 else if(IS("turn")){Actor*o=actor(A(0));o->ty=N(1);if(in)o->yaw=N(1);}else if(IS("spin"))actor(A(0))->spin=N(1);
 else if(IS("sp")){if(!in){int k=N(3);float q=HAS(4)&&N(4)?N(4):1;for(int i=0;i<k;i++){int j=-1;for(int z=0;z<220;z++)if(SPK[z].d<=0){j=z;break;}if(j<0)break;float u=rnd()*TAU,v=rnd();Spark*s=&SPK[j];s->x=N(0);s->y=N(1);s->z=N(2);s->vx=sn(u)*v*1.6f*q;s->vy=(1+rnd()*2.4f)*q;s->vz=cs(u)*v*1.6f*q;s->t=0;s->d=.8f+rnd()*1.4f;s->k=HAS(5)?(!strcmp(a[5],"glass")?1:!strcmp(a[5],"up")?2:0):0;}}}
 else if(IS("lens")){B.lens=N(0);}else if(IS("glow"))actor(A(0))->gl=N(1);else if(IS("ey"))actor(A(0))->ey=N(1);else if(IS("shut"))actor(A(0))->shut=N(1);else if(IS("tint"))actor(A(0))->tint=N(1);else if(IS("sz"))actor(A(0))->sc=N(1);else if(IS("y")){Actor*o=actor(A(0));o->yset=1;o->y=N(1);}
 else if(IS("fade")){snprintf(actor(A(0))->fade,10,"%s",A(1));pset(A(1),0);}
 else if(IS("im"))B.imo=A(0)[0]=='-'?NOV:N(0);else if(IS("specs"))B.specs=N(0);else if(IS("eyes"))B.eyesOn=N(0);else if(IS("eyeb"))B.eyeb=N(0);else if(IS("hollow"))B.hollow=N(0);else if(IS("tug"))B.tug=N(0);else if(IS("snow"))B.snow=N(0);else if(IS("runround"))B.rr=N(0);else if(IS("bench")){}
 else if(IS("curt"))B.curt=N(0);else if(IS("pulse")){B.pulse=N(0);if(!FAST)pulse_=B.pulse;}
 else if(IS("carry")){B.carryon=A(0)[0]!='-';if(B.carryon){snprintf(B.carry[0],12,"%s",A(0));snprintf(B.carry[1],12,"%s",A(1));}}
 else if(IS("climb")){if(A(0)[0]=='-')B.climb=0;else{B.climb=1;pset("climb",N(0));}}
 else if(IS("allyawn")){for(int i=0;i<28;i++)if(AT[i].on&&AT[i].n[0]=='g'){ps_(&AT[i],N(0)?"yawn":"stand");if(in){AT[i].cur=AT[i].tgt;AT[i].pt=1;}}}
 else if(IS("guests")){int k=N(0);static const float G[2][6][3]={{{1.1f,4.9f,1.3f},{1,6,1.7f},{3.4f,8,2.9f},{4.4f,8.1f,-2.9f},{10.8f,6.2f,-1.7f},{7.6f,8.2f,3.1f}},{{5,5,.9f},{6.4f,4.3f,.1f},{7.5f,5.2f,-1.1f},{7.1f,6.4f,-2.3f},{5.4f,4.1f,.3f},{8.4f,6.6f,-1.9f}}};char q[4]="g1";for(int i=0;i<6;i++){q[1]='1'+i;Actor*o=fa(q);if(o)o->on=0;if(k==1||k==2)p_(actor(q),(i+1)%3==1?"arm":(i+1)%3==2?"cross":"stand",G[k-1][i][0],G[k-1][i][1],G[k-1][i][2]);}}
 else if(IS("dance")){B.dance=N(0);char q[4]="d1";for(int i=0;i<6;i++){q[1]='1'+i;Actor*o=fa(q);if(o)o->on=0;if(B.dance)p_(actor(q),"dance",6,4,0);}}
 else if(IS("waltz")){B.waltz=N(0);if(B.waltz){ps_(actor("nath"),"dance");ps_(actor("olimpia"),"dance");}}
 else if(IS("link")){snprintf(B.Lk,10,"%s",A(0));B.Lkg=N(1);B.Lk0=N(2);B.Lk1=N(3);}
 else if(IS("keep")){if(A(0)[0]=='-')B.keepon=0;else{B.keepon=1;B.keepv=.2f;snprintf(B.keep,80,"%s",A(0));}}
 else if(IS("wait")){const char*k=A(0);int ht=!strcmp(k,"hold")||!strcmp(k,"tap");if(in){if(ht){pset(A(3),1);if(!strcmp(B.Lk,A(3))&&B.Lk[0]){B.Lg[B.Lkg][0]=B.Lk0;B.Lg[B.Lkg][1]=B.Lk1;}}return;}memset(&B.w,0,sizeof B.w);B.w.on=1;snprintf(B.w.k,8,"%s",k);B.w.a=a;B.w.n=n;B.w.l=HAS(1)?a[1]:"";if(!strcmp(k,"go")||!strcmp(k,"find"))B.w.l=n>4?a[n-1]:"";if(!strcmp(k,"first"))B.w.l="";if(!strcmp(k,"draw")){nmine=0;B.w.cx=.5f;B.w.cy=.35f;pic(6,"slate",1);}if(ht)pset(A(3),0);SDL_LockAudio();aV.on=0;SDL_UnlockAudio();}
 else fprintf(stderr,"cmd? %s\n",c);}
/* ---- a chapter from the card */
static void ch_free(void){if(CP.txt){for(int i=0;i<CP.ns;i++){for(int j=0;j<CP.s[i].ne;j++)free(CP.s[i].e[j].a);free(CP.s[i].e);free(CP.s[i].w);free(CP.s[i].sb);}free(CP.txt);}memset(&CP,0,sizeof CP);}
static int ch_load(int c){ch_free();char q[40];if(c==99)strcpy(q,"data/home.txt");else snprintf(q,40,"data/c%02d.txt",c);CP.txt=(char*)slurp(q,0);if(!CP.txt)return 0;Seg*s=0;int cw=0,ce=0;for(char*l=CP.txt;l&&*l;){char*e=strchr(l,'\n');if(e)*e=0;char k=l[0];char*r=l+2;if(k=='N')CP.name=r;else if(k=='A')CP.ask=1;else if(k=='P'){for(char*p=strtok(r," ");p;p=strtok(0," "))if(CP.np<6)snprintf(CP.place[CP.np++],12,"%s",p);}else if(k=='S'){s=&CP.s[CP.ns++];char*p=strchr(r,' ');*p=0;snprintf(s->f,12,"%s",r);s->d=strtof(p+1,0);cw=ce=0;}
  else if(k=='W'){if(s->nw==cw){cw=cw?cw*2:256;s->w=realloc(s->w,cw*sizeof(Wd));}Wd*w=&s->w[s->nw++];w->a=strtol(r,&r,10)*.01f;w->b=strtol(r,&r,10)*.01f;r++;char*p=strchr(r,' ');*p=0;w->sp=-1;if(r[0]!='-'){int i=0;for(;i<nspk;i++)if(!strcmp(spk_[i],r))break;if(i==nspk&&nspk<16)snprintf(spk_[nspk++],14,"%s",r);w->sp=i;}w->s=p+1;}
  else if(k=='E'){if(s->ne==ce){ce=ce?ce*2:128;s->e=realloc(s->e,ce*sizeof(Ev));}Ev*v=&s->e[s->ne++];v->t=strtol(r,&r,10)*.01f;v->nd=strtol(r,&r,10)*.01f;r++;char*t[20];int n=0;for(char*p=strtok(r," ");p&&n<20;p=strtok(0," "))t[n++]=p;v->n=n;v->a=malloc(n*sizeof(char*));memcpy(v->a,t,n*sizeof(char*));}
  l=e?e+1:0;}
 for(int i=0;i<CP.ns;i++){Seg*g=&CP.s[i];g->sb=malloc((g->nw+1)*sizeof(Sub));int len=0;Sub*b=0;char last=0,last2=0;for(int j=0;j<g->nw;j++){Wd*w=&g->w[j];int L=strlen(w->s);char q=last;if((q=='"'||q=='\''))q=last2;if(!b||len+1+L>50||(strchr(".;:!?",q)&&q&&len>16)||(q==','&&len>34)||w->a-b->b>1){b=&g->sb[g->ns++];b->a=w->a;b->i0=j;len=L;}else len+=1+L;b->b=w->b;b->i1=j;last=w->s[L-1];last2=L>1?w->s[L-2]:0;}}
 return 1;}
static float sv_img;static int sv_sc;
static void chapter(int ch,int seg,float t){float img=B.img;int sc=B.sc;hush();if(!FAST&&ch!=99)music(0,0,1,0);if(!ch_load(ch))return;memset(&B,0,sizeof B);B.img=img;B.sc=sc;B.ch=ch;if(seg>=CP.ns)seg=0;B.seg=seg;B.on=1;B.win[0]=.5f;B.pane[1]=.1f;B.em=1;B.dark=B.darkT=1;B.darkS=.6f;B.idle=9;B.eye=1.55f;B.imo=NOV;memset(AT,0,sizeof AT);memset(OB,0,sizeof OB);memset(PM,0,sizeof PM);memset(SPK,0,sizeof SPK);if(ch>reach_&&ch<23)reach_=ch;ZOOM=1;shake_=flash_=0;
 for(int i=0;i<6;i++){int k=0;for(int j=0;j<CP.np;j++)k|=PL[i].d&&!strcmp(PL[i].n,CP.place[j]);if(!k&&PL[i].d){if(lmp==&PL[i])lmp=0;place_free(&PL[i]);}}for(int j=0;j<CP.np;j++){int k=0;for(int i=0;i<6;i++)k|=PL[i].d&&!strcmp(PL[i].n,CP.place[j]);if(!k)for(int i=0;i<6;i++)if(!PL[i].d){place_load(&PL[i],CP.place[j]);break;}}pl=0;lmp=0;
 pic(1,"letter",1);pic(2,"father",1);pic(3,"land",1);pic(4,"clock",0);pic(5,"family",1);pic(6,"slate",1);pic(7,"clara",1);pic(8,"blank",1);
 B.inst=1;B.darkT=0;for(int s=0;s<=seg;s++)for(int i=0;i<CP.s[s].ne;i++){Ev*e=&CP.s[s].e[i];if(s==seg&&e->t>=t)break;B.cd=e->nd>0?e->nd:9;run_(e->n,e->a);}B.inst=0;B.ei=1<<30;for(int i=0;i<CP.s[seg].ne;i++)if(CP.s[seg].e[i].t>=t){B.ei=i;break;}B.dark=B.darkT;
 if(!seg&&t<=0&&ch!=99){B.title_on=1;B.title=0;B.dark=B.darkT=1;for(int i=0;i<CP.s[0].ne;i++)if(!strcmp(CP.s[0].e[i].a[0],"in")){B.inst=1;run_(CP.s[0].e[i].n,CP.s[0].e[i].a);B.inst=0;break;}if(ch==0&&!FAST){Actor*o=0;(void)o;}}if(ch==99){B.inst=1;run_(CP.s[0].e[0].n,CP.s[0].e[0].a);B.inst=0;B.dark=1;B.darkT=1;}B.t=t;if(!B.title_on&&!FAST&&ch!=99)voice(CP.s[seg].f,t);}
static void voice_go(void){if(!FAST&&B.on&&!B.w.on&&!B.title_on&&!B.ask)voice(CP.s[B.seg].f,B.t);}
static void done(void){if(!B.w.on)return;int ht=!strcmp(B.w.k,"hold")||!strcmp(B.w.k,"tap");if(ht){pset(B.w.a[3],1);if(B.Lk[0]&&!strcmp(B.Lk,B.w.a[3])){B.Lg[B.Lkg][0]=B.Lk0;B.Lg[B.Lkg][1]=B.Lk1;}if(B.w.n>4&&B.w.a[4][0]!='-'&&!FAST)sfx(B.w.a[4],.6f,1);}if(!strcmp(B.w.k,"draw")){if(B.w.ink<.8f)nmine=0;pic(6,"mine",1);}if(!strcmp(B.w.k,"go")){B.need=0;B.idle=6;}B.w.on=0;voice_go();}
static void ink(float x,float y,int nw){B.w.idle=0;if(nmine>=699)return;if(!nw&&nmine){float d=hyp(mine[nmine-1][0]-x,mine[nmine-1][1]-y);if(d<.012f)return;B.w.ink+=d;}mine[nmine][0]=x;mine[nmine][1]=y;minen[nmine]=nw||!nmine;nmine++;if(nw){pic(6,"mine",1);return;}u8*o=pics[5];brush(o,mine[nmine-2][0]*128,mine[nmine-2][1]*128,x*128,y*128,1.3f,240,205,.95f);}
static void near_f(Place*P,float x,float z,float*o){PHead*h=P->h;float bd=1e9;for(int j=0;j<h->wh;j++)for(int i=0;i<h->ww;i++){int v=P->wk[j*h->ww+i];if(v==255)continue;float y=v/20.f-2;if(ab(y)>.3f&&!isst("tstair"))continue;float X=h->gx+i*.125f,Z=h->gz+j*.125f,d=(X-x)*(X-x)+(Z-z)*(Z-z);if(d<bd){bd=d;o[0]=X;o[1]=Z;o[2]=y;}}}
static int step_ok(Place*P,float x,float z,float y0){float y;if(!floor_at(P,x,z,&y)||ab(y-y0)>.32f)return 0;for(int i=0;i<28;i++)if(AT[i].on){float d=hyp(AT[i].x-x,AT[i].z-z);if(d<.38f&&d<hyp(AT[i].x-B.fx,AT[i].z-B.fz))return 0;}return 1;}
static int walk_free(float dt){float turn=key.right-key.left,fw=key.up-key.down,sd=key.r-key.l,lk=key.x-key.b;int act=turn||fw||sd||lk;if(B.fm>0||B.need){cam.yaw-=turn*dt*1.8f;cam.pitch=cl(cam.pitch+lk*dt*1.1f,-.8f,.8f);}
 if((B.fmT||B.need)&&pl&&B.fset){float big=isst("garden")||isst("street")?2.1f:1.25f,h=hyp(f_[0],f_[2])+1e-6f;float tx=(f_[0]/h*fw+r_[0]*sd)*big,tz=(f_[2]/h*fw+r_[2]*sd)*big,k=mn(1,dt*8);B.fv[0]+=(tx-B.fv[0])*k;B.fv[1]+=(tz-B.fv[1])*k;float nx=B.fx+B.fv[0]*dt,nz=B.fz+B.fv[1]*dt;if(step_ok(pl,nx,nz,B.fy_)){B.fx=nx;B.fz=nz;}else if(step_ok(pl,nx,B.fz,B.fy_)){B.fx=nx;B.fv[1]=0;}else if(step_ok(pl,B.fx,nz,B.fy_)){B.fz=nz;B.fv[0]=0;}else B.fv[0]=B.fv[1]=0;float y;if(floor_at(pl,B.fx,B.fz,&y))B.fy_+=(y-B.fy_)*mn(1,dt*9);float s=hyp(B.fv[0],B.fv[1]);B.fst+=s*dt*1.55f;if(B.fst>2)B.fst-=2;B.fbob=ab(sn(B.fst*PI))*.022f*mn(1,s);}return act;}
#define WK_(s) (!strcmp(B.w.k,s))
static void wait_step(float dt,int act){int hold=!strcmp(B.w.k,"hold"),tap=!strcmp(B.w.k,"tap");
 #define WK(s) (!strcmp(B.w.k,s))
 char**a=B.w.a;int n=B.w.n;B.w.t+=dt;B.w.idle=act||(key.a&&!WK_("draw"))?0:B.w.idle+dt;B.w.pop*=.86f;float ao=FAST?1.2f:WK("draw")?40:WK("go")?45:26;if(WK("first")){if(B.w.t>1.2f)done();return;}
 if(hold){float d=N(2)?N(2):1.5f;if(key.a||B.w.autoo||(!strcmp(A(3),"hush")&&key.y))B.w.v=mn(1,B.w.v+dt/d);else B.w.v=mx(0,B.w.v-dt*.25f);pset(A(3),B.w.v);if(!strcmp(A(3),"paint"))pic(8,"canvas",B.w.v);if(B.w.v>=1){done();return;}}
 else if(tap){float q=N(2)?N(2):4;float ph=B.w.t/.5f;int nw=(int)ph!=(int)((B.w.t-dt)/.5f);if(hit.a||(B.w.autoo&&nw)){B.w.cnt++;B.w.pop=1;if(HAS(4)&&a[4][0]!='-'&&!FAST)sfx(a[4],.45f,.9f+.2f*rnd());}B.w.v+=(B.w.cnt/q-B.w.v)*mn(1,dt*9);pset(A(3),B.w.v);if(B.w.cnt>=q&&B.w.v>.97f){done();return;}}
 else if(WK("go")){B.need=1;float d=hyp(cam.x-N(1),cam.z-N(2));if(d<(N(3)?N(3):.7f)||B.w.autoo){done();return;}}
 else if(WK("find")){float v[3]={N(1)-cam.x,N(2)-cam.y,N(3)-cam.z},l=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]),s=(v[0]*f_[0]+v[1]*f_[1]+v[2]*f_[2])/l;B.w.s=s;if(s>.995f||B.w.autoo)B.w.v=mn(1,B.w.v+dt/1.4f);else B.w.v=mx(0,B.w.v-dt);if(B.w.v>=1){done();return;}}
 else if(WK("beat")){float p=60/(152/3.f),x=B.w.t/p,q=x-(int)x;int nw=(int)x!=(int)((B.w.t-dt)/p);float m=N(2);if(hit.a){if(mn(q,1-q)<.24f){B.w.cnt++;B.w.pop=1;}else B.w.pop=-1;}if(B.w.autoo&&nw)B.w.cnt++;B.w.v+=(B.w.cnt/m-B.w.v)*mn(1,dt*6);B.w.ph=q;if(B.w.cnt>=m){done();return;}}
 else if(WK("draw")){float s=.55f;float dx=(key.right-key.left+key.r-key.l),dy=key.down-key.up;if(dx||dy){B.w.cx=cl(B.w.cx+dx*dt*s,0,1);B.w.cy=cl(B.w.cy+dy*dt*s*1.15f,0,1);}if(key.a){ink(B.w.cx,B.w.cy,!B.w.pen);B.w.pen=1;}else B.w.pen=0;if((B.w.ink>1.1f&&B.w.idle>3.5f)||(B.w.ink>.8f&&hit.start)){done();return;}}
 if(B.w.idle>ao||B.w.t>(FAST?12:90))B.w.autoo=1;if(B.w.autoo&&WK("draw"))done();}
static void settle(void){for(int i=0;i<40;i++)if(PM[i].run){PM[i].v=PM[i].b;PM[i].run=0;}}
static void couple(const char*a,const char*b,float c0,float c1,float r,float ph,float rx,float w){float k=T*w*.32f,X=c0+r*rx*cs(k+ph),Z=c1+r*sn(k+ph),y=T*w+ph;for(int s=1;s>=-1;s-=2){Actor*q=fa(s>0?a:b);if(!q)continue;q->x=X+s*.24f*sn(y);q->z=Z+s*.24f*cs(y);q->yaw=wn(y+(s>0?PI:0));q->ty=NOV;q->wk=T*1.1f;q->w1=.7f;q->sp=.9f;q->path=0;}}
static int says(const Actor*a){const Seg*S=&CP.s[B.seg];if(B.w.on||B.title_on||!S->nw)return 0;int lo=0,hi=S->nw-1;while(lo<hi){int m=(lo+hi+1)>>1;if(S->w[m].a<=B.t)lo=m;else hi=m-1;}const Wd*w=&S->w[lo];if(w->sp<0||B.t>=w->b+.12f)return 0;const char*s=spk_[w->sp],*n=WHO[a->who].n,*v=WHO[a->who].v;if(v[0])return strstr(v,s)!=0;return !strncmp(s,n,strlen(n));}
static int next_ch=0; /* 1: the chapter is over, 2: the book is over */
static void book_update(float dt){T+=dt;Tm=T;if(T>6000)T-=6000;shake_=mx(0,shake_-dt*1.6f);flash_=mx(0,flash_-dt*1.4f);float IT=B.imo>NOV?B.imo:B.img;im+=(IT-im)*mn(1,dt*1.5f);if(!pl)return;Seg*S=&CP.s[B.seg];
 if(B.title_on){B.title+=dt;if(B.title>3.4f||(FAST&&B.title>.3f)||(hit.a&&B.title>.6f)){B.title_on=0;B.darkT=0;B.darkS=1.6f;hit.a=0;if(!FAST&&!B.w.on)voice(S->f,B.t);}}
 if(!B.w.on&&!B.title_on&&!B.ask){if(FAST)B.t+=dt*FAST;else if(!snd_ok||B.ch==99)B.t+=dt;else if(aV.on||aV.end){if(aV.end)B.t+=dt;else{float v=voice_t();B.t+=dt;float d=v-B.t;if(ab(d)>.25f)B.t=v;else B.t+=d*.12f;}}else B.t+=dt;}
 while(!B.w.on&&!B.title_on&&B.ei<S->ne&&S->e[B.ei].t<=B.t){Ev*e=&S->e[B.ei++];B.cd=B.cd;float nd=e->nd;if(nd>0)B.cd=nd;run_(e->n,e->a);if(nd>0)B.cd=nd;}
 if(!B.w.on&&!B.ask&&!B.title_on&&B.t>=S->d){if(B.ch==99||B.seg+1<CP.ns){B.seg=(B.seg+1)%CP.ns;B.t=0;B.ei=0;S=&CP.s[B.seg];if(!FAST&&B.ch!=99)voice(S->f,0);}else if(CP.ask)B.ask=1;else{next_ch=1;return;}}
 for(int i=0;i<40;i++)if(PM[i].run){Par*p=&PM[i];p->t+=dt/p->d;p->v=mix(p->a,p->b,ease(p->t));if(p->t>=1)p->run=0;}for(int g=0;g<3;g++)if(B.Lr[g]){B.Lt[g]+=dt/mx(B.Ld[g],.01f);for(int i=0;i<2;i++)B.Lg[g][i]=mix(B.La[g][i],B.Lb[g][i],ease(B.Lt[g]));if(B.Lt[g]>=1)B.Lr[g]=0;}
 {float q=dt/mx(B.darkS,.01f);B.dark+=cl(B.darkT-B.dark,-q,q);}
 if(B.dron){B.drt+=dt/mx(B.drd,.01f);float q=mn(1,B.drt);if(++B.drk%2==0||q>=1)pic(B.drid,B.drn,q);if(q>=1&&strcmp(B.drn,"poem"))B.dron=0;}
 if(B.keepon){B.keepv+=dt*.055f;if(hit.a){B.keepv=mx(0,B.keepv-.34f);if(!FAST)sfx("s_coffee",.7f,1);}if(B.keepv>1){B.keepv=.5f;B.keepover=1.5f;}B.keepover=mx(0,B.keepover-dt);}
 for(int i=0;i<220;i++){Spark*s=&SPK[i];if(s->d<=0)continue;s->t+=dt;s->vy-=dt*(s->k==2?-.4f:5);s->x+=s->vx*dt;s->y=mx(.01f,s->y+s->vy*dt);s->z+=s->vz*dt;if(s->t>=s->d)s->d=0;}
 for(int i=0;i<20;i++)if(OB[i].on&&OB[i].fly){Obj*h=&OB[i];h->v[1]-=dt*6;h->x+=h->v[0]*dt;h->y+=h->v[1]*dt;h->z+=h->v[2]*dt;h->yaw+=h->w*dt;if(h->y<.02f){h->y=.02f;h->fly=0;}}
 /* the camera: the film, until you take it over */
 int act=walk_free(dt);if(B.w.on)wait_step(dt,act);int lock=!B.hasfree||(B.w.on&&(WK("draw")||WK("find")||WK("first")||WK("beat")))||B.lens>0;
 if(act&&!lock&&!B.title_on){B.idle=0;if(!B.fmT){B.fmT=1;if(!B.fset||strcmp(B.fpn,B.pn)){float q[3]={B.fr[0],B.fr[1],0};near_f(pl,B.fr[0],B.fr[1],q);B.fx=q[0];B.fz=q[1];B.fy_=q[2];strcpy(B.fpn,B.pn);B.fset=1;B.fturn=1;B.fturny=B.fr[2];}}}else B.idle+=dt;
 if(B.need&&!B.fmT){B.fmT=1;float q[3]={B.fr[0],B.fr[1],0};near_f(pl,B.fr[0],B.fr[1],q);B.fx=q[0];B.fz=q[1];B.fy_=q[2];strcpy(B.fpn,B.pn);B.fset=1;B.fturn=1;B.fturny=B.fr[2];}
 if(B.fmT&&!B.need&&(B.idle>9||strcmp(B.fpn,B.pn)))B.fmT=0;B.fm=cl(B.fm+(B.fmT?dt*1.6f:-dt*1.2f),0,1);
 if(B.cam){B.ct+=dt;float q=cl(B.ct/mx(B.cd,.1f),0,1),k=q*q*(3-2*q)*.55f+q*.45f;float p[3],l[3];for(int i=0;i<3;i++){p[i]=mix(B.ca[i],B.ca[6+i],k);l[i]=mix(B.ca[3+i],B.ca[9+i],k);}Actor*o=B.cam>1?fa(B.camn):0;
  if(B.cam==3&&o){float s=sn(o->yaw),c=cs(o->yaw);p[0]=o->x+s*B.coff[0]+c*B.coff[2];p[1]=o->yy+B.coff[1];p[2]=o->z+c*B.coff[0]-s*B.coff[2];l[0]=o->x;l[1]=o->yy+o->hh-.06f;l[2]=o->z;}
  else if(B.cam==2){if(o){float L[3];if(o->k){float v[3]={0,1.6f,.02f},w[3];at_(&o->head,v,w);a_w(o,w,L);}else head_of(o,L);if(!B.cHs){memcpy(B.cH,L,12);B.cHs=1;}float e=B.ct<.2f?1:mn(1,dt*5);for(int i=0;i<3;i++)B.cH[i]+=(L[i]-B.cH[i])*e;}float D=B.cr*mix(1.08f,.9f,k),g=B.cyw+B.cg*mix(1.15f,.8f,k)+mix(.05f,-.04f,k);p[0]=B.cH[0]+sn(g)*D;p[1]=mx(.12f,B.cH[1]+B.ch_);p[2]=B.cH[2]+cs(g)*D;l[0]=B.cH[0];l[1]=B.cH[1]-.03f-.05f*B.cr;l[2]=B.cH[2];}
  p[0]+=.006f*sn(T*.7f);p[1]+=.006f*sn(T*.9f+1);float d0=l[0]-p[0],d1=l[1]-p[1],d2=l[2]-p[2],Y=at2(d0,d2),Pt=at2(d1,hyp(d0,d2)),z=mix(B.cz0,B.cz1,k);
  if(B.lens>0){if(!B.lkset){B.lkset=1;cam.yaw=Y;cam.pitch=Pt;}cam.yaw-=(key.right-key.left+key.r-key.l)*dt*.5f;cam.pitch=cl(cam.pitch+(key.up-key.down)*dt*.5f,-.8f,.8f);cam.yaw=Y+cl(wn(cam.yaw-Y),-.6f,.6f);cam.pitch=cl(cam.pitch,Pt-.4f,Pt+.4f);cam.x=p[0];cam.y=p[1];cam.z=p[2];ZOOM=z*B.lens;}
  else{B.lkset=0;float f=ease(B.fm);if(B.fm<=0||!B.fset){cam.x=p[0];cam.y=p[1];cam.z=p[2];cam.yaw=Y;cam.pitch=Pt;ZOOM=z;}else{if(B.fturn){cam.yaw=B.fturny;cam.pitch=0;B.fturn=0;}if(B.fmT){B.fyaw[0]=cam.yaw;B.fyaw[1]=cam.pitch;}cam.x=mix(p[0],B.fx,f);cam.y=mix(p[1],B.fy_+B.eye+B.fbob,f);cam.z=mix(p[2],B.fz,f);if(!B.fmT){cam.yaw=Y+wn(B.fyaw[0]-Y)*f;cam.pitch=mix(Pt,B.fyaw[1],f);}ZOOM=mix(z,1,f);}}}
 cam.x+=shake_*.03f*sn(T*61);cam.y+=shake_*.03f*sn(T*53);basis();
 if(B.waltz||B.dance){float w=(152/60.f/3)*PI;if(B.waltz)couple("nath","olimpia",6,4.4f,1.3f,0,1.3f,w);if(B.dance){couple("d1","d2",6,4.3f,2.7f,1,1.35f,w);couple("d3","d4",6,4.3f,2.7f,3.09f,1.35f,w);couple("d5","d6",6,4.3f,2.7f,5.18f,1.35f,w);}}
 if(B.tug){float s=sn(T*2.1f)*.22f+sn(T*5.3f)*.05f;static const char*q[3]={"spal","coppola","olimpia"};static const float X[3]={2.9f,4.7f,3.8f};for(int i=0;i<3;i++){Actor*o=fa(q[i]);if(o){o->x=X[i]+s;if(i<2){o->wk=T*.5f;o->w1=.4f;}}}}
 if(B.carryon){Actor*a=fa(B.carry[0]),*b=fa(B.carry[1]);if(a&&b){a->x=b->x-sn(b->yaw)*.1f;a->z=b->z-cs(b->yaw)*.1f;a->yaw=b->yaw+PI;a->yset=1;a->y=.62f+.03f*sn(T*9);}}
 if(B.rr){Actor*a=fa("nath");if(a){float s=T*2.4f;s-=16.8f*fli(s/16.8f);int q=s/4.2f;float u=s-q*4.2f-2.1f;q&=3;a->x=q==0?u:q==1?2.1f:q==2?-u:-2.1f;a->z=q==0?2.1f:q==1?-u:q==2?-2.1f:u;a->ty=q==0?1.57f:q==1?3.14f:q==2?-1.57f:0;a->wk=T*2.4f;a->w1=1;a->sp=2.4f;a->yset=1;a->y=ab(sn(T*5))*.18f;if(B.fireon){B.fire[0]=a->x;B.fire[2]=a->z;}}}
 if(B.climb&&pl->h->npath>1){int L=pl->h->npath;float u=cl(pv("climb"),0,1)*(L-1.001f);int i=u;float f=u-i,p[3];float P[2][3],nq[3];memcpy(P,pl->path+i*3,24);int j=i+(f>.5f?2:1);if(j>L-1)j=L-1;memcpy(nq,pl->path+j*3,12);for(int k=0;k<3;k++)p[k]=mix(P[0][k],P[1][k],f);float y=at2(nq[0]-p[0],nq[2]-p[2]);if(!B.cyset){B.cyc=y;B.cyset=1;}else B.cyc+=wn(y-B.cyc)*mn(1,dt*3);cam.x=p[0];cam.y=p[1]+1.5f+.03f*ab(sn(u*14));cam.z=p[2];cam.yaw=B.cyc;cam.pitch=.28f;ZOOM=.85f;basis();}else B.cyset=0;
 if(B.Lk[0]&&B.w.on&&par(B.Lk,0)){float v=pv(B.Lk);B.Lg[B.Lkg][0]=B.Lk0*v;B.Lg[B.Lkg][1]=B.Lk1*v;}
 for(int i=0;i<28;i++){Actor*a=&AT[i];if(!a->on)continue;a->ph+=dt;if(a->path){float dx=a->px-a->x,dz=a->pz-a->z,d=hyp(dx,dz),s=a->sp*dt;if(d<=s){a->x=a->px;a->z=a->pz;a->path=0;a->wk=0;if(a->end>NOV)a->ty=a->end;if(a->endp[0])ps_(a,a->endp);}else{a->x+=dx/d*s;a->z+=dz/d*s;a->ty=at2(dx,dz);a->wk+=s;a->w1=mn(1,a->w1+dt*4);}}if(!a->path)a->w1=mx(0,a->w1-dt*4);int st=WHO[a->who].st;if(a->ty>NOV){float d=wn(a->ty-a->yaw),m=dt*(st?1.4f:3.2f);a->yaw+=cl(d,-m,m);if(ab(d)<.01f)a->ty=NOV;}if(a->spin)a->yaw+=a->spin*dt;if(a->pt<1){a->pt=mn(1,a->pt+dt/mx(a->ps,.05f));plerp(&a->cur,&a->from,&a->tgt,ease(a->pt));}
  a->me=says(a);a->talk+=((a->me?.35f+.65f*ab(sn(T*13+sn(T*7)*2)):0)-a->talk)*mn(1,dt*22);}
}
/* ---- everything that stands somewhere, for this moment */
static void people(void){for(int i=0;i<28;i++){Actor*a=&AT[i];if(!a->on)continue;const Who*W=&WHO[a->who];float fy=a->yset?a->y:stand_at(pl,a->x,a->z);if(!a->yyset||a->yset){a->yy=fy;a->yyset=1;}else a->yy+=(fy-a->yy)*.25f;Pose p=a->cur;int st=W->st;float t=st?fli(a->ph*7)/7.f:a->ph,w=a->w1,s=a->wk/(.62f*a->sc)*PI,A_=.5f*w*(W->fem?.6f:1)*cl((a->sp?a->sp:.9f)/.9f,.6f,1.5f);
  p.h=p.h-.012f*w+ab(cs(s))*.02f*w;if(w>0){float S=sn(s),q=st?(S<0?-1:1)*mn(1,ab(S)*2):S,C=cs(s);p.l[0]+=q*A_;p.k[0]-=q*A_;p.l[1]+=mx(0,-C)*A_*1.1f;p.k[1]+=mx(0,C)*A_*1.1f;p.L[0]-=q*A_*.8f;p.R[0]+=q*A_*.8f;p.c[0]+=.04f*w*cl(a->sp,0,2);}
  float br=st?0:sn(t*1.5f);p.c[0]+=.012f*br;p.L[1]+=.01f*br;p.R[1]+=.01f*br;if(!st){p.n[1]+=.05f*sn(t*.43f);p.n[0]+=.03f*sn(t*.61f);}if(a->me){p.n[0]+=.05f*sn(T*5.1f);p.c[1]+=.04f*sn(T*2.3f);p.R[2]+=.16f*sn(T*3.1f);p.R[0]+=.1f*sn(T*2.2f);}
  float L[3];int hl=0;if(a->lookk==1){L[0]=cam.x;L[1]=cam.y;L[2]=cam.z;hl=1;}else if(a->lookk==2){Actor*b=fa(a->lookn);if(b){L[0]=b->x;L[1]=b->yy+b->hh;L[2]=b->z;hl=1;}}else if(a->lookk==3){memcpy(L,a->look,12);hl=1;}float ty=0,tp=0;if(hl){float dx=L[0]-a->x,dz=L[2]-a->z;ty=cl(wn(at2(dx,dz)-a->yaw-p.c[1]),-1.1f,1.1f);tp=cl(-at2(L[1]-a->yy-a->hh,hyp(dx,dz)),-.5f,.6f);}float k=st?.1f:.15f;a->lk[0]+=(ty-a->lk[0])*k;a->lk[1]+=(tp-a->lk[1])*k;p.n[1]+=a->lk[0]*.8f;if(hl)p.n[0]=mix(p.n[0],a->lk[1],.6f);if(st&&w)p.c[2]+=.03f*(sn(s)<0?-1:1);
  bones(&p,a->B,a->hand,&a->head);a->k=1;float v[3]={0,1.6f,.02f},h0[3];at_(&a->head,v,h0);a->hh=h0[1]*a->sc;a->fadev=a->fade[0]?1-pv(a->fade):1;float c=cs(a->yaw),n=sn(a->yaw);a->X[0]=c;a->X[1]=0;a->X[2]=-n;a->Zz[0]=n;a->Zz[1]=0;a->Zz[2]=c;}}
static const Fc FC0={0,0,0,1,0,1,{0,0},.1f,0,0,0,1};
static void thing(const char*m,float x,float y,float z,float yaw,float s,float t){int f=fig_id(m);if(f<0)return;float c=cs(yaw),n=sn(yaw),mo[12]={c,0,-n,0,1,0,n,0,c,x,y,z};cube_at(pl,x,z,1);Fc q=FC0;q.tint=t;fig_draw(&FG[f],0,mo,s,pl->h->hy,&q);}
static int grip(const char*m){static const char*g[]={"rapier","candle","cane","cup","pot","bell","glass","pipe","book","sheet"};for(int i=0;i<10;i++)if(!strcmp(g[i],m))return i<1?1:i<6?2:3;return 0;}
static float MOT[90][4];static long tm_[8];
static void view_draw(int m,float foc){begin_view(m,foc);Place*P=pl;PHead*h=P->h;for(int i=0;i<h->np&&i<8;i++)partv[i]=pv(P->pt[i].n);reflon=!m&&h->refl;place_draw(P);
 for(int i=0;i<h->nms;i++){Thing*q=P->ms+i;if(m&&strcmp(q->n,"chand"))continue;thing(q->n,q->x,q->y,q->z,q->yaw,q->s,q->t?q->t:1);}for(int i=0;i<20;i++)if(OB[i].on)thing(OB[i].m,OB[i].x,OB[i].y,OB[i].z,OB[i].yaw,OB[i].s,OB[i].t);
 if(B.specs&&!m)for(int i=0;i<B.specs;i++){float u=i*2.39996f,r=.42f*sqrtf((i+.5f)/60);thing("specs",1.75f+r*cs(u),.745f+.006f*(i%3),3.25f+r*sn(u),i*1.7f,1,1);}
 for(int i=0;i<28;i++){Actor*a=&AT[i];if(!a->on||!a->k||a->fig<0||a->fadev<=.02f)continue;const Who*W=&WHO[a->who];cube_at(P,a->x,a->z,.74f);float mo[12]={a->X[0],0,a->X[2],0,1,0,a->Zz[0],0,a->Zz[2],a->x,a->yy,a->z};Fc f;f.face=1;f.talk=a->talk*(W->st?.6f:1);f.blink=a->shut>NOV?a->shut:W->st?0:sn(a->ph*.83f)>.985f||sn(a->ph*1.31f+2)>.99f?1:0;f.eye=!strcmp(a->pn,"horror")||!strcmp(a->pn,"fist")?1.3f:W->old==2?.8f:1;f.old=W->old;f.hs=W->hs;if(a->lookk){f.look[0]=a->lk[0]*.6f;f.look[1]=-a->lk[1]*.8f;}else{f.look[0]=.25f*sn(a->ph*.7f);f.look[1]=0;}f.iris=W->iris;f.brow=W->brow;f.fem=W->fem;f.em=a->ey;f.tint=a->tint*a->fadev;fig_draw(&FG[a->fig],a->B,mo,a->sc,h->hy,&f);
  for(int k=0;k<2;k++)if(a->hold[k][0]){int g=fig_id(a->hold[k]);if(g<0)continue;const float*G=a->hand[k].m;float R[9];for(int q=0;q<3;q++){R[q*3]=G[q*3]*a->X[0]+G[q*3+2]*a->Zz[0];R[q*3+1]=G[q*3+1];R[q*3+2]=G[q*3]*a->X[2]+G[q*3+2]*a->Zz[2];}float l[3]={.262f*(k?-1:1),.835f,.05f},t[3],v[3];at_(&a->hand[k],l,t);a_w(a,t,v);int ty=grip(a->hold[k]);float M[12];
    #define COL(i,s,j) for(int e=0;e<3;e++)M[(i)*3+e]=(s)*R[(j)*3+e]
    if(ty==1){COL(0,1,0);COL(1,-1,2);COL(2,1,1);}else if(ty==2){float I[9]={1,0,0,0,1,0,0,0,1};memcpy(M,I,36);}else if(ty==3){COL(0,1,0);COL(1,1,2);COL(2,-1,1);}else memcpy(M,R,36);memcpy(M+9,v,12);Fc q=FC0;if(!strcmp(a->hold[k],"candle"))q.em=.12f;fig_draw(&FG[g],0,M,1,h->hy,&q);if(q.em>0&&!m){dot(v[0],v[1]+.225f,v[2],.02f,2.4f,.1f,0);}}}
 if(!m){sky_draw(B.sky[0]*.7f,B.sky[1]*.36f,B.sky[2],B.sky[4]);
  for(int i=0;i<28;i++){Actor*a=&AT[i];if(!a->on||!a->k||a->fadev<=.02f||(isst("tower")&&a->yy<-5)||!strncmp(a->pn,"lie",3))continue;float v[3]={0,.95f,0},w[3];a_w(a,v,w);shade(w[0],a->yy+.018f,w[2],.46f*a->sc,.62f);}
  float fk=pv("faces");if(fk>0)for(int i=0;i<5;i++){float x=3.35f+i*.35f,y=1.55f+.18f*sn(i*2.1f+T*.4f),z=-1.05f+.06f*sn(T+i);halo(x,y,z,.17f,.10f*fk,.32f*fk,0,0,0);halo(x-.036f,y+.02f,z+.02f,.03f,1.3f*fk,0,1,0,0);halo(x+.036f,y+.02f,z+.02f,.03f,1.3f*fk,0,1,0,0);halo(x,y-.06f,z+.02f,.022f,1.3f*fk,0,1,0,0);}
  if(B.hollow){float p[3];for(int i=0;i<3;i++)p[i]=cam.x*(i==0)+cam.y*(i==1)+cam.z*(i==2)+f_[i]*.7f;halo(p[0],p[1],p[2],.27f,.3f,.75f,2,.35f,1);for(int s=-1;s<=1;s+=2)for(int k=0;k<4;k++)halo(p[0]+r_[0]*s*.075f,p[1]+.035f,p[2]+r_[2]*s*.075f,.062f,1,0,1,0,1);}
  if(B.smokeon){float*q=B.smoke;int n=q[4]?q[4]:14;float lw=mx(GW[0],mx(GW[1],GW[2])),lc=mx(GC[0],mx(GC[1],GC[2]));if(n>18)n=18;for(int i=0;i<n;i++){float u=T*(q[5]?q[5]:.12f)+i*.37f;u-=(int)u;float a=i*2.4f,x=q[0]+q[3]*.6f*sn(a+T*.2f)*(.4f+u),y=q[1]+u*1.6f,z=q[2]+q[3]*.6f*cs(a)*(.4f+u),r=q[3]*(.4f+u);halo(x,y,z,r,.55f*(1-u)*mn(1,u*5),0,1,0,0);halo(x,y,z,r,lw*.022f*(1-u),lc*.022f*(1-u),0,0,0);}}
  int k=0;for(int i=0;i<h->nfl;i++){Flame*f=P->fl+i;float v=GW[f->g];if(v<.05f||k++>14)continue;halo(f->x,f->y,f->z,.15f+f->r*4.5f,mn(.4f,.2f*v*mn(1.1f,f->b))*cl((sqrtf((f->x-cam.x)*(f->x-cam.x)+(f->y-cam.y)*(f->y-cam.y)+(f->z-cam.z)*(f->z-cam.z))-.25f)/.9f,0,1),0,0,0,0);}
  for(int i=0;i<28;i++){Actor*a=&AT[i];if(a->on&&a->k)for(int k=0;k<2;k++)if(!strcmp(a->hold[k],"candle")){float l[3]={.262f*(k?-1:1),.835f,.05f},t[3],v[3];at_(&a->hand[k],l,t);a_w(a,t,v);halo(v[0],v[1]+.22f,v[2],.45f,.5f,0,0,0,0);}}}
 /* points of light */
 for(int i=0;i<28;i++){Actor*a=&AT[i];if(!a->on||!a->k||a->fadev<=.02f)continue;int cp=B.sc>0&&im>.4f&&!strncmp(a->n,"copp",4);if(a->gl||cp){const Who*W=&WHO[a->who];for(int s=-1;s<=1;s+=2){/* on the iris itself, wherever it looks */float ix=(s*.031f+(a->lookk?a->lk[0]*.6f:0)*.0065f)*W->hs,iy=1.5f+.112f*W->hs,l[3]={ix,iy,cp?.09f:.078f},t[3],v[3];at_(&a->head,l,t);a_w(a,t,v);if(a->gl)dot(v[0],v[1],v[2],.0045f,.25f*a->gl,.03f,.5f*a->gl);if(cp)dot(v[0],v[1],v[2],.007f,1.1f*im,.06f,0);}}}
 if(B.specs&&B.eyesOn)for(int i=0;i<B.specs;i++){float u=i*2.39996f,r=.42f*sqrtf((i+.5f)/60),x=1.75f+r*cs(u),z=3.25f+r*sn(u);if(sn(T*(1.5f+i%5*.4f)+i*4)>-.7f)for(int s=-1;s<=1;s+=2)dot(x+s*.034f*cs(i*1.7f),.775f,z-s*.034f*sn(i*1.7f),.009f,(B.eyesOn>1?1.7f:.7f)*(.6f+.4f*sn(T*5+i)),.08f,.15f);}
 if(B.eyeb){if(!m)B.eb=B.eyeb>1?mn(1,B.eb+.04f):0;float t=B.eb;for(int s=-1;s<=1;s+=2){float x=mix(2.6f,2.4f,t)+s*.05f,y=mix(.03f,1.25f,t)+.5f*sn(t*3.14f),z=mix(3.5f,4,t);dot(x,y,z,.022f,.35f,.02f,.75f);}}
 for(int i=0;i<h->nfl;i++){Flame*f=P->fl+i;float v=GW[f->g];if(v<.03f)continue;float j=.5f+.5f*sn(T*9+f->x*30)*sn(T*13+f->z*20);dot(f->x+.004f*sn(T*7+f->x*9),f->y+f->r*.4f*j,f->z,f->r*(.8f+.3f*j),mn(3,f->b*1.7f*mn(1.2f,v)),.1f,0);dot(f->x,f->y+f->r*1.1f+f->r*.5f*j,f->z,f->r*.55f,mn(3,f->b*mn(1.2f,v)),.1f,0);}
 for(int i=0;i<220;i++){Spark*s=&SPK[i];if(s->d>0){float q=1-s->t/s->d;dot(s->x,s->y,s->z,s->k==1?.012f:.009f,s->k==1?.1f:1.6f*q,.05f,s->k==1?.9f*q:0);}}
 if(B.fireon){float*F=B.fire;for(int i=0;i<70;i++){float a=i/70.f*TAU-T*F[4],k=1-(i%30)/30.f,x=F[0]+F[3]*cs(a)*r_[0],y=F[1]+F[3]*sn(a),z=F[2]+F[3]*cs(a)*r_[2];if((x-cam.x)*(x-cam.x)+(y-cam.y)*(y-cam.y)+(z-cam.z)*(z-cam.z)>.64f)dot(F[0]+F[3]*cs(a)*r_[0]*(1+.04f*sn(i*9)),F[1]+F[3]*sn(a)*(1+.04f*cs(i*7)),z,.03f*F[3]*(.5f+k),1.8f*k,.05f,0);}}
 if(!m){if(B.snow)for(int i=0;i<180;i++){float u=i*.618f,v=i*.377f,w=T*.5f+i*.13f;u-=(int)u;v-=(int)v;w-=3.6f*fli(w/3.6f);dot(cam.x+(u-.5f)*8,cam.y+1.8f-w,cam.z+(v-.5f)*8,.008f,0,0,.4f);}
  else if(!isst("garden")&&!isst("street")&&!isst("tower")){float lw=mx(GW[0],mx(GW[1],GW[2])),lc=mx(GC[0],mx(GC[1],GC[2]));for(int i=0;i<90;i++){float*q=MOT[i];float y=q[1]-T*.008f*(.4f+q[3]);y-=fli(y);dot(cam.x+(q[0]-.5f)*4,y*2.6f,cam.z+(q[2]-.5f)*4,.003f+.002f*q[3],.13f*lw*(.5f+.5f*sn(T*.8f+q[3]*50)),0,.12f*lc*(.5f+.5f*sn(T*.7f+q[3]*40)));}}}}
static int bar_=0;
static void book_draw(void){if(!pl)return;float fl=1+.05f*sn(T*11)*sn(T*7.3f)+im*.14f*sn(T*1.9f)*sn(T*.7f);for(int g=0;g<3;g++){float k=B.Lg[g][0]>B.Lg[g][1]?fl:1;GW[g]=mx(0,B.Lg[g][0]*k);GC[g]=mx(0,B.Lg[g][1]*(im>.3f?1+.1f*sn(T*.9f+g):1));}fogk=B.fog;hazek=B.fog>0?0:.6f;winw=B.win[0];winc=B.win[1];panea=B.pane[0];paneb=B.pane[1];emk=B.em*(isst("street")?1:mn(1.4f,mx(GW[2],0)*1.2f));people();float foc=FOCK*RW*ZOOM*(1+im*.07f*sn(T*.7f));Uint32 a=SDL_GetTicks();
 if(B.dark<.995f){if(pl->h->refl){view_draw(1,foc);/* a floor is not a mirror: what it shows runs out downwards */int w=RW/2,h=RH/2;for(int y=h-1;y>0;y--)for(int x=0;x<w;x++){u32 p=rfb[y*w+x],q=rfb[(y-1)*w+x];rfb[y*w+x]=((p>>1)&0x7fff7fff)+((q>>1)&0x7fff7fff);}for(int y=1;y<h;y++)for(int x=0;x<w;x++){u32 p=rfb[y*w+x],q=rfb[(y-1)*w+x];rfb[y*w+x]=((p>>1)&0x7fff7fff)+((q>>1)&0x7fff7fff);}}view_draw(0,foc);}
 Uint32 b=SDL_GetTicks();tm_[0]+=b-a;if(B.curt&&B.fm<.5f)curtain(T,mx(.4f,pv("gap")*62),(B.w.on&&!strcmp(B.w.k,"hold")&&!strcmp(B.w.a[3],"hush")&&key.a?.2f:1.1f)+shake_*7,flash_);Post o={0};o.im=im;o.black=B.dark;o.flash=flash_;o.iris=B.lens>0?.47f:0;o.dim=1;o.bar=bar_;post(&o);tm_[1]+=SDL_GetTicks()-b;tm_[2]++;}
static void book_init(void){for(int i=0;i<90;i++)for(int k=0;k<4;k++)MOT[i][k]=hsh(i,k+40);}
