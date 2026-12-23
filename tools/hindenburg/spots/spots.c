// free rectangles on walls. in: tris.bin (float x9 + int class), jobs on stdin
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
typedef struct{float a[3],b[3],c[3];int m;}Tri; typedef struct{double x,y,z,a;int m;double s;}Hit;
static Tri*T;static int N;static int*idx,ni;
static double ray(const double*o,const double*d,int*m){double best=1.6;*m=-1;for(int q=0;q<ni;q++){Tri*t=T+idx[q];double e1[3],e2[3],p[3],s[3],r[3];for(int i=0;i<3;i++){e1[i]=t->b[i]-t->a[i];e2[i]=t->c[i]-t->a[i];s[i]=o[i]-t->a[i];}
 p[0]=d[1]*e2[2]-d[2]*e2[1];p[1]=d[2]*e2[0]-d[0]*e2[2];p[2]=d[0]*e2[1]-d[1]*e2[0];double k=e1[0]*p[0]+e1[1]*p[1]+e1[2]*p[2];if(fabs(k)<1e-9)continue;k=1/k;double u=(s[0]*p[0]+s[1]*p[1]+s[2]*p[2])*k;if(u<0||u>1)continue;
 r[0]=s[1]*e1[2]-s[2]*e1[1];r[1]=s[2]*e1[0]-s[0]*e1[2];r[2]=s[0]*e1[1]-s[1]*e1[0];double v=(d[0]*r[0]+d[1]*r[1]+d[2]*r[2])*k;if(v<0||u+v>1)continue;double h=(e2[0]*r[0]+e2[1]*r[1]+e2[2]*r[2])*k;if(h>1e-4&&h<best){best=h;*m=t->m;}}return best;}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");fseek(f,0,2);N=ftell(f)/sizeof(Tri);rewind(f);T=malloc(N*sizeof(Tri));if(fread(T,sizeof(Tri),N,f)!=N)return 1;idx=malloc(N*4);char nm[4000];double x0,x1,z0,z1,fy,W,H,yc;int n,want;
 while(scanf("%3999s %d %lf %lf %lf %lf %lf %d %lf %lf %lf",nm,&want,&x0,&x1,&z0,&z1,&fy,&n,&W,&H,&yc)==11){ni=0;for(int i=0;i<N;i++){float*p=T[i].a;double lo[3],hi[3];for(int k=0;k<3;k++){lo[k]=fmin(p[k],fmin(p[3+k],p[6+k]));hi[k]=fmax(p[k],fmax(p[3+k],p[6+k]));}if(hi[0]<x0-1.2||lo[0]>x1+1.2||hi[2]<z0-1.2||lo[2]>z1+1.2||hi[1]<fy+.8||lo[1]>fy+2.2)continue;idx[ni++]=i;}
  static Hit C[20000];int nc=0;double tol=n>4?.04:.018;for(double x=x0;x<=x1;x+=.13)for(double z=z0;z<=z1;z+=.13)for(int i=0;i<n;i++){double a=i*2*M_PI/n,d[3]={cos(a),0,sin(a)},s[3]={-d[2],0,d[0]};for(int j=0;j<3;j++){double Y=yc+(j==1?.13:j==2?-.13:0),o[3]={x,fy+Y,z};int m,m2;double q=ray(o,d,&m);if(m<0||q<.28||m)continue;
    double hx=x+d[0]*q,hz=z+d[2]*q;int dup=0;for(int k=0;k<nc;k++)if(hypot(C[k].x-hx,C[k].z-hz)<.09&&fabs(C[k].a-a)<.2)dup=1;if(dup)break;int ok=1;for(int k=0;k<9*13&&ok;k++){int g=(k*37)%117;double u=(g%9-4)/4.*W/2,w=(g/9-6)/6.*H/2;double P[3]={o[0]+s[0]*u,o[1]+w,o[2]+s[2]*u};double e=ray(P,d,&m2);if(m2!=0||fabs(e-q)>tol)ok=0;}if(!ok)continue;C[nc++]=(Hit){hx,fy+Y,hz,a,m,0};break;}}
  printf("%s %d",nm,nc);int pick[200],np=0;while(np<want&&np<nc){int b=0;double bd=-1;for(int i=0;i<nc;i++){double m=np?1e9:1;for(int k=0;k<np;k++){double h=hypot(C[i].x-C[pick[k]].x,C[i].z-C[pick[k]].z);if(h<m)m=h;}if(m>bd){bd=m;b=i;}}if(np&&bd<W+.03)break;pick[np++]=b;}for(int i=0;i<np;i++)printf(" %.3f,%.3f,%.3f,%.4f",C[pick[i]].x,C[pick[i]].y,C[pick[i]].z,C[pick[i]].a);printf("\n");fflush(stdout);}
 return 0;}
