/* Pass 1 baker: tileable ridged noise -> domain warp -> carved flight corridor -> hydraulic erosion -> slope cap.
   gcc -O3 -ffast-math erode.c -lm -o erode && ./erode out.ppm [droplets] [seed]
   Output: binary PPM (N x N). R,G = 16-bit height, B = water flow (gullies). Convert to PNG losslessly.
   -DHARBOUR bakes the small night-harbour world instead (2 m cells, a bay with a building shelf on its +x shore).
   metres = (R*256+G)/65535*2000-200.  Tile is N*CELL metres and repeats seamlessly on both axes. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define N 1024
#ifdef HARBOUR
#define CELL 2.0f
#else
#define CELL 7.5f
#endif
#define W(i) ((i)&(N-1))
#define TAU 6.2831853f
static float h[N*N],fl[N*N],t[N*N]; static int seed=7; static unsigned long long rs=88172645463325252ull;
static float rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (rs>>40)/(float)(1<<24);}
static unsigned hs(int x,int y,int s){unsigned a=x*374761393u+y*668265263u+(s+seed)*2246822519u;a=(a^(a>>13))*1274126177u;return a^(a>>16);}
static float gr(int x,int y,int p,int s,float dx,float dy){x=((x%p)+p)%p;y=((y%p)+p)%p;float a=(hs(x,y,s)&65535)/65536.f*TAU;return cosf(a)*dx+sinf(a)*dy;}
/* x,y in 0..1 tile space, p = lattice period, so every octave wraps */
static float pn(float x,float y,int p,int s){x*=p;y*=p;int X=floorf(x),Y=floorf(y);float a=x-X,b=y-Y,u=a*a*a*(a*(a*6-15)+10),v=b*b*b*(b*(b*6-15)+10);
 float q=gr(X,Y,p,s,a,b),r=gr(X+1,Y,p,s,a-1,b),c=gr(X,Y+1,p,s,a,b-1),d=gr(X+1,Y+1,p,s,a-1,b-1);
 return 1.5f*((q+(r-q)*u)+((c+(d-c)*u)-(q+(r-q)*u))*v);}
static float ss(float a,float b,float x){x=(x-a)/(b-a);x=x<0?0:x>1?1:x;return x*x*(3-2*x);}
/* the flight path: the game and the clouds use this same formula */
static float path(float z){float k=TAU/(N*CELL);return 420*sinf(k*z)+160*sinf(2*k*z+1.3f);}
#ifdef HARBOUR
/* e = metres inland from the shoreline, shelf = width of the flat building ground */
static float shore(float x,float y,float*shelf){float X=x*N*CELL,Z=y*N*CELL,L=N*CELL,s=X-L/2-40*sinf(TAU*y);s-=L*roundf(s/L);
 float a=(Z-1024)/230,b=(Z-1015)/170,v=s>0?expf(-b*b*b*b):0;*shelf=8+52*v;return fabsf(s)-(70+110*expf(-a*a))+(1-.8f*v)*(26*pn(x,y,9,60)+9*pn(x,y,31,61));}
static float ground(float e){return e<0?fmaxf(-14,-.6f+e*.22f):-.6f+ss(0,9,e)*2.6f+ss(5,60,e)*3;}
#endif
static float samp(float x,float y,float*gx,float*gy){int X=floorf(x),Y=floorf(y);float u=x-X,v=y-Y;float a=h[W(Y)*N+W(X)],b=h[W(Y)*N+W(X+1)],c=h[W(Y+1)*N+W(X)],d=h[W(Y+1)*N+W(X+1)];
 *gx=(b-a)*(1-v)+(d-c)*v;*gy=(c-a)*(1-u)+(d-b)*u;return a*(1-u)*(1-v)+b*u*(1-v)+c*(1-u)*v+d*u*v;}
int main(int c,char**v){long drops=c>2?atol(v[2]):1500000;if(c>3)seed=atoi(v[3]);
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){float x=i/(float)N,y=j/(float)N;
  float wx=x+.045f*pn(x,y,4,1)+.014f*pn(x,y,11,2),wy=y+.045f*pn(x,y,4,3)+.014f*pn(x,y,11,4);
  float a=1,s=0,pr=1,no=0;int p=5;for(int o=0;o<8;o++){float n=1-fminf(1,1.55f*fabsf(pn(wx,wy,p,10+o)));n*=n;s+=a*n*pr;no+=a;pr=.25f+.75f*n;a*=.56f;p=p*2+(o==0);}
  s/=no;
#ifdef HARBOUR
  float sw,e=shore(x,y,&sw),X0=i*CELL,Z0=j*CELL;h[j*N+i]=ground(e)+ss(sw,sw+330,e)*(12+640*powf(s,1.2f)*(.72f+.55f*pn(x,y,3,40))*(1-.62f*(X0>1024)*expf(-(Z0-1015)*(Z0-1015)/150000.f)*(1-ss(1500,1900,X0))));}
