/* r3d.h - the picture: rooms with baked light, people with bones, light that glows, and the black, white and amber finish.
 * Everything is drawn by the processor. Two lights are kept apart per pixel: w (lamplight) and c (cold light); 4096 = 1.0.
 * No libm except sqrtf: the FunKey's sin, floor and exp are unreliable. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define SC 240
#define ONE 4096.f
typedef uint32_t u32;typedef uint16_t u16;typedef uint8_t u8;
/* ---- maths */
static inline int fli(float x){int i=(int)x;return i>x?i-1:i;}
static inline float mn(float a,float b){return a<b?a:b;}static inline float mx(float a,float b){return a>b?a:b;}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;}static inline float ab(float x){return x<0?-x:x;}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline float ease(float t){t=cl(t,0,1);return t*t*(3-2*t);}
static inline float sst(float a,float b,float x){return ease((x-a)/(b-a));}
#define PI 3.14159265f
#define TAU 6.28318531f
static float sintab[1026],exptab[1026];
static void math_init(void){double s=0,c=1,a=6.283185307179586/1024,a2=a*a,ds=a*(1-a2/6*(1-a2/20)),dc=1-a2/2*(1-a2/12*(1-a2/30));for(int i=0;i<=1025;i++){sintab[i]=(float)s;double t=s*dc+c*ds;c=c*dc-s*ds;s=t;}
 double e=1,k=1-1./128+1./32768-1./12582912;for(int i=0;i<=1025;i++){exptab[i]=(float)e;e*=k;}}
static inline float sn(float a){float p=a*162.97466f;int i=fli(p);float f=p-i;i&=1023;return sintab[i]+(sintab[i+1]-sintab[i])*f;}
static inline float cs(float a){return sn(a+1.57079633f);}
static inline float ex(float x){/* e^-x, x>=0 */if(x>=7.99f)return 0;if(!(x>0))return 1;float p=x*128;int i=(int)p;float f=p-i;return exptab[i]+(exptab[i+1]-exptab[i])*f;}
static float at2(float y,float x){float a=ab(x),b=ab(y),m=mx(a,b);if(m<1e-12f)return 0;float t=mn(a,b)/m,s=t*t,r=((-.0464964749f*s+.15931422f)*s-.327622764f)*s*t+t;if(b>a)r=1.57079637f-r;if(x<0)r=PI-r;return y<0?-r:r;}
static inline float wn(float a){return a-TAU*fli(a/TAU+.5f);}
static inline float hyp(float a,float b){return sqrtf(a*a+b*b);}
static float asn(float x){x=cl(x,-1,1);return at2(x,sqrtf(1-x*x));}
static u32 rs_=12345;static float rnd(void){rs_=rs_*1664525u+1013904223u;return (rs_>>8)*(1.f/16777216.f);}
static inline float hsh(int a,int b){u32 h=(u32)a*374761393u+(u32)b*668265263u;h=(h^(h>>13))*1274126177u;h^=h>>16;return (h&0xffff)*(1.f/65536.f);}
static inline float vns(float x,float y){int i=fli(x),j=fli(y);float f=x-i,g=y-j;f=f*f*(3-2*f);g=g*g*(3-2*g);return mix(mix(hsh(i,j),hsh(i+1,j),f),mix(hsh(i,j+1),hsh(i+1,j+1),f),g);}
/* ---- files that come with the game */
static char gdir[300]="";
static u8*slurp(const char*n,int*len){char p[400];snprintf(p,sizeof p,"%s%s",gdir,n);FILE*f=fopen(p,"rb");if(!f){fprintf(stderr,"no %s\n",p);return 0;}fseek(f,0,SEEK_END);long z=ftell(f);fseek(f,0,SEEK_SET);u8*d=malloc(z+8);if(d){z=fread(d,1,z,f);memset(d+z,0,8);}fclose(f);if(len)*len=z;return d;}
/* ---- tiles */
typedef struct{int w,h,n;float am,sh;const u8*l[10];}Tex;static Tex TX[48];static int ntx;static u8 nz8[64*64];
static void tex_load(void){u8*d=slurp("data/tex.bin",0),*p=d;ntx=*(u32*)p;p+=4;for(int i=0;i<ntx;i++){Tex*t=&TX[i];u16*h=(u16*)p;t->w=h[0];t->h=h[1];t->n=h[2];t->am=*(float*)(p+8);t->sh=*(float*)(p+12);p+=16;u8*q=p;for(int k=0;k<t->n;k++){t->l[k]=q;q+=(t->w>>k)*(t->h>>k);}p=d+(((q-d)+3)&~3);}
 for(int y=0;y<64;y++)for(int x=0;x<64;x++){float v=0,a=.62f;for(int o=0;o<2;o++){int P=o?32:16;float X=x*P/64.f,Y=y*P/64.f;int i=X,j=Y;float f=X-i,g=Y-j;f=f*f*(3-2*f);g=g*g*(3-2*g);v+=a*mix(mix(hsh(i%P,j%P+o*99),hsh((i+1)%P,j%P+o*99),f),mix(hsh(i%P,(j+1)%P+o*99),hsh((i+1)%P,(j+1)%P+o*99),f),g);a=.38f;}nz8[y*64+x]=cl(v,0,1)*255;}}
/* ---- a place */
#pragma pack(push,1)
typedef struct{float o[3],u[3],w[3],ua,ub,va,vb,u0,v0;u16 lx,ly,lw,lh;u8 t,k,part;int8_t pic;}Face;
typedef struct{char n[12];float p[3];int ax;float r,m[3];}Part;
typedef struct{int g;float x,y,z,r,b;}Flame;
typedef struct{char n[12];float x,y,z,yaw,s,t;}Thing;
typedef struct{char n[12];u16 nf,np,nfl,nms,lw,lh,refl,npath;float gx,gz,g;int nx,nz,ww,wh;float hy[3];}PHead;
#pragma pack(pop)
typedef struct{char n[12];u8*d;PHead*h;Face*f;Part*pt;Flame*fl;Thing*ms;float*path;u8*pr,*wk,*lm;float*fc;}Place;
static int place_load(Place*P,const char*n){char q[60];snprintf(q,sizeof q,"data/p_%s.bin",n);u8*d=slurp(q,0),*p=d;if(!d)return 0;memset(P,0,sizeof*P);snprintf(P->n,12,"%s",n);P->d=d;P->h=(PHead*)p;PHead*h=P->h;p+=sizeof(PHead);P->f=(Face*)p;p+=h->nf*sizeof(Face);P->pt=(Part*)p;p+=h->np*sizeof(Part);P->fl=(Flame*)p;p+=h->nfl*sizeof(Flame);P->ms=(Thing*)p;p+=h->nms*sizeof(Thing);P->path=(float*)p;p+=h->npath*12;P->pr=p;p+=h->nx*h->nz*54;p=d+(((p-d)+3)&~3);P->wk=p;p+=h->ww*h->wh;p=d+(((p-d)+3)&~3);P->lm=p;
 P->fc=malloc(h->nf*16);for(int i=0;i<h->nf;i++){Face f;memcpy(&f,P->f+i,sizeof f);float a=f.u[1]*f.w[2]-f.u[2]*f.w[1],b=f.u[2]*f.w[0]-f.u[0]*f.w[2],c=f.u[0]*f.w[1]-f.u[1]*f.w[0],l=sqrtf(a*a+b*b+c*c);if(l<1e-9f)l=1;P->fc[i*4]=a/l;P->fc[i*4+1]=b/l;P->fc[i*4+2]=c/l;P->fc[i*4+3]=(a*f.o[0]+b*f.o[1]+c*f.o[2])/l;}return 1;}
