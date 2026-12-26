#include <stdio.h>
#include <stdlib.h>
#include "fm.h"
#include <string.h>
#define W 240
#define H 240
typedef unsigned char u8; typedef unsigned int u32;
static u8 fb[H][W][3]; 

static const int B4[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
static inline float cl(float v,float a,float b){return v<a?a:v>b?b:v;}
static float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static u32 h2(int x,int y){u32 h=x*374761393u+y*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static float hf(int x,int y){return (h2(x,y)&0xffff)/65535.f;}
/* noise from a 128x128 table that fits the small cache */
static u8 NT[128*129];
static void ns_init(void){for(int j=0;j<129;j++)for(int i=0;i<128;i++)NT[j*128+i]=(u8)(hf(i*7+3,(j&127)*13+5)*255.f);}
static inline float ns(float x,float y){int i=fm_fi(x),j=fm_fi(y);float u=x-(float)i,v=y-(float)j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 const u8*r=NT+(j&127)*128;int a=i&127,b=(i+1)&127;int p=r[a],q=r[b],s=r[a+128],t=r[b+128];float m=(float)p+(float)(q-p)*u,n=(float)s+(float)(t-s)*u;return (m+(n-m)*v)*(1/255.f);}
static float fbm(float x,float y){return .5f*ns(x,y)+.27f*ns(x*2.1f+7,y*2.1f+3)+.15f*ns(x*4.3f+1,y*4.3f)+.08f*ns(x*8.7f,y*8.7f+5);}
/* ramps, dark->light */
static const u32 SKY[12]={0x141a2c,0x1c2438,0x263148,0x323f58,0x404f69,0x51617a,0x65748a,0x7d8896,0x979c9f,0xb3aea2,0xd2c09c,0xf0d596};
static const u32 SEA[11]={0x0c1524,0x101d30,0x15283d,0x1b354b,0x24455a,0x30586a,0x426d7a,0x5c858a,0x82a09a,0xb4b79c,0xecd49a};
static const u32 RED[8]={0x24121f,0x3b1624,0x581c28,0x7a262b,0x9c342d,0xbb4a33,0xd66c43,0xeb9a60};
static const u32 GRS[9]={0x0b1018,0x10181f,0x162326,0x1e302b,0x2a3f31,0x3b5139,0x546543,0x787a50,0xa89560};
static const u32 PTH[8]={0x12141e,0x1c1f2b,0x292d3a,0x3a3d49,0x504f56,0x6c6560,0x90806a,0xbda076};
static const u32 COAT[6]={0x161420,0x2b2030,0x5a3a22,0x94602a,0xc98c35,0xecb850};
static const u32 WARM[5]={0x5a3324,0x9a5a2c,0xd98d3c,0xf6c561,0xfff0b4};
static inline void put(int x,int y,u32 c){if(x<0||y<0||x>=W||y>=H)return;fb[y][x][0]=c>>16;fb[y][x][1]=c>>8;fb[y][x][2]=c;}
static inline u32 rp(const u32*r,int n,float v,int x,int y){int i=floorf(v+(B4[y&3][x&3]+.5f)/16.f*.8f+.1f);return r[i<0?0:i>=n?n-1:i];}
static float seaL[H][W];
#define PUT2(R,N,V) do{put(x,y,rp(R,N,V,x,y));put(x+1,y,rp(R,N,V,x+1,y));put(x,y+1,rp(R,N,V,x,y+1));put(x+1,y+1,rp(R,N,V,x+1,y+1));}while(0)
/* painted figure helper */
static void disc(float cx,float cy,float rx,float ry,const u32*r,int n,float base,float lit){
 for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float a=(x+.5f-cx)/rx,b=(y+.5f-cy)/ry;if(a*a+b*b<=1)put(x,y,r[(int)cl(base+lit*(-a*.8f-b*.6f)+.5f,0,n-1)]);}}
static void limb(float x0,float y0,float x1,float y1,float w,u32 c,u32 c2){int n=20;for(int i=0;i<=n;i++){float t=i/(float)n,x=x0+(x1-x0)*t,y=y0+(y1-y0)*t;int a=floorf(x-w/2+.5f);for(int k=0;k<(int)w;k++)put(a+k,(int)floorf(y+.5f),k==0?c2:c);}}
static void gull(int x,int y,int ph,int big,u32 a,u32 b){
 static const int dy[4]={-3,-1,2,-1};int d=dy[ph&3];int s=big?7:4;
 for(int i=1;i<=s;i++){float t=i/(float)s;int yy=y+(int)roundf(d*sinf(t*2.0f)*(big?1.3f:.8f));put(x-i,yy,a);put(x+i,yy,a);if(big&&i<5){put(x-i,yy+1,b);put(x+i,yy+1,b);}}
 put(x,y,a);put(x+1,y,a);put(x,y+1,b);if(big){put(x-1,y+1,b);put(x+1,y+1,b);put(x+2,y,a);put(x+3,y,0xd98d3c);put(x-2,y+1,a);}}
static void text(u8 (*m)[240],int row0,int y0,int h,u32 c,float p){for(int y=0;y<h;y++)for(int x=0;x<W;x++)if(m[y][x]){
  if(p<1&&(B4[y&3][x&3]+.5f)/16>p)continue;for(int j=-1;j<=1;j++)for(int i=-1;i<=2;i++){int X=x+i,Y=y+j;if(X>=0&&X<W&&Y>=0&&Y<h&&m[Y][X])continue;put(X,y0+Y+0,0x0a0e1a);}}
 for(int y=0;y<h;y++)for(int x=0;x<W;x++)if(m[y][x]&&!(p<1&&(B4[y&3][x&3]+.5f)/16>p))put(x,y0+y,c);(void)row0;}
static float ghgt(float wx){return 184+3*sinf(wx*.021f)+2*sinf(wx*.047f+1);}
static int OLD=0;static void scene(float t,float loud,float wk){
 float q=floorf(t*12)/12;            /* scene moves in held steps */
 float cam=floorf(t*9), HZ=126;
 float wake=wk;                          /* day slowly gets lighter */
 float lx=floorf(206-cam*.11f), ly=44;          /* lantern */
 float ba=q*.62f; float bc=cosf(ba), bs=sinf(ba);
 /* SKY */
 for(int y=0;y<HZ;y+=2)for(int x=0;x<W;x+=2){ /* painted in 2x2, dithered in 1x1 */
  float g=1.2f+wake*.9f+3.6f*powf(y/HZ,1.6f);
  float py=60.f/(HZ+14-y);                      /* clouds flatten to the horizon */
  float u=(x-120)*py*.045f, n1,n2,v=g;
  float a=u+q*.16f+20, b=py*5.2f;
  n1=fbm(a,b);n2=fbm(a+.05f,b+.22f);
  float d=ss(.40f,.66f,n1)*(OLD?.35f:1);
  v+=d*(1.1f+7.5f*(n2-n1)+.9f*(y/HZ));          /* undersides catch the low light */
  float a2=u*1.7f+q*.30f+90;float m1=fbm(a2,b*1.6f),m2=fbm(a2+.04f,b*1.6f+.25f);
  float d2=ss(.52f,.70f,m1)*(OLD?.3f:1);if(OLD){v+=1.6f;float sx=x-74,sy=y-88,sr=sqrtf(sx*sx+sy*sy);v+=sr<9?6:3.4f*expf(-(sr-9)/16.f);}v=v*(1-d2*.75f)+d2*.75f*(g*.72f+.4f+8*(m2-m1));
  float sl=expf(-powf((y-117)/7.f,2))*expf(-powf((x-62)/62.f,2));  /* slit of low sun */
  v+=sl*(4.6f*wake)*(1-.45f*d2);
  float dx=x-lx,dy=y-ly,r=sqrtf(dx*dx+dy*dy)+.1f; /* beam in the mist */
  if(fabsf(bc)>.08f){float s=bc>0?1:-1;float al=dx*s,w=2+al*(.09f+.12f*fabsf(bs));if(al>0){float e=fabsf(dy+dx*.03f*s)/w;if(e<1)v+=(1-e*e)*3.3f*sqrtf(fabsf(bc))*expf(-al/150.f)*(.75f+.5f*n1);}}
  v+=2.6f*expf(-r/7.f)+1.1f*expf(-r/22.f)*(.5f+.5f*bs);
  PUT2(SKY,12,v);}
 /* far island and a ferry */
 for(int x=0;x<W;x++){float wx=x+cam*.05f;int h=2+(int)(2.6f*ns(wx*.06f,3)+1.2f*ns(wx*.3f,9));if(x<150)for(int k=0;k<h;k++)put(x,HZ-1-k,k==h-1?0x65748a:0x51617a);}
 if(OLD){int fx=(int)floorf(44+fmodf(t,60)*1.1f);for(int y=0;y<4;y++)for(int x=y;x<24-y;x++)put(fx+x,HZ-3+y,0x263148);
  for(int y=0;y<26;y++){put(fx+11,HZ-3-y,0x263148);for(int x=1;x<=(26-y)*.45f+1;x++)put(fx+11+x,HZ-4-y*.9f,x<3?0xb3aea2:0x7d8896);for(int x=1;x<=(24-y)*.32f;x++)put(fx+11-x,HZ-4-y*.9f,0x979c9f);}}
 else{ int fx=(int)floorf(30+t*1.25f);
 for(int y=0;y<5;y++)for(int x=0;x<26;x++){if(y==0&&(x<4||x>21))continue;put(fx+x,HZ-1-5+y+1,y<3?0xb3aea2:0x323f58);}
 for(int x=6;x<21;x++)for(int y=0;y<3;y++)put(fx+x,HZ-8+y,y==1&&x%3!=0?0xf6c561:0x979c9f);
 put(fx+17,HZ-9,0x404f69);put(fx+17,HZ-10,0x404f69);
}
 /* SEA */
 for(int y=HZ;y<196;y++)for(int x=0;x<W;x++){
  float d=(y-HZ)+1.5f,z=70/d;float wx=(x-120)*z*.05f+cam*.004f;
  float wv=sinf(z*5.5f+wx*.5f+q*1.5f)+.6f*sinf(z*9.f-wx*1.3f+q*2.1f)+1.5f*(ns(wx*2.6f-q*.7f,z*7+q*.5f)-.5f);
  float v=2.0f+wake*.6f+1.9f*expf(-d/16.f)+wv*(.45f+.35f*loud);
  float gl=expf(-powf((x-62)/(26+d*.8f),2));v+=wake*gl*(3.4f*expf(-d/34.f))*(.45f+.55f*cl(wv+.4f,0,1.5f));
  float rl=expf(-powf((x-lx)/(5+d*.12f),2));v+=rl*1.6f*cl(wv,0,1);
  if(wv>1.55f&&d>9)v+=2.4f;                     /* wind crests */
  put(x,y,rp(SEA,11,v,x,y));}
 /* DUNE + lighthouse: middle plane */
 for(int x=0;x<W;x++){float wx=x+cam*.11f;float hh=21*ss(118,182,wx)+4*ns(wx*.05f,2)*ss(120,170,wx);if(hh<1.5f)continue;int top=147-(int)hh;
  int bot=146+(int)(4*ns(wx*.09f,8)+2.5f*ss(120,200,wx));put(x,bot,0x82a09a);if(hf((int)wx,(int)(q*3)/3)>.4f)put(x,bot+1,0x426d7a);for(int y=top;y<bot;y++){float n=ns(wx*.13f,y*.22f);float v=2.6f+(OLD?1.8f:0)+wake*.8f-(y-top)*.10f+(n-.5f)*2.6f+(ns((wx-3)*.05f,2)-ns((wx+3)*.05f,2))*5;if(y==top)v+=1.6f;put(x,y,rp(GRS,9,v,x,y));}}
 int bx=lx;for(int y=52;y<128;y++){float k=(y-52)/76.f,hw=5.5f+k*4.5f;for(int x=-(int)hw;x<=(int)hw;x++){float a=x/hw;float v=3.4f+wake*.6f-2.9f*a-1.6f*a*a;
   int seam=((y-52)%13==0);if(seam)v-=1.2f;if((y-52)%13==1)v+=.7f;put(bx+x,y,rp(RED,8,v,x&1,y&1));}
  if((y-58)%26<4&&y<120&&y>=58){put(bx-1,y,0x24121f);put(bx,y,0x24121f);if((y-58)%26==1)put(bx,y,0xf6c561);}}
 for(int x=-8;x<=8;x++){put(bx+x,51,0x979c9f);put(bx+x,50,0x3b1624);if(x%2==0){put(bx+x,48,0x65748a);put(bx+x,49,0x65748a);}put(bx+x,47,0x7d8896);}
 for(int y=40;y<50;y++)for(int x=-4;x<=4;x++)put(bx+x,y,(x==-4||x==4||x==0)?0x24121f:WARM[(int)cl(2+2*fabsf(bs)*(y>41&&y<48),0,4)]);
 for(int i=0;i<5;i++)for(int x=-(5-i);x<=5-i;x++)put(bx+x,39-i,x<0?0x9c342d:0x581c28);put(bx,33,0x3b1624);put(bx,32,0x3b1624);
 /* keeper's houses */
 for(int k=0;k<2;k++){int hx=bx-30+k*44,hy=126+k*2;for(int y=0;y<9;y++)for(int x=0;x<15;x++)put(hx+x,hy+y-6,x<5?0x979c9f:0x65748a);
  for(int i=0;i<6;i++)for(int x=i;x<17-i;x++)put(hx-1+x,hy-7-i,x<8?0x7a262b:0x3b1624);
  for(int j=0;j<3;j++)for(int i=0;i<2;i++){put(hx+3+i,hy-3+j,0xf6c561);put(hx+9+i,hy-3+j,0xf6c561);}}
 /* gulls, carried by the wind */
 for(int g=0;g<7;g++){int big=g<3;float sp=big?17+g*3:8+g;float x=fmodf(g*71+q*sp,300)-30;float y=(big?66:44)+g*7+7*sinf(q*.5f+g*2);int ph=(int)(q*(big?5:4)+g*1.7f);if(((int)(q*.4f+g))%3==0)ph=1;
  gull((int)x,(int)y,ph,big,big?0xd8d8d0:0x979c9f,big?0x7d8896:0x65748a);}
 /* DIKE: near plane, lamps and path */
 float lamp0=-fmodf(cam,130);
 for(int x=0;x<W;x++){float wx=x+cam;int top=ghgt(wx)-9;
  for(int y=top;y<202;y++){float dep=y-top;float L=0;for(int k=0;k<(OLD?0:4);k++){float px=lamp0+k*130+22,dx=(x-px)/34.f,dy=(y-(ghgt(px+cam)-2))/11.f;L+=expf(-(dx*dx+dy*dy));}
   int path=dep>=7&&dep<15;
   if(path){float v=2.0f+wake*.5f+L*3.4f+(ns(wx*.35f,y*.9f)-.5f)*1.6f;if(dep==7)v+=1;put(x,y,rp(PTH,8,v,(int)wx,y));}
   else{float v=1.9f+wake*.6f+(OLD?3.4f*ns(wx*.5f,y*1.1f)+.8f:0)+L*2.8f+(ns(wx*.22f,y*.4f)-.5f)*2.4f-(dep>15?(dep-15)*.16f:0);put(x,y,rp(GRS,9,v,(int)wx,y));}}
  /* bending grass */
  int gi=(int)wx;if(hf(gi,77)>.45f){int gh=3+hf(gi,5)*6;float b=1.2f+1.6f*ns(wx*.03f-q*1.6f,1)+.5f*loud;for(int k=0;k<gh;k++){float s=k/(float)gh;put(x+(int)(b*s*s*2.6f),top-k,GRS[(int)cl(2+wake+s*3.2f,0,7)]);}}}
 for(int k=0;k<(OLD?0:3);k++){int px=lamp0+k*130+8;int gy=ghgt(px+cam)-9;if(px<-30||px>W+20)continue;
  for(int y=gy-46;y<gy+2;y++){put(px,y,0x323f58);put(px+1,y,0x141a2c);}for(int x=0;x<13;x++)put(px+x,gy-47,0x323f58);
  for(int x=8;x<16;x++){put(px+x,gy-47,0x141a2c);if(x>8&&x<15)put(px+x,gy-46,0xfff0b4);if(x>8&&x<15)put(px+x,gy-45,0xf6c561);}
  for(int y=0;y<44;y++){int w=3+y/4;for(int x=-w;x<=w;x++){int X=px+12+x,Y=gy-44+y;if(X<0||X>=W)continue;if((B4[Y&3][X&3]+.5f)/16<.30f*(1-y/46.f)*(1-fabsf(x)/(w+1.f))){u8*p=fb[Y][X];p[0]=cl(p[0]+52,0,255);p[1]=cl(p[1]+38,0,255);p[2]=cl(p[2]+14,0,255);}}}}
 signpost(cam,t);
 /* WALKER */
 {float sx=92,wx=sx+cam;float gy=ghgt(wx)+2;float ph=t*9/9.0f*3.1416f*.98f;ph=floorf(ph*12/6.2832f)*6.2832f/12; /* 12 poses */
  float bob=fabsf(sinf(ph))*1.6f;float hy=gy-15-roundf(bob*.6f);int near;
  float L=0;for(int k=0;k<(OLD?0:4);k++){float d=(sx-(lamp0+k*130+20))/30;L+=expf(-d*d);}
  for(near=0;near<2;near++){float p=ph+(near?0:3.1416f);float fxo=sinf(p)*5.0f,lift=cl(cosf(p),0,1)*3.0f;
   float kx=sx+fxo*.5f+1.3f+lift*.5f,ky=gy-7-lift*.5f;u32 c=near?0x263148:0x141a2c,c2=near?0x404f69:0x1c2438;
   limb(sx,hy+1,kx,ky,3,c,c2);limb(kx,ky,sx+fxo-lift*.8f,gy-1-lift,3,c,c2);int ax=sx+fxo-lift*.8f;for(int i=-1;i<4;i++)put(ax+i,(int)(gy-lift),0x0c1524);}
  float b=1.2f+L*1.5f;
  for(int y=0;y<14;y++){float w=y<3?3.2f:3.4f+y*.17f;float flap=y>9?1.6f*sinf(q*7)+1.5f:0;for(int x=-(int)w;x<=(int)(w+flap);x++){float a=x/w;put(sx+x,hy-11+y,COAT[(int)cl(b+1.5f-1.5f*a+((x+y)&1)*.3f,1,5)]);}}
  float aa=sinf(ph+3.1416f)*3.5f;limb(sx,hy-9,sx+aa*.6f-1,hy-4,3,COAT[(int)cl(b+.6f,1,4)],COAT[(int)cl(b+1.9f,2,5)]);limb(sx+aa*.6f-1,hy-4,sx+aa+1,hy+0,3,COAT[(int)cl(b+.6f,1,4)],COAT[(int)cl(b+1.9f,2,5)]);
  disc(sx+1,hy-15,3.6f,3.8f,(const u32[]){0x6b4030,0xa86a4a,0xd89a6c,0xf0c090},4,1.6f+L*.5f,1.1f);
  for(int y=0;y<4;y++)for(int x=-4;x<=4;x++)if(!(y==0&&(x<-2||x>2)))put(sx+1+x,hy-20+y,y==3?(x<0?0x82a09a:0x426d7a):(x<-1?0x5c858a:0x24455a));
  put(sx+1,hy-21,0xd2c09c);put(sx+3,hy-15,0x141a2c);put(sx+5,hy-14,0xd89a6c);
  for(int i=0;i<18;i++){int y=hy-10+roundf(1.9f*sinf(i*.55f-q*8)*(i/18.f)-i*.22f);u32 c=(i/3)&1?0xbb4a33:0xeb9a60;put(sx+2+i,y,c);put(sx+2+i,y+1,(i/3)&1?0x7a262b:0xbb4a33);if(i<14)put(sx+2+i,y+2,0x7a262b);}
  for(int x=-3;x<=4;x++){put(sx+x,hy-11,0xeb9a60);put(sx+x,hy-10,0xbb4a33);}}
 /* blown leaves, 2px */
 for(int i=0;i<9;i++){float x=fmodf(i*47+q*(44+i*5),280)-20,y=150+i*5+8*sinf(q*1.7f+i);put(x,y,0xc98c35);put(x+1,y+(((int)(q*6)+i)&1),0x94602a);}
}
