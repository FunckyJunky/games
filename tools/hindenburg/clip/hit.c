// hit samples.bin tri.bin mesh.bin : limb capsules against all triangles; prints sample limb mesh dist/r point
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
typedef float F; typedef struct{F x,y,z;}V; static V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};} static F dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V cr(V a,V b){return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} static V mad(V a,V b,F t){return (V){a.x+b.x*t,a.y+b.y*t,a.z+b.z*t};}
static F cl(F x){return x<0?0:x>1?1:x;}
static F ss(V p1,V q1,V p2,V q2){V d1=sub(q1,p1),d2=sub(q2,p2),r=sub(p1,p2);F a=dot(d1,d1)+1e-12f,e=dot(d2,d2)+1e-12f,f=dot(d2,r),c=dot(d1,r),b=dot(d1,d2),D=a*e-b*b,s=D>1e-9f?cl((b*f-c*e)/D):0,t=(b*s+f)/e;if(t<0){t=0;s=cl(-c/a);}else if(t>1){t=1;s=cl((b-c)/a);}V u=sub(mad(p1,d1,s),mad(p2,d2,t));return dot(u,u);}
static F pt(V p,V a,V b,V c){V n=cr(sub(b,a),sub(c,a));F l=dot(n,n);if(l>1e-14f){F s1=dot(cr(sub(b,a),sub(p,a)),n),s2=dot(cr(sub(c,b),sub(p,b)),n),s3=dot(cr(sub(a,c),sub(p,c)),n);if(s1>=0&&s2>=0&&s3>=0){F d=dot(sub(p,a),n);return d*d/l;}}return 1e9;}
static F segtri(V p,V q,V a,V b,V c){V n=cr(sub(b,a),sub(c,a));F dp=dot(sub(p,a),n),dq=dot(sub(q,a),n);if(dp*dq<0){F t=dp/(dp-dq);V x=mad(p,sub(q,p),t);if(pt(x,a,b,c)<1e8f)return 0;}F m=pt(p,a,b,c),k;if((k=pt(q,a,b,c))<m)m=k;if((k=ss(p,q,a,b))<m)m=k;if((k=ss(p,q,b,c))<m)m=k;if((k=ss(p,q,c,a))<m)m=k;return m;}
#define C .2f
#define X0 24.f
#define Z0 -25.f
#define Y0 -1.f
#define NX 1080
#define NY 250
#define NZ 250
int main(int c,char**v){FILE*f=fopen(v[2],"rb");fseek(f,0,2);long n=ftell(f)/36;rewind(f);V*T=malloc(n*36);fread(T,36,n,f);fclose(f);int*M=malloc(n*4);f=fopen(v[3],"rb");fread(M,4,n,f);fclose(f);
int*H=calloc((size_t)NX*NY*NZ+1,4),*L;
#define LOOP(BODY) for(long i=0;i<n;i++){V*t=T+i*3;int a0=(fminf(t[0].x,fminf(t[1].x,t[2].x))-X0)/C,a1=(fmaxf(t[0].x,fmaxf(t[1].x,t[2].x))-X0)/C,b0=(fminf(t[0].y,fminf(t[1].y,t[2].y))-Y0)/C,b1=(fmaxf(t[0].y,fmaxf(t[1].y,t[2].y))-Y0)/C,c0=(fminf(t[0].z,fminf(t[1].z,t[2].z))-Z0)/C,c1=(fmaxf(t[0].z,fmaxf(t[1].z,t[2].z))-Z0)/C;if(M[i]<0||(long)(a1-a0+1)*(b1-b0+1)*(c1-c0+1)>60000)continue;for(int a=a0<0?0:a0;a<=a1&&a<NX;a++)for(int b=b0<0?0:b0;b<=b1&&b<NY;b++)for(int e=c0<0?0:c0;e<=c1&&e<NZ;e++){size_t k=((size_t)a*NY+b)*NZ+e;BODY}}
LOOP(H[k+1]++;) for(size_t k=0;k<(size_t)NX*NY*NZ;k++)H[k+1]+=H[k];L=malloc(4L*H[(size_t)NX*NY*NZ]);int*P=malloc(4L*NX*NY*NZ);memcpy(P,H,4L*NX*NY*NZ);LOOP(L[P[k]++]=i;)
int*S=calloc(n,4),st=0;f=fopen(v[1],"rb");float r[9];/* sample limb ax ay az bx by bz r */while(fread(r,4,9,f)==9){st++;V p={r[2],r[3],r[4]},q={r[5],r[6],r[7]};F R=r[8];int hm[24],hn=0;F hd[24];long ht[24];int a0=(fminf(p.x,q.x)-R-X0)/C,a1=(fmaxf(p.x,q.x)+R-X0)/C,b0=(fminf(p.y,q.y)-R-Y0)/C,b1=(fmaxf(p.y,q.y)+R-Y0)/C,c0=(fminf(p.z,q.z)-R-Z0)/C,c1=(fmaxf(p.z,q.z)+R-Z0)/C;for(int a=a0<0?0:a0;a<=a1&&a<NX;a++)for(int b=b0<0?0:b0;b<=b1&&b<NY;b++)for(int e=c0<0?0:c0;e<=c1&&e<NZ;e++){size_t k=((size_t)a*NY+b)*NZ+e;for(int j=H[k];j<H[k+1];j++){int i=L[j];if(S[i]==st)continue;S[i]=st;F d=sqrtf(segtri(p,q,T[i*3],T[i*3+1],T[i*3+2]));if(d>=R)continue;int m=0;for(;m<hn;m++)if(hm[m]==M[i])break;if(m==hn){if(hn==24)continue;hm[hn]=M[i];hd[hn]=9;ht[hn]=0;hn++;}if(d<hd[m]){hd[m]=d;ht[m]=i;}}}
for(int m=0;m<hn;m++){V*t=T+ht[m]*3;printf("%d %d %d %.3f %.2f %.2f %.2f\n",(int)r[0],(int)r[1],hm[m],hd[m]/R,(t[0].x+t[1].x+t[2].x)/3,(t[0].y+t[1].y+t[2].y)/3,(t[0].z+t[1].z+t[2].z)/3);}}}
