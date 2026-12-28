// top of what is drawn over each floor cell: cells.bin tri.bin mesh.bin -> top.bin (height of highest nearly flat surface within -.2..+.24 of the floor; -99 none)
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
typedef float F;
int main(int c,char**v){FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f)/12;rewind(f);F*A=malloc(n*12);fread(A,12,n,f);fclose(f);f=fopen(v[2],"rb");fseek(f,0,2);long m=ftell(f)/36;rewind(f);F*T=malloc(m*36);fread(T,36,m,f);fclose(f);int*M=malloc(m*4);f=fopen(v[3],"rb");fread(M,4,m,f);fclose(f);
#define NX 4800
#define NZ 1000
int*H=calloc(NX*NZ,4),*N=malloc(n*4);memset(H,-1,4L*NX*NZ);for(long i=0;i<n;i++){long k=(long)lrintf(A[i*3])*NZ+(long)lrintf(A[i*3+1])+500;N[i]=H[k];H[k]=i;}
F*O=malloc(n*4);int*W=malloc(n*4);for(long i=0;i<n;i++)O[i]=-99,W[i]=-1;
for(long t=0;t<m;t++){if(M[t]<0)continue;F*p=T+t*9;F ux=p[3]-p[0],uy=p[4]-p[1],uz=p[5]-p[2],wx=p[6]-p[0],wy=p[7]-p[1],wz=p[8]-p[2],nx=uy*wz-uz*wy,ny=uz*wx-ux*wz,nz=ux*wy-uy*wx,l=sqrtf(nx*nx+ny*ny+nz*nz);if(l<1e-9f||fabsf(ny)/l<.75f)continue;
F x0=fminf(p[0],fminf(p[3],p[6])),x1=fmaxf(p[0],fmaxf(p[3],p[6])),z0=fminf(p[2],fminf(p[5],p[8])),z1=fmaxf(p[2],fmaxf(p[5],p[8]));int a0=ceilf(x0/.05f-.4f),a1=floorf(x1/.05f+.4f),b0=ceilf(z0/.05f-.4f),b1=floorf(z1/.05f+.4f);if((long)(a1-a0)*(b1-b0)>4000000)continue;for(int a=a0<0?0:a0;a<=a1&&a<NX;a++)for(int b=b0;b<=b1;b++){if(b<-500||b>=500)continue;long k=(long)a*NZ+b+500;if(H[k]<0)continue;F x=a*.05f,z=b*.05f;x=x<x0?x0:x>x1?x1:x;z=z<z0?z0:z>z1?z1:z;F D=uz*wx-ux*wz;F q=((z-p[2])*wx-(x-p[0])*wz)/D,r=((x-p[0])*uz-(z-p[2])*ux)/D;/* p=p0+q u+r w */
if(q<-.02f||r<-.02f||q+r>1.02f)continue;F y=p[1]+q*uy+r*wy;for(int i=H[k];i>=0;i=N[i]){F d=y-A[i*3+2];if(d>-.2f&&d<.24f&&y>O[i]){O[i]=y;W[i]=M[t];}}}}
f=fopen("top.bin","wb");fwrite(O,4,n,f);fwrite(W,4,n,f);fclose(f);}
