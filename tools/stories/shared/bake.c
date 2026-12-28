// light for quads: 3 groups of lamps, soft shadows, two bounces, and small light cubes for the people
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define MQ 14000
typedef struct{float x,y,z;}V;
static inline V v(float a,float b,float c){V r={a,b,c};return r;}
static inline V ad(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} static inline V sb(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V mu(V a,float s){return v(a.x*s,a.y*s,a.z*s);} static inline float dt(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V cr(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);} static inline V nm(V a){return mu(a,1/sqrtf(dt(a,a)+1e-20f));}
static float nx[MQ],ny[MQ],nz[MQ],nd[MQ],ax[MQ],ay[MQ],az[MQ],ad_[MQ],bx[MQ],by[MQ],bz[MQ],bd[MQ];static int no,oid[MQ];
typedef struct{V o,u,w,n;float al,em;int occ,x,y,W,H;}Q;static Q q[MQ];static int nq;
typedef struct{int g,t;V p,d;float r,s,i;V u,w;}L;static L l[64];static int nl;static float sky[3][2];
static unsigned rs=1;static inline float R(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs>>8)*(1.f/16777216.f);}
static int hit(V p,V d,float tm,float*T){float best=tm;static __thread float t_[MQ];
 #pragma GCC ivdep
 for(int i=0;i<no;i++){float dn=nx[i]*d.x+ny[i]*d.y+nz[i]*d.z,t=(nd[i]-nx[i]*p.x-ny[i]*p.y-nz[i]*p.z)/(dn+1e-12f);float X=p.x+t*d.x,Y=p.y+t*d.y,Z=p.z+t*d.z;float a=ax[i]*X+ay[i]*Y+az[i]*Z-ad_[i],b=bx[i]*X+by[i]*Y+bz[i]*Z-bd[i];
  int ok=(t>1e-4f)&(t<best)&(a>=0)&(a<=1)&(b>=0)&(b<=1);t_[i]=ok?t:1e9f;}
 int k=-1;for(int i=0;i<no;i++)if(t_[i]<best){best=t_[i];k=i;}*T=best;return k;}
static int blocked(V p,V d,float tm){int c=0;
 #pragma GCC ivdep
 for(int i=0;i<no;i++){float dn=nx[i]*d.x+ny[i]*d.y+nz[i]*d.z,t=(nd[i]-nx[i]*p.x-ny[i]*p.y-nz[i]*p.z)/(dn+1e-12f);float X=p.x+t*d.x,Y=p.y+t*d.y,Z=p.z+t*d.z;float a=ax[i]*X+ay[i]*Y+az[i]*Z-ad_[i],b=bx[i]*X+by[i]*Y+bz[i]*Z-bd[i];
  c+=(t>1e-4f)&(t<tm)&(a>=0)&(a<=1)&(b>=0)&(b<=1);}return c;}
static void direct(V p,V n,int ns,float*o){o[0]=o[1]=o[2]=0;for(int k=0;k<nl;k++){L*a=l+k;float s=0;
  if(a->t==0){V c=sb(a->p,p);if(dt(c,n)<-a->s)continue;float D=sqrtf(dt(c,c));if(a->i/(D*D+.02f)<.002f||(a->r>0&&D>a->r))continue;}
  for(int i=0;i<ns;i++){if(a->t==0){V e=v(R()-.5f,R()-.5f,R()-.5f);V c=sb(ad(a->p,mu(e,2*a->s)),p);float D2=dt(c,c),D=sqrtf(D2);V d=mu(c,1/D);float cs=dt(d,n);if(cs<=0)continue;if(!blocked(p,d,D-.02f))s+=a->i*cs/(D2+.03f);}
   else if(a->t==1){V c=sb(ad(a->p,ad(mu(a->u,R()),mu(a->w,R()))),p);float D2=dt(c,c),D=sqrtf(D2);V d=mu(c,1/D);float cs=dt(d,n),ce=-dt(d,a->d);if(cs<=0||ce<=0)continue;if(!blocked(p,d,D-.02f))s+=a->i*cs*ce/(D2+.05f);}
   else{V d=nm(ad(mu(a->d,-1),v((R()-.5f)*a->s,(R()-.5f)*a->s,(R()-.5f)*a->s)));float cs=dt(d,n);if(cs<=0)continue;if(!blocked(p,d,200))s+=a->i*cs;}}
  o[a->g]+=s/ns;}}
static float*D0,*D1;static int AW,AH;
static void bounce(V p,V n,int ns,float*src,float*o){o[0]=o[1]=o[2]=0;V t=nm(fabsf(n.y)<.9f?cr(n,v(0,1,0)):cr(n,v(1,0,0))),b=cr(n,t);float r0=R(),r1=R();
 for(int i=0;i<ns;i++){float u=(i+r0)/ns;if(u>=1)u-=1;float f=6.2831853f*(i*.618034f+r1),s=sqrtf(u);V d=ad(ad(mu(t,s*cosf(f)),mu(b,s*sinf(f))),mu(n,sqrtf(1-u)));float T;int k=hit(p,d,400,&T);
  if(k<0){for(int g=0;g<3;g++)o[g]+=d.y>0?sky[g][0]:sky[g][1];continue;}Q*c=q+oid[k];if(dt(c->n,d)>0)continue;V h=ad(p,mu(d,T));float a=ax[k]*h.x+ay[k]*h.y+az[k]*h.z-ad_[k],e=bx[k]*h.x+by[k]*h.y+bz[k]*h.z-bd[k];
  int X=c->x+(int)(a*(c->W-.01f)),Y=c->y+(int)(e*(c->H-.01f));float*z=src+3*(Y*AW+X);for(int g=0;g<3;g++)o[g]+=c->al*z[g];}
 for(int g=0;g<3;g++)o[g]/=ns;}