static Place*fblp;static void place_free(Place*P){if(fblp==P)fblp=0;free(P->d);free(P->fc);memset(P,0,sizeof*P);}
static int floor_at(Place*P,float x,float z,float*y){PHead*h=P->h;int i=fli((x-h->gx)/.125f+.5f),j=fli((z-h->gz)/.125f+.5f);if(i<0||j<0||i>=h->ww||j>=h->wh)return 0;int v=P->wk[j*h->ww+i];if(v==255)return 0;*y=v/20.f-2;return 1;}
/* ---- people and things */
#pragma pack(push,1)
typedef struct{int16_t p[3];int8_t n[3];u8 a,b,w,al;u8 z[3];}FV;
#pragma pack(pop)
typedef struct{float s;int nv,nt;FV*v;u16*t;}Lod;typedef struct{char n[12];int nl;Lod l[2];float R;}Fig;static Fig FG[48];static int nfg;
static void figs_load(void){u8*d=slurp("data/figs.bin",0),*p=d;nfg=*(u32*)p;p+=4;for(int i=0;i<nfg;i++){Fig*F=&FG[i];memcpy(F->n,p,12);F->nl=*(u32*)(p+12);p+=16;for(int k=0;k<F->nl;k++){Lod*L=&F->l[k];L->s=*(float*)p;L->nv=*(u32*)(p+4);L->nt=*(u32*)(p+8);p+=12;L->v=(FV*)p;p+=L->nv*sizeof(FV);L->t=(u16*)p;p+=L->nt*6;p=d+(((p-d)+3)&~3);}}}
static int fig_id(const char*n){for(int i=0;i<nfg;i++)if(!strcmp(FG[i].n,n))return i;return -1;}
/* ---- the picture being made */
static int RW=SC,RH=SC;static float zb[SC*SC];static u32 cb[SC*SC];static u32 rfb[(SC/2)*(SC/2)];
static float *Z_=zb;static u32*C_=cb;static int BW=SC,BH=SC,mir=0;
static float cx_,cy_,cz_,F_[3],R_[3],U_[3],FO,HX,HY; /* camera, axes, focal length in pixels, middle */
static struct{float x,y,z,yaw,pitch;}cam;static float f_[3],r_[3],u_[3];
static void basis(void){float c=cs(cam.pitch),s=sn(cam.pitch),a=sn(cam.yaw),b=cs(cam.yaw);f_[0]=a*c;f_[1]=s;f_[2]=b*c;r_[0]=-b;r_[1]=0;r_[2]=a;u_[0]=r_[1]*f_[2]-r_[2]*f_[1];u_[1]=r_[2]*f_[0]-r_[0]*f_[2];u_[2]=r_[0]*f_[1]-r_[1]*f_[0];}
static float GW[3],GC[3],fogk,fogw,fogc,hazek,winw=.5f,winc,panea,paneb=.1f,emk=1,glk=1,dang=1,Tm;static float sun_[4],rubyg=0;static u8 pics[12][128*128*3];
static void begin_view(int m,float foc){mir=m;if(m){BW=RW/2;BH=RH/2;C_=rfb;foc*=.5f;}else{BW=RW;BH=RH;C_=cb;}Z_=zb;FO=foc;HX=BW*.5f;HY=BH*.5f;float s=m?-1:1;cx_=cam.x;cy_=cam.y*s;cz_=cam.z;for(int i=0;i<3;i++){float q=i==1?s:1;F_[i]=f_[i]*q;R_[i]=r_[i]*q;U_[i]=u_[i]*q;}memset(Z_,0,BW*BH*4);memset(C_,0,BW*BH*4);
 fogc=(GC[0]*.35f+GC[1]*.5f+GC[2]*.1f)*.42f;fogw=GW[0]*.08f+GW[1]*.12f;}
static inline u32 pk(float w,float c){int a=w*ONE,b=c*ONE;a=a<0?0:a>65535?65535:a;b=b<0?0:b>65535?65535:b;return a|(u32)b<<16;}
static inline u32 addp(u32 a,u32 b){u32 w=(a&0xffff)+(b&0xffff),c=(a>>16)+(b>>16);return (w>65535?65535:w)|(c>65535?65535:c)<<16;}
/* light of this moment: the three lamps of the place mixed into one pair per texel */
static u16*lmc;static int lmn;static float lmg[6]={-1};static Place*lmp;
static void light_mix(Place*P){int n=P->h->lw*P->h->lh;float g[6]={GW[0],GW[1],GW[2],GC[0],GC[1],GC[2]};float d=0;for(int i=0;i<6;i++)d=mx(d,ab(g[i]-lmg[i])/(.03f+ab(lmg[i])));if(lmp==P&&d<.012f)return;if(lmn<n){free(lmc);lmc=malloc(n*4+16);lmn=n;}lmp=P;memcpy(lmg,g,sizeof g);
 /* (v/255)^2*4*g, kept as 2048 = 1.0 */u32 k[6];for(int i=0;i<6;i++)k[i]=(u32)(cl(g[i],0,8)*(4.f*2048/65025)*4096);const u8*restrict s=P->lm;u16*restrict o=lmc;
 for(int i=0;i<n;i++){u32 a=s[i*3]*s[i*3],b=s[i*3+1]*s[i*3+1],c=s[i*3+2]*s[i*3+2];u32 w=(a>>2)*(k[0]>>2)+(b>>2)*(k[1]>>2)+(c>>2)*(k[2]>>2),q=(a>>2)*(k[3]>>2)+(b>>2)*(k[4]>>2)+(c>>2)*(k[5]>>2);w>>=8;q>>=8;o[i*2]=w>65535?65535:w;o[i*2+1]=q>65535?65535:q;}}
/* ---- flat faces */
static short xl_[SC+2],xr_[SC+2];
typedef struct{float x,y,z;}V3;
static int nearclip(V3*a,int n,V3*o){int m=0;const float N=.045f;for(int i=0;i<n;i++){V3 p=a[i],q=a[(i+1)%n];int A=p.z>=N,B=q.z>=N;if(A)o[m++]=p;if(A!=B){float t=(N-p.z)/(q.z-p.z);o[m++]=(V3){p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,N};}}return m;}
static int polyspan(V3*p,int n,int*y0,int*y1){float sx[8],sy[8],a=1e9,b=-1e9,l=1e9,r=-1e9;for(int i=0;i<n;i++){float k=FO/p[i].z;sx[i]=HX+p[i].x*k;sy[i]=HY-p[i].y*k;a=mn(a,sy[i]);b=mx(b,sy[i]);l=mn(l,sx[i]);r=mx(r,sx[i]);}if(b<=0||a>=BH||r<=0||l>=BW)return 0;
 int Y0=a<=0?0:fli(a+.5f),Y1=b>=BH?BH:fli(b+.5f);if(Y0>=Y1)return 0;for(int y=Y0;y<Y1;y++){xl_[y]=BW;xr_[y]=0;}static float L[SC+2],R[SC+2];for(int y=Y0;y<Y1;y++){L[y]=1e9;R[y]=-1e9;}
 for(int i=0;i<n;i++){int j=(i+1)%n;float x0=sx[i],q0=sy[i],x1=sx[j],q1=sy[j];if(q0>q1){float t=x0;x0=x1;x1=t;t=q0;q0=q1;q1=t;}int e0=q0<=Y0?Y0:fli(q0+.5f),e1=q1>=Y1?Y1:fli(q1+.5f);if(e0>=e1)continue;float k=(x1-x0)/(q1-q0),x=x0+(e0+.5f-q0)*k;for(int y=e0;y<e1;y++){if(x<L[y])L[y]=x;if(x>R[y])R[y]=x;x+=k;}}
 for(int y=Y0;y<Y1;y++){float a_=L[y]-.06f,b_=R[y]+.06f;xl_[y]=a_<=0?0:a_>=BW?BW:fli(a_+.5f);xr_[y]=b_>=BW?BW:b_<=0?0:fli(b_+.5f);}*y0=Y0;*y1=Y1;return 1;}