#else
  float X=i*CELL,d=X-(N*CELL/2)-path(j*CELL),L=N*CELL;d-=L*roundf(d/L);d=fabsf(d);
  d+=90*pn(x,y,9,30)+35*pn(x,y,23,31);
  float m=ss(150,1250,d),big=.72f+.55f*pn(x,y,3,40);
  h[j*N+i]=-70+m*(210+1950*powf(s,1.2f)*big)+18*ss(120,500,d)*pn(x,y,40,33);}
#endif
 /* hydraulic erosion in cell units */
 for(int i=0;i<N*N;i++)h[i]/=CELL;
 enum{R=3};static float bw[49];float bs=0;for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++){float w=R-sqrtf(x*x+y*y);w=w>0?w:0;bw[(y+R)*7+x+R]=w;bs+=w;}for(int i=0;i<49;i++)bw[i]/=bs;
 for(long k=0;k<drops;k++){float x=rnd()*N,y=rnd()*N,dx=0,dy=0,sp=1,wa=1,se=0;
  for(int l=0;l<90;l++){int X=floorf(x),Y=floorf(y);float u=x-X,vv=y-Y,gx,gy,h0=samp(x,y,&gx,&gy);if(h0<-3)break;
   dx=dx*.08f-gx*.92f;dy=dy*.08f-gy*.92f;float le=sqrtf(dx*dx+dy*dy);if(le<1e-6f)break;dx/=le;dy/=le;x+=dx;y+=dy;
   float g1,g2,dh=samp(x,y,&g1,&g2)-h0;float cap=fmaxf(-dh,.012f)*sp*wa*1.5f;
   fl[W(Y)*N+W(X)]+=wa;
   if(se>cap||dh>0){float de=dh>0?fminf(dh,se):(se-cap)*.25f;se-=de;de*=.55f; /* most sediment is carried out to sea, otherwise closed basins fill up flat */
    h[W(Y)*N+W(X)]+=de*(1-u)*(1-vv);h[W(Y)*N+W(X+1)]+=de*u*(1-vv);h[W(Y+1)*N+W(X)]+=de*(1-u)*vv;h[W(Y+1)*N+W(X+1)]+=de*u*vv;}
   else{float er=fminf((cap-se)*.3f,-dh);for(int b=-R;b<=R;b++)for(int a=-R;a<=R;a++)h[W(Y+b)*N+W(X+a)]-=er*bw[(b+R)*7+a+R];se+=er;}
   sp=sqrtf(fmaxf(.01f,sp*sp-dh*2.f));if(sp>5)sp=5;wa*=.985f;}}
 /* thermal pass: nothing steeper than ~62 degrees, so no spikes or walls */
 for(int it=0;it<40;it++){memcpy(t,h,sizeof h);for(int j=0;j<N;j++)for(int i=0;i<N;i++){static const int q[4][2]={{1,0},{-1,0},{0,1},{0,-1}};for(int n=0;n<4;n++){int o=W(j+q[n][1])*N+W(i+q[n][0]);float d=t[j*N+i]-t[o];if(d>1.9f){float m=(d-1.9f)*.2f;h[j*N+i]-=m;h[o]+=m;}}}}
 float lo=1e9,hi=-1e9;FILE*f=fopen(v[1],"wb");fprintf(f,"P6\n%d %d\n255\n",N,N);
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){float H=h[j*N+i]*CELL,X=i*CELL,L=N*CELL,d=X-L/2-path(j*CELL);d-=L*roundf(d/L);d=fabsf(d);
#ifdef HARBOUR
  float sw,e=shore(i/(float)N,j/(float)N,&sw);H=H+(ground(e)-H)*(1-ss(sw,sw+14,e));
#else
  if(d<170)H=fminf(H,-25+ss(110,170,d)*22); /* corridor stays flyable whatever erosion did */
#endif
  if(H<lo)lo=H;if(H>hi)hi=H;int q=(H+200)/2000*65535;q=q<0?0:q>65535?65535:q;int b=logf(1+fl[j*N+i])*32;fputc(q>>8,f);fputc(q&255,f);fputc(b>255?255:b,f);}
 fclose(f);fprintf(stderr,"height %.0f..%.0f m\n",lo,hi);}