int main(int c,char**a){FILE*f=fopen(a[1],"r");int ns,nb,gx,gz;float ox,oz,gs,gy[3];if(fscanf(f,"%d %d %d %d %d %d",&nq,&nl,&AW,&AH,&ns,&nb)!=6)return 1;for(int g=0;g<3;g++)if(fscanf(f,"%f %f",&sky[g][0],&sky[g][1])!=2)return 2;
 for(int i=0;i<nq;i++){Q*k=q+i;if(fscanf(f,"%f %f %f %f %f %f %f %f %f %f %d %d %d %d %d",&k->o.x,&k->o.y,&k->o.z,&k->u.x,&k->u.y,&k->u.z,&k->w.x,&k->w.y,&k->w.z,&k->al,&k->occ,&k->x,&k->y,&k->W,&k->H)!=15)return 3;k->n=nm(cr(k->u,k->w));
  if(k->occ){V n=k->n;int j=no++;oid[j]=i;nx[j]=n.x;ny[j]=n.y;nz[j]=n.z;nd[j]=dt(n,k->o);V U=k->u,W=k->w;float uu=dt(U,U),ww=dt(W,W),uw=dt(U,W),de=uu*ww-uw*uw;V A=mu(sb(mu(U,ww),mu(W,uw)),1/de),B=mu(sb(mu(W,uu),mu(U,uw)),1/de);ax[j]=A.x;ay[j]=A.y;az[j]=A.z;ad_[j]=dt(A,k->o);bx[j]=B.x;by[j]=B.y;bz[j]=B.z;bd[j]=dt(B,k->o);}}
 for(int i=0;i<nl;i++){L*k=l+i;if(fscanf(f,"%d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f",&k->g,&k->t,&k->p.x,&k->p.y,&k->p.z,&k->d.x,&k->d.y,&k->d.z,&k->r,&k->s,&k->i,&k->u.x,&k->u.y,&k->u.z,&k->w.x,&k->w.y,&k->w.z)!=17)return 4;k->d=nm(k->d);}
 float wy;if(fscanf(f,"%f %f %f %d %d %f %f %f %f",&ox,&oz,&gs,&gx,&gz,gy,gy+1,gy+2,&wy)!=9)return 5;fclose(f);
 D0=calloc(AW*AH*3,4);D1=calloc(AW*AH*3,4);float*S=calloc(AW*AH*3,4);
 for(int ps=0;ps<3;ps++){for(int i=0;i<nq;i++){Q*k=q+i;rs=i*7919+ps*31+7;for(int y=0;y<k->H;y++)for(int x=0;x<k->W;x++){float U=fmaxf(.25f,fminf(k->W-1.25f,x))/(k->W-1),W=fmaxf(.25f,fminf(k->H-1.25f,y))/(k->H-1);V p=ad(ad(k->o,ad(mu(k->u,U),mu(k->w,W))),mu(k->n,.006f));float*o=(ps==0?D0:D1)+3*((k->y+y)*AW+k->x+x);if(ps==0){direct(p,k->n,ns,o);}else bounce(p,k->n,nb,S,o);}}
  if(ps==0)memcpy(S,D0,AW*AH*12);else for(int i=0;i<AW*AH*3;i++)S[i]=D0[i]+D1[i];
  if(ps){float*tmp=malloc(AW*AH*12);memcpy(tmp,S,AW*AH*12);for(int i=0;i<nq;i++){Q*k=q+i;for(int y=0;y<k->H;y++)for(int x=0;x<k->W;x++)for(int g=0;g<3;g++){float s=0,w=0;for(int Y=-1;Y<2;Y++)for(int X=-1;X<2;X++){int A=x+X,B=y+Y;if(A<0||B<0||A>=k->W||B>=k->H)continue;float e=(X?.6f:1)*(Y?.6f:1);int z=3*((k->y+B)*AW+k->x+A)+g;s+=e*(D1[z]);w+=e;}int z=3*((k->y+y)*AW+k->x+x)+g;S[z]=D0[z]+s/w;}}free(tmp);}}
 f=fopen(a[2],"wb");fwrite(S,12,AW*AH,f);fclose(f);
 // light cubes, floor heights and where one can walk
 f=fopen(a[3],"wb");V dd[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 for(int h=0;h<3;h++)for(int z=0;z<gz;z++)for(int x=0;x<gx;x++){rs=h*99991+z*331+x*7+3;V p=v(ox+x*gs,gy[h],oz+z*gs);for(int k=0;k<6;k++){float o[3],e[3];direct(p,dd[k],8,o);bounce(p,dd[k],64,S,e);for(int g=0;g<3;g++)o[g]+=e[g];fwrite(o,4,3,f);}}
 int wx=(int)((gx-1)*gs/.125f)+1,wz=(int)((gz-1)*gs/.125f)+1;for(int z=0;z<wz;z++)for(int x=0;x<wx;x++){V p=v(ox+x*.125f+.003f,wy,oz+z*.125f+.004f);float T,y=-99;int k=hit(p,v(0,-1,0),200,&T);if(k>=0)y=wy-T;V m=v(p.x,y+.55f,p.z);float t;for(int i=0;i<8;i++){float an=i*.785398f;V d=v(cosf(an),0,sinf(an));if(blocked(m,d,.24f)||blocked(ad(m,v(0,.6f,0)),d,.24f)){y=-99;break;}}fwrite(&y,4,1,f);}
 fclose(f);return 0;}