static long st_px,st_sp,st_tr;static int reflon;
static inline float bend(float z){z-=13;return z>0?z*z*.075f:0;}
static void face_draw(Place*P,Face*fp,const float*nn,const float*pm){Face f=*fp;float n[3]={nn[0],nn[1],nn[2]};
 if(pm){/* turned about a hinge or pushed aside: 3x3, then moved */for(int q=0;q<3;q++){float*v=q==0?f.o:q==1?f.u:f.w,a=v[0]-(q?0:pm[9]),b=v[1]-(q?0:pm[10]),c=v[2]-(q?0:pm[11]);v[0]=pm[0]*a+pm[1]*b+pm[2]*c+(q?0:pm[9]+pm[12]);v[1]=pm[3]*a+pm[4]*b+pm[5]*c+(q?0:pm[10]+pm[13]);v[2]=pm[6]*a+pm[7]*b+pm[8]*c+(q?0:pm[11]+pm[14]);}float a=n[0],b=n[1],c=n[2];n[0]=pm[0]*a+pm[1]*b+pm[2]*c;n[1]=pm[3]*a+pm[4]*b+pm[5]*c;n[2]=pm[6]*a+pm[7]*b+pm[8]*c;
  if(pm[14]!=0){/* what drives along the line follows its curve */float z=f.o[2],b0=bend(z);f.u[0]+=bend(z+f.u[2])-b0;f.w[0]+=bend(z+f.w[2])-b0;f.o[0]+=b0;n[0]=f.u[1]*f.w[2]-f.u[2]*f.w[1];n[1]=f.u[2]*f.w[0]-f.u[0]*f.w[2];n[2]=f.u[0]*f.w[1]-f.u[1]*f.w[0];float l=1/(sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])+1e-9f);n[0]*=l;n[1]*=l;n[2]*=l;}}
 float ox=f.o[0]-cx_,oy=f.o[1]-cy_,oz=f.o[2]-cz_;float fac=n[0]*ox+n[1]*oy+n[2]*oz;if(fac>=0)return;
 if(mir&&f.o[1]+mx(f.u[1],0)+mx(f.w[1],0)<.02f)return;
 #define VT(o,a,b,c) o.x=(a)*R_[0]+(b)*R_[1]+(c)*R_[2];o.y=(a)*U_[0]+(b)*U_[1]+(c)*U_[2];o.z=(a)*F_[0]+(b)*F_[1]+(c)*F_[2]
 V3 O,U,W;VT(O,ox,oy,oz);VT(U,f.u[0],f.u[1],f.u[2]);VT(W,f.w[0],f.w[1],f.w[2]);
 V3 p[8],q[8];p[0]=O;p[1]=(V3){O.x+U.x,O.y+U.y,O.z+U.z};p[2]=(V3){p[1].x+W.x,p[1].y+W.y,p[1].z+W.z};p[3]=(V3){O.x+W.x,O.y+W.y,O.z+W.z};
 {float tx=HX/FO,ty=HY/FO;int A=15,B=0;for(int i=0;i<4;i++){float z=p[i].z;int c=(p[i].x>z*tx)|(p[i].x<-z*tx)<<1|(p[i].y>z*ty)<<2|(p[i].y<-z*ty)<<3;A&=c;B|=z<.045f;}if(A)return;int m=4;V3*g=p;if(B){m=nearclip(p,4,q);g=q;if(m<3)return;}int y0,y1;if(!polyspan(g,m,&y0,&y1))return;
 V3 A_={W.y*O.z-W.z*O.y,W.z*O.x-W.x*O.z,W.x*O.y-W.y*O.x},B_={O.y*U.z-O.z*U.y,O.z*U.x-O.x*U.z,O.x*U.y-O.y*U.x},C={U.y*W.z-U.z*W.y,U.z*W.x-U.x*W.z,U.x*W.y-U.y*W.x};float oc=O.x*C.x+O.y*C.y+O.z*C.z;if(ab(oc)<1e-12f)return;float ioc=1/oc,ifo=1/FO;
 /* a = A.d/C.d, b = B.d/C.d, 1/z = C.d/(O.C) with d = the ray through the pixel */
 if(f.k==8)ioc*=.9985f;/* what lies on top wins from the thin sides under it */float dzx=C.x*ifo*ioc,dax=A_.x*ifo*ioc,dbx=B_.x*ifo*ioc;const Tex*t=f.t<48?&TX[f.t]:0;int kind=f.k;
 int lvl=0;float zc=0;for(int i=0;i<4;i++)zc=mx(zc,p[i].z);
 float lU=sqrtf(U.x*U.x+U.y*U.y+U.z*U.z)+1e-9f,lW=sqrtf(W.x*W.x+W.y*W.y+W.z*W.z)+1e-9f,dens=t?mx(mx(ab(f.ua)/lU,ab(f.ub)/lW),mx(ab(f.va)/lU,ab(f.vb)/lW)):0;
 float am=t?t->am:0;int isfl=n[1]>.9f&&P->h->refl&&reflon&&!mir&&f.o[1]<.05f&&t&&t->sh>.3f;
 const u16*lm=lmc;int LW=P->h->lw;float lx0=f.lx,ly0=f.ly,lwx=f.lw-1,lhy=f.lh-1;if(kind==5){f.u0+=Tm*.35f*t->w/5;}
 float cn=ab(fac)/sqrtf(ox*ox+oy*oy+oz*oz+1e-6f);cn=mx(cn,.06f);float adj=1/sqrtf(cn);
 for(int y=y0;y<y1;y++){int x=xl_[y],xe=xr_[y];if(x>=xe)continue;float dy=(HY-(y+.5f))*ifo,dx=(x+.5f-HX)*ifo;float iz=(C.x*dx+C.y*dy+C.z)*ioc,na=(A_.x*dx+A_.y*dy+A_.z)*ioc,nb=(B_.x*dx+B_.y*dy+B_.z)*ioc;float*zp=Z_+y*BW;u32*cp=C_+y*BW;
  /* skip what is hidden from the start of the row */while(x<xe&&zp[x]>=iz){x++;iz+=dzx;na+=dax;nb+=dbx;}if(x>=xe)continue;
  float z=1/(iz>1e-6f?iz:1e-6f),a=cl(na*z,0,1),b=cl(nb*z,0,1);
  float U0=0,V0=0,W0,C0,aw0,ac0;
  #define LITE(a,b,z,LWo,LCo,AW,AC) {float X=lx0+(a)*lwx,Y=ly0+(b)*lhy;int i=X,j=Y;float g=X-i,h=Y-j;const u16*s=lm+(j*LW+i)*2;float w0=s[0]+(s[2]-(float)s[0])*g,c0=s[1]+(s[3]-(float)s[1])*g;const u16*s2=(h>0)?s+LW*2:s;float w1=s2[0]+(s2[2]-(float)s2[0])*g,c1=s2[1]+(s2[3]-(float)s2[1])*g;LWo=(w0+(w1-w0)*h)*(1.f/2048);LCo=(c0+(c1-c0)*h)*(1.f/2048);AW=0;AC=.0072f*hazek*(1-ex((z)*.09f));\
    if(fogk>0){float q=ex((z)*fogk);LWo*=q;LCo*=q;AW=AW*q+fogw*(1-q);AC=AC*q+fogc*(1-q);}}
  LITE(a,b,z,W0,C0,aw0,ac0);if(t){U0=f.u0+a*f.ua+b*f.ub;V0=f.v0+a*f.va+b*f.vb;}
  if(t){float q=dens*z*ifo*adj*.8f;lvl=0;while(q>1&&lvl<t->n-1){q*=.5f;lvl++;}}
  while(x<xe){int m=16-(x&15);if(m>xe-x)m=xe-x;float e=m;float iz1=iz+dzx*e,na1=na+dax*e,nb1=nb+dbx*e,z1=1/(iz1>1e-6f?iz1:1e-6f),a1=cl(na1*z1,0,1),b1=cl(nb1*z1,0,1),W1,C1,aw1,ac1;st_sp++;LITE(a1,b1,z1,W1,C1,aw1,ac1);float im=m==16?.0625f:1/e;
   if(kind>=6){/* a lit window, the red lamp, a hole */float g0=kind==6?glk*.95f*(.92f+.08f*sn(Tm*9+f.o[0]*7)):kind==7?dang*(1.2f+.12f*sn(Tm*7)*sn(Tm*3.1f)):0;for(int i=0;i<m;i++,iz+=dzx)if(iz>zp[x+i]){zp[x+i]=iz;float qb=b+(b1-b)*i*im,g=kind==6?g0*(.55f+.6f*qb):g0;cp[x+i]=pk(g+W0*.05f+aw0*.3f,C0*.05f+ac0*.3f);}}
   else if(kind==1||kind==3){/* a window: night, or someone's light */for(int i=0;i<m;i++,iz+=dzx)if(iz>zp[x+i]){zp[x+i]=iz;float qa=a+(a1-a)*i*im,qb=b+(b1-b)*i*im;if(kind==3)cp[x+i]=pk(W0*.03f+winw,C0*.03f+winc*(.3f+.7f*qb));else{float s=.5f+.5f*sn(qa*7+sn(qb*9));cp[x+i]=pk(panea*(.8f+.3f*qb),paneb*(.5f+.6f*qb+.2f*s));}}}
   else if(kind==2){const u8*pc=pics[(f.pic-1)&15];float w=W0+W1,c=C0+C1;w*=.5f;c*=.5f;for(int i=0;i<m;i++,iz+=dzx)if(iz>zp[x+i]){zp[x+i]=iz;int qa=(a+(a1-a)*i*im)*127.9f,qb=(1-(b+(b1-b)*i*im))*127.9f;const u8*s=pc+(qb*128+qa)*3;float A=s[0]*(1/255.f);cp[x+i]=pk(w*A+s[2]*(.8f/255)+aw0,c*A+s[1]*(.5f/255)+ac0);}}
   else{float U1=f.u0+a1*f.ua+b1*f.ub,V1=f.v0+a1*f.va+b1*f.vb;float ks=1.f/(1<<lvl);int us=U0*ks*65536.f,vs=V0*ks*65536.f,du=(U1-U0)*ks*65536.f*im,dv=(V1-V0)*ks*65536.f*im;int tw=t->w>>lvl,mu=tw-1,mv=(t->h>>lvl)-1,sh=0;while((1<<sh)<tw)sh++;const u8*tx=t->l[lvl];
    if(kind==4){float g=emk*am*(ONE/255);int gg=g*256;for(int i=0;i<m;i++,iz+=dzx,us+=du,vs+=dv)if(iz>zp[x+i]){zp[x+i]=iz;int A=tx[((vs>>16&mv)<<sh)+(us>>16&mu)];int w=A*gg>>8;cp[x+i]=(w>65535?65535:w)|(u32)(w>>5)<<16;}}
    else{const float K=ONE*128/255;float k0=am*K;int lw=cl(W0,0,9)*k0,lc=cl(C0,0,9)*k0,dw=(cl(W1,0,9)*k0-lw)*im,dc=(cl(C1,0,9)*k0-lc)*im;int ax=aw0*ONE*128,ay=ac0*ONE*128,dax_=(aw1-aw0)*ONE*128*im,day_=(ac1-ac0)*ONE*128*im;
     if(isfl){float vy=ab(cam.y-f.o[1])*iz*.9f;vy=mn(vy,1);float fr=(.12f+.7f*(1-vy)*(1-vy)*(1-vy))*1.15f*t->sh;int fq=fr*256;const u32*rb=rfb+(y>>1)*(BW/2);int wob=t->am<.2f?(int)(2.4f*sn(Tm*2.1f+(y+.5f-HY)*.55f)*sn(Tm*.9f+y*.13f)+2.5f)-2:0;for(int i=0;i<m;i++,iz+=dzx,us+=du,vs+=dv,lw+=dw,lc+=dc)if(iz>zp[x+i]){zp[x+i]=iz;int A=tx[((vs>>16&mv)<<sh)+(us>>16&mu)];u32 w=(A*lw)>>7,c=(A*lc)>>7;int X=((x+i)>>1)+((A>>5)&1)+wob;X=X<0?0:X>=BW/2?BW/2-1:X;u32 r=rb[X];w+=((r&0xffff)*fq)>>8;c+=((r>>16)*fq)>>8;cp[x+i]=(w>65535?65535:w)|(c>65535?65535:c)<<16;}}
     else if(kind==5){int gc=(.3f*1.6f*(GC[0]*.4f+GC[1]*.4f+GC[2]*.8f))*ONE/110*16,gw=.25f*1.6f*GW[0]*ONE/110*16;for(int i=0;i<m;i++,iz+=dzx,us+=du,vs+=dv,lw+=dw,lc+=dc)if(iz>zp[x+i]){zp[x+i]=iz;int A=tx[((vs>>16&mv)<<sh)+(us>>16&mu)];int s=A-150;s=s<0?0:s;u32 w=((A*lw)>>7)+(s*gw>>4),c=((A*lc)>>7)+(s*gc>>4);cp[x+i]=w|c<<16;}}
     else{float*zq=zp+x;u32*cq=cp+x;for(int i=0;i<m;i++,iz+=dzx){if(iz>zq[i]){zq[i]=iz;int A=tx[((vs>>16&mv)<<sh)+(us>>16&mu)];cq[i]=(u32)((A*lw+ax)>>7)|(u32)((A*lc+ay)>>7)<<16;}us+=du;vs+=dv;lw+=dw;lc+=dc;ax+=dax_;ay+=day_;}}}
    U0=U1;V0=V1;}
   st_px+=m;x+=m;iz=iz1;na=na1;nb=nb1;a=a1;b=b1;z=z1;W0=W1;C0=C1;aw0=aw1;ac0=ac1;}}}
}
static float partv[8]; /* how far each hinged part is */
#define MXF 11200
static float*fbl; /* per face: middle and radius */static Place*fblp;static int fbln;
static void place_draw(Place*P){light_mix(P);PHead*h=P->h;/* near things first, so that what is hidden costs little */static u16 od[MXF];static u8 bk[MXF];int cnt[66]={0};int N=h->nf>MXF?MXF:h->nf;
 if(fblp!=P){fblp=P;if(fbln<N){free(fbl);fbl=malloc(N*16);fbln=N;}for(int i=0;i<N;i++){Face f;memcpy(&f,P->f+i,sizeof f);float*o=fbl+i*4,e=0,g=0;for(int k=0;k<3;k++){o[k]=f.o[k]+(f.u[k]+f.w[k])*.5f;float a=f.u[k]+f.w[k],b=f.u[k]-f.w[k];e+=a*a;g+=b*b;}o[3]=sqrtf(mx(e,g))*.5f;}}
 float tx=HX/FO,ty=HY/FO,ax=sqrtf(1+tx*tx),ay=sqrtf(1+ty*ty),small=.32f/FO;
 for(int i=0;i<N;i++){const float*n=P->fc+i*4,*o=fbl+i*4;int part=P->f[i].part;float X=o[0]-cx_,Y=o[1]-cy_,Z=o[2]-cz_,r=o[3];bk[i]=255;if(!part){if(n[0]*cx_+n[1]*cy_+n[2]*cz_-n[3]<=0)continue;float z=X*F_[0]+Y*F_[1]+Z*F_[2];if(z<-r)continue;float x=ab(X*R_[0]+Y*R_[1]+Z*R_[2]);if(x-z*tx>r*ax)continue;float y=ab(X*U_[0]+Y*U_[1]+Z*U_[2]);if(y-z*ty>r*ay)continue;if(r<z*small)continue;}
  float d=sqrtf(X*X+Y*Y+Z*Z);int b=d<10?(int)(d*3):30+(int)((d-10)*.6f);if(b>62)b=62;bk[i]=b;cnt[b+1]++;}for(int i=1;i<64;i++)cnt[i]+=cnt[i-1];int tot=0;for(int i=0;i<N;i++)if(bk[i]!=255){od[cnt[bk[i]]++]=i;tot++;}
 float pm[8][15];for(int i=0;i<h->np&&i<7;i++){Part*q=P->pt+i;float k=partv[i],g=q->r*k,c=cs(g),s=sn(g);float*m=pm[i+1];memset(m,0,60);if(q->ax){m[0]=c;m[2]=s;m[4]=1;m[6]=-s;m[8]=c;}else{m[0]=1;m[4]=c;m[5]=-s;m[7]=s;m[8]=c;}for(int j=0;j<3;j++){m[9+j]=q->p[j];m[12+j]=q->m[j]*k;}}
 for(int i=0;i<tot;i++){Face*f=P->f+od[i];int p=f->part;if(p&&partv[p-1]>=9)continue;face_draw(P,f,P->fc+od[i]*4,p?pm[p]:0);}}
/* ---- bodies. a bone is 12 numbers: three columns and a place */
typedef struct{float m[12];}M34;
typedef struct{int face;float talk,blink,eye,old,hs,look[2],iris,brow,fem,em,tint,gold;}Fc;
typedef struct{float x,y,iz,w,c,u,v,r[3];}SV;static SV sv_[2600];static float AC[3][6][2];
static void cube_at(Place*P,float x,float z,float k){PHead*h=P->h;float fx=cl((x-h->gx)/h->g,0,h->nx-1.001f),fz=cl((z-h->gz)/h->g,0,h->nz-1.001f);int i=fx,j=fz;float a=fx-i,b=fz-j;float q[4]={(1-a)*(1-b),a*(1-b),(1-a)*b,a*b};int I[4]={i,i+1,i,i+1},J[4]={j,j,j+1,j+1};for(int H=0;H<3;H++)for(int d=0;d<6;d++){float w=0,c=0;for(int e=0;e<4;e++){const u8*o=P->pr+((H*h->nz+J[e])*h->nx+I[e])*18+d*3;for(int g=0;g<3;g++){float s=o[g]*o[g]*(4.f/65025)*q[e];w+=s*GW[g];c+=s*GC[g];}}AC[H][d][0]=w*k;AC[H][d][1]=c*k;}}
static inline float fns(float x,float y){return nz8[(((int)y)&63)*64+(((int)x)&63)]*(1/255.f);}
/* the face is painted on the skin, by where a point lies on the resting head */
static inline float facepx(const float*r,const Fc*f,float*e){float A=1;if(r[1]>1.52f&&(r[2]<.028f||(r[1]-1.5f)>.168f*f->hs)){float q=ab(r[2]+.02f)>ab(r[0])?r[0]*620:r[2]*620;A*=.55f+.85f*fns(q+200,r[1]*90);return A;}
 float ih=1/f->hs,x=r[0]*ih,y=(r[1]-1.5f)*ih+1.5f,z=r[2]*ih,ax=ab(x);if(z>.035f&&y>1.5f&&y<1.68f&&ax<.062f){float s=x<0?-1:1,dx=ax-.031f,dy=y-1.612f;float op=mix(1,.08f,f->blink)*f->eye;float rr=dx*dx*4328.f+dy*dy/(7.744e-5f*op*op+1e-7f);
   if(rr<1){float lx=x-s*.031f-f->look[0]*.0065f,ly=dy-f->look[1]*.004f,ir=lx*lx+ly*ly;A=-.72f;if(ir<5.2e-5f)A=-f->iris;if(ir<1.22e-5f)A=-.02f;lx-=.0025f;ly-=.0028f;if(lx*lx+ly*ly<3.4e-6f)*e=.35f;return A;}else if(rr<1.7f+f->fem*.5f&&dy>-.002f)A*=.28f;else if(rr<2.2f)A*=.72f;
   float by=y-1.632f-f->brow*(.02f-ax)*.35f-.002f*f->old;if(ab(by)<.0024f+.002f*f->old+.0018f*(1-f->fem)&&ax>.012f&&ax<.052f)A*=f->old>1.5f?1.25f:.34f;
   float my=y-1.5505f,mw=.021f-.006f*f->fem,mh=.0016f+.0075f*f->talk;if(z>.05f&&x*x/(mw*mw)+my*my/(mh*mh)<1)return -.05f;
   if(f->old>.5f&&z>.03f){float cr=ab(ax-.034f-(1.575f-y)*.35f);if(y>1.54f&&y<1.585f&&cr<.0025f)A*=.68f;if(y>1.65f){float q=y*90;q-=(int)q;if(ab(q-.5f)<.12f)A*=.85f;}}}return A;}
/* the gilded clothes: quilted cloth, a collar, buttons, a hem */
static inline float goldpx(const float*r){float y=r[1],ax=ab(r[0]);if(y>1.475f||y<.60f||(ax>.215f&&y<.905f))return 1;float u=(ax>.17f?r[2]*1.2f:r[0])*15,v=y*15,p=u+v,q=u-v,k=1;p-=fli(p);q-=fli(q);if(y>1.06f){float e=mn(ab(p-.5f),ab(q-.5f));k=e<.10f?.5f+e*5:1;}if(y>1.408f&&y<1.425f)k=.25f;if(y<.665f&&y>.62f)k=.35f;if(y>1.075f&&y<1.41f&&r[2]>.02f&&ax<.030f){k=.62f;float b=y*17;b=(b-fli(b)-.5f)/17;if(r[0]*r[0]+b*b<1.6e-4f)k=1.7f;}if(ax>.215f&&y<.94f)k=1.3f;return k;}
static int flipw=0;
static void tri_draw(const SV*a,const SV*b,const SV*c,const Fc*fc,int face){float ar=(b->x-a->x)*(c->y-a->y)-(c->x-a->x)*(b->y-a->y);if((mir^flipw)?ar<=0:ar>=0)return;const SV*t;if(a->y>b->y){t=a;a=b;b=t;}if(b->y>c->y){t=b;b=c;c=t;}if(a->y>b->y){t=a;a=b;b=t;}int y0=a->y<=0?0:fli(a->y+.5f),y2=c->y>=BH?BH:fli(c->y+.5f);if(y0>=y2)return;float mnx=mn(a->x,mn(b->x,c->x)),mxx=mx(a->x,mx(b->x,c->x));if(mxx<=0||mnx>=BW)return;st_tr++;
 float x1=b->x-a->x,q1=b->y-a->y,x2=c->x-a->x,q2=c->y-a->y,D=x1*q2-x2*q1;if(ab(D)<1e-6f)return;float iD=1/D;
 #define GR(F) float F##1=b->F-a->F,F##2=c->F-a->F,F##x=(F##1*q2-F##2*q1)*iD,F##y=(F##2*x1-F##1*x2)*iD
 GR(iz);GR(w);GR(c);GR(u);GR(v);float rx[3]={0},ry[3]={0};if(face)for(int i=0;i<3;i++){float s=b->r[i]-a->r[i],q=c->r[i]-a->r[i];rx[i]=(s*q2-q*q1)*iD;ry[i]=(q*x1-s*x2)*iD;}
 float kl=x2/(q2+1e-9f),k1=q1>1e-6f?x1/q1:0,k2=(c->y-b->y)>1e-6f?(c->x-b->x)/(c->y-b->y):0;
 for(int y=y0;y<y2;y++){float Y=y+.5f;float xa=a->x+(Y-a->y)*kl,xb=Y<b->y?a->x+(Y-a->y)*k1:b->x+(Y-b->y)*k2;if(xa>xb){float q=xa;xa=xb;xb=q;}int x=xa<=0?0:fli(xa+.5f),xe=xb>=BW?BW:fli(xb+.5f);if(x>=xe)continue;float dx=x+.5f-a->x,dy=Y-a->y;float iz=a->iz+izx*dx+izy*dy;float*zp=Z_+y*BW;u32*cp=C_+y*BW;
  if(!face){int w=(a->w+wx*dx+wy*dy)*16384,q=(a->c+cx*dx+cy*dy)*16384,uu=(a->u+ux*dx+uy*dy)*65536,vv=(a->v+vx*dx+vy*dy)*65536,dw=wx*16384,dc=cx*16384,du=ux*65536,dv=vx*65536;for(;x<xe;x++,iz+=izx,w+=dw,q+=dc,uu+=du,vv+=dv)if(iz>zp[x]){zp[x]=iz;int n=220+(nz8[(vv>>16&63)*64+(uu>>16&63)]*72>>8);int W=(w>>2)*n>>8,C=(q>>2)*n>>8;W=W<0?0:W;C=C<0?0:C;cp[x]=(W>65535?65535:W)|(u32)(C>65535?65535:C)<<16;}}
  else{float w=a->w+wx*dx+wy*dy,q=a->c+cx*dx+cy*dy,r[3];for(int i=0;i<3;i++)r[i]=a->r[i]+rx[i]*dx+ry[i]*dy;for(;x<xe;x++,iz+=izx,w+=wx,q+=cx,r[0]+=rx[0],r[1]+=rx[1],r[2]+=rx[2])if(iz>zp[x]){zp[x]=iz;float e=0,A=face==2?goldpx(r):facepx(r,fc,&e);if(A<0)A=-A/(.8f);cp[x]=pk(w*A+e*(w+.05f),q*A+e*(q+.05f));}}}}
/* mo: how the thing stands in the world (columns x,y,z, place) */
static void fig_draw(Fig*F,const M34*B,const float*mo,float sc,const float*hy,const Fc*fc){float X=mo[9]-cx_,Y=mo[10]-cy_,Z=mo[11]-cz_;float d=X*F_[0]+Y*F_[1]+Z*F_[2];float rad=(fc->face?1.95f:1.2f)*sc+.3f;if(!strcmp(F->n,"tree"))rad=4.6f*sc;if(!strncmp(F->n,"reeds",5))rad=2.6f*sc;if(d<-rad)return;{float x=X*R_[0]+Y*R_[1]+Z*R_[2];if(ab(x)-rad*1.25f>mx(d,.1f)*HX/FO)return;}
 float px_=sc*FO/mx(d,.05f);int l=F->nl>1&&px_<95*(BW/240.f)*1.f?1:0;if(mir&&F->nl>1)l=1;Lod*L=&F->l[l];int nb=B?11:1;static float vm[11][25];
 for(int i=0;i<nb;i++){float w[12];const float id[12]={1,0,0,0,1,0,0,0,1,0,0,0};const float*b=B?B[i].m:id;for(int q=0;q<4;q++)for(int r=0;r<3;r++)w[q*3+r]=mo[r]*b[q*3]+mo[3+r]*b[q*3+1]+mo[6+r]*b[q*3+2];float*v=vm[i];
  /* rows: view x,y,z of a rest point; world y; world normal */
  float ls=L->s*sc;for(int q=0;q<3;q++){v[q]=(w[q*3]*R_[0]+w[q*3+1]*R_[1]+w[q*3+2]*R_[2])*ls;v[4+q]=(w[q*3]*U_[0]+w[q*3+1]*U_[1]+w[q*3+2]*U_[2])*ls;v[8+q]=(w[q*3]*F_[0]+w[q*3+1]*F_[1]+w[q*3+2]*F_[2])*ls;v[12+q]=w[q*3+1]*ls;}
  float tx=w[9]*sc+X,ty=w[10]*sc+Y,tz=w[11]*sc+Z;v[3]=tx*R_[0]+ty*R_[1]+tz*R_[2];v[7]=tx*U_[0]+ty*U_[1]+tz*U_[2];v[11]=tx*F_[0]+ty*F_[1]+tz*F_[2];v[15]=w[10]*sc+mo[10];for(int q=0;q<9;q++)v[16+q]=w[q];}
 float i1=1/(hy[1]-hy[0]),i2=1/(hy[2]-hy[1]);
 for(int i=0;i<L->nv;i++){const FV*q=L->v+i;SV*o=sv_+i;float p0=q->p[0],p1=q->p[1],p2=q->p[2],n0=q->n[0],n1=q->n[1],n2=q->n[2];float vx,vy,vz,wy,nx,ny,nZ;
  #define TF(m) {vx=m[0]*p0+m[1]*p1+m[2]*p2+m[3];vy=m[4]*p0+m[5]*p1+m[6]*p2+m[7];vz=m[8]*p0+m[9]*p1+m[10]*p2+m[11];wy=m[12]*p0+m[13]*p1+m[14]*p2+m[15];nx=m[16]*n0+m[19]*n1+m[22]*n2;ny=m[17]*n0+m[20]*n1+m[23]*n2;nZ=m[18]*n0+m[21]*n1+m[24]*n2;}
  int A=B?q->a:0;TF(vm[A]);if(B&&q->w<250&&q->b!=q->a){float a=vx,b=vy,c=vz,d2=wy,e=nx,f=ny,g=nZ,w=q->w*(1/255.f);TF(vm[q->b]);vx+=(a-vx)*w;vy+=(b-vy)*w;vz+=(c-vz)*w;wy+=(d2-wy)*w;nx+=(e-nx)*w;ny+=(f-ny)*w;nZ+=(g-nZ)*w;}
  if(vz<.05f){o->iz=-1;continue;}float iz=1/vz;o->iz=iz;o->x=HX+vx*FO*iz;o->y=HY-vy*FO*iz;float nl=nx*nx+ny*ny+nZ*nZ+1e-6f,in=1/nl;float sx=nx*nx*in,sy=ny*ny*in,sz=nZ*nZ*in;int h=wy<hy[1]?0:1;float t=h?(wy-hy[1])*i2:(wy-hy[0])*i1;t=cl(t,0,1);const float*a0=AC[h][nx>0?0:1],*b0=AC[h][ny>0?2:3],*c0=AC[h][nZ>0?4:5],*a1=AC[h+1][nx>0?0:1],*b1=AC[h+1][ny>0?2:3],*c1=AC[h+1][nZ>0?4:5];
  float lw=sx*(a0[0]+(a1[0]-a0[0])*t)+sy*(b0[0]+(b1[0]-b0[0])*t)+sz*(c0[0]+(c1[0]-c0[0])*t),lc=sx*(a0[1]+(a1[1]-a0[1])*t)+sy*(b0[1]+(b1[1]-b0[1])*t)+sz*(c0[1]+(c1[1]-c0[1])*t);
  float vd=(nx*F_[0]+ny*F_[1]+nZ*F_[2])*vz+(nx*R_[0]+ny*R_[1]+nZ*R_[2])*vx+(nx*U_[0]+ny*U_[1]+nZ*U_[2])*vy;float r=1-ab(vd)/sqrtf(nl*(vx*vx+vy*vy+vz*vz));r=r<0?0:r;r=r*r*r;float al=q->al*(1/255.f)*fc->tint,k=al*(1+1.3f*r)+.03f*r;lw=lw*k+(fc->face?fc->em*al*(.30f+.25f*sy+1.6f*r):fc->em);lc*=k;if(fc->gold>0){float s2=1-ab(vd)/sqrtf(nl*(vx*vx+vy*vy+vz*vz)),h2=(.3478f*nx+.4968f*ny+.7949f*nZ)*sqrtf(in);h2=h2>0?h2*h2:0;s2=s2>0?s2*s2*.8f:0;s2+=h2*h2*h2*.9f;float g=(lw+lc)*(1.15f+1.1f*s2);lw+=(g-lw)*fc->gold;lc+=(g*.04f-lc)*fc->gold;}if(fogk>0){float e=ex(vz*fogk);lw=lw*e+fogw*(1-e);lc=lc*e+fogc*(1-e);}o->w=lw;o->c=lc;float X_=p0*L->s,Y_=p1*L->s,Z_2=p2*L->s;o->u=X_*170+Z_2*115+300;o->v=Y_*45+100;o->r[0]=X_;o->r[1]=Y_;o->r[2]=Z_2;}
 int fcx=fc->face&&!mir&&px_>45,gcx=fcx&&fc->gold>.5f&&px_>210;const u16*t=L->t;for(int i=0;i<L->nt;i++,t+=3){const SV*a=sv_+t[0],*b=sv_+t[1],*c=sv_+t[2];if(a->iz<0||b->iz<0||c->iz<0)continue;int fa=fcx&&a->r[1]>1.455f&&b->r[1]>1.455f&&c->r[1]>1.455f&&(a->r[2]>.02f||b->r[2]>.02f||a->r[1]>1.52f);if(!fa&&gcx)fa=2;tri_draw(a,b,c,fc,fa);}}
/* ---- light and dark that hang in the air */
static int proj(float x,float y,float z,float*sx,float*sy,float*d){x-=cx_;y-=cy_;z-=cz_;*d=x*F_[0]+y*F_[1]+z*F_[2];if(*d<.05f)return 0;float k=FO/ *d;*sx=HX+(x*R_[0]+y*R_[1]+z*R_[2])*k;*sy=HY-(x*U_[0]+y*U_[1]+z*U_[2])*k;return 1;}
/* mode 0 adds light (soft), 1 takes light away (soft), 2 hard edged light, 3 dark with a harder edge */
static void halo(float x,float y,float z,float r,float w,float c,int mode,float hard,int top){float sx,sy,d;if(!proj(x,y,z,&sx,&sy,&d))return;float R=r*FO/d,iz=top?1e9f:1/d;if(R<.4f)return;int x0=mx(0,sx-R),x1=mn(BW-1,sx+R+1),y0=mx(0,sy-R),y1=mn(BH-1,sy+R+1);float ir=1/R;int W_=w*ONE,C2=c*ONE;for(int Y=y0;Y<=y1;Y++){float dy=(Y+.5f-sy)*ir;for(int X=x0;X<=x1;X++){float dx=(X+.5f-sx)*ir,q=dx*dx+dy*dy;if(q>=1)continue;u32*p=C_+Y*BW+X;if(Z_[Y*BW+X]>iz)continue;float a;if(mode>=2)a=1-sst(1-hard,1,sqrtf(q));else{a=1-sqrtf(q);a*=a;}
   if(mode==0||mode==2){a*=a;int A=a*256;u32 e=(*p&0xffff)+(W_*A>>8),f=(*p>>16)+(C2*A>>8);*p=(e>65535?65535:e)|(f>65535?65535:f)<<16;}else{int k=256-(int)(cl(a*w,0,1)*256);*p=((*p&0xffff)*k>>8)|((*p>>16)*k>>8)<<16;}}}}
static void shade(float x,float y,float z,float r,float a){/* the dark spot under someone's feet */if(mir||cy_<=y+.02f)return;float sx,sy,d;if(!proj(x,y,z,&sx,&sy,&d))return;float X=x-cx_,Z=z-cz_;for(int Y=0;Y<BH;Y++){float dy=(HY-(Y+.5f))/FO,ry=U_[1]*dy+F_[1];if(ry>=-1e-3f)continue;float t=(y-cy_)/ry;float bx=(F_[0]+U_[0]*dy)*t-X,bz=(F_[2]+U_[2]*dy)*t-Z,k=t/FO,gx=R_[0]*k,gz=R_[2]*k;/* where this row crosses the round spot */float A=gx*gx+gz*gz,B=bx*gx+bz*gz,C=bx*bx+bz*bz-r*r,D=B*B-A*C;if(D<=0||A<1e-12f)continue;D=sqrtf(D);int x0=mx(0,HX+(-B-D)/A),x1=mn(BW-1,HX+(-B+D)/A);float iz=1/t*1.004f,ir=1/r;for(int q=x0;q<=x1;q++){int i=Y*BW+q;if(Z_[i]>iz*1.02f||Z_[i]<iz*.9f)continue;float u=q+.5f-HX,ex_=(bx+gx*u)*ir,ez=(bz+gz*u)*ir,e=1-sqrtf(ex_*ex_+ez*ez);if(e<=0)continue;int m=256-(int)(e*e*a*256);C_[i]=((C_[i]&0xffff)*m>>8)|((C_[i]>>16)*m>>8)<<16;}}}
static void dot(float x,float y,float z,float r,float w,float b,float c){float sx,sy,d;if(!proj(x,y,z,&sx,&sy,&d)||d<.12f)return;float R=r*FO/d;if(R<.5f){/* smaller than a pixel: one pixel, as much less bright */float k=mir?1:mx(R*2,.35f);R=.5f;w*=k;b*=k;c*=k;}if(sx<-R||sy<-R||sx>BW+R||sy>BH+R)return;float iz=1/(d-mn(b,d*.5f));u32 v=pk(w,c);if(R<1){int X=sx,Y=sy;if(X>=0&&Y>=0&&X<BW&&Y<BH&&Z_[Y*BW+X]<=iz)C_[Y*BW+X]=addp(C_[Y*BW+X],v);return;}
 int x0=mx(0,sx-R),x1=mn(BW-1,sx+R),y0=mx(0,sy-R),y1=mn(BH-1,sy+R);float ir=1/R;int W_=w*ONE,C2=c*ONE;for(int Y=y0;Y<=y1;Y++)for(int X=x0;X<=x1;X++){float dx=(X+.5f-sx)*ir,dy=(Y+.5f-sy)*ir,q=dx*dx+dy*dy;if(q>=1||Z_[Y*BW+X]>iz)continue;int A=(q<.25f?1:1-sst(.5f,1,sqrtf(q)))*256;u32*p=C_+Y*BW+X,e=(*p&0xffff)+(W_*A>>8),f=(*p>>16)+(C2*A>>8);*p=(e>65535?65535:e)|(f>65535?65535:f)<<16;}}
static void sky_draw(float a,float b,float moon,float cl_){float sl=sqrtf(sun_[0]*sun_[0]+sun_[1]*sun_[1]+sun_[2]*sun_[2])+1e-6f,sx_=sun_[0]/sl,sy_=sun_[1]/sl,sz_=sun_[2]/sl;float m[3]={.3480f,.4971f,-.7954f};for(int y=0;y<BH;y+=2){float dy=(HY-(y+1))/FO;for(int x=0;x<BW;x+=2){int i=y*BW+x;if(Z_[i]>0&&Z_[i+1]>0&&Z_[i+BW]>0&&Z_[i+BW+1]>0)continue;float dx=(x+1-HX)/FO,d[3];float l=0;for(int k=0;k<3;k++){d[k]=F_[k]+R_[k]*dx+U_[k]*dy;l+=d[k]*d[k];}l=1/sqrtf(l);for(int k=0;k<3;k++)d[k]*=l;float Y=mx(d[1],0),q=1/(Y+.12f),cx=d[0]*q,cz=d[2]*q,c=vns(cx*1.3f+Tm*.01f+50,cz*1.3f+50)*.6f+vns(cx*3.1f-Tm*.013f+50,cz*3.1f+50)*.4f;float w=a*ex(Y*4)*(.7f+.6f*c),k=b*(.55f+.45f*ex(Y*3))+b*cl_*sst(.45f,.75f,c)*sst(0,.07f,d[1]);if(sun_[3]>0){float q=d[0]*sx_+d[1]*sy_+d[2]*sz_;if(q>0){float p=q*q,p5=p*p*q,p8=p*p;p8*=p8;p8*=p8*p8;w+=sun_[3]*((1.5f*sst(.9975f,.9985f,q)+.75f*p8+.35f*p5)*(.55f+.7f*c)+.5f*sst(.42f,.8f,c)*p*sst(0,.05f,d[1]));}}
   float star=0;if(moon>0){float t=d[0]*m[0]+d[1]*m[1]+d[2]*m[2];k+=moon*(sst(.9985f,.9988f,t)*1.6f+(t>.9f?.25f*ex((1-t)*60):0));if(d[1]>0){int gx=fli(at2(d[0],d[2])*90),gy=fli(d[1]*90);float h=hsh(gx,gy);if(h>.985f)star=.55f*moon*hsh(gx+3,gy);}}u32 v=pk(w,k);for(int e=0;e<4;e++){int j=i+(e&1)+(e>>1)*BW;if(Z_[j]<=0)C_[j]=v;}if(star>0){int e=(hsh(x>>3,y>>3)*4),j=i+(e&1)+(e>>1)*BW;(void)e;if(Z_[j]<=0)C_[j]=pk(w,k+star);}}}}
/* ---- from light to picture */
static u16 fb[SC*SC];static u8 tone_[8193],vig_[SC*SC];static u16 rec_[8193];static u16 pal_[34][17];static float tone_im=-1;
static u16 rgb5(float r,float g,float b){int R=cl(r,0,255),G=cl(g,0,255),B=cl(b,0,255);return (R>>3)<<11|(G>>2)<<5|B>>3;}
static void post_init(void){for(int y=0;y<SC;y++)for(int x=0;x<SC;x++){float a=(x+.5f)/SC*2-1,b=(y+.5f)/SC*2-1,d=a*a+b*b;vig_[y*SC+x]=cl(1-d*.17f,0,1)*255;}rec_[0]=65535;for(int i=1;i<=8192;i++)rec_[i]=65536/i>65535?65535:65536/i;}
static void tone_set(float im){if(ab(im-tone_im)<.02f)return;tone_im=im;for(int i=0;i<=8192;i++){float l=i/2048.f,v=sqrtf(l*1.9f);v=v/(1+v*.3f)*1.2f;float h=v*v*(3-2*mn(1.2f,v));v=mix(h*.62f+v*.38f,v*.738f+h*.182f,im);v=mix(v,v*v*(3-2*mn(v,1.2f)),.18f+.42f*im);tone_[i]=cl(v/1.2f,0,1)*255;}
 float Q=15+17*im;int n=Q;for(int i=0;i<34;i++)for(int k=0;k<17;k++){float v=mn(1,(float)i/n),c=k/16.f*cl((v-.4f)*2.2f,0,1);pal_[i][k]=rgb5(10+v*(236-c*PAL_R),9+v*(230-c*PAL_G),11+v*(212-c*PAL_B));}}
static float bloom_[2][(SC/4)*(SC/4)][2];static u32 cur_[SC*SC];
typedef struct{float im,black,flash,iris,curt,gap,dim;float cth,shk;int bar;}Post;
static void curtain(float T,float gap,float sway,float fl){/* the cloth in front of your eyes, with a chink in it */float CX=120,pyy=112;for(int y=0;y<RH;y++){float Y=y*240.f/RH,sw=sway*sn(Y*.021f+T*2)*cl(Y/240,0,1.4f)+tone_im*3.2f*sn(Y*.03f+T*.8f),L=CX-gap*(1+.25f*sn(Y*.017f+1))+sw,R=CX+1+gap*(1+.25f*sn(Y*.013f))+sw*.8f;float kl=1/mx(20,L-CX+150),kr=1/mx(20,CX+150-R),dy=(Y-pyy)/95;dy=ex(dy*dy*1.3f);float ph0=.25f*sn(Y*.011f);
  for(int x=0;x<RW;x++){float X=x*240.f/RW;float in=mn(X-L,R-X);u32*p=cb+y*RW+x;if(in>=0){int s=256*(1-.55f*ex(in*.22f));*p=((*p&0xffff)*s>>8)|((*p>>16)*s>>8)<<16;continue;}int lf=X<L;float u=lf?(X-CX+150)*kl:(CX+150-X)*kr,ww=u>0?u*u*.35f+u*.65f:u*.65f,ph=ww*(lf?39:41)+(lf?0:2)+ph0;float s=mx(0,.5f+.5f*sn(ph)+.22f*sn(ph*2.7f+1)),ed=lf?L-X:X-R,rim=ex(ed*.33f)*(gap>1?1:.25f),dx=(X-118)/90,gl=ex(dx*dx*1.3f)*dy*.9f;float w=.012f+.075f*s*s*gl+rim*.17f*gl+fl*.05f*s,c=.012f+.022f*s*s+fl*.1f*s;*p=pk(w,c);}}}
static void post(const Post*o){float im=o->im;tone_set(im);int q=RW/4,r=RH/4;
 for(int y=0;y<r;y++)for(int x=0;x<q;x++){u32 a=0,b=0;for(int j=0;j<4;j+=1){const u32*p=cb+(y*4+j)*RW+x*4;a+=(p[0]&0xffff)+(p[1]&0xffff)+(p[2]&0xffff)+(p[3]&0xffff);b+=(p[0]>>16)+(p[1]>>16)+(p[2]>>16)+(p[3]>>16);}float w=a*(1.f/65536)-.55f,c=b*(1.f/65536)-.4f;bloom_[0][y*q+x][0]=w>0?mn(w,3.4f):0;bloom_[0][y*q+x][1]=c>0?mn(c,3.6f):0;}
 for(int k=0;k<3;k++){float(*A)[2]=bloom_[0],(*B)[2]=bloom_[1];for(int y=0;y<r;y++)for(int x=0;x<q;x++){int a=x?x-1:0,b=x<q-1?x+1:x,e=x>1?x-2:0,f=x<q-2?x+2:q-1;for(int c=0;c<2;c++)B[y*q+x][c]=.28f*A[y*q+x][c]+.22f*(A[y*q+a][c]+A[y*q+b][c])+.14f*(A[y*q+e][c]+A[y*q+f][c]);}for(int y=0;y<r;y++){int a=y?y-1:0,b=y<r-1?y+1:y,e=y>1?y-2:0,f=y<r-2?y+2:r-1;for(int x=0;x<q;x++)for(int c=0;c<2;c++)A[y*q+x][c]=.28f*B[y*q+x][c]+.22f*(B[a*q+x][c]+B[b*q+x][c])+.14f*(B[e*q+x][c]+B[f*q+x][c]);}}
 static const int8_t by[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};int Q=15+17*im,damp=(.075f-.035f*im)*256*Q;static short xm[SC],ym[SC],wy[SC];float wa=im>.05f?2.6f*im:0;for(int i=0;i<SC;i++){xm[i]=i*RW/SC;ym[i]=i*RH/SC;wy[i]=wa>0?(int)(wa*.8f*sn(i*.045f+Tm*.9f)*1.f+(wa*.8f*sn(i*.045f+Tm*.9f)<0?-.5f:.5f)):0;}
 int blk=256*(1-cl(o->black,0,1))*cl(o->dim,0,1),fl=o->flash*.8f*256;float ri=o->iris*240;
 for(int y=0;y<SC;y++){u16*d=fb+y*SC;if(y<o->bar||y>=SC-o->bar||blk<=0){memset(d,0,SC*2);if(blk<=0&&fl<=0){u16 b=pal_[0][0];for(int x=0;x<SC;x++)d[x]=0*b;}continue;}int sx=wa>0?(int)(wa*(sn(y*.052f+Tm*1.1f)+.5f*sn(y*.13f-Tm*1.7f))+(100.5f))-100:0;float hw=1e9;if(ri>0){float e=(y+.5f-120)/ri;hw=ab(e)>=1?-1:ri*sqrtf(1-e*e);}
  int Y0=ym[y];const u8*vg=vig_+y*SC;float fy=(Y0-1.5f)*.25f;int by0=fy<0?0:(int)fy;if(by0>r-2)by0=r-2;float ty=cl(fy-by0,0,1);static int bw[SC/4+1],bc[SC/4+1];for(int x=0;x<q;x++){bw[x]=(bloom_[0][by0*q+x][0]*(1-ty)+bloom_[0][(by0+1)*q+x][0]*ty)*.38f*2048;bc[x]=(bloom_[0][by0*q+x][1]*(1-ty)+bloom_[0][(by0+1)*q+x][1]*ty)*.4f*2048;}bw[q]=bw[q-1];bc[q]=bc[q-1];
  for(int x=0;x<SC;x++){int X=x+sx,Y=Y0;X=X<0?0:X>SC-1?SC-1:X;X=xm[X];if(wa>0){int yy=y+wy[x];yy=yy<0?0:yy>SC-1?SC-1:yy;Y=ym[yy];}const u32*p=cb+Y*RW+X;u32 v=*p;int w=(v&0xffff)>>1,c=v>>17,l;
   {int bx=X-2;int b0=bx<0?0:bx>>2,tx=bx<0?0:bx&3;if(b0>=q)b0=q-1;w+=bw[b0]+((bw[b0+1]-bw[b0])*tx>>2);c+=bc[b0]+((bc[b0+1]-bc[b0])*tx>>2);}
   l=w+c;if(X>0&&X<RW-1&&Y>0&&Y<RH-1){u32 a=p[-1],b=p[1],e=p[-RW],f=p[RW];int s=(int)((v&0xffff)+(v>>16))-(int)(((a&0xffff)+(a>>16)+(b&0xffff)+(b>>16)+(e&0xffff)+(e>>16)+(f&0xffff)+(f>>16))>>2);s=s>820?820:s<-820?-820:s;l+=s>>2;if(l<0)l=0;}
   int li=l>8192?8192:l;int V=tone_[li]*vg[x]>>8;V=V*blk*307>>16;/* 1.2 */if(fl)V+=fl*(256-V)>>8;if(ri>0){float e=ab(x+.5f-120)-hw;if(e>1){d[x]=0;continue;}if(e>0)V=V>>1;}
   int th=(by[(y&3)*4+(x&3)]*16-120);int amp=64+V*3;if(amp>256)amp=256;int k=(V*Q*256+128*256+((th*amp>>8)*damp))>>16;k=k<0?0:k>Q?Q:k;int wc=l>0?(int)((u32)(w>32767?32767:w)*rec_[li]>>12):0;if(l>8192)wc=w*16/l;d[x]=pal_[k][wc>16?16:wc<0?0:wc];}}}
