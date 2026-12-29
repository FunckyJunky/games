#include <stdio.h>
static int SIGN=0;static void signpost(float cam,float t);static void dialcode(void);
#include "kit.h"
#include "day.gen.h"   /* made by pipe/make.py from day/day.json */
#include "voice.h"
#include "bank.h"      /* made by pipe/vq.py from assets/vragen.json */
#include "klv.h"       /* made by pipe/klets.py from assets/klets.json */
#ifdef WEB
#define EXP(n) __attribute__((export_name(#n)))
#else
#define EXP(n)
#endif
u8 blob[D_LEN+64];
/* ONLINE: error.online, the same hut on an iPhone, where the real Glovia is there too (live.h). On the FunKey all of this is nothing */
#ifdef ONLINE
#define NAME_ "Glovia"
#define ONL_ 1
static int lcall=0,lnews=0;static float llvl=0;static char lt[30][1900]; /* 0 what she says now, 1-6 the journal of today and the five days before, 7 a line of the song, 8 a title, 10-29 the news of now, a page each */
static int lpm=-1,lsong=0,lsdir=1,lnohi=0;static float llook=0,lstep=0; /* mouths in a fresh show, another song than the morning song, tilting the phone, walking with it */
#else
#define NAME_ "Glovia"
#define ONL_ 0
enum{lcall=0,lnews=0,lpm=-1,lsong=0,lsdir=1};static const float llvl=0,llook=0,lstep=0;
#endif
static u8 fw[112],fg[112][20][16];
static float ot=0,mt=0;static int snd=0; /* clock, media clock, sound wanted */
enum{S_BLIP=S_NTRK,S_OPEN,S_BACK,S_PAGE,S_STOP,S_N0,S_N1,S_N2,S_N3,S_WIN,S_PEN};
#define TB(k) TR_[k].t,TR_[k].b
static void play(int s){snd=s;}
static int curcap=-1;
static void loadcap(int tT,int tB){if(curcap==tT)return;curcap=tT;u8*p=blob+tT;memcpy(&nc,p,4);p+=4;for(int i=0;i<nc;i++){memcpy(&cs[i],p,4);memcpy(&ce[i],p+4,4);memcpy(&cn[i],p+8,4);memcpy(ct[i],p+12,80);p+=92;}memcpy(cap,blob+tB,nc*38*240);}
static void ch(int c,int x,int y,int s,u32 col){if(c<32||c>143)return;for(int j=0;j<20;j++)for(int i=0;i<16;i++)if(fg[c-32][j][i])for(int b=0;b<s;b++)for(int a=0;a<s;a++)put(x+i*s+a,y+j*s+b,col);}
static int tlen(const char*s,int k){int w=0;for(;*s;s++)w+=fw[(u8)*s-32]*k;return w;}
static void T(const char*s,int x,int y,int k,u32 c){for(;*s;s++){ch((u8)*s,x,y,k,c);x+=fw[(u8)*s-32]*k;}}
static void TO(const char*s,int x,int y,int k,u32 c){for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)if(a||b)T(s,x+a,y+b,k,0x0a0e1a);T(s,x,y,k,c);}
static void TC(const char*s,int y,int k,u32 c){T(s,(W-tlen(s,k))/2,y,k,c);}
static void TCO(const char*s,int y,int k,u32 c){TO(s,(W-tlen(s,k))/2,y,k,c);}
/* a big word with an outline; p 0..1 lets it appear in dots; x<0 = in the middle */
static void title(const char*s,int k,int x,int y,u32 c,float p){if(p<=0)return;if(x<0)x=(W-tlen(s,k))/2;for(int pass=0;pass<2;pass++){int X=x;for(const char*q=s;*q;q++){int g=(u8)*q;if(g>31&&g<144){for(int j=0;j<20*k;j++)for(int i=0;i<16*k;i++)if(fg[g-32][j/k][i/k]&&(p>=1||(B4[(y+j)&3][(X+i)&3]+.5f)/16<=p)){if(pass)put(X+i,y+j,c);else for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)put(X+i+a,y+j+b,0x0a0e1a);}X+=fw[g-32]*k;}}}}
#include "art/num.h"
static void signpost(float cam,float t){if(!SIGN)return;int x=300-(int)fmodf(cam+60,300)-40;if(x>W)return;int y=ghgt(x+cam)-30;rect(x+18,y+14,3,20,0x4a2e22);rect(x+18,y+14,1,20,0x8a5a38);rect(x,y,40,17,0x2a1814);rect(x+1,y+1,38,15,0xb07a48);rect(x+1,y+1,38,1,0xe0b078);rect(x+1,y+15,38,1,0x7a4a2c);T(CODE,x+20-tlen(CODE,1)/2,y-1,1,0x2a1410);(void)t;}
static void dialcode(void){if(SIGN)T(CODE,146-tlen(CODE,1)/2,110,1,0x5a2a1c);}
static u32 mix(u32 a,u32 b,float t){t=cl(t,0,1);int r=0;for(int s=0;s<24;s+=8){float x=(a>>s)&255,y=(b>>s)&255;r|=(int)(x+(y-x)*t)<<s;}return r;}
static void cappanel(float t){for(int y=202;y<H;y++)for(int x=0;x<W;x++)put(x,y,y==202?0x4a2a1c:y==203?0x1c100c:0x140d10);
 for(int i=0;i<nc;i++)if(t>=cs[i]&&t<ce[i])for(int y=0;y<36;y++)for(int x=0;x<W;x++){int w=cap[i][y+1][x];if(w&&203+y<240)put(x,203+y,t>=ct[i][w-1]-.05f?0xfff0dc:0x6b5650);}}
static void treasure_big(int x,int y);
static int found=0,npod=0,podsel=0,podon=-1;static char pod[12][96];static float podlen=0; /* found: treasures of this week, one bit each */
static int cabopen=0,dig[3]={1,1,1},tried=0;static float cabt=0,shk=0,roll[3];
/* little copper lighthouse, k = size */
static void mini(int x,int y,int k){static const u32 CU[5]={0x4a2418,0x8a4a28,0xc87a3c,0xf0b060,0xfff0b4};for(int j=0;j<13*k;j++){float w=(1.6f+j/(13.f*k)*1.9f)*k;for(int i=-w;i<=w;i++){float a=i/w;put(x+i,y-13*k+j,CU[(int)cl(2.5f-1.7f*a-(((j/k)%4)==0?.8f:0),0,4)]);}}rect(x-3*k,y,6*k+1,k,CU[1]);rect(x-2*k,y-14*k,4*k+1,k,CU[1]);rect(x-k,y-17*k,2*k+1,3*k,CU[4]);for(int j=0;j<2*k;j++)rect(x-j-1,y-19*k+j,2*j+3,1,CU[2]);}
/* brass plate with the code of the day */
static void plate(int x,int y){int w=tlen(CODE,1)+10;rect(x,y,w,17,0x3a2414);rect(x+1,y+1,w-2,15,0xd6a24a);rect(x+1,y+1,w-2,1,0xffe8a8);rect(x+1,y+15,w-2,1,0x9a6a2c);T(CODE,x+5,y-1,1,0x3a2010);}
/* ================= the room ================= */
#define RW 886
#define RH 202
static float al[RH][RW][3],lm[RH][RW][3],fr[RH][RW];static u8 em[RH][RW];static int emis=0;
static void pr(int x,int y,u32 c){if(x<0||y<0||x>=RW||y>=RH)return;al[y][x][0]=(c>>16)&255;al[y][x][1]=(c>>8)&255;al[y][x][2]=c&255;em[y][x]=emis;}
static void bx(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)pr(x+i,y+j,c);}
static u32 dk(u32 c,float k){int r=0;for(int s=0;s<24;s+=8){int v=((c>>s)&255)*k;r|=(v>255?255:v)<<s;}return r;}
/* for the pictures of every day: the wayside board with the code, and Glovia small (lean = pixels against the wind; arm 0 down, 1 waves, 2 holds her hat) */
static void board(float x,float y){rect(x+19,y+16,3,24,0x4a3a34);rect(x,y,42,18,0x2a2430);rect(x+1,y+1,40,16,0x4a7a88);rect(x+1,y+1,40,1,0x9ad0d8);T(CODE,x+21-tlen(CODE,1)/2,y-1,1,0xf4fbf0);}
static void gsmall(float x,float y,float ph,float lean,int arm){float s=sinf(ph);int b=fabsf(s)*1.6f;PX=put;pl(x-1,y-10,x-1+5*s,y,2,0xe8b898);pl(x+1,y-10,x+1-5*s,y,2,0xc89878);pb(x-3+5*s,y-1,5,2,0x3a6a8a);pb(x-1-5*s,y-1,5,2,0x3a6a8a);
 for(int j=0;j<15;j++)pb(x-3-j*.22f+lean*(1-j/15.f),y-24-b+j,7+j*.44f+(j>9?2+sinf(ot*9)*1.4f:0),1,j&1?0xe8788c:0xf4a0ac);for(int k=0;k<6;k++)pl(x+lean+2,y-34-b+k,x+lean+13+k%3*2,y-35-b+k*1.6f+2*sinf(ot*8+k),2,k&1?0xa84a28:0xc86a3a);po(x+lean,y-30-b,8,9,0xc86a3a,0xa84a28,0x7a3018);po(x+lean-1.5f,y-29-b,4.6f,5,0xffe0c0,0xf4c4a0,0xd89a78);pb(x+lean-4,y-30-b,1,2,0x2a2030);pb(x+lean-1,y-30-b,1,2,0x2a2030);pb(x+lean-3,y-26-b,2,1,0xc04050);
 if(arm==1)pl(x+lean+3,y-21-b,x+lean+11+3*sinf(ot*7),y-37-b,2,0xf0c8a0);else if(arm==2)pl(x+lean+4,y-21-b,x+lean+6,y-39-b,2,0xf0c8a0);else pl(x+lean+4,y-21-b,x+9,y-13-b,2,0xf4a0ac);}
/* wooden box: lit top and left edge, dark right and foot, grain along it */
static void wbox(int x,int y,int w,int h,u32 c,int seed){for(int j=0;j<h;j++)for(int i=0;i<w;i++){float g=.86f+.28f*ns(i*.09f+seed,j*.8f+seed*3);if(j==0)g*=1.34f;else if(i==0)g*=1.16f;if(i==w-1)g*=.62f;if(j==h-1)g*=.66f;pr(x+i,y+j,dk(c,g));}}
static void shad(float cx,float cy,float rx,float ry,float k){for(int y=cy-ry;y<=cy+ry;y++)for(int x=cx-rx;x<=cx+rx;x++){if(x<0||y<0||x>=RW||y>=RH)continue;float a=(x-cx)/rx,b=(y-cy)/ry,r=a*a+b*b;if(r<1){float m=1-k*(1-r);for(int c=0;c<3;c++)al[y][x][c]*=m;}}}
static void ball(float cx,float cy,float rx,float ry,u32 c){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float a=(x+.5f-cx)/rx,b=(y+.5f-cy)/ry;if(a*a+b*b<=1)pr(x,y,dk(c,.95f-.32f*a-.34f*b));}}
static void ln(float x0,float y0,float x1,float y1,int w,u32 c){int n=fabsf(x1-x0)+fabsf(y1-y0)+1;for(int i=0;i<=n;i++){float t=i/(float)n;bx(roundf(x0+(x1-x0)*t),roundf(y0+(y1-y0)*t),w,w,c);}}
/* the room can be changed (error.online: she does it when they ask): the fire 0 out .22 .45 1 1.6, the lamps, the little lights, the candle, the curtains (1 closed). want -> now, slowly */
static float rw_[5]={1,1,1,1,0},rn_[5]={1,1,1,1,0};
static float dke=0,ngx=0,ngy=0; /* licht.h: how dark it is when everything is out, 0..1, and where her night light is */
static float lmL[RH][RW][3],lmC[RH][RW][3];static float (*LM_)[RW][3]=lm;
#define LMP(g) LM_=(g)==1?lmL:(g)==3?lmC:lm;
static void lamp(float x,float y,float r,float R,float G,float B){for(int j=0;j<RH;j++)for(int i=0;i<RW;i++){float d=sqrtf((i-x)*(i-x)+(j-y)*(j-y)*1.25f)/r;float v=1/(1+d*d*2.6f);if(d>2.6f)v*=cl((3.4f-d)/.8f,0,1);LM_[j][i][0]+=v*R;LM_[j][i][1]+=v*G;LM_[j][i][2]+=v*B;}}
#define N 15
static const int OX[N]={44,106,166,216,268,330,400,466,518,572,628,680,802,850,742};
static const char*ON_[N]={"Ochtendkrant","Sterren van vannacht","Brief van gisteren","Podcast","Radio","Hoorspel","Vraag van Glovia","Dagboek","Tijdmachine","Mini-documentaire","Puzzel van de dag","Geheim kastje","Geluidswandeling","Radioshow","Prikbord"};
static const char*OS_[N]={"het nieuws in het kort","wat staat er boven je huis?","post uit een andere tijd",
#ifdef ONLINE
"vers van internet"
#else
"van je eigen kaart"
#endif
,"elke dag een nieuw nummer","elke dag een aflevering","ze is nieuwsgierig","wat jullie samen maken","honderd jaar terug","elke dag een onderwerp","elke dag een andere soort","wat is de code vandaag?","even ergens anders zijn","nieuws, weer en het lied","al je gevonden schatten"};
static int seen[N],nseen=0,answers=0;
static void bake(void){
 u32 LOG=0x8a5a38;
 for(int y=0;y<RH;y++)for(int x=0;x<RW;x++){
  if(y<164){int r=y%15;float p=(r+.5f)/15*2-1;int row=y/15;float s=sqrtf(cl(1-p*p,0,1));float g=.30f+.62f*s-.16f*p+.26f*(ns(x*.045f+row*17,r*.34f+row*5)-.5f);float kn=ns(x*.021f+row*31,row*7.3f);if(kn>.80f&&r>4&&r<11)g*=.72f;if(r==14)g*=.35f;if(r==0)g*=.8f;pr(x,y,dk(mix(LOG,0xa06a40,hf(row,3)),g*1.18f));}
  else{float d=y-160;float z=150/d;float wx=(x-RW/2)*1.f; int pl=(int)floorf(sqrtf(d)*2.1f);float e=sqrtf(d)*2.1f-pl;float g=.72f+.2f*hf(pl,((int)(x+hf(pl,5)*160))/96)+.26f*(ns(x*.05f+pl*13,d*.7f)-.5f);if(e<.16f)g*=.55f;if(((int)(x+hf(pl,5)*160))%96==0)g*=.55f;(void)z;(void)wx;pr(x,y,dk(0x7c4e34,g));}}
 for(int x=0;x<RW;x++){for(int y=0;y<11;y++)pr(x,y,dk(0x4c2e22,.7f+.5f*ns(x*.04f,y*.7f)+(y==10?-.3f:0)));for(int y=158;y<164;y++)pr(x,y,dk(0x5a3626,y==158?1.4f:.9f));}
 for(int k=0;k<9;k++){int x=k==7?708:k*102+2;wbox(x,0,9,164,0x5e3a28,k);}
 for(int x=0;x<RW;x++)for(int y=164;y<171;y++)for(int c=0;c<3;c++)al[y][x][c]*=.62f+.055f*(y-164);
 /* rugs */
 for(int k=0;k<2;k++){int cx=k?572:366,rw=k?78:104;for(int y=174;y<198;y++)for(int x=cx-rw;x<=cx+rw;x++){float a=(x-cx)/(float)rw,b=(y-185.5f)/12.f,r=a*a+b*b;if(r>1)continue;float g=.8f+.25f*hf(x/2,y);u32 c=r>.86f?0xe8d3a8:r>.62f?0xb0525a:r>.5f?0xe8d3a8:r>.2f?0x6d3a52:0xcf8a7a;if(((int)(atan2f(b,a)*9+20)&1)&&r>.62f&&r<.86f)c=0x8a3c4c;pr(x,y,dk(c,g));}}
 /* 0 door + paper */
 {int x=OX[0];wbox(x-24,56,48,108,0x4f3022,3);for(int i=0;i<4;i++)wbox(x-20+i*10,60,10,104,0x86543a,11+i);wbox(x-20,82,40,6,0x5f3a28,4);wbox(x-20,136,40,6,0x5f3a28,5);for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++)if(i*i+j*j<82){pr(x+i,100+j+4,(i*i+j*j>52)?0x3a241c:0x5f86a4);}bx(x-9,104,19,1,0x3a241c);bx(x,95,1,19,0x3a241c);ball(x+15,122,2.4f,2.4f,0xd6a24a);
  shad(x+2,172,26,5,.4f);wbox(x-20,169,42,6,0x6f5a40,8);bx(x-14,163,26,7,0xe9dfc6);bx(x-14,163,26,1,0xfffaf0);for(int i=0;i<4;i++)bx(x-12,165+i,i&1?14:20,1,i==0?0x3a3230:0x9a8f7e);bx(x+4,166,6,3,0x7d7466);
  /* coat on a peg */ bx(x+30,72,3,3,0xd6a24a);for(int j=0;j<44;j++){int w=5+j*.14f;for(int i=-w;i<=w;i++)pr(x+32+i,75+j,dk(0xd9a03a,1.0f-.05f*i-(((i+j/9)%5)==0?.18f:0)));}}
 /* 1 window + telescope */
 {int x=OX[1];wbox(x-27,44,54,72,0x5b3726,6);emis=2;bx(x-22,49,44,60,0x203048);emis=0;bx(x-1,49,3,60,0x6d4530);bx(x-22,76,44,3,0x6d4530);wbox(x-31,114,62,6,0x7a4c34,7);
  for(int s=0;s<2;s++)for(int j=0;j<74;j++){int w=11-(j>40?(j-40)/6:0)*0-(j<46?j/9:5-(j-46)/9);for(int i=0;i<w;i++){int X=s?x+31-i:x-31+i;pr(X,42+j,dk(0xb0525a,.8f+.3f*sinf(i*1.4f+j*.03f)));}}bx(x-34,40,68,3,0xd6a24a);
  shad(x+4,172,20,5,.4f);ln(x+4,142,x-8,172,2,0x4a2e22);ln(x+4,142,x+16,172,2,0x4a2e22);ln(x+4,142,x+5,174,2,0x5f3a28);for(int i=0;i<40;i++){float X=x-14+i*.92f,Y=150-i*.62f;int w=i>27?5:4;for(int q=-w;q<=w;q++)pr(X+q*.5f,Y+q*.75f,dk(i>36||i==27?0xf0c860:0xc08a3c,1.05f-.09f*q));}}
 /* 2 writing desk, letter, candle */
 {int x=OX[2];shad(x,173,30,6,.5f);wbox(x-24,130,48,6,0x9a6240,9);wbox(x-21,136,4,36,0x6a4230,2);wbox(x+17,136,4,36,0x6a4230,2);wbox(x-17,136,34,10,0x7e4f35,1);ball(x,141,1.6f,1.6f,0xd6a24a);bx(x-14,125,19,6,0xefe4c8);bx(x-14,125,19,1,0xffffff);ln(x-14,126,x-5,129,1,0xb8a888);ln(x+4,126,x-5,129,1,0xb8a888);bx(x-6,127,3,3,0xb0323a);
  bx(x+12,120,4,10,0xf2e6cc);bx(x+9,129,10,2,0xd6a24a);ball(x-19,123,3,4,0x3b4a7a);ln(x-19,120,x-13,106,1,0xf0ece0);ln(x-18,117,x-12,106,1,0xd8d0c0);
  /* picture frame */wbox(x-15,66,30,24,0xc08a3c,3);bx(x-12,69,24,18,0x7fa0b0);bx(x-12,79,24,8,0x3f6272);ln(x-8,78,x+2,78,1,0xf0e4c8);ln(x-3,70,x-3,78,1,0x5a3a2a);ln(x-2,71,x+3,77,1,0xf0e4c8);}
 /* 3 headphones on a stool */
 {int x=OX[3];shad(x,173,18,5,.45f);wbox(x-13,142,26,5,0x9a6240,4);ln(x-10,147,x-13,172,2,0x6a4230);ln(x+9,147,x+12,172,2,0x6a4230);bx(x-9,158,18,2,0x5f3a28);for(int k=0;k<60;k++){float a=3.1416f*k/59;bx(x+10*cosf(a)-1,133-12*sinf(a),3,2,k>14&&k<30?0x6f7788:0x3c4352);}ball(x-10,135,4,6,0xc8505a);ball(x+10,135,4,6,0xa03a48);bx(x-3,136,7,6,0x2a2f3c);emis=1;bx(x-1,138,3,2,0x7fe0c0);emis=0;}
 /* 4 radio on a cabinet */
 {int x=OX[4];shad(x,173,32,6,.5f);wbox(x-26,132,52,40,0x7a4a32,5);wbox(x-23,138,22,29,0x935c3c,6);wbox(x+1,138,22,29,0x935c3c,7);ball(x-4,152,1.5f,1.5f,0xd6a24a);ball(x+4,152,1.5f,1.5f,0xd6a24a);
  for(int j=0;j<27;j++)for(int i=-19;i<=19;i++){float e=0;if(j<8){float yy=(8-j)/8.f;e=powf(fabsf(i)/19.f,3)+yy*yy;}if(e<1)pr(x+i,105+j,dk(0xa8643a,1.12f-.012f*(i+19)-(j>24?.3f:0)+.2f*(ns(i*.2f,j*.9f)-.5f)));}
  for(int j=0;j<14;j++)for(int i=0;i<16;i++)if((i-8)*(i-8)/64.f+(j-7)*(j-7)/49.f<1)pr(x-17+i,113+j,(i+j)&1?0x4a2c20:0xd0b080);emis=1;bx(x+2,112,14,7,0xffd48a);emis=0;bx(x+2,115,14,1,0xb06a30);bx(x+9,112,1,7,0xc03a2a);ball(x+5,125,2.6f,2.6f,0xf0d090);ball(x+13,125,2.6f,2.6f,0xf0d090);ln(x+14,105,x+24,84,1,0xc8c8cc);
  ball(x-22,126,3,6,0x6f9aa0);for(int k=0;k<5;k++){ln(x-22,120,x-28+k*3,108+abs(k-2)*2,1,0x5f7a48);ball(x-28+k*3,107+abs(k-2)*2,2,2,k&1?0xf0a0a8:0xf6d080);}}
 /* 5 hearth */
 {int x=OX[5];for(int y=11;y<172;y++){int hw=y<78?20:34;for(int i=-hw;i<=hw;i++){int row=y/9,sx=(x+i+(row&1)*8+(int)(hf(row,2)*6));int st=sx/16;float g=.75f+.4f*hf(st,row);if(y%9==0||sx%16==0)g=.34f;else if(y%9==1)g*=1.2f;g*=1-.14f*(i/(float)hw);pr(x+i,y,dk(mix(0x8d8078,0x9c7a66,hf(row,st)),g));}}
  shad(x,173,44,6,.4f);wbox(x-40,74,80,7,0x8a5636,12);wbox(x-38,166,76,7,0x70655e,3);emis=3;for(int y=108;y<166;y++)for(int i=-22;i<=22;i++){float a=y<126?(126-y)/18.f:0;if(a*a+powf(i/22.f,2)<1)pr(x+i,y,0x140a0c);}emis=0;
  /* boat on the mantel, mug, clock */for(int j=0;j<4;j++)bx(x-24+j,69+j,20-2*j,1,0x9c342d);bx(x-15,55,1,14,0x3a241c);for(int j=0;j<11;j++)bx(x-14,57+j,j*.75f+1,1,0xf0e4c8);for(int j=0;j<9;j++)bx(x-17-j*.4f,60+j,j*.4f+1,1,0xd8c8a8);bx(x+12,66,7,8,0xe8e0d0);bx(x+19,68,2,4,0xe8e0d0);bx(x+12,68,7,2,0x5f86a4);
  for(int k=0;k<3;k++){ball(x+42+k*3,166-(k==1?7:0)+k,4,4,0xa06a40);}}
 /* 6 sofa */
 {int x=OX[6];shad(x,175,46,7,.5f);for(int j=0;j<34;j++)for(int i=-38;i<=38;i++){if(j<4&&abs(i)>34+j)continue;float g=1-.10f*(j/10.f)-.004f*i;if((i+38)%26==0)g*=.7f;if(j<2)g*=1.25f;pr(x+i,128+j,dk(0x5f8088,g));}
  for(int j=0;j<16;j++)for(int i=-36;i<=36;i++){float g=j<3?1.3f:.86f-.02f*j;if(i==0)g*=.6f;pr(x+i,152+j,dk(0x6c919a,g));}for(int s=-1;s<=1;s+=2)for(int j=0;j<30;j++)for(int i=0;i<10;i++)if(!(j<3&&(i<2||i>7)))pr(x+s*40-5+i,141+j,dk(0x567680,(j<4?1.3f:.95f)-.03f*i));bx(x-38,170,5,5,0x3a241c);bx(x+34,170,5,5,0x3a241c);
  for(int j=0;j<15;j++)for(int i=0;i<16;i++)if(!((j==0||j==14)&&(i==0||i==15)))pr(x-31+i,139+j,dk(((i-8)*(i-8)+(j-7)*(j-7)<14)?0xf6d080:0xdd9294,1.1f-.03f*i-.01f*j));
  for(int j=0;j<24;j++)for(int i=0;i<19;i++){u32 c=((i/5+j/5)&1)?0xe8d3a8:0xb0525a;pr(x+17+i,130+j+(i%3==0&&j>21),dk(c,1.05f-.015f*j));}
  wbox(x-15,66,30,30,0xd6b070,5);bx(x-12,69,24,24,0x241a2c);} /* her three lights hang in this frame */
 /* 7 table with the diary */
 {int x=OX[7];shad(x,174,32,6,.5f);for(int i=-26;i<=26;i++)for(int j=0;j<5;j++)pr(x+i,138+j,dk(0xa06a44,(j==0?1.4f:1.f)-.005f*i));wbox(x-3,143,6,26,0x6a4230,3);bx(x-13,168,26,4,0x5f3a28);
  for(int i=0;i<14;i++){bx(x-15+i,133-(i>10?1:0),1,5,dk(0xf4ead0,.9f+.01f*i));bx(x+1+i,133-(i<4?1:0),1,5,dk(0xf4ead0,1.0f-.012f*i));}for(int k=0;k<3;k++){bx(x-13,133+k*2-0,10,1,0x9aa0b8);bx(x+4,133+k*2,9,1,0x9aa0b8);}bx(x-1,132,2,6,0xb0525a);ln(x+16,136,x+22,128,1,0xe0a040);bx(x-22,131,6,7,0xe8b0b0);bx(x-24,133,2,3,0xe8b0b0);
  /* pendant lamp */bx(x,11,1,36,0x2a1a16);for(int j=0;j<12;j++)bx(x-4-j,47+j,9+2*j,1,dk(0xc8505a,1.2f-.03f*j));emis=4;bx(x-6,59,13,2,0xfff0b4);emis=0;}
 /* 8 clock */
 {int x=OX[8];shad(x,174,18,5,.5f);wbox(x-14,62,28,110,0x6e3f2a,8);for(int j=0;j<9;j++)bx(x-16+j,61-j,32-2*j,1,dk(0x8a5236,1.2f-.05f*j));wbox(x-17,162,34,11,0x7e4a30,6);ball(x,79,11,11,0xd6a24a);for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++)if(i*i+j*j<82)pr(x+i,79+j,dk(0xf6ecd0,1-.01f*(i+j)));for(int k=0;k<12;k++)bx(x+7.4f*cosf(k*.5236f),79+7.4f*sinf(k*.5236f),1,1,0x3a241c);emis=2;bx(x-8,97,17,56,0x1c1214);emis=0;}
 /* 9 bookcase + globe */
 {int x=OX[9];shad(x,174,32,6,.5f);wbox(x-28,64,56,108,0x5c3626,9);for(int s=0;s<4;s++){int y=68+s*26;bx(x-25,y,50,22,0x2a1814);for(int i=x-24,k=0;i<x+22;k++){int w=3+h2(k,s+9)%3,h=13+h2(k,s+3)%7;static const u32 BC[8]={0xb0525a,0x5f8088,0xd6a24a,0x6d3a52,0x7a8f5a,0xe8d3a8,0x3f5f86,0xa8643a};if(s==1&&i>x-4){break;}if(h2(k,s)%7==0){i+=w;continue;}u32 c=BC[h2(k,s+1)%8];for(int j=0;j<h;j++)for(int q=0;q<w;q++)pr(i+q,y+22-h+j,dk(c,(q==0?1.2f:q==w-1?.7f:1.f)*((j==2||j==h-3)?1.35f:1)));i+=w;}wbox(x-26,y+22,52,4,0x7a4a32,s);}
  ball(x+9,104,9,9,0x4f86a8);for(int j=-8;j<=8;j++)for(int i=-8;i<=8;i++)if(i*i+j*j<64&&ns(i*.22f+3,j*.22f+8)>.55f)pr(x+9+i,104+j,dk(0x9ab060,1.05f-.04f*(i+j)));bx(x+5,113,9,3,0xd6a24a);}
 /* 10 puzzle chest */
 {int x=OX[10];shad(x,174,28,6,.5f);wbox(x-22,144,44,28,0x7e5a34,7);for(int j=0;j<13;j++){int in=j<4?4-j:0;for(int i=-22+in;i<22-in;i++)pr(x+i,132+j,dk(0x946a3c,1.3f-.05f*j-.006f*i));}for(int s=0;s<3;s++)bx(x-19+s*17,133,4,39,0x4a4a52);bx(x-22,144,44,2,0x4a4a52);bx(x-4,142,9,10,0xe0b050);bx(x-1,145,3,4,0x3a241c);
  for(int j=0;j<10;j++)for(int i=0;i<10;i++)pr(x+6+i,122+j,dk(0xc8505a,1.1f-.02f*(i+j)));bx(x+10,119,3,3,0xc8505a);bx(x+16,125,3,3,0xc8505a);
  wbox(x-14,66,28,22,0x8a5a38,4);bx(x-11,69,22,16,0xe8dcc0);for(int j=0;j<4;j++)for(int i=0;i<5;i++)if((h2(i,j)&3)==0)bx(x-11+i*4+1,69+j*4,4,4,0x3a3230);}
 /* 11 blackboard */
 {int x=OX[11];shad(x,174,28,6,.5f);wbox(x-24,108,48,64,0x4a5a58,5);wbox(x-27,104,54,6,0x8a5a38,3);wbox(x-26,169,52,5,0x5f3a28,3);bx(x-20,113,40,53,0x2c3a3a);for(int j=0;j<51;j++)for(int i=0;i<38;i++)pr(x-19+i,114+j,dk(0x54706a,1.12f-.012f*i-.004f*j+.10f*ns(i*.3f,j*.3f)));
  for(int s=0;s<2;s++){bx(x-24,118+s*36,48,3,0xc08a3c);bx(x-24,121+s*36,48,1,0x6a4a24);for(int k=0;k<4;k++)bx(x-22+k*14,118+s*36,2,2,0xf6d080);}
  for(int k=0;k<3;k++){bx(x-16+k*11,128,10,13,0x241a14);bx(x-15+k*11,129,8,11,0xf0e0b8);bx(x-15+k*11,129,8,2,0xb09a70);bx(x-15+k*11,138,8,2,0xb09a70);}ball(x,147,3,3,0xe0b050);bx(x,146,1,4,0x241a14);
  wbox(x-14,66,28,22,0x8a5a38,4);bx(x-11,69,22,16,0x6d3a52);for(int k=0;k<7;k++)bx(x-9+(k%4)*5+(k>3)*2,72+(k>3)*6,3,3,0x3a2430);}
 /* 12 shell on a small table */
 {int x=OX[12];shad(x,173,20,5,.45f);wbox(x-15,140,30,5,0x9a6240,6);wbox(x-2,145,5,26,0x6a4230,4);bx(x-9,169,19,3,0x5f3a28);for(int a=0;a<260;a++){float A=a*.05f,r=10-a*.036f;if(r<1)break;ball(x-2+r*.62f*cosf(A),131+r*.55f*sinf(A)-2,r*.42f+1,r*.42f+1,mix(0xf0b0a0,0xfff0dc,.5f+.5f*sinf(A*3)));}ln(x+4,133,x+13,137,2,0xf0c8b0);bx(x-12,138,25,2,0xe8d3a8);
  /* fish-net and float */for(int k=0;k<6;k++){ln(x-20+k*7,60,x-14+k*5,88,1,0xb89a70);ln(x-20,62+k*4,x+18,64+k*4+(k&1),1,0xb89a70);}ball(x-12,88,5,5,0x5f9a90);ball(x+8,90,4,4,0xc8705a);}
 /* 13 microphone desk */
 {int x=OX[13];shad(x,174,32,6,.5f);wbox(x-26,142,52,6,0x7a4a32,2);wbox(x-24,148,5,25,0x5f3a28,2);wbox(x+19,148,5,25,0x5f3a28,2);wbox(x-22,126,20,16,0x3c4352,4);for(int k=0;k<4;k++){ball(x-18+k*4.4f,131,1.4f,1.4f,0xf0d090);bx(x-19+k*5,135,2,5,0x8a93a6);}
  bx(x+4,139,14,3,0x3c4352);ln(x+11,139,x+11,124,2,0x8a93a6);for(int j=0;j<19;j++)for(int i=0;i<13;i++){float a=(i-6)/6.5f,b=j<6?(6-j)/6.f:j>13?(j-13)/6.f:0;if(a*a+b*b<1)pr(x+5+i,105+j,dk(((i+j)&1)&&j<13?0x8a93a6:0xd0d6e0,1.15f-.05f*i));}bx(x+5,117,13,2,0xc8505a);
  wbox(x-18,70,36,17,0x3a2a2a,3);emis=1;bx(x-15,73,30,11,0xb02a2a);emis=0;}
 /* 14 pin board, basket of wood under it */
 {int x=OX[14];wbox(x-31,66,62,56,0x7a4a30,4);for(int j=0;j<48;j++)for(int i=0;i<54;i++)pr(x-27+i,70+j,dk(0xc08a58,.82f+.34f*hf(i,j)-.2f*(j<2)));shad(x,174,20,5,.45f);for(int j=0;j<20;j++){int w=13+j/7*0-(j>15?j-15:0);for(int i=-w;i<=w;i++)pr(x+i,152+j,dk(0xa8743c,((i/3+j/3)&1?1.1f:.75f)-.012f*i));}for(int k=0;k<4;k++)ball(x-9+k*6,151-(k&1)*3,4,4,0xa06a40);}
 /* shelf, plants and string of little lights */
 for(int k=0;k<3;k++){int x=k==0?216:k==1?628+52:784-50;if(k==0){wbox(x-16,86,32,4,0x8a5a38,3);for(int q=0;q<3;q++){bx(x-13+q*10,79,7,7,q==1?0x5f86a4:0xc8705a);for(int l=0;l<7;l++)ln(x-10+q*10,79,x-16+q*10+l*2,70+abs(l-3)*2,1,l&1?0x6f8f50:0x4f7048);}}}
 emis=5;for(int x=16;x<RW;x+=11){int y=17+6*sinf(fmodf(x,102)/102.f*3.1416f);static const u32 LC[4]={0xffe0a0,0xffb060,0xffe0a0,0xf09090};bx(x,y,2,2,LC[(x/11)&3]);}emis=0;
 /* light */
 for(int y=0;y<RH;y++)for(int x=0;x<RW;x++){lm[y][x][0]=.40f;lm[y][x][1]=.37f;lm[y][x][2]=.46f;float d=sqrtf((x-OX[5])*(x-OX[5])*.62f+(y-150)*(y-150)*1.1f)/58.f;fr[y][x]=1.25f/(1+d*d*1.5f);}
 LMP(1)lamp(OX[7],62,56,1.05f,.74f,.42f);LMP(0)lamp(OX[1],80,40,.18f,.28f,.50f);LMP(3)lamp(OX[2]+14,117,34,.95f,.60f,.28f);LMP(0)lamp(OX[4]+8,115,30,.62f,.42f,.20f);lamp(OX[6],84,34,.70f,.42f,.36f);lamp(OX[13],82,38,.85f,.36f,.26f);LMP(1)lamp(678,62,54,1.0f,.72f,.42f);lamp(OX[0]+10,60,44,.70f,.50f,.30f);lamp(590,50,46,.55f,.40f,.26f);
 lamp(OX[14],84,46,.62f,.46f,.30f);LMP(0)
 for(int y=0;y<RH;y++)for(int x=0;x<RW;x++)for(int c=0;c<3;c++)lm[y][x][c]+=lmL[y][x][c]+lmC[y][x][c]; /* all of it together, for when all is on */
}
static float cam=0;
/* what she knows: the time, the weather outside, how long you were away */
static float nowm=560;static int wx=-1,wtemp=9,gapm=-1;enum{WX_SUN,WX_GREY,WX_RAIN,WX_WIND,WX_SNOW};
static int tslot(void){int h=(int)(nowm/60)%24;return h>=5&&h<8?0:h>=8&&h<12?1:h>=12&&h<18?2:h>=18&&h<23?3:4;} /* early, morning, afternoon, evening, night */
static float dayl_(void);
/* the song of the day can play on, quietly */
static int obg=1,bgs=0,bgp=0;static float bgt=0,bgm=9; /* bgs: see prog.h */
static int hi=-1,hn=0,hq[8];static float hit=0;static int ncap=0;
/* the sun over Den Helder on this date: rise and set in minutes of the clock on the wall (summer time too), so the light in and round the hut is the light outside */
static float slat=1.3255f,snoon=0;static int sunday_=-999;static float srise=530,sset=990;static int clockday=DAY_NUM;
static void sun_(void){if(sunday_==clockday)return;sunday_=clockday;float n=fmodf(clockday+.0f,365.2425f);float de=-.4091f*cosf(6.2832f*(n+10)/365.2425f),x=-slat*tanf(de);float h=acosf(cl(x-.0252f,-1,1))*229.183f,g=6.2832f*(n-1)/365.2425f,eq=229.18f*(.000075f+.001868f*cosf(g)-.032077f*sinf(g)-.014615f*cosf(2*g)-.040849f*sinf(2*g));
 int summer;{int y=clockday*400LL/146097,d0=y*365+(y+3)/4-(y+99)/100+(y+399)/400;if(clockday<d0){y--;d0=y*365+(y+3)/4-(y+99)/100+(y+399)/400;}int lp=(y%4==0&&y%100)||y%400==0;int m31=d0+58+lp+31,o31=d0+272+lp+31;m31-=(m31+6)%7;o31-=(o31+6)%7;summer=clockday>=m31&&clockday<o31;}
 float noon=snoon>0?snoon-eq:720+60-19.0f-eq+(summer?60:0);srise=noon-h;sset=noon+h;}
static float dayl_(void){float m=nowm;sun_();return ss(srise-38,srise+42,m)*(1-ss(sset-42,sset+38,m));}
/* red sky: 1 right at sunrise or sunset */
static float glow_(void){float m=nowm;sun_();float a=(m-srise-4)/34,b=(m-sset+4)/34;return fmaxf(expf(-a*a),expf(-b*b));}
static void litpx(int sx,int y,int rx,float*o){if(rx<0)rx=0;if(rx>=RW)rx=RW-1;float fl=.88f+.10f*ns(ot*7,2)+.05f*ns(ot*17,4);float f=fr[y][rx]*fl*rn_[0];
 const float*T_=lm[y][rx];if(rn_[1]>=.999f&&rn_[3]>=.999f){o[0]=T_[0];o[1]=T_[1];o[2]=T_[2];}else{const float*A=lmL[y][rx],*B=lmC[y][rx];float a=.62f+.38f*fminf(1,rn_[1]);for(int k=0;k<3;k++)o[k]=(T_[k]-A[k]-B[k])*a+A[k]*rn_[1]+B[k]*rn_[3];}
 if(dke>0){float dx=rx-ngx,dy=y-ngy,g=.62f*dke/(1+(dx*dx+dy*dy*1.3f)*.0011f);g*=g*1.5f;o[0]=o[0]*(1-.66f*dke)+g;o[1]=o[1]*(1-.57f*dke)+g*.78f;o[2]=o[2]*(1-.34f*dke)+g*.42f;}
 o[0]+=f*1.10f;o[1]+=f*.60f;o[2]+=f*.26f;}
static void quant(int x,int y,float r,float g,float b){float d=((B4[y&3][x&3]+.5f)/16-.5f)*13;int v[3]={(int)(cl(r+d,0,255)/13)*13+4,(int)(cl(g+d,0,255)/13)*13+4,(int)(cl(b+d,0,255)/13)*13+4};put(x,y,(v[0]>255?255:v[0])<<16|(v[1]>255?255:v[1])<<8|(v[2]>255?255:v[2]));}
static void licht_stap(void);static void vogel(int c);static void sfeer(int c); /* leven2.h: seasons, feasts, dust */
static void room(void){int c=cam;float q=floorf(ot*12)/12;licht_stap();const float dl_=dayl_(),ga_=tslot()==4?.80f:.90f+.16f*dl_;
 for(int y=0;y<RH;y++)for(int x=0;x<W;x++){int rx=x+c;int e=em[y][rx];if(e==1||e>3){float k=.94f+.06f*sinf(ot*3+rx*.2f);if(e==4)k*=.24f+.76f*fminf(1,rn_[1]);if(e==5)k*=(.20f-.12f*dke)+.80f*rn_[2];if(e==1)k*=1-.80f*dke;put(x,y,dk((int)al[y][rx][0]<<16|(int)al[y][rx][1]<<8|(int)al[y][rx][2],k));continue;}float L[3];litpx(x,y,rx,L);float wd=dl_>0?dl_*.55f*expf(-((rx-OX[1]-(y-80)*.35f)*(rx-OX[1]-(y-80)*.35f))/2600.f):0;if(dke>0){float m_=.34f*dke*(1-dl_)*expf(-((rx-OX[1]-(y-80)*.35f)*(rx-OX[1]-(y-80)*.35f))/2200.f);L[0]+=m_*.55f;L[1]+=m_*.80f;L[2]+=m_*1.5f;}quant(x,y,al[y][rx][0]*(L[0]*ga_+wd*.9f),al[y][rx][1]*(L[1]*ga_+wd),al[y][rx][2]*(L[2]*(ga_+.05f*dl_)+wd*1.1f));}
 #define VIS(k,w) (OX[k]-c>-w&&OX[k]-c<W+w)
 if(VIS(1,40)){int X=OX[1]-c;for(int y=49;y<109;y++)for(int x=X-22;x<X+22;x++){if(em[y][x+c<0?0:x+c]!=2)continue;float v=2.8f+3.6f*(y-49)/60.f+2.2f*(fbm((x-X)*.05f+q*.12f,y*.09f)-.5f);float tr=88+9*fabsf(sinf((x-X)*.33f+.5f))+4*ns((x-X)*.4f,1);static const u32 DY[2][8]={{0x5f7f9c,0x6f94b2,0x82a9c6,0x98bdd6,0xaed0e2,0xc6e0ea,0xe0eff0,0xfffbe6},{0x56626e,0x66737f,0x778590,0x8a979f,0x9da9ae,0xb1bbbc,0xc5cccb,0xdadedb}};if(dl_<.4f)v=v*.45f+.4f;u32 cc=rp(SKY,12,v,x,y);if(dl_<.4f&&wx!=WX_RAIN&&wx!=WX_SNOW&&wx!=WX_GREY&&(h2((x-X)*3+7,y)%97)==0)cc=0xfff2c0;if((B4[y&3][x&3]+.5f)/16<dl_)cc=rp(DY[wx==WX_SUN?0:1],8,2.0f+(y-49)*.06f+(wx==WX_WIND?3.4f:2.4f)*(fbm((x-X)*.05f+q*(wx==WX_WIND?.5f:.12f),y*.09f)-.4f)+(wx==WX_SUN?1.2f:0),x,y);float tb_=wx==WX_WIND?2.5f*sinf(q*3+x*.2f):0;tr+=tb_;if(y>tr)cc=dl_>.5f?(y>104?0x4a5a52:0x34493f):y>104?0x1c2438:0x141f2a;else if(y>tr-7&&((x*7+y*3)%5<2))cc=dl_>.5f?0x44594c:0x1c2b36;if(wx==WX_SNOW&&(y>tr-2&&y<tr+2||y>103))cc=0xe8eef4;put(x,y,cc);}
  if(dl_<.4f&&wx!=WX_RAIN&&wx!=WX_SNOW)for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++)if(i*i+j*j<18&&(i+2)*(i+2)+j*j>9){int x=X+11+i;if(x>=0&&x<W&&em[60+j][x+c]==2)put(x,60+j,0xfff2c0);}
  if(wx==WX_SNOW)for(int i=0;i<22;i++){int y=49+(int)fmodf(hf(i,1)*60+ot*14,60),x=X-22+(int)fmodf(hf(i,2)*44+5*sinf(ot+i)+44,44);if(x+c>=0&&x>=0&&x<W&&em[y][x+c]==2)put(x,y,0xffffff);}
  if(wx==WX_RAIN||wx<0)for(int i=0;i<16;i++){int y=49+(int)(fmodf(hf(i,1)*60+q*70,60)),x=X-22+(int)fmodf(hf(i,2)*44+(y-49)*.4f,44);if(x+c>=0&&em[y][x+c]==2){put(x,y,0x7d8896);if(y<107&&em[y+1][x+c]==2)put(x,y+1,0x65748a);}}}
 if(rn_[4]>.02f&&VIS(1,40)){int X=OX[1]-c,w=(int)(23*rn_[4]);for(int y=48;y<112;y++)for(int s=0;s<2;s++)for(int i=0;i<w;i++){int x=s?X+22-i:X-23+i;if(x<0||x>=W)continue;float L[3];litpx(x,y,x+c,L);float g=.72f+.26f*sinf(i*1.3f+y*.02f)+(y>108?-.2f:0);quant(x,y,0xb0*g*L[0]*ga_,0x52*g*L[1]*ga_,0x5a*g*L[2]*ga_);}}
 if(rn_[3]>.5f&&VIS(2,40)){int X=OX[2]-c+13;for(int j=0;j<6;j++){int w=j==0||j==5?1:2;rect(X+(j<2?(int)(1.3f*sinf(q*6)):0),114+j,w,1,j<2?0xf79b3a:j<4?0xfccb62:0xfff2c0);}}
 if(VIS(5,60)){int X=OX[5]-c;for(int y=108;y<166;y++)for(int i=-22;i<=22;i++){int x=X+i;if(x<0||x>=W||em[y][x+c]!=3)continue;float fz_=rn_[0],h=(164-y)/44.f/(fz_<.06f?.06f:fz_>1?.1f+.9f*fz_:fz_);float w=1-powf(fabsf(i)/(fz_<1?9+12*fz_:21.f),2);float n=fbm(i*.12f+3,y*.09f+q*3.6f);float v=(w*1.15f-h*1.05f+(n-.42f)*1.7f)*7.5f;if(fz_>.05f&&v>.8f)put(x,y,rp(LAV,7,v,x,y));else if(y>148)put(x,y,rp(ASH,9,1.3f+n,x,y));}
  for(int k=0;k<3;k++)for(int j=0;j<6;j++)for(int i=0;i<26;i++){int x=X-13+i+(k==1?0:k*3-3),y=153+k*3+(k==1?-4:0)+j;if(j>4)continue;{float eb=fminf(1,rn_[0]*1.6f+.22f+.10f*sinf(ot*1.6f+i*.7f+k));put(x,y,j==0?mix(0x4a3c3a,0xb93a1e,eb):((i*5+k)%7==0)?mix(0x3a2a28,0xe5682a,eb):0x33191a);}}
  for(int i=0;i<(int)(7*rn_[0]+.4f);i++){float a=fmodf(q*.7f+hf(i,3),1);put(X-14+hf(i,1)*28+3*sinf(a*7+i),158-a*46,a<.5f?0xfccb62:0xe5682a);}}
 if(VIS(6,40)&&dke<.5f){int X=OX[6]-c;for(int k=0;k<3;k++){float b=.7f+.3f*sinf(ot*2.1f+k*1.1f);int x=X-7+k*7,y=81+roundf(1.6f*sinf(ot*1.7f+k*.9f));for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){float d=sqrtf(i*i+j*j);if(d<2.3f)put(x+i,y+j,0xffe0a8);else if((B4[(y+j)&3][(x+i)&3]+.5f)/16<(1-d/5)*b*.8f)put(x+i,y+j,0xd98d3c);}}}
 if(VIS(8,30)){int X=OX[8]-c;float a=.32f*sinf(ot*3.14f);for(int k=0;k<38;k++)put(X+sinf(a)*k,99+k*cosf(a),0xd6a24a);disc(X+sinf(a)*40,99+40*cosf(a),4.2f,4.2f,(const u32[]){0x7e4a20,0xb07a30,0xe0b050,0xfff0b4},4,1.6f,1.2f);float ma=fmodf(nowm,60)*.10472f,ha=fmodf(nowm,720)*.0087266f;for(int k=0;k<8;k++)put(X+roundf(sinf(ma)*k),79-roundf(cosf(ma)*k),0x3a241c);for(int k=0;k<5;k++)put(X+roundf(sinf(ha)*k),79-roundf(cosf(ha)*k),0xb0323a);}
 if(VIS(11,40)){int X=OX[11]-c;float b=.5f+.5f*sinf(ot*2.4f);if(cabopen){rect(X-9,72,3,3,0xf6d080);for(int j=0;j<50;j++)for(int i=0;i<7;i++)put(X+13+i,114+j,dk(mix(0xf6d080,0xa06030,j/50.f),1-.8f*dke));}else for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++){float d=sqrtf(i*i+j*j);if(d>3&&(B4[(147+j)&3][(X+i)&3]+.5f)/16<b*.7f*(1-d/9)*(1-.8f*dke))put(X+i,147+j,0xf6b050);}}
 if(VIS(14,40)){int X=OX[14]-c;static const int P[7][2]={{-19,74},{-4,72},{12,75},{-13,88},{4,89},{-20,103},{12,104}};for(int k=0;k<7;k++){int a=X+P[k][0],b=P[k][1];if(found>>k&1){rect(a,b,11,10,0xf6eeda);rect(a+1,b+1,9,6,0x4a2438);rect(a+4,b+2,3,5,0xf0b060);rect(a+5,b-1,2,2,0xe04a4a);}else for(int i=0;i<11;i++)for(int j=0;j<10;j++)if((i==0||j==0||i==10||j==9)&&((i+j)&1))put(a+i,b+j,0x6a4028);}}
 if(VIS(13,40)){int X=OX[13]-c;T("LIVE",X-tlen("LIVE",1)/2,70,1,dk(0xffe0c8,1-.75f*dke));}
 if(VIS(4,40)){int X=OX[4]-c;for(int k=0;k<2;k++){float a=fmodf(ot*.45f+k*.5f,1);int x=X-6+k*10+4*sinf(a*6),y=100-a*26;if(a<.9f){rect(x,y,3,2,0xffd48a);rect(x+2,y-5,1,6,0xffd48a);put(x+3,y-4,0xffd48a);}}}
 /* sheds of the hanging lamps that have no picture yet */
 int LX[3]={678,590,54};for(int k=0;k<3;k++){int X=LX[k]-c;if(X<-20||X>W+20)continue;int yb=k==1?40:k==0?50:46;rect(X,11,1,yb-11,0x2a1a16);for(int j=0;j<9;j++)rect(X-3-j,yb+j,7+2*j,1,dk(0xd6a24a,(1.1f-.06f*j)*(1-.72f*dke)));rect(X-6,yb+9,13,2,rn_[1]<.98f?mix(dk(0x5a4636,1-.5f*dke),0xfff0b4,rn_[1]):0xfff0b4);}
 #undef VIS
 vogel(c);sfeer(c);
}
/* ================= Mini Glovia ================= */
static u32 sp[72][72];static u8 sm[72][72];
static void sp1(int x,int y,u32 c){if(x<0||y<0||x>=72||y>=72)return;sp[y][x]=c;sm[y][x]=1;}
static void sdisc(float cx,float cy,float rx,float ry,u32 c,float sh){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float a=(x+.5f-cx)/rx,b=(y+.5f-cy)/ry;if(a*a+b*b<=1){float l=a*.7f+b*.6f;sp1(x,y,l>sh?dk(c,.74f):l<-.62f?dk(c,1.16f):c);}}}
static void slimb(float x0,float y0,float x1,float y1,int w,u32 c){for(int i=0;i<=16;i++){float t=i/16.f;int x=floorf(x0+(x1-x0)*t-w/2.f+.5f),y=floorf(y0+(y1-y0)*t+.5f);for(int k=0;k<w;k++)sp1(x+k,y,k==w-1&&w>1?dk(c,.78f):c);}}
/* her looks and the options */
enum{L_HAIR,L_CUT,L_DRESS,L_PAT,L_BOW,L_EYE,L_N};static int lk[L_N]={0,0,0,0,0,0};static int oplay=1,obub=1,osay=1,osnd=1,oclk=1,obri=1;
static const u32 HC[7]={0x9a4a2c,0x5a3424,0xd8a24c,0x2e2430,0xc8a8b4,0x7a4a8a,0x3f7a86},DC_[8]={0xe08a96,0xc8404a,0xf0c050,0x6aa87a,0x5f8fc0,0x8a6ab8,0xf0e6d8,0x3a3a56},BC_[6]={0xf6d080,0xe05a6a,0x7fc8d8,0xffffff,0x9a7ad0,0},EC_[5]={0x35506a,0x3f6a3c,0x5a3a24,0x6a4a8a,0x2a2a30};
static const u8 LN_[L_N]={7,4,8,4,6,5};
#define HAIR HC[lk[L_HAIR]]
#define SKIN 0xf2bd98
#define DRESS DC_[lk[L_DRESS]]
/* walk phase ph, moving 0..1, twirl -1 or 0..1, wave, blink, face 0 front 1 side, talk */
static int opkijk=0; /* she looks up, thinking */
static int sit=0,arm=0;static float sway=0,armx=1,army=0; /* idle pose: on the floor; arms 1 up, 2 to the fire, 3 book, 4 petting, 5 on hips, 6 pointing along armx,army */
static void glovia(float ph,float mv,float tw,float wv,int blink,int side,float talk){memset(sm,0,sizeof sm);float cx=36;float sw=sinf(ph),bob=mv*fabsf(sw)*1.4f+(1-mv)*.5f*(1+sinf(ot*2.2f));bob=roundf(bob);float tA=tw>=0?tw*6.2832f*2:0;float open=tw>=0?sinf(cl(tw,0,1)*3.1416f):0;int back=tw>=0&&cosf(tA)<-.2f;float sx=tw>=0?sinf(tA):0;float Y=66;
 float hy=Y-16-bob;if(sit)hy=Y-7-(bob>0); /* hip */
 float hair=(mv*1.6f)+open*3.f*(sx>0?1:-1);
 /* hair behind */
 for(int j=0;j<(lk[L_CUT]==1?17:lk[L_CUT]>1?13:29);j++){float w=lk[L_CUT]==1&&j>9?9.6f:j<14?8.6f:8.6f-(j-14)*.10f-(j>25?(j-25)*1.2f:0);float off=-hair*(j/14.f)+.7f*sinf(ot*2+j*.3f)*(j/20.f);for(int x=-w;x<=w;x++){float a=x/w;sp1(cx+x+off-side*1.2f,hy-31+j,dk(HAIR,.92f-.22f*a+(((x+20)%4)==0?-.12f:0)));}}
 if(lk[L_CUT]==2)sdisc(cx+sway*.8f,hy-34,4.6f,4.2f,HAIR,.6f); /* bun */
 if(lk[L_CUT]==3)for(int e=-1;e<=1;e+=2)for(int j=0;j<21;j++){float o=e*(8.4f+j*.10f)-hair*(j/14.f)+.7f*sinf(ot*2+j*.3f)*(j/20.f);int wd=j>18?1:2;for(int x=-wd;x<=wd;x++)sp1(cx+o+x,hy-19+j,j==17?(BC_[lk[L_BOW]]?BC_[lk[L_BOW]]:0xf6d080):dk(HAIR,1.05f-.12f*x-((j+(x>0))%4==0?.28f:0)));} /* two braids */
 /* legs, bare feet */
 if(sit)for(int k=0;k<2;k++){int d=k?1:-1;slimb(cx+d*3,Y-4,cx+d*10,Y-3,3,k?SKIN:dk(SKIN,.9f));slimb(cx+d*10,Y-3,cx+d*2,Y-1,3,k?SKIN:dk(SKIN,.84f));}
 else for(int k=0;k<2;k++){float p=ph+(k?3.1416f:0);float f=mv*sinf(p)*5.f,l=mv*cl(cosf(p),0,1)*3.f;float x0=cx+(k?1.7f:-1.7f)*(1-.6f*side*mv);float fx=x0+f+(tw>=0?(k?1:-1)*open*1.2f:0);u32 c=k?SKIN:dk(SKIN,.84f);slimb(x0,hy,x0+f*.6f+l*.5f,hy+8-l*.5f,3,c);slimb(x0+f*.6f+l*.5f,hy+8-l*.5f,fx-l*.6f,Y-2-l,3,c);sp1(fx-l*.6f-1,Y-1-l,c);sp1(fx-l*.6f,Y-1-l,c);sp1(fx-l*.6f+1,Y-1-l,c);sp1(fx-l*.6f+(side?2:k?2:-2),Y-1-l,dk(c,.9f));}
 /* dress */
 float wind=mv*1.4f;for(int j=0;j<20;j++){float y=hy-13+j;float w=j<3?4.6f-j*.2f:j<7?3.7f:3.9f+(j-7)*(.52f+open*.62f);if(sit&&j>7){if(j>15)break;w+=(j-7)*.5f;}float lift=j>7?open*(j-7)*.34f:0;float lag=j>7?-wind*(j-7)/12.f+(j-7)*.10f*sinf(ph*2)*mv:0;for(int x=-floorf(w);x<=floorf(w);x++){float a=x/(w+.01f);int fold=j>7&&(((int)(x*1.0f+40+lag*2+sx*6))%4==0);u32 c=dk(DRESS,1.08f-.24f*a-(fold?.16f:0)+(j==19?.1f:0));{int P_=lk[L_PAT],xx=(int)(x+40),jj=j;u32 pc=lk[L_DRESS]==6?0xe08a96:0xfff0dc;if(P_==1&&j>7&&((xx+(jj/4&1)*3)%6)<2&&jj%4<2)c=dk(pc,1.0f-.2f*a);if(P_==2&&(jj%5)<2)c=mix(c,pc,.7f);if(P_==3&&j>7&&((xx%6)<2||(jj%6)<2))c=mix(c,(xx%6)<2&&(jj%6)<2?0x2a1a30:pc,.45f);}if(j==7)c=0xfff0dc;if(j>=18)c=mix(c,0xfff0dc,.55f);sp1(cx+x+lag,y-lift,c);}}
 if(!back){sp1(cx-1,hy-12,0xfff0dc);sp1(cx+1,hy-12,0xfff0dc);sp1(cx,hy-11,0xfff0dc);}
 /* arms */
 {float a=mv*sinf(ph+3.1416f)*3.2f;float ax=cx-4.6f,bx2=cx+4.4f,sy=hy-11;if(tw>=0){slimb(ax,sy,ax-6*open-1,sy+4-3*open,2,SKIN);slimb(bx2,sy,bx2+6*open+1,sy+4-3*open,2,SKIN);}
  else if(arm==1){float u=sinf(ot*3)*.8f;slimb(ax,sy,ax-5,sy-7,2,dk(SKIN,.9f));slimb(ax-5,sy-7,ax-5+u,sy-17,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy-7,2,SKIN);slimb(bx2+5,sy-7,bx2+5+u,sy-17,2,SKIN);}
  else if(arm==2){float u=sinf(ot*5)*.8f;slimb(ax,sy,cx+4,sy+4,2,dk(SKIN,.9f));slimb(cx+4,sy+4,cx+10+u,sy+2,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy+3,2,SKIN);slimb(bx2+4,sy+3,bx2+8-u,sy,2,SKIN);}
  else if(arm==3){slimb(ax,sy,ax-2,sy+5,2,dk(SKIN,.9f));slimb(ax-2,sy+5,cx-4,sy+7,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+2,sy+5,2,SKIN);slimb(bx2+2,sy+5,cx+4,sy+7,2,SKIN);}
  else if(arm==4){float u=sinf(ot*6)*2;slimb(ax,sy,ax-1,sy+7,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy+4,2,SKIN);slimb(bx2+5,sy+4,bx2+10+u,sy+6,2,SKIN);}
  else if(arm==5){slimb(ax,sy,ax-5,sy+4,2,dk(SKIN,.9f));slimb(ax-5,sy+4,ax,sy+8,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy+4,2,SKIN);slimb(bx2+5,sy+4,bx2,sy+8,2,SKIN);}
  else if(arm==6){float r=10.5f+1.2f*sinf(ot*7);slimb(ax,sy,ax-4,sy+4,2,dk(SKIN,.9f));slimb(ax-4,sy+4,ax,sy+8,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+armx*r,sy+army*r,3,SKIN);sp1(bx2+armx*(r+1.6f),sy+army*(r+1.6f),SKIN);sp1(bx2+armx*(r+2.6f),sy+army*(r+2.6f),SKIN);}
  else if(arm==8){float u=1.2f*sinf(ot*8),v=1.2f*cosf(ot*8);slimb(ax,sy,ax-4,sy-1,2,dk(SKIN,.9f));slimb(ax-4,sy-1,cx-3+u,sy-8+v,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy-1,2,SKIN);slimb(bx2+4,sy-1,cx+4-u,sy-8+v,2,SKIN);} /* both fists in her eyes */
  else if(arm==7){float u=sinf(ot*5.2f)>.55f?-1:0;slimb(ax,sy,ax+1,sy+6,2,dk(SKIN,.9f));slimb(ax+1,sy+6,cx+3,sy+5,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy+4,2,SKIN);slimb(bx2+4,sy+4,cx+side*2+2,sy-2+u,2,SKIN);} /* a finger at her chin */
  else{slimb(ax,sy,ax-1+a*.7f,sy+9,2,dk(SKIN,.9f));if(wv>0){float w=sinf(ot*9)*2*wv;slimb(bx2,sy,bx2+4,sy-4,2,SKIN);slimb(bx2+4,sy-4,bx2+5+w,sy-11,2,SKIN);}else slimb(bx2,sy,bx2+1-a*.7f,sy+9,2,SKIN);}sp1(ax,sy-1,DRESS);sp1(ax-1,sy,DRESS);sp1(bx2,sy-1,DRESS);sp1(bx2+1,sy,DRESS);}
 /* head */
 float hx=cx+side*.8f+sway,hY=hy-22;sdisc(hx,hY-1,9.4f,9.2f,HAIR,.72f);if(!back){sdisc(hx+side*1.2f,hY+1,7.6f,7.2f,SKIN,.8f);
  for(int x=-8;x<=8;x++){int d=4-abs(x+3-side*2)/3+((x&3)==0?1:0);for(int j=0;j<d;j++)sp1(hx+x,hY-7+j,dk(HAIR,1.12f-.03f*x-(j==d-1?.2f:0)));}for(int s=-1;s<=1;s+=2)for(int j=0;j<9-(s>0?side*4:0);j++)sp1(hx+s*8,hY-3+j,dk(HAIR,s<0?1.1f:.8f));
  int ex=hx+side*2;for(int s=-1;s<=1;s+=2){int x=ex+(s<0?-4:2)+(side&&s<0?1:0);if(blink){sp1(x,hY+3,0x5a2a20);sp1(x+1,hY+3,0x5a2a20);}else{for(int j=0;j<4;j++)for(int i=0;i<2;i++)sp1(x+i,hY+j-opkijk,j==0?0x3a1c1c:EC_[lk[L_EYE]]);sp1(x,hY+1-opkijk,0xffffff);}sp1(x+(s<0?-1:1),hY+5,0xf09a90);sp1(x+(s<0?0:2),hY+5,0xf09a90);}
  if(talk>.3f){sp1(ex-1,hY+6,0x9a3a3a);sp1(ex,hY+6,0x9a3a3a);sp1(ex-1,hY+7,0xd86a6a);sp1(ex,hY+7,0xd86a6a);}else{sp1(ex-2,hY+5,0xb0505a);sp1(ex-1,hY+6,0xb0505a);sp1(ex,hY+6,0xb0505a);sp1(ex+1,hY+5,0xb0505a);}}
 else for(int x=-6;x<=6;x+=3)for(int j=0;j<10;j++)sp1(hx+x,hY-5+j,dk(HAIR,.82f));
 if(ncap){for(int j=0;j<7;j++){float w=9.4f-j*.75f;for(int x=-w;x<=w;x++)sp1(hx+x,hY-5-j,dk(((j/2)&1)?0x5f78b8:0x8fa6dc,1.08f-.03f*x));}for(int x=-9;x<=9;x++)sp1(hx+x,hY-4,0xf4f0ea);for(int k=0;k<11;k++){float a=k/10.f;for(int q=0;q<4-k/4;q++)sp1(hx+2+a*10,hY-11-3*sinf(a*3.1f)+a*9+q,dk(0x7f96cc,1-.02f*k));}sdisc(hx+13,hY-1+(int)(.8f*sinf(ot*3)),2.2f,2.2f,0xffffff,.7f);}
 /* small bow */
 if(!back&&!ncap&&BC_[lk[L_BOW]]){u32 bw=BC_[lk[L_BOW]],bd=dk(bw,.88f);int b=hx-6;sp1(b,hY-8,bw);sp1(b-1,hY-9,bw);sp1(b+1,hY-9,bw);sp1(b-2,hY-8,bw);sp1(b+2,hY-8,bw);sp1(b-1,hY-7,bd);sp1(b+1,hY-7,bd);}
}
static void blit(int x0,int y0,int k,int flip,int lit,int rx){for(int j=0;j<72;j++)for(int i=0;i<72;i++){int s=flip?71-i:i;if(!sm[j][s])continue;u32 c=sp[j][s];if(lit){int Y=y0+j;if(Y<0||Y>=RH||x0+i<0||x0+i>=W)continue;float L[3];litpx(0,Y,rx+i-36,L);float m=.38f-.20f*dke;quant(x0+i,Y,((c>>16)&255)*(m+L[0]*.80f),((c>>8)&255)*(m+L[1]*.80f),(c&255)*(m+L[2]*.80f));}else for(int b=0;b<k;b++)for(int a=0;a<k;a++)put(x0+i*k+a,y0+j*k+b,c);}}
/* ================= state ================= */
static float gx=390,gph=0,mvs=0,still=0,twt=-1;static int gdir=1,held[13];
static int scr=-1,app=-1,next=-2,sub=0,sel=0,menu=0,guide=1;static float iris=1,appt=0,greet=-1,say=0;static int playing=0;
static int pz=0,pzdone=0,nlog=0,logs[6];
enum{K_L,K_R,K_U,K_D,K_A,K_B,K_S,K_M,K_X,K_Y,K_F,K_LB,K_RB};static int klq,klm;static void klantw(int ja);
static int pzy=-1,dpick=0;static float dturn=9;static int solved[4],tomorrow=0; /* riddle, slide, melody, difference */
static int tl[9],gap=8,smv=0,seq[5],sn=1,sp_i=0,sin_=0,sst=0,lit=-1,dfound[5],dn=0;static float stt=0,slx=0,sly=0,litt=0,wint=0,dcx=180,dcy=120,dmiss=0;static int slt=-1;
static const u8 PORD[4]={0,1,2,3};
static void win(int k){if(!solved[k]){solved[k]=1;pzdone=1;answers++;}wint=.01f;snd=S_WIN;}
static int slide(int dx,int dy){int gx_=gap%3,gy_=gap/3,x=gx_-dx,y=gy_-dy;if(x<0||y<0||x>2||y>2)return 0;int t=y*3+x;tl[gap]=tl[t];slt=gap;slx=-dx*60;sly=-dy*60;tl[t]=8;gap=t;return 1;}
static char lg[6][7];static float man[6][7];static int lmx,lmy,lly,llv=0,lboats=0,llit=0,lturn=0;static u8 lhit[6][7];static float lwin=0;static short bpx[96],bpy[96];static int bpn=0;
#define ISM(v) ((v)=='/'||(v)=='|')
static void ltrace(void){memset(lhit,0,sizeof lhit);llit=0;bpn=0;int x=1,y=lly,dx=1,dy=0;bpx[bpn]=0;bpy[bpn++]=lly;while(x>=0&&y>=0&&x<7&&y<6&&bpn<90){char v=lg[y][x];bpx[bpn]=x;bpy[bpn++]=y;if(v=='#'||v=='L')return;if(v=='B'&&!lhit[y][x]){lhit[y][x]=1;llit++;}if(v=='/'){int t=dx;dx=-dy;dy=-t;}else if(v=='|'){int t=dx;dx=dy;dy=t;}x+=dx;y+=dy;}bpx[bpn]=x;bpy[bpn++]=y;}
static void lload(int n){llv=n;lwin=0;lboats=0;lmx=-1;for(int y=0;y<6;y++)for(int x=0;x<7;x++){char v=lg[y][x]=LV[n][y*7+x];if(v=='L')lly=y;if(v=='B')lboats++;man[y][x]=v=='/'?0:1;if(ISM(v)&&lmx<0){lmx=x;lmy=y;}}if(!n)lturn=0;ltrace();}
static int lmove(int dx,int dy){int bs=999,bx_=-1,by=-1;for(int y=0;y<6;y++)for(int x=0;x<7;x++)if(ISM(lg[y][x])){int a=(x-lmx)*dx+(y-lmy)*dy,s=abs((x-lmx)*dy)+abs((y-lmy)*dx);if(a>0&&a+2*s<bs){bs=a+2*s;bx_=x;by=y;}}if(bx_<0)return 0;lmx=bx_;lmy=by;return 1;}
static void pstart(int k){wint=0;stt=0;if(k==1){for(int i=0;i<9;i++)tl[i]=i;gap=8;int l=9;for(int i=0,n=0;n<14&&i<200;i++){int d=h2(DAY_NUM*3+i,17)%4;if(d==(l^1))continue;static const signed char M[4][2]={{1,0},{-1,0},{0,1},{0,-1}};if(slide(M[d][0],M[d][1])){l=d;n++;}}if(gap==8&&tl[0]==0&&tl[1]==1&&tl[3]==3){slide(1,0);slide(0,1);}slt=-1;smv=0;}
 if(k==2){for(int i=0;i<5;i++)seq[i]=(h2(DAY_NUM,i*7+1)%4);sn=1;sst=0;sp_i=0;sin_=0;stt=-.7f;lit=-1;}
 if(k==3)lload(0);}
static const u8 DP[5][2]={{26,68},{56,70},{107,81},{87,146},{26,180}};
static const char*LOGS[4]={"koffie gedronken","onderweg","iets gemaakt","iets moois gezien"};
static void go(int a){next=a;iris=0;}
enum{C_REST,C_NOTICE,C_WALK,C_RUN,C_SKID,C_HUH,C_OOF,C_POUNCE,C_CATCH,C_TIRED,C_TEASE,C_SNEAK,C_CALL};
static int cst=0,cvar=0,cnr=0,cmiss=0,called=0,cprev=0,wigs=0;static float ct_=0,gv=0,runt=0,chase=0,wig=0,px0=0,px1=0,py0=0,ch_=0;
static float mkx=390,mky=190,mvx=0,mvy=0,gy=190; /* the yellow marker you move; she follows */
static int near_(void);
static int there(void){int n=near_();return n>=0&&(cst==C_REST||cst==C_CATCH)&&fabsf(gx-mkx)<13&&fabsf(gx-OX[n])<33;}
/* options: pages */
enum{M_MAIN,M_GLO,M_LOOK,M_SND,M_SCR,M_PROG,M_QUIT,M_VOL,M_LICHT,M_TYP,M_BETA,M_STUUR};static int mkort=0,rlst=0,rsel=0,rbeeld=0; /* a page of the menu that was opened by itself: B closes it; the radio follows its list */
static void brief_open(int ctx),brief_key(int k),brief_teken(float dt),rkey(int k,int lr,int ud),ropen(void),rzet(int p),a_radio(float dt);static int rcur(void);
static void lichtkies(int r,int d);static int mpg=0,msel=0,mback[12],mrow;static float mt_=0,quit=0;
static const int MN[12]={ONL_?8:9,4,7,5,2,0,2,5,6,0,7,0};static void beta_key(int d,int a),stuur_key(int k),beta_teken(void),stuur_teken(float dt);
static int vso,vsm,vbg,vpo,vpm;static void slider(int*v,int d){int n=*v+d;if(n<0||n>10)return;*v=n;play(S_BLIP);}
static void mopen(int p){mback[mpg]=msel;mpg=p;msel=p==M_QUIT?1:0;mt_=0;}
static void vmenu(void){menu=1;mopen(M_VOL);msel=1;mkort=1;play(S_OPEN);}
static void achtergrond(void);
static void mchg(int d){if(mpg==M_BETA){beta_key(d,0);return;}if(mpg==M_MAIN){if(msel==0)achtergrond();return;}if(mpg==M_LICHT){lichtkies(msel,d);play(S_BLIP);return;}if(mpg==M_LOOK&&msel<L_N)lk[msel]=(lk[msel]+d+LN_[msel])%LN_[msel];else if(mpg==M_GLO&&msel==1)oplay=(oplay+d+3)%3;else if(mpg==M_GLO&&msel==2)obub^=1;else if(mpg==M_GLO&&msel==3)klm=(klm+d+3)%3;else if(mpg==M_VOL){int*V_[5]={&vso,&vsm,&vbg,&vpo,&vpm};slider(V_[msel],d);return;}else if(mpg==M_SND){if(msel==4){if(d>0){mopen(M_VOL);play(S_OPEN);}return;}if(msel==3){obg^=1;if(!obg)bgs=0;}else if(msel==1)osay^=1;else if(msel)oclk^=1;else osnd^=1;}else if(mpg==M_SCR){if(msel==0)obri=(obri+d+3)%3;else guide^=1;}else return;play(S_BLIP);}
static void mkey(int k){if(mpg==M_TYP){brief_key(k);return;}if(mpg==M_STUUR){stuur_key(k);return;}if(mpg==M_BETA&&k==K_A){beta_key(0,1);return;}if(mkort&&k==K_B){menu=0;mkort=0;mpg=M_MAIN;play(S_BACK);return;}if(k==K_M){menu=0;play(S_BACK);return;}
 if(k==K_B){if(mpg==M_MAIN){menu=0;}else{int p=mpg==M_LOOK?M_GLO:mpg==M_VOL?M_SND:M_MAIN;mpg=p;msel=mback[p];mt_=0;}play(S_BACK);return;}
 int n=MN[mpg];if(n&&(k==K_U||k==K_D)){msel=(msel+(k==K_D?1:-1)+n)%n;play(S_BLIP);return;}
 if(mpg==M_QUIT){if(k==K_L||k==K_R){msel^=1;play(S_BLIP);}if(k==K_A){if(msel==0){menu=0;quit=.01f;play(S_STOP);}else{mpg=0;msel=mback[0];mt_=0;play(S_BACK);}}return;}
 if(k==K_L)mchg(-1);if(k==K_R)mchg(1);
 if(k==K_A){if(mpg==M_MAIN&&msel==0)achtergrond();else if(mpg==M_MAIN){if(msel==1){brief_open(-1);return;}static const int G_[9]={0,0,M_GLO,M_LICHT,M_SND,M_SCR,M_PROG,ONL_?M_QUIT:M_BETA,M_QUIT};mopen(G_[msel]);play(S_OPEN);}else if(mpg==M_GLO&&msel==0){mopen(M_LOOK);play(S_OPEN);}else if(mpg==M_LOOK&&msel==L_N){for(int i=0;i<L_N;i++)lk[i]=h2((int)(ot*977)+i*31,i*7+3)%LN_[i];play(S_OPEN);}else if(mpg!=M_VOL)mchg(1);}}
static void slbar(int x,int y,int w,int v,int on){for(int k=0;k<10;k++){int a=x+k*w/10,b=x+(k+1)*w/10-2;rect(a,y,b-a,5,k<v?(on?0xf6d080:0xa8804a):0x2a1a24);if(k<v)rect(a,y,b-a,1,on?0xfff6d8:0xc8a068);}}
static int near_(void){int b=-1;float d=31;for(int i=0;i<N;i++){float e=fabsf(mkx-OX[i]);if(e<d){d=e;b=i;}}return b;}
/* the documentary is a small player: eight parts, pause, previous and next */
static int dpau=0;static float dseek=-1,dkey=9;
/* she reads a page aloud: newspaper 0-2, diary 1-5 */
static int rd=-1;
static int hoor(void);
static void readp(int k){rd=k;mt=0;if(k<0||!TR_[k].f){rd=-1;play(S_STOP);return;}loadcap(TB(k));play(k);}
static int reading(void){return rd>=0&&nc&&mt<ce[nc-1];}
static int dpart(float t){int k=0;while(k<DN-1&&t>=DS[k+1]-.02f)k++;return k;}
static void dgo(float t){dseek=t;mt=t;dkey=0;}
/* time machine: parts; the presenter can stop while the world goes on */
static int tpau=0;static float tvt=0;static int tpart(float t){int k=0;while(k<TN_-1&&t>=TS[k+1]-.02f)k++;return k;}
static void tgo(float t){dgo(t);tvt=t;tpau=0;}
static float tfree(float t);
static int rpau=0;
static int rpart(float t){int k=0;while(k<RPN-1&&t>=RP[k+1]-.02f)k++;return k;}
static int iv=-1,showseen=0;static float showat=0,swait=0; /* the odd way in is seen once a day; after that the show goes on where you left it */
static int act=-1;static float actt=0,late=0;static int bkr=0,krs=0,krp=0,krk=6;static float krt=0; /* bkr: she puts the book back; krs: the paper on the sofa or by the fire: 1 walks, 2 reads */
static float fz=0,fzt=0,dturnt=9,dend=0;static int dlastp=-1,ddir=1,psl=0; /* camera from the radio play to the fire to the room; turning page and end of the documentary; row in the podcast list */
static void radio(void);static int mon;static void showstart(void){iv=-1;mt=0;dseek=-1;dkey=0;curcap=-1;loadcap(TB(S_SH));play(S_STOP);radio();}
/* how often she used each fixed sentence, also when only its words were shown: zt_[0] the remarks (voice.h), 1 the hundred questions, 2 small talk, cat and film (klv.h), 3 the talk on the radio.
 * The list of the sentences: pipe/zinnen.py; he looks at it on the phone (settings of error.online), to make the worn ones richer and change the ones that never come */
static unsigned short zt_[4][256];static void zin(int i){if(ONL_)return;int g=i>=2000?2:i>=1000?1:0,n=i-g*1000;if(n>=0&&n<256&&(g||n<VON)&&zt_[g][n]<9999)zt_[g][n]++;}
static void zin_write(FILE*f){for(int g=0;g<4;g++)for(int s=0;s<256;s+=32){int n=32;while(n&&!zt_[g][s+n-1])n--;if(!n)continue;fprintf(f,"zt %d %d",g,s);for(int i=0;i<n;i++)fprintf(f," %d",zt_[g][s+i]);fputc('\n',f);}}
static int zin_read(const char*l){if(strncmp(l,"zt ",3))return 0;char*p=(char*)l+3,*e;int g=strtol(p,&p,10),s=strtol(p,&p,10);if(g>=0&&g<4&&s>=0&&s<256)for(;s<256;s++){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>0&&v<10000&&v>zt_[g][s])zt_[g][s]=v;}return 1;}
#include "clip.h"
#include "prog.h"
static float BP_[7][2]={{12,16},{90,11},{172,17},{44,68},{132,70},{14,125},{170,127}};
/* what you did when, and how long: day, minute, thing (15 = just being in the hut), seconds, device (0 FunKey, 1 phone). Glovia knows it, and the pin board shows today as dots */
typedef struct{int d;short m;signed char a,v;int s;}Use;static Use use_[64];static int nuse=0;static float uset=0;static int useb=-2,usem=0,used=0;
static void useput(int d,int m,int a,int s,int v){for(int i=0;i<nuse;i++)if(use_[i].d==d&&use_[i].m==m&&use_[i].a==a&&use_[i].v==v){if(s>use_[i].s)use_[i].s=s;return;}if(nuse==64){memmove(use_,use_+1,63*sizeof(Use));nuse--;}int k=nuse++;while(k>0&&(use_[k-1].d>d||(use_[k-1].d==d&&use_[k-1].m>m))){use_[k]=use_[k-1];k--;}use_[k].d=d;use_[k].m=m;use_[k].a=a;use_[k].v=v;use_[k].s=s;}
static void usestep(float dt){int a=app<0?15:app;if(a!=useb){useb=a;uset=0;usem=(int)nowm;used=clockday;}uset+=dt;static float w=0;w+=dt;if(uset>(a==15?20:6)&&w>4){w=0;useput(used,usem,a,(int)uset,ONL_);}}
static float dcat=0; /* how far the documentary was: it goes on there, also on the other device */
static int hold=-1,pend=0,hung=0;static void voxf(int i);
static void openapp(int a);static void qopen(void);static void qkey(int k,int lr,int ud);static void chill(void);static void say_bye(void);static float podwhere(int i);static int bmode;static void bkey(int k,int lr,int ud);static int bfrom;static int krback=-1;static void slbar(int x,int y,int w,int v,int on);
static void leer_ding(int a);
static void openapp(int a){leer_ding(a);app=a;appt=0;mt=0;rd=-1;sub=0;sel=0;playing=1;tried=0;dpick=0;dturn=9;hold=-1;if(a==14&&pend){hold=TRN;BP_[TRN][0]=96;BP_[TRN][1]=66;hung=1;}pend=0;if(cabopen)cabt=100;if(a==10)sel=DAY_PUZ;if(a==14&&hold<0)sel=TRN;if(!seen[a]){seen[a]=1;nseen++;}
 switch(a){case 2:loadcap(TB(S_BR));play(S_BR);break;case 4:ropen();break;case 5:loadcap(TB(S_HO));play(S_HO);fz=fzt=0;break;case 8:loadcap(TB(S_TM));tpau=0;tvt=0;AMB=0;dseek=-1;dkey=0;play(S_TM);break;case 9:loadcap(TB(S_DC));dpau=0;dseek=dcat>4?dcat-1:-1;dkey=0;dturnt=9;dlastp=-1;dend=0;play(S_DC);break;case 12:play(S_WALK);break;case 13:rpau=0;swait=0;dseek=-1;dkey=0;curcap=-1;if(!showseen){bgs=P_NONE;showseen=1;showat=0;iv=DAY_IV;appt=9;loadcap(TB(S_IA));play(S_IA);}
  else{iv=-1;loadcap(TB(S_SH));play(S_STOP);if(rlst){rlst=0;bgs=P_NONE;}if(bgs==P_RAD){bgp=0;break;}if(showat>5&&showat<RTOT-5){showat-=1;radio();swait=VOL_[QV0+28]+.25f;voxf(QV0+28);}else{if(showat>0)showat=showat>RTOT-6?-1:0;radio();}}break;case 6:play(S_STOP);qopen();break;case 0:if(krback>=0){sub=krback;krback=-1;}readp(S_K0+sub);break;case 3:play(S_STOP);psl=npod?podsel:0;break;default:play(S_STOP);playing=0;}}
static void hello(void);static void leer_ding(int a);static void mzadd(int i,int d);
static int flm=0;static int film_er(void);static void film_start(void),film_key(int k);static void cat(int x,int y,int dir,int pose,float t); /* the film of his week (film.h) */
static int dv=0,ndag=0;static int dpages(void); /* page within a day, and how many days the real journal has (journal.h) */
EXP(start) void start(void){scr=0;greet=-1;app=-1;act=-1;iris=1.2f;next=-2;hi=-1;}
static float iall=0;static const int I_WAVE0=6,I_CAT_=11,I_BAL_=23;static float kx;static int kat_mag(void);static void istop(void);static void istart(int k);static void ipick(int n);
static int mon,mcnt;static int voxq=-1;static float voxt=0,voxl=0;void opening(void);int quitdone(void);
EXP(key) void key(int k,int d){int was=held[k];held[k]=d;if(!d||was||scr<0||iris<1)return;
 if(quit>0){if(quitdone()&&(k==K_A||k==K_S||k==K_M)){quit=0;gapm=0;opening();}return;}
 if(mon){mon=0;voxl=0;hello();return;}
 if(menu){mkey(k);return;}
 if(k==K_M){menu=1;mkort=0;mpg=msel=0;mt_=0;for(int i=0;i<6;i++)held[i]=0;play(S_OPEN);return;}
 if(k==K_LB||k==K_RB){if(app<0&&klq>=0)klantw(k==K_LB);return;}
 if(app<0&&act<0&&(k==K_X||k==K_Y)&&cst==C_REST&&greet<0){istop();if(fabsf(kx-gx)<46&&kat_mag())istart(k==K_X?I_BAL_:I_CAT_);else if(k==K_X)ipick(-1);else istart(I_WAVE0);iall=0;return;}
 if(app<0&&k==K_S&&act<0){if(!bgs){bgs=P_SONG;bgp=0;}else bgp^=1;bgm=0;play(S_BLIP);return;}
 if(krs){if(k==K_B){krs=0;play(S_STOP);say_bye();}else if(k==K_A){int p=krp;krs=0;play(S_STOP);krback=p;go(0);}else if((k==K_L||k==K_R)&&krs==2){krp=(krp+(k==K_R?1:NP-1))%NP;krt=0;readp(S_K0+krp);}return;}
 if(app<0){if(act>=0){if(k==K_B||bkr){act=-1;bkr=0;play(S_BACK);}return;}if(k==K_A){int n=near_();if(n>=0&&wegd_(n)){play(S_BACK);return;}if(n>=0){if(there()){istop();twt=-1;mvx=mvy=0;cst=C_REST;wig=0;act=n;actt=0;greet=-1;hi=-1;play(n==13?S_STOP:S_BLIP);}else{late=1.6f;play(S_BACK);}}}if(k==K_B&&cst==C_REST){istop();twt=0;}return;}
 if(k==K_B&&app==4&&rbeeld){rbeeld=0;rsel=rcur()<0?0:rcur();play(S_BACK);return;}
 if(k==K_B&&app==7&&flm){film_key(k);return;}
 if(k==K_B&&app==7&&dpick){dpick=0;play(S_BACK);return;}
 if(k==K_B&&app==6&&bmode==2){bmode=bfrom;voxl=0;play(S_BACK);return;}
 if(k==K_B&&app==10&&sub){sel=sub-1;sub=0;play(S_BACK);return;}
 if(k==K_B){if(app==14&&hold>=0){hold=-1;hung=1;}if(app==11&&cabopen)hung=1;if(app==4||app==3||app==13){if(!obg)bgs=P_NONE;if(app==13&&iv>=0)showat=0;bgm=0;if(app==13&&rpau)bgp=1;}play(S_STOP);if(app==5)chill();go(-1);return;}
 int lr=k==K_L?-1:k==K_R?1:0,ud=k==K_U?-1:k==K_D?1:0;
 switch(app){
  case 0:if(lr)sub=(sub+lr+NP+lnews)%(NP+lnews);if(lr||k==K_A)readp(sub<NP?S_K0+sub:-1);break;
  case 1:break;
  case 3:{int nr_=npod+2;if(ud){psl=(psl+ud+nr_)%nr_;if(psl<npod)podsel=psl;play(S_BLIP);}if(lr){if(psl>=npod)slider(psl==npod?&vpo:&vpm,lr);else if(bgs==P_POD&&podon==podsel){pgt=pgs=cl(pgt+lr*15,0,fmaxf(0,podlen-2));play(S_BLIP);}}
   if(k==K_A&&psl<npod){if(bgs==P_POD&&podon==podsel)bgp^=1;else{podon=podsel;podlen=0;bgs=P_POD;bgp=0;pgload(PG_POD,podwhere(podsel));}bgm=9;}}break;
  case 6:if(bmode)bkey(k,lr,ud);else qkey(k,lr,ud);break;
  case 7:if(flm){film_key(k);break;}if(k==K_X&&film_er()&&!dpick){film_start();break;}if(dpick){if(ud){sel=(sel+ud+4)%4;play(S_BLIP);}if(k==K_A){if(nlog<4)logs[nlog++]=sel;answers++;dpick=0;play(S_PAGE);}}else{if(lr){int n=sub-lr;if(n>=0&&n<=(ndag?ndag-1:5)){sub=n;dturn=.0f;
   dv=0;readp(n&&!ndag?S_D1+n-1:-1);
   }}
   if(ud&&ndag&&dv+ud>=0&&dv+ud<dpages()){dv+=ud;dturn=.12f;play(S_PAGE);}
   if(k==K_A){if(sub)readp(-1);sub=0;dv=0;dpick=1;sel=0;play(S_BLIP);}}break;
  case 2:if(k==K_A)openapp(app);break;
  case 4:rkey(k,lr,ud);break;
  case 5:if(k==K_A){if(fzt<.5f)openapp(app);else fzt=0;}if(k==K_D&&fabsf(fz-fzt)<.35f&&fzt<2){fzt+=1;if(fzt>1.5f)play(S_STOP);else play(S_BLIP);}if(k==K_U&&fzt>0&&fzt<1.5f){fzt=0;play(S_BLIP);}break;
  case 13:if(iv>=0){if(k==K_A){rpau=!rpau;dkey=0;}if(lr>0){rpau=0;showstart();}break;}if(k==K_A){rpau=!rpau;bgp=rpau;dkey=0;}if(k==K_U&&nclip){rpau=bgp=0;swait=0;dkey=0;rclip();break;}if(!lr)break;rpau=bgp=0;swait=0;dkey=0;if(rk==R_SHOW){int p=rpart(pgt);if(lr>0){if(p<RPN-1)pgt=pgs=RP[p+1];else{showat=-1;rlast[0]=0;rstep(1);}}else pgt=pgs=pgt-RP[p]>2.6f||!p?RP[p]:RP[p-1];}else rstep(lr);break;
  case 8:{int p=tpart(mt);if(k==K_A){if(mt>TTOT-1)tgo(0);else{tpau=!tpau;dkey=0;}}if(lr>0&&p<TN_-1)tgo(TS[p+1]);if(lr<0)tgo(mt-TS[p]>2.6f||!p?TS[p]:TS[p-1]);}break;
  case 9:{int p=dpart(mt);if(dend>0){if(k==K_A){dend=0;dlastp=-1;dpau=0;dgo(0);play(S_DC);}break;}if(k==K_A){if(mt>DTOT-.8f){dpau=0;dgo(0);}else{dpau=!dpau;dkey=0;}}if(lr>0&&p<DN-1)dgo(DS[p+1]);if(lr<0)dgo(mt-DS[p]>1.8f||!p?DS[p]:DS[p-1]);}break;
  case 14:if(hold>=0){if(k==K_A){hold=-1;hung=1;play(S_OPEN);}break;}
   if(lr||ud){int b=-1;float bd=1e9;for(int i=0;i<7;i++){if(i==sel)continue;float dx=BP_[i][0]-BP_[sel][0],dy=BP_[i][1]-BP_[sel][1],a=lr?dx*lr:dy*ud,q=lr?dy:dx;if(a<4)continue;float d=a+2*fabsf(q);if(d<bd){bd=d;b=i;}}if(b>=0)sel=b;play(S_BLIP);}
   if(k==K_A&&(found>>sel&1)){hold=sel;play(S_PAGE);}break;
  case 10:if(sub==0){if(lr)sel^=1;if(ud)sel^=2;if(lr||ud)play(S_BLIP);if(k==K_A){sub=sel+1;sel=0;pstart(sub-1);play(S_OPEN);}}
   else if(wint>0){if(k==K_A&&wint>.8f){pstart(sub-1);play(S_PAGE);}}
   else if(sub==1){if(!solved[0]){if(ud){sel=(sel+ud+3)%3;play(S_BLIP);}if(k==K_A){pz=sel;solved[0]=1;pzdone=1;answers++;play(S_PAGE);}}}
   else if(sub==2){if(lr||ud){if(slide(lr,ud)){smv++;play(S_BLIP);int ok=1;for(int i=0;i<9;i++)if(tl[i]!=i)ok=0;if(ok)win(1);}}}
   else if(sub==3){int p=k==K_U?0:k==K_R?1:k==K_D?2:k==K_L?3:-1;if(sst==1&&p>=0){lit=p;litt=.25f;play(S_N0+p);if(p==seq[sin_]){if(++sin_>=sn){if(sn>=5)win(2);else{sn++;sst=0;sp_i=0;stt=-.9f;sin_=0;}}}else{sst=2;stt=0;}}}
   else if(sub==4&&lwin<=0){if(lr||ud){if(lmove(lr,ud))play(S_BLIP);}if(k==K_A){char*m=&lg[lmy][lmx];*m=*m=='/'?'|':'/';lturn++;ltrace();play(S_N0+(lturn&3));if(llit>=lboats){lwin=.01f;if(llv<2)play(S_OPEN);}}}
   break;
  case 11:if(cabopen){if(k==K_A&&cabt>1.6f){pend=!hung;play(S_STOP);go(14);}break;}if(lr){sel=(sel+lr+3)%3;play(S_BLIP);}if(ud){dig[sel]=(dig[sel]-ud+10)%10;roll[sel]=-ud;tried=0;play(S_BLIP);}if(k==K_A){if(dig[0]==CODE_A&&dig[1]==CODE_B&&dig[2]==CODE_C){cabopen=1;cabt=0;found|=1<<TRN;hung=0;if(seen[14]){seen[14]=0;nseen--;}answers++;loadcap(TB(S_KS));mt=0;play(S_KS);}else{tried++;shk=.5f;play(S_BACK);}}break;
 }}
/* ================= small apps ================= */
#include "day/paper.h"
#ifdef ONLINE
static void lkrant(void);
#endif
static void a_dagr(float dt);
static void paperbg(int seed){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float v=9.6f+1.4f*(fbm(x*.03f+seed,y*.03f)-.5f)*2-1.6f*(powf((x-120)/140.f,4)+powf((y-120)/140.f,4));put(x,y,rp(SEP,12,v,x,y));}}
static void paper_pic(int k);
static u8 thumb[101][120];static int th=-1;
static void mkthumb(int w){if(th==w)return;th=w;static u8 kp[H][W][3];memcpy(kp,fb,sizeof fb);paper_pic(w);for(int y=0;y<101;y++)for(int x=0;x<120;x++){int s=0;for(int j=0;j<2;j++)for(int i=0;i<2;i++){u8*p=fb[y*2+j][x*2+i];s+=p[0]*3+p[1]*5+p[2]*2;}thumb[y][x]=cl(s/40*1.55f+8,0,255);}memcpy(fb,kp,sizeof fb);}
static void hint(const char*s){rect(0,222,W,18,0x140d10);TC(s,221,1,0xd6a24a);}
static void a_krant(void){
#ifdef ONLINE
 if(sub>=NP){lkrant();return;}
#endif
 const Page*P=&PG[sub];if(P->pic>=0)mkthumb(P->pic);paperbg(1);u32 K=0x2a1c16;TC("DE OFFLINE",0,2,K);rect(8,39,224,1,K);rect(8,41,224,1,K);T(DAY_SHORTY,10,42,1,0x5d412a);T("nummer " CODE,232-tlen("nummer " CODE,1),42,1,0x9a3a2a);rect(8,62,224,1,K);
 int y=64;for(int k=0;k<2;k++)if(P->h[k]){TC(P->h[k],y,1,K);y+=16;}
 if(P->pic>=0){for(int j=0;j<62;j++)for(int x=0;x<120;x++){int v=thumb[j+PICY[P->pic]][x];put(44+x,j+98,(B4[j&3][x&3]+.5f)*16>v?K:0xead3a9);}for(int i=0;i<122;i++){put(43+i,97,K);put(43+i,160,K);}for(int i=0;i<64;i++){put(43,97+i,K);put(164,97+i,K);}y=162;}else y+=4;
 for(int k=0;k<7&&P->b[k];k++,y+=17)T(P->b[k],P->pic>=0?(tlen(P->b[k],1)>190?24:44):16,y,1,P->b[k][0]=='('?0x7a3b2c:K);
 int tk=reading(),x=P->pic>=0?172:180,y2=P->pic>=0?91:134;float loud=tk?.5f+.5f*sinf(ot*21)*sinf(ot*5.3f):0;glovia(0,0,-1,tk&&sinf(ot*.9f)>.35f?1:0,fmodf(ot,3.7f)<.13f,0,loud);blit(x,y2,1,1,0,0);
 if(tk){cappanel(mt);}else{char s[48];sprintf(s,"< %d van %d >  A lees voor  B terug",sub+1,NP+lnews);hint(s);}}
typedef struct{const char*n;float ra,de,m;const char*s;}Star;
static const Star SR[]={{"Betelgeuze",5.919f,7.41f,.5f,"rode reus, ontploft ooit"},{"Rigel",5.242f,-8.2f,.1f,"blauw en heel heet"},{"Bellatrix",5.418f,6.35f,1.6f,"schouder van Orion"},{"Mintaka",5.533f,-.3f,2.2f,"gordel van Orion"},{"Alnilam",5.604f,-1.2f,1.7f,"gordel van Orion"},{"Alnitak",5.679f,-1.94f,1.8f,"gordel van Orion"},{"Saiph",5.796f,-9.67f,2.1f,"voet van Orion"},{"Sirius",6.752f,-16.72f,-1.4f,"de helderste van allemaal"},{"Procyon",7.655f,5.22f,.4f,"komt op voor de Hondsster"},{"Aldebaran",4.599f,16.51f,.9f,"het oog van de Stier"},{"Plejaden",3.79f,24.1f,1.6f,"zeven zussen dicht bijeen"},{"Capella",5.278f,46.0f,.1f,"eigenlijk vier sterren"},{"Menkalinan",5.992f,44.95f,1.9f,"in de Voerman"},{"Elnath",5.438f,28.6f,1.7f,"hoorn van de Stier"},{"Castor",7.577f,31.89f,1.6f,"zes sterren samen"},{"Pollux",7.755f,28.03f,1.1f,"de helderste Tweeling"},{"Alhena",6.629f,16.4f,1.9f,"voet van de Tweelingen"},{"Regulus",10.14f,11.97f,1.4f,"het hart van de Leeuw"},{"Dubhe",11.062f,61.75f,1.8f,"wijst naar de Poolster"},{"Merak",11.031f,56.38f,2.4f,"in de Steelpan"},{"Phecda",11.897f,53.69f,2.4f,"in de Steelpan"},{"Megrez",12.257f,57.03f,3.3f,"in de Steelpan"},{"Alioth",12.9f,55.96f,1.8f,"in de Steelpan"},{"Mizar",13.399f,54.93f,2.2f,"twee sterren met een blik"},{"Alkaid",13.792f,49.31f,1.9f,"einde van de steel"},{"Poolster",2.53f,89.26f,2.f,"staat altijd in het noorden"},{"Schedar",.675f,56.54f,2.2f,"in Cassiopeia"},{"Caph",.153f,59.15f,2.3f,"in Cassiopeia"},{"Navi",.945f,60.72f,2.4f,"midden van de W"},{"Ruchbah",1.43f,60.24f,2.7f,"in Cassiopeia"},{"Segin",1.907f,63.67f,3.3f,"in Cassiopeia"},{"Mirfak",3.405f,49.86f,1.8f,"in Perseus"},{"Algol",3.136f,40.96f,2.1f,"de knipperende ster"},{"Hamal",2.12f,23.46f,2.f,"in de Ram"},{"Almach",2.065f,42.33f,2.2f,"in Andromeda"},{"Mirach",1.162f,35.62f,2.1f,"in Andromeda"},{"Alpheratz",.14f,29.09f,2.1f,"hoek van Pegasus"},{"Deneb",20.69f,45.28f,1.2f,"heel ver, heel groot"},{"Wega",18.616f,38.78f,0.f,"laag in het noorden"},{"Kochab",14.845f,74.16f,2.1f,"in de Kleine Beer"}};
#define NS ((int)(sizeof SR/sizeof*SR))
static const u8 SL[][2]={{0,2},{2,3},{3,4},{4,5},{5,0},{5,6},{6,1},{1,3},{9,13},{14,15},{15,16},{11,12},{12,13},{18,19},{19,20},{20,21},{21,18},{21,22},{22,23},{23,24},{27,26},{26,28},{28,29},{29,30},{31,32},{36,35},{35,34}};
static float saz=135,sal=32;
static int sproj(float ra,float de,int*px,int*py){double D=DAY_NUM+.375;double L=fmod(280.46062+360.98564737*D+4.76,360.0);float hh=(L-ra*15)*.0174533f,d=de*.0174533f,la=52.956f*.0174533f;float x=-cosf(d)*sinf(hh),y=sinf(d)*cosf(la)-cosf(d)*cosf(hh)*sinf(la),z=sinf(d)*sinf(la)+cosf(d)*cosf(hh)*cosf(la);
 float a=saz*.0174533f,e=sal*.0174533f;float r=x*cosf(a)-y*sinf(a),f=x*sinf(a)+y*cosf(a);float F=f*cosf(e)+z*sinf(e),U=-f*sinf(e)+z*cosf(e);if(F<-.2f)return 0;float k=230/(1+F);*px=120+r*k;*py=100-U*k;return z>-.02f;}
static void a_ster(float dt){if(held[K_L])saz-=42*dt;if(held[K_R])saz+=42*dt;if(held[K_U])sal=cl(sal+30*dt,16,70);if(held[K_D])sal=cl(sal-30*dt,16,70);
 float e=sal*.0174533f;for(int y=0;y<222;y++)for(int x=0;x<W;x++){float alt=sal+(100-y)*.44f;float v=.5f+3.2f*expf(-cl(alt,0,90)/17.f)+.5f*(ns(x*.02f+saz*.05f,y*.03f)-.5f);u32 c=rp(NAV,8,v,x,y);u32 h=h2((int)(x+saz*4.0f),y-(int)(sal*4));if(h%487==0&&alt>4)c=h&4096?0x3a5c82:0x5f8aa6;put(x,y,c);}
 int P[NS][3];for(int i=0;i<NS;i++)P[i][2]=sproj(SR[i].ra,SR[i].de,&P[i][0],&P[i][1]);
 for(int i=0;i<(int)(sizeof SL/2);i++){int a=SL[i][0],b=SL[i][1];if(!P[a][2]||!P[b][2])continue;float dx=P[b][0]-P[a][0],dy=P[b][1]-P[a][1];int n=fmaxf(fabsf(dx),fabsf(dy));if(n>300)continue;for(int k=4;k<n-4;k++)if(k%3)put(P[a][0]+dx*k/n,P[a][1]+dy*k/n,0x274064);}
 int best=-1;float bd=34*34;for(int i=0;i<NS;i++){if(!P[i][2])continue;int x=P[i][0],y=P[i][1];if(x<-9||x>249||y<-9||y>215)continue;u32 c=(i==0||i==9)?0xffb080:i==1||i==7?0xc8e4ff:0xfff4e0;int r=SR[i].m<.6f?2:SR[i].m<1.7f?1:0;float tw_=sinf(ot*3+i*2);rect(x,y,2,2,c);if(r>0){put(x-1,y,c);put(x+2,y+1,c);put(x,y-1,c);put(x+1,y+2,c);}if(r>1){rect(x-3,y,8,1,mix(0x274064,c,.6f+.3f*tw_));rect(x,y-3,1,8,mix(0x274064,c,.6f+.3f*tw_));}if(i==10)for(int k=0;k<6;k++)put(x-4+(int)(hf(k,1)*9),y-4+(int)(hf(k,2)*8),0xc8e4ff);float d=(x-120)*(x-120)+(y-100)*(y-100);if(d<bd){bd=d;best=i;}}
 /* horizon with house, lighthouse */
 {int hz=100+(int)(tanf(e*.5f)*230);for(int x=0;x<W;x++){float az=saz+(x-120)*.43f;int h=3+4*ns(az*.12f+50,2)+8*(ns(az*.3f+50,7)>.72f);for(int y=hz-h;y<222;y++)put(x,y,0x05070f);}const char*WD[8]={"N","NO","O","ZO","Z","ZW","W","NW"};for(int k=0;k<8;k++){float d=fmodf(k*45-saz+900,360)-180;int x=120+d/.43f;if(x>4&&x<228)TO(WD[k],x-5,(hz+2<186?hz+2:186),1,0xd6a24a);}}
 for(int k=0;k<24;k++){float a=k*.2618f;put(120+13*cosf(a),100+13*sinf(a),0xd6a24a);}
 TCO(appt<7?DAY_STARTIP:"vanavond om 22:00",0,1,appt<7?0xf6d080:0x9fc4d8);plate(4,24);if(best>=0){rect(0,184,W,38,0x0a1020);rect(0,184,W,1,0x274064);TC(SR[best].n,184,1,0xfff2c0);TC(SR[best].s,202,1,0xc8d8e4);}hint("pijltjes: rondkijken   B terug");}
static void a_brief(void){for(int y=0;y<202;y++)for(int x=0;x<W;x++){float d=sqrtf((x-206)*(x-206)+(y-52)*(y-52));float v=.6f+4.6f/(1+d*d/5200.f)+(ns(x*.03f,y*.5f)-.5f)*1.3f+.25f*ns(ot*6,1);put(x,y,rp(BRK,7,v,x,y));}
 for(int j=0;j<178;j++)for(int i=0;i<172;i++){int x=16+i+(int)(j*.05f),y=12+j-(int)(i*.03f);float d=sqrtf((x-206)*(x-206)+(y-52)*(y-52));float v=5.8f+4.6f/(1+d*d/9000.f)+(fbm(i*.05f,j*.05f)-.5f)*1.6f-((i<2||j<2||i>169||j>175)?1.6f:0)-(j==88||j==89?.9f:0);put(x,y,rp(SEP,12,v,x,y));}
 for(int k=0;k<8;k++){int n=cl((mt-LTT[k])*16,0,40);if(k==0)n=40;char b[42];int i=0;for(;LT[k][i]&&i<n;i++)b[i]=LT[k][i];b[i]=0;T(b,(k==0?52:k==7?120:25),k==0?16:8+k*18,1,k==0?0x765537:0x2f3a66);}
 T("P.S.  " CODE,27,160,1,0x9a3a2a);rect(202,64,9,60,0xf2e6cc);rect(202,64,2,60,0xfffaf0);rect(209,64,2,60,0xc2a888);rect(194,122,25,5,0xb07a30);for(int j=0;j<18;j++){float w=3.6f*sinf(j/18.f*3.1f)*(j<9?.8f:1.1f);int o=roundf(1.6f*sinf(ot*5)*(1-j/18.f));rect(206-w+o,46+j,w*2+1,1,j<5?0xf79b3a:j<11?0xfccb62:0xfff2c0);}
 cappanel(mt);TO("verzonnen",6,184,1,0xead3a9);}
static void a_pod(void);
static void btn(const char*s,int x,int y,int w,int on){rect(x,y,w,21,on?0xe08a96:0x3a2430);rect(x,y,w,1,on?0xffc0c0:0x5a3a48);rect(x,y+20,w,1,on?0xa85a68:0x241620);T(s,x+(w-tlen(s,1))/2,y,1,on?0x2a1018:0xe8d0c8);}

static void heart(int x,int y,u32 c);static void a_vraag(float dt);
/* Glovia's own drawings: coloured pencil, redrawn a little differently three times a second */
static int px_,py_;static int boil(void){return (int)(ot*3)%4;}
static void dp(int x,int y,u32 q){if(x<0||y<0||x>=168||y>=88)return;u8*p=fb[py_+y][px_+x];u32 b=p[0]<<16|p[1]<<8|p[2];put(px_+x,py_+y,mix(b,q,.62f+.34f*hf(x+boil()*3,y)));}
static void ds(float x0,float y0,float x1,float y1,int w,u32 q){int n=fabsf(x1-x0)+fabsf(y1-y0)+1;float s=x0*.13f+y1*.31f+boil()*7;for(int i=0;i<=n;i++){float t=i/(float)n;float o=1.5f*(ns(i*.11f+s,s)-.5f)*2;int x=roundf(x0+(x1-x0)*t+(fabsf(y1-y0)>fabsf(x1-x0)?o:0)),y=roundf(y0+(y1-y0)*t+(fabsf(y1-y0)>fabsf(x1-x0)?0:o));if(hf(i+(int)(s*9),w)>.05f)for(int a=0;a<w;a++){dp(x+a,y,q);if(w>1)dp(x,y+a,q);}}}
/* pencil hatching inside an ellipse or a box */
static int hz(int x,int y){return ((x+y+(int)(2*ns(x*.1f,y*.1f)*3))%4)!=0&&hf(x+boil()*5,y)>.13f;}
static void dq(int x,int y,u32 q){if(x<0||y<0||x>=168||y>=88)return;put(px_+x,py_+y,mix(0xfdf8ec,q,hz(x,y)?.95f:.74f));}
static void de(float cx,float cy,float rx,float ry,u32 q,int line){for(int y=cy-ry;y<=cy+ry;y++)for(int x=cx-rx;x<=cx+rx;x++){float a=(x-cx)/rx,b=(y-cy)/ry;if(a*a+b*b<1)dq(x,y,q);}if(line){int n=(rx+ry)*3.4f;for(int i=0;i<n;i++){float a=i*6.2832f/n,w=1+.05f*(ns(a*3+boil(),cx)-.5f)*2;dp(cx+rx*w*cosf(a),cy+ry*w*sinf(a),0x3a2c30);}}}
static void db(int x,int y,int w,int h,u32 q,int line){for(int j=0;j<h;j++)for(int i=0;i<w;i++)dq(x+i,y+j,q);if(line){ds(x,y,x+w,y,1,0x3a2c30);ds(x+w,y,x+w,y+h,1,0x3a2c30);ds(x+w,y+h,x,y+h,1,0x3a2c30);ds(x,y+h,x,y,1,0x3a2c30);}}
static void dtri(float cx,float top,float hw,float h,u32 q){for(int j=0;j<h;j++){float w=hw*j/h;for(int i=-w;i<=w;i++)dq(cx+i,top+j,q);}ds(cx,top,cx-hw,top+h,1,0x3a2c30);ds(cx,top,cx+hw,top+h,1,0x3a2c30);ds(cx-hw,top+h,cx+hw,top+h,1,0x3a2c30);}
/* how she draws herself, 40 high, feet at x,y */
static void dme(int x,int y,int arm){de(x,y-31,8,9,0xb0552e,0);db(x-8,y-30,4,15,0xb0552e,0);db(x+5,y-30,4,15,0xb0552e,0);ds(x-2,y-8,x-3,y,2,0xe8a888);ds(x+3,y-8,x+4,y,2,0xe8a888);dtri(x,y-24,9,16,0xe88098);de(x,y-30,6,6,0xf8d0b0,1);dp(x-2,y-31,0x2a2030);dp(x-2,y-30,0x2a2030);dp(x+2,y-31,0x2a2030);dp(x+2,y-30,0x2a2030);dp(x-1,y-27,0xc04050);dp(x,y-26,0xc04050);dp(x+1,y-27,0xc04050);ds(x-5,y-20,x-11,y-14,1,0x3a2c30);if(arm)ds(x+5,y-20,x+13,y-29,1,0x3a2c30);else ds(x+5,y-20,x+11,y-14,1,0x3a2c30);}

#include "vraag_words.h"
#include "art/diary.h"
static void ddraw(int k){DD_[k-1]();}
#include "journal.h"
#include "film.h"
static void a_dag(float dt){dturn+=dt;if(flm){film_tick(dt);return;}if(film_nieuw()&&!dpick&&appt>.5f&&(!reading()||1)){film_start();film_tick(dt);return;}
 if(ndag&&!dpick){a_dagr(dt);return;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,rp(BRK,7,2.0f+(ns(x*.03f,y*.4f)-.5f)*1.6f,x,y));
 for(int s=2;s>=0;s--)for(int y=6;y<218;y++)for(int x=14;x<228;x++){if(s){if(x>220)put(x+s*2,y+s,s==2?0xb09468:0xc8ac7c);continue;}float v=9.9f+(fbm(x*.04f+sub*7,y*.04f)-.5f)*1.4f-(x>224||y>214?2:0)-(x<30?(30-x)*.12f:0);u32 c=rp(SEP,12,v,x,y);int L=sub?(y>124&&(y-126)%18==16):((y-34)%19==17&&y>40);if(L&&x>34)c=mix(c,0x7f94b8,.5f);if(x==38)c=mix(c,0xc8505a,.6f);put(x,y,c);}
 for(int y=16;y<214;y+=13){rect(18,y,5,5,0x3b1c1a);rect(10,y+1,11,2,0xb8b8c0);}
 u32 K=0x2f3a66;char s[64];T(DT[sub],46,10,1,0x9a3a44);
 if(sub){px_=48;py_=32;rect(46,30,172,92,0xd8c49c);rect(45,29,172,92,0xfffdf4);rect(px_,py_,168,88,0xfaf6ea);ddraw(sub);for(int e=0;e<2;e++)for(int j=0;j<8;j++)for(int i=0;i<22;i++){int x=(e?196:42)+i+(e?j/3:-j/3),y=26+j+(e?i/5:4-i/5);u8*p=fb[y][x];u32 b=p[0]<<16|p[1]<<8|p[2];put(x,y,mix(b,0xf0d890,.62f));}
  for(int k=0;k<3;k++)T(DX[sub][k],46,125+k*18,1,K);T("- Glovia",164,180,1,0x9a3a44);}
 else{T(DAY_TODAY[0],46,30,1,K);T(DAY_TODAY[1],46,49,1,K);int y=68;if(hist[0].date==DAY_NUM){sprintf(s,"Slaap: %d van 10.",qv[0]);T(s,46,y,1,K);y+=19;T(qv[4]==0?"Je gaat naar buiten.":qv[4]==1?"Lekker binnen vandaag.":"Buiten? Eerst de wind.",46,y,1,K);y+=19;sprintf(s,"Zin in: %s.",QA[5][qv[5]]);T(s,46,y,1,K);y+=19;}else{T("(Ze wacht op je antwoord",46,y,1,0x8f6b46);y+=19;T("bij de bank.)",46,y,1,0x8f6b46);y+=19;}
  for(int i=0;i<nlog&&y<182;i++){sprintf(s,"* %s",LOGS[logs[i]]);T(s,46,y,1,0x7a3b6c);y+=19;}
  if(y<165){T("Vannacht maak ik hier",46,y+19<164?164:y+19,1,0xa88e60);T("een tekening bij.",46,y+19<164?181:y+36,1,0xa88e60);}
  T("Niet vergeten: " CODE,46,200,1,0x9a3a44);}
 /* the page that turns */
 if(dturn<.28f){float t=dturn/.28f;int e=228-t*214;for(int y=6;y<218;y++)for(int x=14;x<e;x++){float d=(e-x)/26.f;put(x,y,rp(SEP,12,d<1?7.4f+2.6f*d:10.2f-(x&3?0:.2f),x,y));}}
 if(dpick){rect(40,74,164,112,0x241620);rect(42,76,160,108,0x3a2430);TC("Wat heb je gedaan?",78,1,0xfff0dc);for(int k=0;k<4;k++)btn(LOGS[k],52,98+k*21,140,sel==k);}
 if(sub&&reading())cappanel(mt);else hint(dpick?"pijltjes kiezen   A schrijf op":sub==0?film_er()?"< eerder   A moment   X film":"< eerder   A moment   B terug":sub==5?"later >   B terug":"< eerder   later >   B terug");}
static u8 pic[180][180][3];static int picok=0;static const u32 NC[4]={0xe86a6a,0xf6c050,0x6ac0a0,0x6a9ae0};
static void pzbg(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++){int xx=x+(int)(ot*3),a=(xx/30+(y/30))&1;float v=1.6f+a*.7f+2.0f*expf(-((x-120)*(x-120)+(y-90)*(y-90))/11000.f);int k=(xx%30-15)*(xx%30-15)+(y%30)*(y%30);if(k<26)v+=.7f;put(x,y,rp(GRS,9,v,x,y));}}
static void confetti(void){if(wint<=0)return;static const u32 CC[5]={0xe08a96,0xf6d080,0x7fe0c0,0x9fc4d8,0xfff0dc};for(int k=0;k<46;k++){float a=wint-hf(k,1)*.5f;if(a<0||a>3.2f)continue;int x=hf(k,2)*240+9*sinf(a*4+k),y=-8+a*(60+50*hf(k,3))+20*a*a;rect(x,y,2+(((int)(a*8)+k)&1)*2,3,CC[k%5]);}}
static void banner(const char*a,const char*b){rect(22,70,196,60,0x5a3a48);rect(24,72,192,56,0x241620);TC(a,74,2,0xf6d080);TC(b,108,1,0xfff0dc);}
static void icon(int k,int x,int y){ /* 44x34 */
 if(k==0){T("?",x+14,y-4,2,0xf4ead0);}
 if(k==1){static const u32 Q[4]={0x5f8aa6,0xe08a96,0xf6d080,0};for(int i=0;i<4;i++){int X=x+8+(i&1)*15,Y=y+2+(i>>1)*15;if(Q[i]){rect(X,Y,14,14,Q[i]);rect(X,Y,14,1,0xfff0dc);rect(X,Y+13,14,1,dk(Q[i],.6f));}else rect(X,Y,14,14,0x1c2420);}}
 if(k==2)for(int i=0;i<4;i++){int X=x+22+(i==1?12:i==3?-12:0),Y=y+16+(i==0?-11:i==2?11:0);disc(X,Y,6,6,(const u32[]){dk(NC[i],.6f),NC[i],mix(NC[i],0xffffff,.4f)},3,1,1);}
 if(k==3){mini(x+6,y+27,1);for(int i=0;i<20;i++){rect(x+10+i,y+12,1,2,0xfccb62);}for(int i=0;i<14;i++)rect(x+30,y+13+i,2,1,0xfccb62);for(int i=-5;i<6;i++)rect(x+30+i,y+12+i,2,2,0xc8e4ff);rect(x+24,y+27,14,2,0xd6c8a8);rect(x+26,y+29,10,2,0x8a3a34);rect(x+28,y+23,5,4,0xf4ead0);}}
static void a_puz(float dt){if(wint>0)wint+=dt;stt+=dt;litt-=dt;dmiss=fmaxf(0,dmiss-dt);
 if(!picok){static u8 kp[H][W][3];slide_draw();for(int y=0;y<180;y++)memcpy(pic[y],fb[y+18]+52,540);(void)kp;picok=1;}
 if(sub==0){pzbg();static const char*PN[4]={"Raadsel","Schuifpuzzel","Melodie","Lichtstraal"};TCO("Puzzelkist",0,2,0xf6d080);for(int k=0;k<4;k++){int x=12+(k&1)*112,y=42+(k>>1)*70,on=sel==k;rect(x-2,y-2,108,66,on?0xfff2c0:0x1c2420);rect(x,y,104,62,on?0x4a6a58:0x33483e);rect(x,y,104,1,0x7a9a84);icon(k,x+30,y+3);TC("",0,1,0);T(PN[k],x+52-tlen(PN[k],1)/2,y+36,1,0xfff0dc);if(k==DAY_PUZ){rect(x+44,y-7,62,16,0xe08a96);T("vandaag",x+75-tlen("vandaag",1)/2,y-9,1,0x2a1018);}if(solved[k])T("*",x+4,y+2,1,0xf6d080);}
  plate(99,99);TC(sel==DAY_PUZ?"Dit is de puzzel van vandaag.":"Deze is er vandaag ook.",184,1,0xf4ead0);hint("pijltjes kiezen  A speel  B terug");return;}
 if(sub==1){pzbg();u32 K=0x2a3f31;rect(14,24,212,86,0x2a1c16);rect(16,26,208,82,0xf4ead0);TCO("Raadsel",0,1,0xf6d080);for(int k=0;k<3;k++)TC(RID[k],29+k*17,1,K);TC(RID[3],84,1,0x9a3a44);
  if(!solved[0]){for(int k=0;k<3;k++)btn(RIDA[k],45,114+k*23,150,sel==k);if(RIDY[0]){rect(0,186,W,36,0x140d10);TC(RIDY,185,1,0xf6d080);TC(pzy<0?"dat was het raadsel van gisteren":pzy==RIDYG?"en dat had jij goed!":"gisteren dacht je iets anders",202,1,pzy==RIDYG?0x9fe0b0:0xb89a88);}hint("pijltjes kiezen   A antwoord");}
  else{TCO("Jouw antwoord:",118,1,0xf4ead0);btn(RIDA[pz],45,140,150,1);TCO("Morgen hoor je of het klopt!",176,1,0xf6d080);hint("B terug");}return;}
 if(sub==2){rect(0,0,W,H,0x140d10);slx*=fmaxf(0,1-dt*16);sly*=fmaxf(0,1-dt*16);int peek=held[K_A]&&wint<=0,X=30,Y=20;TC("Schuifpuzzel",1,1,0xf6d080);char s[24];sprintf(s,"%d",smv);T(s,W-6-tlen(s,1),1,1,0x9a7a70);rect(X-4,Y-1,188,184,0x5a3626);rect(X-1,Y+1,182,181,0x241a16);
  for(int i=0;i<9;i++){int n=peek?i:tl[i];if(n==8&&wint<=0&&!peek)continue;int ox=X+(i%3)*60,oy=Y+2+(i/3)*60;if(i==slt&&!peek){ox+=slx;oy+=sly;}int nx=n%3,ny=n/3,b=(wint>0||peek)?0:1;for(int y=b;y<60-b;y++)for(int x=b;x<60-b;x++){u8*p=pic[ny*60+y][nx*60+x];u32 q=p[0]<<16|p[1]<<8|p[2];if(b){if(y==1||x==1)q=mix(q,0xffffff,.35f);if(y==58||x==58)q=mix(q,0,.45f);}put(ox+x,oy+y,q);}if(b){char d[2]={'1'+n,0};TO(d,ox+4,oy,1,0xfff0dc);}}
  confetti();if(wint>.5f&&wint<4)banner("Gelukt!",DAY_SLIDE);rect(0,204,W,18,0x140d10);TC(wint>0?"Morgen een andere puzzel.":"Schuif de stukjes op volgorde.",203,1,0xfff0dc);hint(wint>0?"A opnieuw   B terug":"pijltjes schuiven   A voorbeeld");return;}
 if(sub==3){if(sst==0&&wint<=0){if(stt>.62f){stt=0;if(sp_i<sn){lit=seq[sp_i];litt=.42f;play(S_N0+lit);sp_i++;}else{sst=1;sin_=0;}}}else if(sst==2&&stt>1.1f){sst=0;sp_i=0;stt=-.3f;sin_=0;}
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=sqrtf((x-120)*(x-120)+(y-104)*(y-104));u32 q=rp(NAV,8,.7f+1.9f*expf(-d/80)+.3f*sinf(d*.12f-ot*2),x,y);put(x,y,q);}
  static const int LP[4][2]={{120,58},{172,106},{120,154},{68,106}};static const char*AR[4]={"","","",""};(void)AR;for(int k=0;k<4;k++){int on=lit==k&&litt>0;float R=on?25:22;int X=LP[k][0],Y=LP[k][1];if(on)for(int j=-44;j<=44;j++)for(int i=-44;i<=44;i++){float d=sqrtf(i*i+j*j);if(d>R&&(B4[(Y+j)&3][(X+i)&3]+.5f)/16<.8f*expf(-(d-R)/9))put(X+i,Y+j,NC[k]);}
   for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){float d=sqrtf(i*i+j*j)/R;if(d>1)continue;float g=on?1.25f-.25f*d:.55f-.12f*(i+j)/R;put(X+i,Y+j,d>.88f?dk(NC[k],on?1.f:.35f):on?mix(NC[k],0xffffff,.55f*(1-d)):dk(NC[k],g));}
   for(int j=0;j<7;j++)for(int i=-j;i<=j;i++){int a=X,b=Y;if(k==0){a+=i;b+=j-4;}else if(k==2){a+=i;b+=4-j;}else if(k==1){a+=4-j;b+=i;}else{a+=j-4;b+=i;}put(a,b,on?0x2a1018:0x140d18);}}
  TCO("Melodie",2,1,0xf6d080);for(int k=0;k<5;k++){int X=86+k*17;rect(X,185,11,11,0x0a1020);rect(X+1,186,9,9,(k<sn-1||wint>0)?0xf6d080:k==sn-1?0x5f8aa6:0x1a2a4a);}
  confetti();if(wint>.5f&&wint<4)banner("Gelukt!","vijf tonen onthouden");rect(0,204,W,18,0x140d10);TC(wint>0?"Morgen een andere puzzel.":sst==0?"Kijk en luister...":sst==2?"Bijna! Ik speel hem nog eens.":"Nu jij, met de pijltjes.",203,1,sst==2?0xe08a96:0xfff0dc);hint(wint>0?"A opnieuw   B terug":"B terug");return;}
 /* bounce the lighthouse beam over mirrors to every boat */
 if(lwin>0){lwin+=dt;if(lwin>1.9f){if(llv<2){lload(llv+1);play(S_PAGE);}else if(wint<=0){win(3);lwin=99;}}}
 {const int X0=8,Y0=19,CW=32,CH=30;float q=floorf(ot*12)/12;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float w=sinf(y*.42f+x*.05f+q*1.3f)+1.6f*(ns(x*.06f-q*.35f,y*.16f+q*.2f)-.5f);put(x,y,rp(NAV,8,1.5f+.5f*w+(w>1.35f?1.2f:0),x,y));}
 for(int y=0;y<=6;y++)for(int x=0;x<=7;x++)rect(X0+x*CW-(x==7),Y0+y*CH-(y==6),1,1,0x3a5c82);
 #define CX(a) (X0+(a)*CW+16)
 #define CY(a) (Y0+(a)*CH+15)
 /* the beam: wide glow first, then the bright line */
 for(int g=0;g<2;g++)for(int i=0;i+1<bpn;i++){int x0=CX(bpx[i]),y0=CY(bpy[i]),x1=CX(bpx[i+1]),y1=CY(bpy[i+1]);int n=abs(x1-x0)>abs(y1-y0)?abs(x1-x0):abs(y1-y0);char last=i+2==bpn&&bpx[i+1]>=0&&bpy[i+1]>=0&&bpx[i+1]<7&&bpy[i+1]<6?lg[bpy[i+1]][bpx[i+1]]:0;if(last=='#'||last=='L')n-=11;for(int k=0;k<=n;k++){float t=k/(float)(abs(x1-x0)>abs(y1-y0)?abs(x1-x0):abs(y1-y0));int x=x0+(x1-x0)*t,y=y0+(y1-y0)*t;if(y>201||y<16)continue;if(!g){int hz_=abs(x1-x0)>abs(y1-y0);for(int s=-7;s<=7;s++){int a=hz_?x:x+s,b=hz_?y+s:y;if(a<0||a>=W||b<16||b>201)continue;if((B4[b&3][a&3]+.5f)/16<.62f*expf(-abs(s)/3.2f)){u8*p=fb[b][a];p[0]=cl(p[0]+70,0,255);p[1]=cl(p[1]+58,0,255);p[2]=cl(p[2]+20,0,255);}}}else{rect(x-1,y-1,3,3,0xf6c050);rect(x,y,1,1,0xfff8d8);if((k+(int)(ot*40)+i*32)%26<3)rect(x-1,y-1,3,3,0xfff8d8);}}}
 for(int y=0;y<6;y++)for(int x=0;x<7;x++){int a=CX(x),b=CY(y);char v=lg[y][x];float bob=roundf(1.2f*sinf(q*1.5f+x*2+y));
  if(v=='#'||v=='L'){for(int j=-9;j<=11;j++)for(int i=-14;i<=14;i++){float d=i*i/190.f+j*j/(j<0?70.f:100.f)+.5f*(ns((a+i)*.2f,(b+j)*.2f)-.5f);if(d<1)put(a+i,b+j,rp(ASH,9,3.6f-i*.07f-j*.16f+(ns((a+i)*.4f,(b+j)*.4f)-.5f)*2,a+i,b+j));else if(d<1.25f&&((i+j+(int)(q*3))&3))put(a+i,b+j,0x82a09a);}
   if(v=='L'){for(int j=0;j<9;j++){float w=3+j*.25f;for(int i=-w;i<=w;i++)put(a+i,b+4+j,RED[(int)cl(4.4f-i*.8f-((j%4)==0?1:0),0,7)]);}rect(a-5,b+3,11,2,0xd8d8d0);rect(a-3,b-3,7,6,0xfff2c0);rect(a-4,b-4,9,1,0x7a262b);rect(a-3,b-6,7,2,0x9c342d);rect(a-1,b-8,3,2,0x9c342d);}}
  if(v=='B'){int on=lhit[y][x];b+=bob;for(int j=0;j<8;j++)for(int i=-12+j*.8f;i<=12-j*.9f;i++)put(a+i,b+2+j,j<2?(on?0xf4ead0:0x5a6478):j<5?(on?0xd6493a:0x3a3044):(on?0x7a262b:0x241c2c));rect(a-6,b-5,10,7,on?0xf4ead0:0x4a5468);rect(a-4,b-3,2,3,on?0xfccb62:0x1a2030);rect(a,b-3,2,3,on?0xfccb62:0x1a2030);rect(a+6,b-9,1,11,on?0xb08a60:0x3a4254);if(on){rect(a+7,b-9+((int)(q*6)&1),4,3,0x7fe0c0);if(llit>=lboats)for(int k=0;k<8;k++){float A=k*.785f+ot;rect(a+16*cosf(A),b-1+13*sinf(A),2,1,0xfff2c0);}}else if(((int)(ot*2)+x)&1)T("?",a-3,b-23,1,0xe08a96);}
  if(ISM(v)){float to=v=='/'?0:1;man[y][x]+=(to-man[y][x])*fminf(1,dt*14);b+=0;int cur=lmx==x&&lmy==y&&lwin<=0;for(int j=0;j<5;j++)for(int i=-7+j;i<=7-j;i++)put(a+i,b+8+j,j<2?0xd6a24a:0x7a4a20);float A=-.785f+1.571f*man[y][x];float ca=cosf(A),sa=sinf(A);for(float s=-12;s<=12;s+=.5f)for(int w=-2;w<=2;w++){int X=roundf(a+ca*s-sa*w*.8f),Y=roundf(b+sa*s+ca*w*.8f);put(X,Y,w==-2||w==2?0x5a4630:fabsf(s)>11?0xd6a24a:fabsf(s+((int)(ot*9)%60-30))<2?0xffffff:0xa6d4ec);}
   if(cur){int p=(int)(ot*3)&1;for(int i=0;i<6;i++){u32 z=0xfff2c0;put(a-15-p+i,b-14-p,z);put(a-15-p,b-14-p+i,z);put(a+15+p-i,b-14-p,z);put(a+15+p,b-14-p+i,z);put(a-15-p+i,b+14+p,z);put(a-15-p,b+14+p-i,z);put(a+15+p-i,b+14+p,z);put(a+15+p,b+14+p-i,z);}}}}
 rect(0,0,W,16,0x140d10);char s[32];T("Lichtstraal",5,-1,1,0xf6d080);sprintf(s,"boten %d/%d",llit,lboats);T(s,108,-1,1,llit>=lboats?0x7fe0c0:0xfff0dc);sprintf(s,"%d van 3",llv+1);T(s,W-5-tlen(s,1),-1,1,0x9fc4d8);
 confetti();if(wint>.5f&&wint<4)banner("Gelukt!","alle boten zien je licht");else if(lwin>.5f&&lwin<90&&llv<2)banner("Goed zo!","nu een moeilijkere");rect(0,204,W,18,0x140d10);TC(wint>0?"Morgen een andere puzzel.":"Stuur het licht naar elke boot.",203,1,0xfff0dc);hint(wint>0?"A opnieuw   B terug":"pijltjes: spiegel   A draai   B terug");}
}
/* the picture of the morning song carries its own title: not when it is the song of the afternoon, evening or night */
static void stitle_(const char*s,int k,int x,int y,u32 c,float p){if(!lsong)title(s,k,x,y,c,p);}
#define title stitle_
#include "day/song.h"
#undef title
#include "day/play.h"
#include "day/walk.h"
static void a_hoor(float dt);
static void a_gel(void){walk_draw();TCO(DAY_PLACE,4,1,0xfff2c0);plate(6,126);rect(0,202,W,20,0x0a1020);TC(DAY_PLACELINE,202,1,0x9fc4d8);hint("koptelefoon op   B terug");}
static void a_kast(float dt){cabt+=cabopen?dt:0;shk=fmaxf(0,shk-dt);float op=cabopen?ss(.25f,1.5f,cabt):0;float q=floorf(ot*12)/12;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int r_=y%17;float v=1.7f+(r_<2?-1.1f:r_<4?.9f:0)+(ns(x*.03f+y/17*9,y*.4f)-.5f)*1.5f+1.4f*expf(-((x-120)*(x-120)+(y-96)*(y-96))/9000.f);put(x,y,rp(BRK,7,v,x,y));}
 int sx=shk>0?roundf(3*sinf(shk*50)*shk*2):0,X=28+sx,Y=24,Wd=184,Hh=160;
 rect(X-7,Y-5,Wd+14,Hh+12,0x120d0c);for(int j=0;j<Hh+6;j++)for(int i=0;i<Wd+8;i++){if(i>7&&i<Wd&&j>5&&j<Hh)continue;put(X-4+i,Y-3+j,rp(GRS,9,(i<3||j<3)?5.4f:(i>Wd+3||j>Hh+2)?1.6f:3.4f+(ns(i*.2f,j*.2f)-.5f),i,j));}
 /* inside: velvet, glow, treasure */
 for(int j=0;j<Hh-6;j++)for(int i=0;i<Wd-8;i++){float dx=i-88,dy=j-78,d=sqrtf(dx*dx+dy*dy);float a=atan2f(dy,dx);float ray=(.5f+.5f*sinf(a*9+q*.6f))*expf(-d/70)*2.2f;float v=.6f+op*(4.2f*expf(-d/46)+ray)+((i%22)<2?-.5f:0);static const u32 VL[8]={0x160a12,0x2c1220,0x4a1c30,0x6d2f48,0xa04c50,0xd68a4a,0xf6c868,0xfff2c0};put(X+4+i,Y+3+j,rp(VL,8,v,i,j));}
 rect(X+4,Y+118,Wd-8,5,0x8a5236);rect(X+4,Y+118,Wd-8,1,0xd6a24a);rect(X+4,Y+123,Wd-8,2,0x2a1410);
 for(int i=-20;i<=20;i++)for(int j=0;j<7;j++)if(i*i/400.f+(j-3)*(j-3)/12.f<1)put(X+92+i,Y+113+j,j<3?0x8a3c4c:0x5a2438);treasure_big(X+92,Y+113);
 if(op>.3f)for(int k=0;k<14;k++){float a=fmodf(q*.22f+hf(k,3),1);int x=X+30+hf(k,1)*124+4*sinf(a*6+k),y=Y+112-a*96;rect(x,y,a<.5f?2:1,a<.5f?2:1,k&1?0xfff2c0:0xf6c868);}
 /* seven places for the seven treasures */
 for(int k=0;k<7;k++){int x=X+16+k*23;rect(x,Y+131,16,16,0x120810);rect(x+1,Y+132,14,14,found>>k&1?0xf6d080:0x2c1220);if(found>>k&1){rect(x+2,Y+133,12,12,0x6d2f48);T("*",x+5,Y+130,1,0xfff2c0);}else T("?",x+5,Y+128,1,0x6d3a52);}
 /* the door swings to the left */
 if(op<1){float sq=cosf(op*1.5f);int dw=(Wd-8)*sq;for(int i=0;i<dw;i++){float u=i/sq;for(int j=0;j<Hh-6;j++){float v=3.7f+op*1.4f-.006f*u-.004f*j+(ns(u*.08f,j*.08f)-.5f)*1.3f+(u<3||j<3?1.5f:0)-(u>Wd-13||j>Hh-11?1.4f:0);u32 c=rp(GRS,9,v,i,j);
   if((j>14&&j<24)||(j>Hh-32&&j<Hh-22)){int jj=j<30?j-14:j-(Hh-32);c=jj<3?0xf6d080:jj>8?0x7a4a20:0xc08a3c;float m=fmodf(u,29)-14;if(m*m+(jj-5)*(jj-5)<7)c=m<0?0xfff0b4:0xe0a848;}
   for(int k=0;k<3;k++){int bx_=22+k*46;if(u>=bx_&&u<bx_+40&&j>=36&&j<96){int on=(sel==k&&!cabopen);c=(u<bx_+3||u>=bx_+37||j<39||j>=93)?(on?0xffe8a8:0x8a6030):0;if(!c){float z=(j-66)/27.f;float s=1-z*z*.75f;c=rp(SEP,12,10.6f*s+.4f,i,j);if(op>=.02f){int g=dig[k],gi=(int)floorf((u-bx_-19+fw['0'+g-32]*1.5f)/3),gj=(j-36)/3;if(gi>=0&&gi<16&&gj>=0&&gj<20&&fg['0'+g-32][gj][gi])c=0x3a1c14;}}}}
   {float d=sqrtf((u-88)*(u-88)+(j-111)*(j-111));if(d<9)c=d>7?0x7a4a20:(u<88)?0xf6d080:0xd6a24a;if(fabsf(u-88)<1.6f&&j>106&&j<117)c=0x1c100c;}
   put(X+4+i,Y+3+j,c);}}
  if(op<.02f)for(int k=0;k<3;k++){roll[k]*=fmaxf(0,1-dt*14);int cx_=X+4+22+k*46+20;for(int n=-1;n<=1;n++){int g=(dig[k]+n+10)%10;float yo=n*27+roll[k]*27;char s[2]={'0'+g,0};int kz=fabsf(yo)<14?3:2;int y0=Y+3+66-kz*10+yo;for(int j=0;j<20*kz;j++)for(int i=0;i<16*kz;i++)if(fg['0'+g-32][j/kz][i/kz]){int yy=y0+j;if(yy>Y+3+40&&yy<Y+3+92)put(cx_-fw['0'+g-32]*kz/2+i+1,yy,kz==3?0x3a1c14:0xa98459);}(void)s;}
   if(sel==k){int b=(int)(ot*3)%2;for(int j=0;j<5;j++){rect(cx_-j,Y+30+j-b,2*j+1,1,0xfff2c0);rect(cx_-j,Y+111-j+b-3,2*j+1,1,0xfff2c0);}}}
 }
 if(cabopen){cappanel(cabt<99?mt:mt);if(cabt<99&&mt<.1f&&cabt>1){}{char z[20];sprintf(z,"schat %d van 7",TRN+1);TCO(z,1,1,0xf6d080);}if(mt>TR_[S_KS].len||cabt>99){rect(0,203,W,37,0x140d10);TC(hung?"Hij hangt op het prikbord.":"Waar hang je hem op?",202,1,0xfff0dc);TC(hung?"A prikbord     B terug":"A kies plek   B hang op, sluit",220,1,0xd6a24a);}}
 else{TCO("Geheim kastje",1,1,0xf6d080);rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(tried?"Nog niet! Kijk eens in de krant.":"De code staat bijna overal.",202,1,tried?0xe08a96:0xfff0dc);TC("pijltjes draaien  A open  B terug",220,1,0xd6a24a);}}
#include "art/treasure.h"

#define STR_ for(int k=0;k<TRSN;k++){int a=SG[k][0],b=SG[k][1];if(!(found>>a&1)||!(found>>b&1))continue;float x0=BP_[a][0]+24,y0=BP_[a][1]+2-(a==hold?5:0),x1=BP_[b][0]+24,y1=BP_[b][1]+2-(b==hold?5:0);for(int i=0;i<=90;i++){float t=i/90.f;int X=x0+(x1-x0)*t,Y=y0+(y1-y0)*t+9*t*(1-t)*2;put(X,Y,0xe04848);put(X,Y+1,0x8a2030);}}
static void a_bord(float dt){if(hold>=0){float v=88*dt;BP_[hold][0]=cl(BP_[hold][0]+v*(held[K_R]-held[K_L]),8,182);BP_[hold][1]=cl(BP_[hold][1]+v*(held[K_D]-held[K_U]),10,133);sel=hold;}
 
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int f_=x<5||x>234||y<5||y>178;float g=.80f+.30f*hf(x,y)+.22f*(fbm(x*.05f,y*.05f)-.5f)-(y<11?.18f:0)-(x<9?.12f:0);put(x,y,f_?dk(0x7a4a30,(x<2||y<2)?1.4f:(x>237||y>181)?.6f:.9f+.2f*ns(x*.05f,y*.05f)):dk(0xb8844f,g));if((h2(x,y)&127)==0&&!f_)put(x,y,0x8a5a34);}
 
 for(int n=0;n<15;n++){int k=n<14?n%7:hold;if(k<0||(n<14&&(k==hold||(found>>k&1)!=(n>6))))continue;if(n==14)STR_;int up=n==14?5:0;int x=BP_[k][0],y=BP_[k][1]-up,on=found>>k&1,pick=sel==k;for(int j=0;j<42;j++)for(int i=0;i<48;i++){int X=x+i+2+up,Y=y+j+2+up*2;if(on&&X<235&&Y<179){u8*p=fb[Y][X];p[0]*=.72f;p[1]*=.70f;p[2]*=.70f;}}
  if(on){rect(x,y,48,42,0xf6eeda);rect(x,y+41,48,1,0xc8b898);rect(x+47,y,1,42,0xd8c8a8);bitem(k,x+5,y+5);rect(x+12,y+35,24,1,0xa89080);}
  else{for(int i=0;i<48;i++)if((i/4)&1){put(x+i,y,0x7a5030);put(x+i,y+41,0x7a5030);}for(int j=0;j<42;j++)if((j/4)&1){put(x,y+j,0x7a5030);put(x+47,y+j,0x7a5030);}T("?",x+20,y+8,1,0x7a5030);}
  if(pick){int b=(int)(ot*3)&1;for(int i=0;i<10;i++){u32 g=0xfff2c0;put(x-3-b+i,y-3-b,g);put(x-3-b,y-3-b+i,g);put(x+50+b-i,y-3-b,g);put(x+50+b,y-3-b+i,g);put(x-3-b+i,y+44+b,g);put(x-3-b,y+44+b-i,g);put(x+50+b-i,y+44+b,g);put(x+50+b,y+44+b-i,g);}}}
 if(hold<0)STR_;
 for(int k=0;k<7;k++)if(k!=hold&&(found>>k&1))disc(BP_[k][0]+24,BP_[k][1]+2,3,3,(const u32[]){0x8a1c24,0xd63a3a,0xff8a80},3,1.2f,1);
 /* your day as dots: yellow = on the FunKey, pink = on the phone; bigger = longer */
 rect(18,170,204,10,0xf6eeda);rect(18,179,204,1,0xc8b898);for(int h=0;h<=24;h+=6)rect(20+h*200/24-(h==24),171,1,8,h%12?0xd8c8a8:0xb09878);{int any=0;for(int i=0;i<nuse;i++)if(use_[i].d==clockday&&use_[i].a<15){any=1;int X=20+use_[i].m*200/1440,z=use_[i].s>240?3:use_[i].s>60?2:1,Y=use_[i].v?176:173;for(int j=-z;j<=z;j++)for(int k=-z;k<=z;k++)if(j*j+k*k<=z*z)put(X+k,Y+j-(z>2),use_[i].v?0xd85a78:0xd69a20);}if(!any)rect(20+(int)(nowm*200/1440),172,1,6,0xc8505a);}
 rect(0,182,W,58,0x140d10);rect(0,182,W,1,0x4a2a1c);
 if(found>>sel&1){TC(BN[sel],183,1,0xfff0dc);TC(BD[sel],201,1,0xb89a88);}else{TC(found?"nog niet gevonden":"nog leeg",183,1,0xfff0dc);TC(found?"elke dag komt er een bij":"open eerst het geheime kastje",201,1,0xb89a88);}
 if(hold>=0){rect(0,201,W,18,0x140d10);TC("pijltjes: zoek een plek",201,1,0xb89a88);}
 TC(hold>=0?"A hang op  B hang op en sluit":found>>sel&1?"A pak op   B terug":"B terug",220,1,0xd6a24a);}

/* old Harmen, drawn like Glovia in a 72 box, waist at 50 */
static void notes(int x,int y,float t);
static void harmen(float talk,int blink,float sip,float lean){memset(sm,0,sizeof sm);float cx=36+lean,hy=52+(sinf(ot*1.6f)>0);u32 N_=0x34507a,Y_=0xeab038,B_=0xf0ece2,S_=0xe0a585;
 for(int j=0;j<22;j++){float w=j<5?7+j*1.7f:14.8f+(j-5)*.12f;for(int x=-w;x<=w;x++){float a=x/w;int kn=((int)(x+40)%3)==0;sp1(cx+x,hy-19+j,dk(N_,1.08f-.26f*a-(kn?.12f:0)-(j%4==3?.06f:0)));}}
 for(int x=-6;x<=6;x++)for(int j=0;j<3;j++)sp1(cx+x,hy-21+j,dk(0x4a6a98,1.05f-.03f*x));
 float hx=cx+(talk>.3f?.6f:0),hY=hy-29+(talk>.3f?-1:0);
 sdisc(hx,hY,9.2f,9.0f,S_,.7f);for(int e=-1;e<=1;e+=2)sdisc(hx+e*9,hY+1,1.8f,2.6f,dk(S_,.92f),.9f);
 /* beard with a mouth in it */
 for(int j=0;j<14;j++){float w=j<5?9.4f:9.4f-(j-5)*.85f;for(int x=-w;x<=w;x++){if(j<2&&fabsf(x)<5)continue;sp1(hx+x,hY+3+j,dk(B_,1.0f-.022f*x-.018f*j-(((x*3+j*5+60)%7)==0?.14f:0)));}}
 for(int x=-5;x<=5;x++)for(int j=0;j<2;j++)sp1(hx+x,hY+4+j,dk(B_,x==0?.8f:1.04f));
 int mo=talk>.3f?2+((int)(ot*11)&1):1;for(int j=0;j<mo;j++)for(int x=-2;x<=2;x++)sp1(hx+x,hY+7+j,mo>1?0x6a2028:0xa09488);
 sdisc(hx,hY+2,2.2f,2.4f,0xd8806c,.6f);
 for(int e=-1;e<=1;e+=2){int x=hx+e*4;if(blink){sp1(x-1,hY-1,0x7a4a3a);sp1(x,hY-1,0x7a4a3a);sp1(x+1,hY-1,0x7a4a3a);}else{sp1(x,hY-2,0x2a3a50);sp1(x,hY-1,0x2a3a50);sp1(x-1,hY-1,0xffffff);}for(int q=-2;q<=2;q++)sp1(x+q,hY-4+(q*e<0?1:0)-(talk>.3f&&((int)(ot*2)&1)),B_);}
 /* sou'wester */
 for(int j=0;j<9;j++){float w=9.6f*sqrtf(1-powf((8-j)/9.4f,2));for(int x=-w;x<=w;x++)sp1(hx+x,hY-13+j,dk(Y_,1.12f-.022f*x-.03f*(8-j)-((x+30)%6==0?.1f:0)));}
 for(int x=-14;x<=14;x++)for(int j=0;j<(abs(x)>9?3:2);j++)sp1(hx+x,hY-6+j+(abs(x)>6)+(abs(x)>9)+(abs(x)>11)+(abs(x)>12),dk(Y_,j?.78f:1.08f));
 /* the mug goes up when he is quiet */
 float mx=cx-13+sip*8,my=hy-6-sip*15;slimb(cx-12,hy-13,cx-15+sip*2,hy-7-sip*3,4,dk(N_,.92f));slimb(cx-15+sip*2,hy-7-sip*3,mx+2,my+3,4,dk(N_,1.05f));
 for(int j=0;j<8;j++)for(int x=0;x<7;x++)sp1(mx-3+x,my-4+j,dk(0xe8e4d8,j==2||j==3?.72f:1.1f-.06f*x));sp1(mx+4,my-2,0xc8c4b8);sp1(mx+5,my-1,0xc8c4b8);sp1(mx+5,my,0xc8c4b8);sp1(mx+4,my+1,0xc8c4b8);sdisc(mx+1,my+3,2,2,S_,.8f);}
/* Admiraal, the gull with one crooked leg */
static void admiraal(int x,int y,float t,int fly){int up=fly?(int)(4*fabsf(sinf(t*5))):0;y-=up;for(int k=0;k<2;k++)for(int j=0;j<5;j++)put(x-2+k*4+(k&&j>1?j-1:0),y-5+j+up*(j>3),0xe0a040);for(int i=-8;i<=6;i++)for(int j=-6;j<=1;j++){float a=i/8.f,b=(j+2.5f)/4.2f;if(a*a+b*b<1)put(x+i,y-8+j,j>-1?0xd8dce0:0xffffff);}
 if(fly&&((int)(t*9)&1)){for(int i=0;i<9;i++)rect(x-4-i/2,y-13-i,5,1,i>6?0x3a4450:0xb8c0c8);}else for(int i=-9;i<=2;i++)rect(x+i,y-11+(i<-4?1:0),1,3,i<-6?0x3a4450:0xb0b8c0);
 int hb=((int)(t*1.3f))%4==0;for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++)if(i*i+j*j<11)put(x+7+i+hb,y-15+j,0xffffff);put(x+8+hb,y-16,0x202020);rect(x+11+hb,y-15,4,2,0xf0a030);put(x+14+hb,y-13,0xe06030);}
/* ---- how she gets to the show: five arrivals ---- */
static void istart2(void);static void fr_(int x,int y,int w,int h,u32 c);
static void ivpos(int*x,int*y){const Intro*I_=&IVD;float w=mt-I_->c;*x=*y=0;if(w<.12f){*x=-400;return;}w-=.12f;
 if(iv==2){if(w<.42f)*y=-170+170*(w/.42f)*(w/.42f);else if(w<.75f)*y=-(int)(22*sinf((w-.42f)/.33f*3.14f));}
 else{float d=.42f;if(w<d)*x=-140+162*(w/d);else if(w<.85f)*x=22*(1-(w-d)/.43f);}
 if(mt<I_->h-.2f&&w>.8f)*y+=((int)(mt*7)&1)?2:0;}
static void fish(int x,int y,float a,u32 c){float ca=cosf(a),sa=sinf(a);for(int j=-4;j<=4;j++)for(int i=-9;i<=9;i++){float X=i*ca+j*sa,Y=-i*sa+j*ca;int in=(X*X/42+Y*Y/8<1)||(X<-5&&X>-9.5f&&fabsf(Y)<(-X-4)*.8f);if(in)put(x+i,y+j,Y>1?dk(c,1.35f):Y<-1.4f?dk(c,.75f):c);}put(x+4*ca+1*sa,y+4*sa-1*ca,0x101820);}
static void umbrella(int x,int y,int inv,int k){for(int i=-15;i<=15;i++){float a=i/15.f;int h=9*sqrtf(1-a*a);for(int j=0;j<=h;j++){u32 c=((i+45)/6)&1?0xd0484c:0xf4ead0;rect(x+i*k,inv?y-10*k+j*k-(9-0)*k+18*k-h*k*0-(j?0:0):y-j*k,k,k,dk(c,1.05f-.02f*i));}}rect(x-k/2,y,k>1?k:1,20*k,0x4a3028);rect(x,y+20*k,3*k,k,0x4a3028);}
/* what she still carries when she falls into the studio, twice her size; x = middle, y = top of her box */
/* a new way in, made for one day: see day/arrival.h */
typedef struct{float X,Y,fall,hit,sway;int show,flip,run,arm,sit,lift,blink;}Way;
static void xr(float x,float y,float w,float h,u32 c);static float ex_,ey_;static int ez;static void wheel(float x,float y,float a,float r_);static void fr_(int x,int y,int w,int h,u32 c);
static void umbrella(int x,int y,int inv,int k);
#define DRX 204
#define EG 262
#include "day/arrival.h"
static void ivprops(int x,int y){const Intro*I_=&IVD;float w=mt-I_->c;int hy=y+38;if(iv==5)way_land(x,y,w);
 if(iv==0){int X=x+30,Y=y+92-(mt>I_->h&&mt<I_->l?34:0);rect(X-3,Y+4,7,14,0xc8963c);rect(X-3,Y+4,7,2,0xffe8a8);rect(X-1,Y,18,5,0xe0b050);rect(X-1,Y,18,1,0xfff2c0);rect(X-4,Y+8,9,7,0xf2bd98);for(int k=0;k<5;k++)rect(x-18+hf(k,3)*36,hy-2+hf(k,4)*20,4,2,0xb07a48);}
 if(iv==1){int X=x+2,Y=y+104;for(int i=-26;i<=26;i++)rect(X+i,Y+abs(i)/9-(abs(i)>18?2:0),2,3,0xa8b0b8);for(int e=-1;e<=1;e+=2){rect(X+e*27-4,Y+1,9,5,0x2a2028);rect(X+e*20-3,Y,6,7,0xf2bd98);}disc(X+10,Y-3,4,4,(const u32[]){0x8a8a94,0xd8d8e0,0xffffff},3,1,1);fr_(x-16,hy-3,9,3,0x6f8f50);fr_(x-12,hy-6,3,4,0x5a7a40);fr_(x+9,hy+1,7,3,0x8aa050);}
 if(iv==2){for(int k=0;k<8;k++){float a=fmodf(w*.35f+hf(k,1),1);rect(x-50+hf(k,2)*110+8*sinf(a*9+k),20+a*130,5,2,0xffffff);rect(x-49+hf(k,2)*110+8*sinf(a*9+k),22+a*130,3,1,0xb8c0c8);}if(mt<I_->g+.3f){admiraal(x-4,hy+1,ot,mt<I_->h);}else rect(x+4,hy-3,10,3,0xffffff);}
 if(iv==3){umbrella(x+26,y+40-(mt<I_->h?(int)(4*sinf(mt*20)):0),0,2);if(mt>I_->h-.4f)for(int i=-3;i<=3;i++)for(int j=0;j<7;j++)put(x+26+i*8+j/2,y+36-j*3,0x4a3028);for(int k=0;k<6;k++){float a=fmodf(w*1.3f+k*.17f,1);rect(x-22+k*8,hy+22+a*60,2,4,0x9fc4d8);}}
 if(iv==4){fish(x+2,hy-2,.25f+.12f*sinf(ot*9),0x6a8a9a);fish(x-26,y+92+(int)(3*sinf(ot*7)),1.3f,0x8a9aa0);for(int k=0;k<4;k++){float z=w*1.1f-k*.18f;if(z>0&&z<1.4f)fish(20+k*62,-10+z*150,z*5+k,k&1?0x7a94a4:0x9a8a80);}}}
/* the screen that rolls down for the news; pictures 104 by 74 at 68,18 */
static void nb(int x,int y,u32 c){if(x>=0&&x<104&&y>=0&&y<74)put(68+x,18+y,c);}
static void nr(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)nb(x+i,y+j,c);}
static void whale(float x,float y,int k,float t,u32 c){for(int i=-20*k/2;i<=18*k/2;i++){float a=i/(19.f*k/2),h=5.2f*k/2*sqrtf(fmaxf(0,1-a*a))*(i<0?1-.55f*-a:1);for(int j=-h;j<=h*.8f;j++)nb(x+i,y+j,j>h*.25f?dk(c,1.5f):dk(c,1.1f-.02f*i));}int f=(int)(2.5f*sinf(t*3));for(int q=0;q<5*k/2;q++){nr(x-20*k/2-q,y-q*.7f+f*q/4,3,2,c);nr(x-20*k/2-q,y+q*.5f+f*q/4,3,2,dk(c,.8f));}nb(x+11*k/2,y-1,0xffffff);nr(x+2,y+3*k/2,4*k/2,2*k/2,dk(c,.8f));}

#include "day/news.h"
static void newsboard(float t){int p=rpart(t);if(p>5)p=5;float in=cl((t-RP[2])/.6f,0,1)*(1-cl((t-RP[6])/.4f,0,1)),u=t-RP[p];int H_=in*92;float q=floorf(ot*12)/12;
 news_draw(p,u,q);
 {int src=u>4.6f;const char*a=src?DAY_SRC[p-2]:DAY_TAG[p-2];int w=tlen(a,1)+10;for(int j=0;j<17;j++)for(int i=0;i<w;i++)nb(i,j,src?0x241c22:p==5?0x5a3a24:0xc8322a);T(a,73,17,1,src?0xd8c8a8:0xfff6e6);}
 /* frame, and what has not rolled down yet stays window */
 for(int e=0;e<92;e++){put(66,16+e*78/92,0xd8d0c0);put(67,16+e*78/92,0x2a2430);put(172,16+e*78/92,0x2a2430);put(173,16+e*78/92,0xd8d0c0);}rect(62,12,116,5,0x9a8a7c);rect(62,12,116,1,0xe0d4c4);rect(64,92,112,4,0x9a8a7c);rect(118,96,3,6,0xe0d4c4);
 if(H_<92&&in<1){for(int y=17+H_*80/92;y<100;y++)for(int x=62;x<178;x++)if((y+(int)(ot*9))&1)put(x,y,dk(0x3a2a24,1.0f+.2f*(y&3)));}}
static void flowt(const char*s,float f,u32 col);
/* a clip on the radio: the picture, the words under it, and the buttons for a moment */
static void a_clip(void){rect(0,0,W,H,0x0c0a10);if(!clippic(ri,pgt,21))TC(rname(),90,1,0xfff2c0);float bar=rpau?1:cl((1.9f-dkey)/.4f,0,1);const char*l=clipline(ri,pgt);
 if(bar>.3f){TC(rname(),1,1,0xfff0dc);if(rpau){rect(W-19,6,3,9,0xfff0dc);rect(W-14,6,3,9,0xfff0dc);}TC(app==4?rpau?"A verder   < lied >   Y volume   B lijst":"A pauze   < lied >   Y volume   B lijst":rpau?"A verder   < lied >   B terug":"A pauze   < lied >   B speelt door",203,1,0xd6a24a);}
 else if(l)flowt(l,0,0xffe8bc);
 float f=rlen()>1?cl(pgt/rlen(),0,1):0;rect(0,236,W,4,0x263148);rect(0,236,f*W,4,0xd98d3c);}
static void a_show(void){if(iv<0&&rk==R_CLIP){a_clip();return;}const Intro*I_=iv>=0?&IVD:0;const int lv=I_||rk==R_SHOW||rk==R_PART,tl_=!lv&&rk==R_TALK?BAN[ri][rl]:-1;int p=iv>=0?0:rpart(mt);float so=cl((mt-RSONG)/3,0,1)*(1-cl((mt-RP[RPN-1]+1)/2,0,1)),day=ss(RSONG,RSONG+50,mt);if(!lv){so=rk==R_REC?cl(rtl/2,0,1)*cl((rlen()-pgt)/1.5f,0,1):0;day=1;}int mi=(int)(mt*12),mb=(!rpau&&mi>=0&&mi<(I_?(int)strlen(I_->mo):(int)sizeof RMO-1))?(I_?I_->mo:RMO)[mi]-'0':0;if(tl_>=0){mb=pgt>RBA[tl_]&&pgt<RBA[tl_]+RBL[tl_]&&!rpau&&sinf(ot*19)>-.3f?(tl_<RBH?1:2):0;}if(lpm>=0)mb=lpm;int gt=mb&1,ht=mb>>1;
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){int r_=y%19;float v=2.6f+(r_<2?-1.2f:r_<4?.8f:0)+(ns(x*.03f+y/19*9,y*.4f)-.5f)*1.4f+2.0f*expf(-((x-120)*(x-120)*.6f+(y-60)*(y-60))/7000.f)-1.1f*so;put(x,y,rp(BRK,7,v,x,y));}
 /* window: grey sea outside, and during the song the sun comes up */
 rect(62,20,116,84,0x3a2018);rect(64,22,112,80,0x8a5a38);rect(64,22,112,1,0xc08a5a);static const u32 GY[8]={0x3a4656,0x4a586a,0x5e6d7e,0x76858f,0x8f9ca2,0xa9b3b4,0xc2c8c4,0xd8d8cc};static const u32 DW[8]={0x3c3a5e,0x5a4a72,0x86587a,0xb86e74,0xe08e68,0xf4b468,0xfcd890,0xfff2c0};float q=floorf(ot*12)/12;
 for(int y=0;y<72;y++)for(int x=0;x<104;x++){int X=68+x,Y=26+y;float v;if(y<44){v=1.4f+y*.085f+3.0f*(fbm(x*.035f+q*.12f,y*.10f)-.4f);if(day>0){float dx=x-70,dy=y-(50-day*24);float d=sqrtf(dx*dx+dy*dy);v+=day*(4.6f*expf(-d/22));if(d<7)v=7.4f;}}else{float z=y-43;v=2.4f-z*.03f+1.3f*sinf(z*1.5f+q*2.2f+x*.05f)*(.4f+.03f*z);if(day>0)v+=day*3.2f*expf(-powf((x-70)/(5+z*.35f),2));}
  put(X,Y,(B4[y&3][x&3]+.5f)/16<day?rp(DW,8,v,x,y):rp(GY,8,v,x,y));}
 for(int y=0;y<26;y++){int w=2+y/13;rect(90-w+2,46+y-2,w*2,1,(y/6)&1?0xb03a34:0xe8dcc8);}rect(88,41,8,4,0x2a2a34);if(((int)(ot*1.2f))%3==0)rect(89,42,6,2,0xfff2c0);for(int i=0;i<44;i++)put(68+i,70+(int)(2*ns(i*.2f,2)),0x2c3a34);for(int i=0;i<40;i++)rect(68+i,71,1,1+(i<34),0x2c3a34);
 rect(119,26,3,72,0x7a4a30);rect(64,58,112,2,0x7a4a30);rect(58,100,124,6,0x9a6844);rect(58,100,124,1,0xd09a68);
 {int f=mt>RADM-.6f&&mt<RADM+3.6f;if(!I_||iv!=2)admiraal(110,101,ot,f);if(f&&!I_)TO("krauw!",94,62,1,0xfff0dc);}
 if(!I_&&mt>=RP[2]&&mt<RP[6]+.5f)newsboard(mt);
 /* on air lamp */
 {int on=I_?mt>I_->l+.5f:mt>.4f&&mt<RTOT-1.4f;rect(4,20,52,20,0x2a1414);rect(5,21,50,18,on?0xd6302a:0x5a1c1c);T("LIVE",30-tlen("LIVE",1)/2,20,1,on?0xfff0dc:0xa08078);if(on)for(int y=12;y<48;y++)for(int x=0;x<64;x++){float d=sqrtf((x-30)*(x-30)*.5f+(y-30)*(y-30));if(d>13&&d<26&&(B4[y&3][x&3]+.5f)/16<(26-d)/60){u8*z=fb[y][x];z[0]=cl(z[0]*1.5f+30,0,255);}}}
 /* a shelf with records */
 rect(186,40,48,3,0xa06a44);rect(186,43,48,1,0x3a2018);for(int k=0;k<10;k++){static const u32 RC[5]={0xc8505a,0x5f8088,0xf6d080,0x6d3a52,0x7fb070};rect(188+k*4,24+(h2(k,3)%4),3,16-(h2(k,3)%4),RC[k%5]);}
 /* the two of them */
 {float b=ot*2.35f;sit=arm=0;sway=so>0?1.6f*sinf(b)*so:gt?.5f*sinf(ot*5):0;if(so>0.5f)arm=((int)(b/12.566f))&1?1:0;float wv=I_?0:mt>2.8f&&mt<5.2f||mt>RTOT-5?1:0;int bl=fmodf(ot,3.7f)<.13f||(so>.5f&&fmodf(b,25)<9);glovia(0,0,-1,wv>0,bl,0,gt||(so>.6f&&sinf(ot*6)>.2f&&fmodf(b,25)<9));sway=0;arm=0;int gox=0,goy=0;if(I_)ivpos(&gox,&goy);int gy=47-(so>0&&sinf(b)>.6f?2:0)+goy;if(gox>-150)blit(-6+gox,gy,2,0,0,0);if(I_&&gox>-150)ivprops(66+gox,gy);
  /* headphones */if(!I_||mt>I_->g+.2f){int X=66+gox+(so>0?(int)(3.2f*sinf(b)*so):0),Y=gy+54;for(int k=0;k<50;k++){float a=3.1416f*k/49;rect(X+21*cosf(a)-1,Y-2-22*sinf(a),3,3,k>12&&k<24?0x8a93a6:0x3c4352);}for(int e=-1;e<=1;e+=2){rect(X+e*21-3,Y-3,7,13,0x2a2f3c);rect(X+e*21-2,Y-2,5,11,0xc8505a);}}
  float sp_=0;if(I_){float z=mt-I_->c;if(z<.25f)sp_=1;else if(z<.6f)sp_=1-(z-.25f)/.35f;}if(!ht&&p==1&&mt>RP[1]+6){float c=fmodf(mt,11);sp_=c<2.4f?sinf(c/2.4f*3.1416f):0;}if(mt>REYE-1.2f&&mt<REYE+1.6f)sp_=1;harmen(ht,fmodf(ot+1.3f,4.3f)<.14f||so>.7f,sp_,so*1.2f*sinf(b+.5f));blit(102,52-(I_&&mt>I_->c+.3f&&mt<I_->c+.7f?(int)(9*sinf((mt-I_->c-.3f)/.4f*3.14f)):0),2,0,0,0);if(I_){float z=mt-I_->c-.35f;if(z>0&&z<.9f)for(int k=0;k<9;k++)rect(150+(hf(k,1)-.5f)*60*z+k,120-60*z*(.6f+hf(k,2))+150*z*z,3,3,k&1?0x6a4028:0x8a5a38);}}
 /* desk, microphones, dial */
 for(int y=150;y<202;y++)for(int x=0;x<W;x++){float v=y<153?6.2f:3.5f-(y-153)*.03f+(ns(x*.04f,y*.7f)-.5f)*1.6f;put(x,y,rp(BRK,7,v,x,y));}rect(0,150,W,1,0xe0a878);
 for(int k=0;k<2;k++){int X=k?140:104,d=k?1:-1;for(int i=0;i<14;i++)rect(X+(k?-1:1)*(i/3),150-i,3,1,0x3c4352);for(int j=0;j<16;j++)for(int i=0;i<11;i++){float a=(i-5)/5.5f,b=j<5?(5-j)/5.f:j>11?(j-11)/5.f:0;if(a*a+b*b<1)put(X+(k?-9:0)+i,123+j,j>10?0x2a2f3c:((i+j)&1)?0x4a5264:0xa8b0c0);}rect(X+(k?-9:0),133,11,2,(k?ht:gt)?0xff5040:0x6a2a2a);(void)d;}
 rect(70,160,100,34,0x2a1a16);rect(72,162,96,30,0x1a1210);T("zender " CODE,120-tlen("zender " CODE,1)/2,160,1,0xf6d080);for(int k=0;k<22;k++){float lv=rpau?0:(so>.3f?.75f*hf(k,(int)(ot*8)):(mb?hf(k,(int)(ot*14)):.12f*hf(k,(int)(ot*6))));int h=1+lv*11;rect(76+k*4,190-h,3,h,h>9?0xd6493a:h>6?0xf6d080:0x7fb070);}
 rect(8,158,50,36,0x2a1a16);{int X=33,Y=176;for(int j=-16;j<=16;j++)for(int i=-16;i<=16;i++){float d=sqrtf(i*i+j*j);if(d>16)continue;put(X+i,Y+j,d<4?0xe08a96:d<1?0:((int)d%3==0)?0x2c2a34:0x16141c);}float a=so>.05f||mb==0?ot*3.4f:0;for(int k=6;k<15;k++)put(X+k*cosf(a),Y+k*sinf(a),0x5a5a68);}
 rect(182,158,50,36,0x2a1a16);for(int k=0;k<4;k++){rect(188+k*11,162,3,28,0x120c0a);int y=164+(int)(18*(.5f+.5f*sinf(k*2+floorf(ot*.4f))));rect(185+k*11,y,9,5,k&1?0xf6d080:0xe8e0d0);}
 if(so>.2f){notes(66,60,ot);notes(176,66,ot*.8f+4);}
 if(!lv&&rk==R_REC&&rtl<6&&!rpau){float p_=cl(rtl/.5f,0,1)*cl((6-rtl)/.5f,0,1);title(ri?"uit de platenkast":"het lied van vandaag",1,-1,30,0xf6d080,p_);title(rname(),1,-1,50,0xfff2c0,p_);}
 if(lv&&mt<3.2f&&!rpau&&!I_){TCO("RADIO OFFLINE",40,2,0xfff2c0);}
 /* words: Glovia white, Harmen yellow, the song blue */
 if(tl_>=0)flowt(RBT[tl_],(pgt-RBA[tl_])/RBL[tl_],tl_<RBH?0xfff0dc:0xf6c050);else if(!lv){int a=ri?LIBR[ri-1].a:0,b=ri?LIBR[ri-1].b:NLY,q_=-1;const Ly*Y=ri?LIBY:LY;for(int i=a;i<b;i++)if(pgt>=Y[i].a&&pgt<Y[i].b)q_=i;if(q_>=0)flowt(Y[q_].s,0,0xb8dcf0);else flowt(rname(),0,0x7f9ab0);}else cappanel(mt);if(lv)for(int i=0;i<nc;i++)if(mt>=cs[i]&&mt<ce[i]&&(I_?I_->who[i]=='1':i<(int)sizeof RWHO&&RWHO[i]))for(int y=203;y<W;y++)for(int x=0;x<W;x++){u8*z=fb[y][x];if(z[0]==0xff&&z[1]==0xf0)put(x,y,I_||RWHO[i]==1?0xf6c050:0xb8dcf0);}
 if(I_)return;
 float bar=rpau?1:cl((1.9f-dkey)/.4f,0,1);if(bar>.3f){char c[16];if(lv)sprintf(c,"%d/%d",p+1,RPN);else sprintf(c,app==4?"radio":"non-stop");int w=tlen(c,1);TO(c,W-6-w,-1,1,0xf6d080);if(rpau){rect(W-19-w,4,3,9,0xfff0dc);rect(W-14-w,4,3,9,0xfff0dc);}rect(0,202,W,34,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(lv?RNM[p]:rname(),202,1,0xfff0dc);if(nclip)TO(app==4?"":"Omhoog: clip",6,-1,1,0xf6d080);TC(lv?(rpau?"A verder   < deel >   B terug":"A pauze   < deel >   B speelt door"):app==4?(rpau?"A verder   < lied >   B lijst":"A pauze   < lied >   B lijst"):(rpau?"A verder   < lied >   B terug":"A pauze   < lied >   B speelt door"),218,1,0xd6a24a);}
 for(int x=0;x<W;x++)for(int y=236;y<240;y++)put(x,y,0x263148);if(!lv){for(int k=0;k<9;k++)rect((int)fmodf(k*30+(rpau?0:ot*14),270)-28,236,16,4,k&1?0xd98d3c:0xf6d080);return;}for(int k=0;k<RPN;k++){int a=RP[k]/RTOT*240,b=RP[k+1]/RTOT*240,f=cl(mt/RTOT*240,a,b);rect(a,236,f-a,4,0xd98d3c);rect(b-1,236,1,4,0x0c0a10);if(k==p)rect(a,236,b-a-1,1,0xf6d080);}}

/* the broadcasting house, 400 by 300, painted once */
#define EW 400
#define EH 300
#define EG 262
static u32 ext[EH][EW];static int extok=0;
static void ep(int x,int y,u32 c){if(x>=0&&y>=0&&x<EW&&y<EH)ext[y][x]=c;}
static void er(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)ep(x+i,y+j,c);}
static void et(const char*s_,int x,int y,int k,u32 c){for(;*s_;s_++){for(int j=0;j<20*k;j++)for(int i=0;i<16*k;i++)if(fg[(u8)*s_-32][j/k][i/k])ep(x+i,y+j,c);x+=fw[(u8)*s_-32]*k;}}
#define DRX 204
static void extbake(void){static const u32 GY[8]={0x3a4656,0x4a586a,0x5e6d7e,0x76858f,0x8f9ca2,0xa9b3b4,0xc2c8c4,0xd8d8cc};
 for(int y=0;y<EH;y++)for(int x=0;x<EW;x++){float v=1.6f+y*.019f+3.4f*(fbm(x*.018f,y*.05f)-.45f);ep(x,y,rp(GY,8,v,x,y));}
 for(int y=214;y<EG;y++)for(int x=0;x<EW;x++){int h=226+10*(ns(x*.022f,4)-.5f)*2;if(y<h){if(y>216)ep(x,y,rp(GY,8,1.6f+sinf(y*1.7f+x*.06f),x,y));}else ep(x,y,rp(SEP,12,3.6f+2.4f*ns(x*.08f,y*.2f)+(y-h<3?1.5f:0),x,y));}
 for(int k=0;k<60;k++){int x=hf(k,1)*EW,h=226+10*(ns(x*.022f,4)-.5f)*2;for(int q=0;q<4;q++)for(int j=0;j<7;j++)ep(x+q*2-3+(j*(q-1))/5,h-j,0x6a7a52);}
 /* small lighthouse far off */for(int y=0;y<44;y++){int w=3+y/14;er(46-w,180+y,w*2,1,(y/9)&1?0xb03a34:0xe0d8c8);}er(40,174,12,6,0x2a2a34);er(43,176,6,3,0xfff2c0);
 /* the house */
 for(int y=140;y<EG;y++)for(int x=118;x<306;x++){int row=y/6,o=(row&1)*6,st=(x+o)/12;float v=3.4f+1.1f*hf(st,row)-(x-118)*.006f;if(y%6==0||(x+o)%12==0)v-=1.5f;if(y<146)v+=1;put(0,0,0);ep(x,y,rp(BRK,7,v,x,y));}
 er(112,132,200,9,0x5a4a44);er(112,132,200,2,0x9a8a7c);er(112,140,200,2,0x2a1c1c);
 /* mast with stays, dish, skylight */
 for(int y=16;y<132;y++){int w=1+(y-16)/22;ep(170-w,y,0x3c4454);ep(170+w,y,0x6a7486);if(y%10==0)er(170-w,y,w*2,1,0x5a6476);int z=(y%20);z=z<10?z:20-z;ep(170-w+z*w/5,y,0x4a5466);}for(int i=0;i<110;i++){ep(170-i*.5f,24+i,0x5a6476);ep(170+i*.8f,24+i,0x5a6476);}
 for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){float d=sqrtf(i*i+j*j);if(d<12&&i+j<6)ep(284+i,116+j,d>10?0xe8ecf0:rp(ASH,9,4+d*.3f,i,j));}er(283,122,3,11,0x4a5466);
 er(246,126,30,7,0x2a3040);er(248,127,26,5,0xf6d890);er(260,126,2,7,0x2a3040);
 /* windows */
 for(int k=0;k<4;k++){int x=k<2?130+k*30:240+(k-2)*32;er(x,158,22,26,0xe8dcc4);er(x+2,160,18,22,k==1?0x3a3040:0xf0c070);for(int j=0;j<22;j++)for(int i=0;i<18;i++)if(k!=1&&(B4[j&3][i&3]+.5f)/16<.5f-j*.012f)ep(x+2+i,160+j,0xffe0a0);er(x+10,160,2,22,0xe8dcc4);er(x-1,184,24,3,0xb8a890);}
 for(int k=0;k<2;k++){int x=k?250:140;er(x,206,34,30,0xe8dcc4);er(x+2,208,30,26,0x584858);for(int j=0;j<26;j++)for(int i=0;i<30;i++)if((B4[j&3][i&3]+.5f)/16<.6f-j*.015f)ep(x+2+i,208+j,0xe8a860);er(x+16,208,2,26,0xe8dcc4);er(x-1,236,36,3,0xb8a890);}
 /* sign and door */
 {const char*N_="RADIO OFFLINE";int w=tlen(N_,1)+16;er(212-w/2,186,w,20,0x241620);er(212-w/2+1,187,w-2,18,0x3a2430);et(N_,212-w/2+8,186,1,0xffe8b0);}
 er(DRX-5,212,34,50,0xe8dcc4);er(DRX-2,215,28,47,0x1a1216);er(DRX-8,260,40,4,0x9a9088);
 er(DRX+36,224,2,12,0x3a2a28);
 for(int y=EG;y<EH;y++)for(int x=0;x<EW;x++){int row=(y-EG)/5,o=row*7%11;float v=3.6f+1.4f*hf((x+o)/11,row)-((y-EG)%5==0||(x+o)%11==0?1.6f:0);ep(x,y,rp(PTH,8,v,x,y));}
 er(0,EG,EW,2,0xa89c90);extok=1;}
static void xr(float x,float y,float w,float h,u32 c){rect(floorf((x-ex_)*ez),floorf((y-ey_)*ez),w*ez<1?1:w*ez,h*ez<1?1:h*ez,c);}
static void xgl(float x,float y,int flip){blit(floorf((x-36-ex_)*ez),floorf((y-66-ey_)*ez),ez,flip,0,0);}
static void doorleaf(float fall){if(fall<=0){xr(DRX,217,24,45,0x7a3a34);xr(DRX,217,24,1,0xb0605a);xr(DRX+3,221,18,14,0x5a2824);xr(DRX+3,240,18,18,0x5a2824);xr(DRX+5,223,14,9,0xf0c070);}else{float h=45*(1-fall);xr(DRX,217+45*fall,24,h,0x6a302c);xr(DRX-2-8*fall,260-2,28+16*fall,4,0x7a3a34);}}
static void wheel(float x,float y,float a,float r_){for(int k=0;k<40;k++){float t=k*.157f;xr(x+r_*cosf(t),y+r_*sinf(t),1.5f,1.5f,0x1c1c24);}for(int k=0;k<6;k++){float t=a+k*1.047f;for(int q=1;q<r_;q+=2)xr(x+q*cosf(t),y+q*sinf(t),1,1,0xa8b0b8);}}
static void rec(float t){int b=(int)(t*1.6f)&1;if(!b)disc(12,12,4,4,(const u32[]){0x8a1c1c,0xf03a30,0xff8070},3,1,1);TO("REC",20,2,1,0xfff0dc);char c[16];sprintf(c,"0:%02d",(int)t);TO(c,W-8-tlen(c,1),2,1,0xfff0dc);for(int e=0;e<4;e++){int x=e&1?W-8:7,y=e>1?195:24;for(int i=0;i<12;i++){put(e&1?x-i:x+i,y,0xfff0dc);put(x,e>1?y-i:y+i,0xfff0dc);}}}
static void a_intro(void){const Intro*I_=&IVD;float t=mt;int mi=(int)(t*12),gt=(!rpau&&mi>=0&&mi<(int)strlen(I_->mo))?(I_->mo[mi]-'0')&1:0;
 if(t<I_->b){ /* in the hut: she remembers, and is gone */
  room();float g0=I_->b-1.35f,x=gx;sit=arm=0;sway=0;int up=0;if(t<g0){up=t>.3f&&t<.75f?(int)(11*sinf((t-.3f)/.45f*3.14f)):0;arm=t>.3f?1:0;glovia(0,0,-1,0,0,0,gt);}
  else{float u=t-g0;x+=u*u*95+u*70;sway=2.4f;glovia(floorf(t*26)/2,1.25f,-1,0,0,1,gt);for(int k=0;k<7;k++){float z=u-k*.13f;if(z>0&&z<.5f){float X=gx-cam+(k*.13f)*(k*.13f)*95+k*9-8,R=1+z*8;for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++)if(i*i+j*j<=R*R&&(B4[(int)(188+j)&3][(int)(X+i)&3]+.5f)/16<.9f-z*1.7f&&188+j-z*12<202)put(X+i,188+j-z*12,0xd8b898);}}}
  blit((int)(x-cam)-36,(int)gy-66-up,1,0,1,x<RW-40?(int)x:RW-40);arm=0;sway=0;if(t>.3f&&t<g0)TO("!",(int)(gx-cam)-3,(int)gy-72-up,1,0xf6d080);cappanel(t);}
 else if(t<I_->c){if(!extok)extbake();float o=t-I_->b,u=t-I_->a,D=I_->c-I_->a;
  /* the camera: mast, down, sign up close, then trying to keep up with her */
  float px=170,py=60,tx_=216,ty_=212,amp=2.2f;ez=1;float X=-60,Y=EG,ph=0;int show=0,flip=0,run=0;
  float fall=0;int doorless=0;
  if(iv==0){show=u>-1.4f&&u<3.1f;if(u<.35f){X=DRX-8-(.35f-u)*95;run=1;}else if(u<1.6f){X=DRX-8+((int)(u*14)&1?2:-1);}else if(u<2.5f){float z=cl((u-1.6f)/.3f,0,1);X=DRX-8-26*z;Y=EG-14*sinf(z*3.14f);}else{X=DRX-34+(u-2.5f)*86;run=1;}fall=cl((u-2.3f)/.18f,0,1);}
  if(iv==1){show=u>-.9f;if(u<2.2f){X=70+u*122;}else if(u<2.7f)show=0;else{X=352-(u-2.7f)*150;flip=1;run=1;if(X<DRX+14)show=0;}}
  if(iv==2){show=u>-.8f&&u<3.05f;float z=cl((u+.8f)/3.5f,0,1);X=70+z*190+34*sinf(z*11);Y=130-60*sinf(z*3.14f)+20*sinf(z*17)+z*12;if(u>2.7f){float d=u-2.7f;X=260;Y=142+d*d*420-20;}}
  if(iv==3){show=u>-.8f&&u<D-.35f;float z=cl((u+.8f)/(D+.2f),0,1);X=40+z*250-130*ss(.72f,1,z)+20*sinf(z*9)*(1-z);Y=EG-20-92*sinf(z*2.6f)+16*sinf(z*21)*(1-z)-6*z;flip=z>.74f;}
  if(iv==4){show=u>-.9f&&u<3.2f;X=70+(u+.6f)*37+(u+.6f)*(u+.6f)*3.2f;if(u>2.05f){float d=(u-2.05f);X=DRX-14+d*46;Y=EG-34*sinf(cl(d/.6f,0,1)*3.14f);if(d>.55f)show=0;fall=cl(d/.2f,0,1);}}
  Way way={X,Y,0,0,0,0,0,0,0,0,0,0};if(iv==5){way_move(u,D,&way);X=way.X;Y=way.Y;show=way.show;flip=way.flip;run=way.run;fall=way.fall;}
  if(o<1.1f){py=60;px=172;}else if(o<1.5f){float z=ss(1.1f,1.5f,o);py=60+z*150;px=172+z*40;amp=5;}else if(o<2.9f&&u<-.9f){ez=2;px=212;py=200;amp=1.6f;}else if(show){px=X+(iv==1||iv==4?30:10);py=fminf(Y-46,206);amp=3.6f;if(iv==0&&u>.3f){px=DRX;}}else{px=iv==1?(u<2.7f&&u>0?330:DRX+30):DRX+10;py=206;amp=4;}
  static float sx_=172,sy_=60,lt=0;float dt=t-lt;lt=t;if(dt<0||dt>.5f||o<.05f){sx_=px;sy_=py;}else{float k=1-expf(-dt*(o<1.6f?14:6.5f));sx_+=(px-sx_)*k;sy_+=(py-sy_)*k;}
  float hit=0;if(iv==0)hit=fmaxf(expf(-powf((u-2.45f)*5,2)),.4f*expf(-powf((u-1.6f)*6,2)));if(iv==1)hit=u>2.15f?expf(-(u-2.15f)*4):0;if(iv==2)hit=u>2.95f?expf(-(u-2.95f)*5):0;if(iv==4)hit=u>2.05f?expf(-(u-2.05f)*4):0;if(iv==5)hit=way.hit;amp+=hit*9;if(rpau)amp=1;
  float q=floorf(ot*15)/15;ex_=sx_-120.f/ez+amp/ez*(1.3f*sinf(q*9.1f)+.9f*sinf(q*17.3f)+hf((int)(q*15),2)-.5f);ey_=sy_-101.f/ez+amp/ez*(1.1f*sinf(q*11.7f+1)+.8f*sinf(q*21.1f)+hf((int)(q*15),5)-.5f);ex_=floorf(cl(ex_,0,EW-240/ez-1));ey_=floorf(cl(ey_,0,EH-202/ez-1));
  for(int y=0;y<202;y++)for(int x=0;x<W;x++)put(x,y,ext[(int)ey_+y/ez][(int)ex_+x/ez]);
  /* red light and rings on the mast */if(((int)(ot*1.5f))&1)xr(168,11,5,5,0xff4a3a);else xr(168,11,5,5,0x7a2420);for(int k=0;k<3;k++){float a=fmodf(ot*.6f+k/3.f,1),R=6+a*26;for(int e=-1;e<=1;e+=2)for(int m=-9;m<=9;m++)if((B4[m&3][k&3]+.5f)/16<1-a)xr(170+e*R*cosf(m*.08f),13+R*sinf(m*.08f),1,1,0xfff0dc);}
  /* Harmen behind the glass, with his mug */xr(146,214,12,20,0x2a2430);xr(144,212,16,4,0x8a6a20);xr(147,208,10,5,0x8a6a20);xr(148,219,8,9,0xa8a098);if(((int)(ot*.5f))&1)xr(157,221,5,5,0xc8c0b0);
  if(!doorless)doorleaf(fall);if(iv==0&&u<1.6f)xr(DRX+2,238,3,2,0xf0c860);if(iv!=0)xr(DRX+2,238,3,2,0xf0c860);
  /* plate beside the door */xr(DRX+31,228,46,18,0xe8dcc4);xr(DRX+32,229,44,16,0x34507a);{int px_2=(DRX+54-ex_)*ez,py_2=(227-ey_)*ez;T(iv==0?"duw!":"studio",px_2-tlen(iv==0?"duw!":"studio",ez)/2,py_2,ez,0xfff0dc);}
  if(iv==5)way_back(u,&way);
  if(show){sit=arm=0;sway=0;ph=floorf(t*24)/2;int bk_=0;if(iv==5){sit=way.sit;arm=way.arm;sway=way.sway;bk_=way.lift;glovia(way.run?ph:0,way.run?1.2f:0,-1,0,way.blink,way.run,gt);}
   if(iv==0){if(run){sway=2.2f;glovia(ph,1.2f,-1,0,0,1,gt);}else if(u<1.6f){arm=2;sway=-2.5f;glovia(0,0,-1,0,((int)(u*14)&1),1,gt);}else{sit=u>1.85f&&u<2.4f;arm=sit?0:1;glovia(0,0,-1,0,u<2,0,gt);}}
   if(iv==1&&!flip){float a=t*15;wheel(X-17,Y-9,a,9);wheel(X+17,Y-9,a,9);for(int k=0;k<14;k++){xr(X-17+k,Y-9-k*.8f,2,2,0x3a7a8a);xr(X+17-k*.4f,Y-9-k*1.1f,2,2,0x3a7a8a);xr(X-3+k,Y-20,2,2,0x3a7a8a);}xr(X+8,Y-26,9,2,0x4a4a54);arm=2;sway=-1.5f;glovia(ph,.7f,-1,0,0,1,gt);bk_=16;}
   if(iv==1&&flip){sway=2;glovia(ph,1.2f,-1,0,0,1,gt);}
   if(iv==2){arm=1;sway=1.5f*sinf(t*9);glovia(ph,u<2.7f?.8f:.3f,-1,0,0,0,gt);}
   if(iv==3){arm=1;sway=2*sinf(t*5);glovia(ph,.6f,-1,0,0,0,gt);}
   if(iv==4&&u<2.05f){arm=1;glovia(0,0,-1,0,0,0,gt);bk_=12;}else if(iv==4){arm=1;glovia(ph,.8f,-1,0,1,0,gt);}
   xgl(X,Y-bk_,flip);
   if(iv==2&&u<2.75f){float f=((int)(t*8)&1)?1:-1;for(int i=-26;i<=26;i++){int h=fabsf(i)>6?(int)(-f*(abs(i)-6)*.55f):0;xr(X+i,Y-66+h-((abs(i)>18)?0:1),1,fabsf(i)>18?3:5,abs(i)>21?0x3a4450:0xf4f6f8);}xr(X-9,Y-68,18,8,0xffffff);xr(X+8,Y-73,8,7,0xffffff);xr(X+16,Y-70,5,2,0xf0a030);xr(X+12,Y-71,1.5f,1.5f,0x202020);xr(X-3,Y-60,2,9,0xe0a040);xr(X+3,Y-60,2,8,0xe0a040);}
   if(iv==3)umbrella((X+7-ex_)*ez,(Y-60-ey_)*ez,0,ez);
   if(iv==4&&u<2.05f){xr(X-20,Y-19,40,12,0x8a5a34);xr(X-20,Y-19,40,2,0xc08a58);for(int k=0;k<4;k++)xr(X-20+k*13,Y-19,1,12,0x5a3a24);wheel(X-13,Y-5,t*12,5);wheel(X+13,Y-5,t*12,5);for(int k=0;k<5;k++)fish((X-14+k*7-ex_)*ez,(Y-21-ey_)*ez-(int)(3*fabsf(sinf(t*13+k))),.3f*k,k&1?0x7a94a4:0x9aaab0);}
   sit=arm=0;sway=0;}
  if(iv==0&&u>1.6f&&u<2.4f){float d=(u-1.6f);xr(DRX-6-d*50,232-30*d+70*d*d,8,2,0xf0c860);}
  if(iv==0&&u>2.3f&&u<3.3f)for(int k=0;k<14;k++){float z=u-2.3f;xr(DRX+12+(hf(k,1)-.5f)*(30+z*70),258-hf(k,2)*26*z*2,3,3,0xcabcaa);}
  if(iv==1&&u>2.2f){wheel(330-(u-2.2f)*92,EG-9,-t*11,9);if(u<3)for(int k=0;k<10;k++){float z=u-2.2f;xr(338+(hf(k,1)-.5f)*90*z,EG-10-120*z*hf(k,2)+140*z*z,3,3,k&1?0x3a7a8a:0xa8b0b8);}}
  if(iv==2)for(int k=0;k<9;k++){float a=fmodf(t*.5f+hf(k,1),1);if(u>-.8f)xr(X-30+hf(k,2)*60+6*sinf(a*8),Y-50+a*80,3,1,0xffffff);}if(iv==2&&u>2.95f)for(int k=0;k<14;k++){float z=u-2.95f;xr(260+(hf(k,1)-.5f)*110*z,126-90*z*hf(k,2)+170*z*z,2,2,k&1?0xffe8a0:0xc8e4ff);}
  if(iv==3)for(int k=0;k<16;k++){float a=fmodf(t*(1.1f+hf(k,3))+hf(k,1),1);float yy=150+hf(k,2)*110+8*sinf(a*7+k);if(k&1)xr(ex_+a*260-10,yy,4,2,0x8a7a40);else xr(ex_+a*280-30,yy,16,1,0xc8d4d8);}
  if(iv==4&&u>2.05f)for(int k=0;k<9;k++){float z=u-2.05f;fish((DRX+4+(hf(k,1)-.6f)*110*z-ex_)*ez,(EG-14-150*z*(.5f+hf(k,2))+190*z*z-ey_)*ez,z*7+k,k&1?0x7a94a4:0x9aaab0);}
  if(iv==5)way_front(u,&way);
  rec(o);cappanel(t);}
 else{a_show();float w=t-I_->c,am=1.4f+8*expf(-fmaxf(0,w-.4f)*2.6f)*(w>.35f);if(t>I_->l+.4f)am=0;if(rpau)am=0;float q=floorf(ot*15)/15;if(am>0)shake(roundf(am*(sinf(q*13.1f)+.6f*sinf(q*29))),roundf(am*(sinf(q*15.7f+1)+.6f*sinf(q*31))));if(t<I_->l+.4f)rec(t-I_->b);
  if(w<.12f)for(int y=0;y<202;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16<.5f)put(x,y,0xfff0dc);}
 /* words in Harmen's own colour */
 if(t<I_->c)for(int i=0;i<nc;i++)if(t>=cs[i]&&t<ce[i]&&I_->who[i]=='1')for(int y=203;y<W;y++)for(int x=0;x<W;x++){u8*z=fb[y][x];if(z[0]==0xff&&z[1]==0xf0)put(x,y,0xf6c050);}
 if(rpau||dkey<1.4f&&t>1.9f&&t<3.4f||rpau){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(rpau?"even pauze":"te laat!",202,1,0xfff0dc);TC("A verder   > naar de show",218,1,0xd6a24a);}
}
/* ================= frame ================= */
/* her small remarks have a voice: the clip starts with the words */
static int voxs=0;static float voxc[VON+8];static const char*voxw=0;static int voxseen=0;
static void vox(int i){if(voxc[i]>0)return;zin(i);if(!osay){voxc[i]=1.0f+VOL_[i];return;}voxq=i;voxt=0;voxl=VOL_[i];voxc[i]=i==16?5.5f:i==15?4:1.0f+VOL_[i];}
static void voxf(int i){zin(i);voxq=i;voxt=0;voxl=i>=2000?KLL[i-2000]:i>=1000?VQL[i-1000]:VOL_[i];} /* 1000 and up: the hundred questions and her answers */
static void remark(const char*w){voxseen=1;if(voxw==w)return;voxw=w;for(int i=0;i<VON;i++)if(!strcmp(VOX[i],w)){vox(i);return;}}
static void voxstep(float dt){voxt+=dt;for(int i=0;i<VON;i++)if(voxc[i]>0)voxc[i]-=dt;if(!voxseen)voxw=0;voxseen=0;}
static int nban;static short bans[128];
#include "leven.h"
/* sentences: words on two lines, spoken by clip 37 and up; from 25 on the ones of leven.h; 99 = words without a voice (silt) */
#define H0 37
#define HCL(i) ((i)==24?VON+4:(i)>85?WV0+(i)-86+99:(i)>70?WV0+(i)-71+70:(i)>24?WV0+(i)-25:H0+(i)) /* after 70 come the 24 questions of woord.h; after 85 the last words at the lid, brief.h */
#define NHT 89
static const char*HT[NHT][2]={{"Goeiemorgen!",0},{"Goeiemiddag!",0},{"Goeienavond.",0},{"He... nog wakker?",0},{"Zo vroeg al?",0},{"Kom binnen.","Het vuur is al aan."},{"Daar ben je alweer!","Iets vergeten?"},{"Je bent terug! Ik heb je","plekje warm gehouden."},{"Lekker geslapen?","Ik wel."},{"Een paar dagen weg! Ik heb","op het vuur gepast."},{"Dat is lang geleden! Zelfs","de kat vroeg naar je."},{"Fijn, je bent er weer.",0},{"Hoor je dat? Regen.","Lekker binnen blijven."},{"Wat een wind!","De deur klappert ervan."},{"Grijs buiten. Dan maken","wij het hier licht."},{"De zon schijnt! Zullen we","straks even naar buiten?"},{"Brr. Wat is het koud.",0},{"Kijk... sneeuw!",0},{"Eerst thee.","Dan de wereld."},{"Tijd voor iets lekkers.",0},{"Zo stil, 's avonds.","Mooi, he?"},{"Eigenlijk moet","jij slapen."},{"Welterusten.",0},{"Tot morgen!",0},{DAY_HI0,DAY_HI1},
 {"Kijk omhoog!","De slingers hangen al."},{"Oudjaar! Ruik je dat?","Ik bak oliebollen."},{"Kom gauw bij het raam!","Het is bijna zover."},{"Gelukkig nieuwjaar!","Hoera!"},{"Vrolijk kerstfeest!","De kat wil in de boom."},{"Voor jou, een hartje.","Zelf geknipt."},{"Er liggen eitjes in","het hutje. Zie jij ze?"},{"Koningsdag! Alles is","oranje. Bijna alles."},{"Boe! Schrok je?","Ik een beetje."},{"Het is Sint-Maarten.","Mijn lampion brandt al."},{"Ik heb mijn schoen gezet.","Met een wortel."},{"Pakjesavond!","Hoorde jij ook gebonk?"},
 {"Lente! Ik heb tulpen","bij het raam gezet."},{"Zomer. Er zit zand","in mijn bed."},{"Herfst. De bladeren","willen ook naar binnen."},{"Winter. De sokken","hangen bij het vuur."},
 {"Precies op tijd!","De thee is nog warm."},{"Ik wist dat je","zou komen."},{"H\200, jij?","Om deze tijd?"},{"Ik heb het vast","voor je klaargezet."},{"Je was even weg.","Ik heb streepjes gezet."},{"Wat een stof! Loop je","even mee met de bezem?"},{"Zo! Nu is het weer","ons huisje."},{"Deze vind jij mooi, h\205?",0},{"Niet jouw lied? Dan","zoek ik iets anders."},
 {"Weet je nog, dat kastje?","Jij kreeg het open."},{"Ik dacht nog aan","wat je toen zei."},{"Weet je nog, dat raadsel?","Jij wist het."},{"Weet je nog wat","je toen vond?"},{"Kijk, er is iets bij gekomen.","Omdat je hier zo vaak bent."},{"Meer lampjes. Voor al","die avonden samen."},{"Eentje voor jou.","En twee voor mij."},{"Sst. Ik lag al op","je te wachten."},{"Daar ben je!","Thee staat klaar."},
 {"Ik doe de lichten","vast uit."},{"Zo. Alles uit.","Hoor je de zee?"},{"En er was licht!",0},{"Ah. Het vuur","brandt weer."},{"Huh? Wie is daar?","O, jij."},{"O! Dat schrijf ik","meteen op."},{"E\200n woord, en ik","snap je helemaal."},{"Dat had ik nooit","geraden!"},{"Mooi woord.","Dat bewaar ik."},{"Daar moet ik even","over dromen."},{"Dat had ik ook gezegd.","Bijna."},{"Weet je nog welk woord","je toen koos?"},
 {"Poes!","Kom eens hier."},{"H\200, dat is","mijn plekje!"},{"Haal de bal!",0},{"Zag je dat?","Wat een sprong!"},{"Net een broodje.",0},{"Welterusten, poes.",0},{"Ja ja, ik zie je wel.",0},
 {"Typ maar.","Ik schrijf mee."},{"Genoteerd!","Voor later."},{"Die bewaar ik. Met","een ezelsoor erin."},{"Hm! Daar kom","ik op terug."},{"Opgeschreven.","Ik vergeet niks."},{"Dank je.","Ik neem het mee."},{"Je gaf me iets mee voor later.","Weet je nog?"},{"Ik had nog een briefje van jou.",0},{"Ik heb gelezen wat je vertelde.",0},{"Ik had nog een antwoord voor je.",0},{"Ik dacht na over wat je zei.",0}};static int hiseen=0;
static float hlen(int i){return i==99?3.2f:VOL_[HCL(i)];}
static const char*hw(int i,int r){return i==99?silt[r][0]?silt[r]:0:HT[i][r];}
/* what she says about the feast or the season: a feast once a day, a season once when it begins */
static int feestwoord(void){datum();static const signed char F_[12]={-1,25,26,28,29,30,31,32,33,34,35,36};if(vuur_()>0&&fst==F_OUD&&nowm>=1425)return 27;if(fst&&zeif!=clockday){zeif=clockday;return F_[fst];}int s=(szn?jaar_:jaar_+(clockday>dn_(jaar_,6,1)))*4+szn;if(zeis!=s&&!fst){zeis=s;return 37+(szn+3)%4;}return -1;}
static int wclip(void){int sl=tslot();if(wx<0)return -1;if(wx==WX_SNOW)return 17;if(wtemp<=2)return 16;if(wx==WX_RAIN)return 12;if(wx==WX_WIND)return 13;if(wx==WX_SUN)return sl==1||sl==2?15:-1;return sl<=2?14:-1;}
static int mgagv=0; /* she said already that she was waiting */
static void hello(void){
#ifdef ONLINE
 if(lnohi)return; /* on the phone the real Glovia greets, in her own words */
#endif
 int sl=tslot();static const int TG[5]={4,0,1,2,3};hn=0;int far=gapm<0||gapm>=240;if(far)hq[hn++]=TG[sl];if(!hiseen){hiseen=1;hq[hn++]=24;}
 int sp=spec;spec=-1;if(sp>=0){hq[hn++]=sp;if(silt[0][0])hq[hn++]=99;}else if(!mgagv)hq[hn++]=gapm<0?5:gapm<10?6:gapm<240?7:gapm<1200?11:gapm<2880?(sl<=1?8:11):gapm<10080?9:10;
 mgagv=0;{int f=feestwoord();if(f>=0)hq[hn++]=f;else if(far&&sp<0){int w=sl==4?21:wclip();if(w>=0)hq[hn++]=w;}}if(hn)hi=0;hit=0;}
static void vox(int i);
static void histep(float dt){if(hi<0)return;if(hit<=0&&hq[hi]!=99){voxc[HCL(hq[hi])]=0;voxf(HCL(hq[hi]));}hit+=dt;if(hit>hlen(hq[hi])+(hi+1<hn?.32f:.8f)){hi++;hit=0;if(hi>=hn)hi=-1;}}
static void lines(int k){const char*a=hw(k,0),*b=hw(k,1);rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(a,b?202:211,1,0xfff0dc);if(b)TC(b,219,1,0xfff0dc);}
static void bub2(int k,int x,int y){if(obub){const char*a=hw(k,0),*b=hw(k,1);int w=tlen(a,1),v=b?tlen(b,1):0;TO(a,(int)cl(x-w/2,2,W-2-w),y-(b?17:0),1,0xfff0dc);if(b)TO(b,(int)cl(x-v/2,2,W-2-v),y,1,0xfff0dc);}}
/* ---- what she does when you leave her alone ---- */
enum{I_NONE,I_SPIN,I_LOOK,I_STRETCH,I_HOP,I_SING,I_WAVE,I_SNEEZE,I_READ,I_DANCE,I_WARM,I_CAT,I_TOE,I_SLEEP,I_TEA,I_SKY,I_BRR,I_CHILL,I_COZY,I_OLIE,I_ZEG,I_LICHT,I_KLETS,I_BAL,I_NUM};static float kx=430;static int katbij(void),kat_en_zij(int n),roept_=0;static int klpose(void);
static const float IL[I_NUM]={0,1.5f,3.4f,2.8f,2.0f,6.0f,2.6f,3.0f,9.0f,6.0f,7.0f,11.0f,4.0f,1e9f,7.5f,5.2f,3.6f,1e9f,50.0f,9.0f,4.6f,1.9f,1e9f,7.0f};static int zegk=0,lk_i=-1; /* I_ZEG: she says sentence zegk */
static int idl=0,ilast=0,ilast2=0,icnt=0,ictx=-1;static float idt=0,igap=0,wake_=9;
static void istop(void){if(idl==I_SLEEP)wake_=0;idl=0;idt=0;igap=0;}
static void istart(int k){ilast2=ilast;ilast=k;idl=k;idt=0;icnt++;if(k==I_SPIN)twt=0;}
static int stand_=0; /* error.online: they told her to stand here, so she does not sit down by herself */
static void cozypick(int n);static int groove_=0; /* a song from their own music is on (error.online) */
static void ipick(int n){if(!groove_&&!stand_&&kat_en_zij(n))return;if(groove_){ictx=n;istart(icnt%4==3?I_SPIN:I_DANCE);return;}if(stand_&&(n==5||n==6)){static const u8 S_[4]={I_WARM,I_LOOK,I_WARM,I_STRETCH};ictx=n;istart(n==6?icnt&1?I_LOOK:I_STRETCH:S_[icnt&3]);return;}if(n==5&&fst==F_OUD&&rn_[0]>.5f&&ilast!=I_OLIE){ictx=n;istart(I_OLIE);return;}if(n==1&&vuur_()>.3f){ictx=n;istart(icnt%3==0?I_HOP:icnt%3==1?I_WAVE:I_LOOK);return;}
 if((n==5||n==6)&&(ictx!=n||ilast==I_COZY||icnt%3)){ictx=n;cozypick(n);return;}static const signed char CX[N]={I_READ,I_LOOK,I_READ,I_DANCE,I_DANCE,I_WARM,I_CAT,I_READ,I_TOE,I_READ,I_HOP,I_TOE,I_SING,I_SING,I_LOOK};
 const int sl=tslot();if(iall>(sl==4?34:sl==3?70:95)){istart(I_SLEEP);return;}
 if(n>=0&&ictx!=n){ictx=n;istart(CX[n]);return;} /* first something that suits the spot */
 /* early and night: slow and sleepy; morning: tea and stretching; afternoon: lively; evening: cosy */
 static const u8 PL[5][10]={{I_STRETCH,I_TEA,I_SKY,I_STRETCH,I_TEA,I_READ,I_BRR,I_SKY,I_TEA,I_STRETCH},{I_TEA,I_SKY,I_HOP,I_STRETCH,I_SING,I_WAVE,I_DANCE,I_CAT,I_SNEEZE,I_SPIN},{I_DANCE,I_CAT,I_SKY,I_SING,I_TOE,I_SPIN,I_HOP,I_READ,I_TEA,I_SNEEZE},{I_READ,I_TEA,I_CAT,I_SKY,I_SING,I_STRETCH,I_READ,I_TOE,I_TEA,I_SPIN},{I_STRETCH,I_READ,I_SKY,I_TEA,I_STRETCH,I_CAT,I_READ,I_TEA,I_STRETCH,I_SKY}};
 if(icnt==2&&ilast!=I_SKY&&wx>=0){istart(I_SKY);return;}if((wtemp<=2||wx==WX_SNOW)&&icnt%5==4){istart(I_BRR);return;}
 for(int t=0;t<20;t++){int k=PL[sl][h2(icnt*7+t*13+(int)gx,t+icnt)%10];if(k!=ilast&&k!=ilast2){istart(k);return;}}istart(I_SPIN);}
static void fp(int x,int y,u32 c){if(y<202)put(x,y,c);}
static void fr_(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)fp(x+i,y+j,c);}
static void note(float x,float y,int k,u32 c){int X=x,Y=y;for(int o=1;o>=0;o--){u32 q=o?0x24141c:c;fr_(X+o,Y+5+o,3,2,q);fr_(X+2+o,Y+o,1,6,q);if(k&1){fr_(X+6+o,Y+4+o,3,2,q);fr_(X+8+o,Y-1+o,1,6,q);fr_(X+2+o,Y-1+o,7,2,q);}else fr_(X+3+o,Y+o,2,2,q);}}
static void notes(int x,int y,float t){static const u32 C[3]={0xf6d080,0xe08a96,0x9fc4d8};for(int k=0;k<3;k++){float a=fmodf(t*.55f+k/3.f,1);if(t*.55f+k/3.f<1&&k)continue;if(a>.9f)continue;note(x+(k&1?-24:14)+4*sinf(a*7+k),y-a*34,k,C[k]);}}
/* the ginger cat that came in on 22 December */
static int katl=0;static void lq(int x,int y,u32 c); /* katl: he stands in the light of the room (kat.h) */
static void cat(int x,int y,int dir,int pose,float t){u32 a=0xe08a3c,b=0xb0602a,w=0xfff0dc;
 #define CP(i,j,c) (katl?lq(x+(i)*dir,y+(j),c):(void)fp(x+(i)*dir,y+(j),c))
 if(pose==3){float br=.7f*sinf(t*1.6f);for(int j=-11;j<=0;j++)for(int i=-11;i<=11;i++){float X=i/11.f,Y=(j+5.2f)/(5.6f+br*.5f);if(X*X+Y*Y>1)continue;CP(i,j,j>-2?w:((i+22)%5==0&&j<-4)?b:a);}for(int k=0;k<15;k++){float A=.5f+k*.17f;CP((int)(11.5f*cosf(A)),(int)(-2+3.2f*sinf(A)),k>11?w:b);CP((int)(11.5f*cosf(A)),(int)(-3+3.2f*sinf(A)),a);}
  for(int i=3;i<=11;i++)for(int j=-10;j<=-4;j++)if(!((i==3||i==11)&&(j==-10||j==-4)))CP(i,j,j>-6?w:a);for(int j=0;j<3;j++){CP(4,-11-j,b);CP(10,-11-j,b);}CP(5,-7,0x241620);CP(6,-7,0x241620);CP(8,-7,0x241620);CP(9,-7,0x241620);CP(7,-6,0xd0606a);return;}
 int lk5=pose==5?3:0;if(pose==5){pose=0;y+=0;}int was=pose==4;if(was)pose=2;
 if(pose==0){int s=((int)(t*9))&3;for(int i=-9;i<=6;i++)for(int j=-11;j<=-5;j++){if((i==-9||i==6)&&(j==-11||j==-5))continue;CP(i,j,(((i+20)%4)==0&&j<-7)?b:j==-5?w:a);}for(int k=0;k<4;k++){int X=k<2?-7+k*3:2+(k-2)*3,o=((k+s)&1)?1:-1;for(int j=-4;j<=0;j++)CP(X+(j>-2?o:0),j,j==0?w:k&1?b:a);}for(int k=0;k<9;k++)for(int q=0;q<2;q++)CP(-10-k/3+q,-10-k+(int)(sinf(t*4+k*.4f)),k>6?w:a);
  y+=lk5;for(int i=5;i<=12;i++)for(int j=-17;j<=-10;j++){if((i==5||i==12)&&(j==-17||j==-10))continue;CP(i,j,a);}for(int j=0;j<3;j++){CP(6,-18-j,b);CP(11,-18-j,b);if(j<2){CP(7,-18-j,a);CP(10,-18-j,a);}}CP(8,-14,0x241620);CP(11,-14,0x241620);CP(10,-12,0xd0606a);CP(9,-11,w);CP(11,-11,w);}
 else{for(int j=-12;j<=0;j++){int h=j<-8?4:j<-3?5:6;for(int i=-h;i<=h-1;i++)CP(i,j,(((j+20)%4)==0&&i<0)?b:(i>0&&j>-9)?w:a);}for(int k=0;k<10;k++)CP(-6-(k<6?k/2:3),-k/2-(k>5?(int)(1.5f+1.5f*sinf(t*3)):0),a);
  for(int i=-4;i<=5;i++)for(int j=-21;j<=-12;j++){if((i==-4||i==5)&&(j==-21||j==-12))continue;CP(i,j,j==-20&&(i&1)?b:a);}for(int j=0;j<3;j++){CP(-3,-22-j,b);CP(4,-22-j,b);if(j<2){CP(-2,-22-j,a);CP(3,-22-j,a);}}int cl_=pose==2;for(int e=0;e<2;e++){int X=e?3:-1;CP(X,-17,0x241620);if(cl_)CP(X-1,-16,0x241620),CP(X+1,-16,0x241620);else CP(X,-16,0x241620);}CP(1,-15,0xd0606a);CP(0,-14,w);CP(2,-14,w);if(was){int o=(int)(t*5)&1;for(int k=0;k<6;k++){CP(5-k/3,-8-k-o,a);CP(6-k/3,-8-k-o,b);}CP(3,-14-o,w);CP(4,-14-o,w);}}}
static void heart(int x,int y,u32 c){static const u8 HB[5]={0x1b,0x1f,0x1f,0x0e,0x04};for(int o=1;o>=0;o--)for(int j=0;j<5;j++)for(int i=0;i<5;i++)if(HB[j]>>i&1)fp(x+i+o,y+j+o,o?0x24141c:c);}
static float idlex=0,idley=0;static int idflip=0,idblink=0;static float idtalk=0,idwave=0;
/* pose for this moment */
static float sgn_(float v){return v<0?-1:1;}
static void ipose(void){sit=arm=0;sway=idlex=idley=idtalk=idwave=0;idflip=idblink=0;float t=idt;
 if(wake_<.5f)idley=-roundf(7*sinf(wake_*6.28f));
 switch(idl){
  case I_LOOK:idflip=((int)(t/1.1f))&1;sway=1.6f*sinf(t*2.85f);break;
  case I_STRETCH:if(t<2.3f){arm=1;idblink=1;idtalk=t>.5f&&t<1.9f;idley=t>.5f&&t<1.9f?-1:0;}break;
  case I_HOP:{float a=fmodf(t,.5f)/.5f;idley=-roundf(9*4*a*(1-a));arm=1;break;}
  case I_SING:sway=1.5f*sinf(t*3.6f);idtalk=sinf(t*7)>-.1f;idblink=t>2&&t<4.4f;arm=5;break;
  case I_WAVE:idwave=1;idtalk=t>.4f&&t<1.2f;break;
  case I_SNEEZE:if(t<1.3f){idblink=t>.4f;sway=-t*1.6f;idtalk=t>.7f;}else if(t<1.75f){idblink=1;sway=4;idley=-2;idtalk=1;idlex=-(t-1.3f)*8;}else{idlex=-3.6f;sway=.8f*sinf(t*9)*(3-t);}break;
  case I_READ:sit=1;arm=3;sway=.6f*sinf(t*.9f);break;
  case I_DANCE:{float b=t*4.6f;sway=1.8f*sinf(b);idlex=roundf(3*sinf(b*.5f));idley=-fabsf(roundf(2.4f*sinf(b)));arm=((int)(b/6.283f))&1?1:5;idflip=((int)(b/12.566f))&1;break;}
  case I_WARM:arm=2;idblink=t>3&&t<5;idflip=gx>OX[5];break;
  case I_CAT:idflip=0;if(t>2.3f&&t<8.2f){sit=1;arm=t>2.6f&&t<7.8f?4:0;}else if(t<2.3f)idwave=t<1.6f;break;
  case I_BAL:arm=t<.5f?1:t<1?2:5;sway=t<1?0:sgn_(kx-gx)*2.2f;idflip=(kx<gx)!=(gdir<0);break;
  case I_TOE:arm=5;sway=t>2.4f?1.4f:-.6f;break;
  case I_TEA:{float z=fmodf(t,2.4f);arm=3;idblink=z>1.3f&&z<2.0f;sway=z>1.2f&&z<2.0f?.8f:0;sit=tslot()>=3;break;}
  case I_OLIE:arm=2;sway=.9f*sinf(t*4);idflip=gx>OX[5];idblink=t>6&&t<7.4f;idtalk=t>6;break;
  case I_ZEG:arm=5;sway=.8f*sinf(t*3);idtalk=t<2.4f;break;
  case I_LICHT:arm=lk_i==1||lk_i==2||lk_i==4?1:lk_i==3?5:2;sway=lk_i==3?(t<.8f?-2:3):0;idley=(lk_i==1||lk_i==2)&&t>.4f&&t<.8f?-roundf(9*sinf((t-.4f)*7.85f)):0;idtalk=lk_i==3&&t>.6f&&t<1.1f;idflip=lk_i==0&&gx>OX[5];break;
  case I_KLETS:{int p=klpose();arm=p==1?1:p==2?0:t<1?0:5;sway=p==2?2.2f:1.3f*sinf(t*1.3f);if(p==1)idley=-roundf(5*fabsf(sinf(voxt*7))*(voxt<1.3f));idblink=p==2&&voxt<.9f;break;}
  case I_SKY:arm=2;idflip=gx>OX[1];sway=2.2f;idley=t<.3f?-2:0;break;
  case I_BRR:arm=5;idlex=((int)(t*22)&1);sway=.8f*sinf(t*24);idblink=t<1.4f;break;
  case I_CHILL:sit=1;arm=fmodf(t,14)>9?2:0;sway=1.2f*sinf(t*.7f);idblink=fmodf(t,9)>5.5f;idflip=1;break;
  case I_SLEEP:sit=t>.8f;idblink=1;idtalk=t<.8f;sway=1.6f+.8f*sinf(t*.8f);break;}}
/* props around her; x,y = her feet on the screen */
static void TB_(const char*w,int x,int y,int k,u32 c){remark(w);if(obub||w[0]=='z'||w[0]=='Z')TO(w,x,y,k,c);}
static void olie(int x,int y,float t);static void lichtprops(int x,int y,float t);
static void iprops(int x,int y){float t=idt;int hd=sit?y-42:y-50;
 switch(idl){
  case I_STRETCH:if(t>.6f&&t<2)TB_("gaap",x+17,hd-2,1,0xfff0dc);break;
  case I_HOP:for(int k=0;k<4;k++){float a=fmodf(t*1.1f+k*.25f,1);fr_(x-20+k*13,hd-4-a*12,a<.5f?2:1,a<.5f?2:1,0xf6d080);}break;
  case I_SING:{static int hm=0;int z=t/2.3f;if(z!=hm||t<.05f){hm=z;vox(23);}}/* fall through */
  case I_DANCE:notes(x,hd+8,t);break;
  case I_WAVE:if(t>.4f&&t<2)TB_("hoi!",x-36,hd+2,1,0xfff0dc);break;
  case I_SNEEZE:if(t>.3f&&t<1.3f)TB_("ha...",x-42,hd+2,1,0xfff0dc);if(t>=1.3f&&t<2.5f){TB_("hatsjoe!",(int)cl(x-26,4,170),hd-17,1,0xf6d080);for(int k=0;k<9;k++){float a=(t-1.3f)*(26+hf(k,2)*30);int d=gdir<0?-1:1;if(a<30)fp(x+d*(10+a),hd+20+(hf(k,3)-.5f)*a*.8f,0xc8e4ff);}}break;
  case I_READ:{int by=y-15,f=fmodf(t,2.6f)<.24f;fr_(x-9,by-1,18,10,0x6a2438);fr_(x-8,by-2,8,9,0xfff6e0);fr_(x+1,by-2,8,9,0xf4e6c8);fr_(x,by-1,1,9,0xb09a78);for(int k=0;k<3;k++){fr_(x-7,by+k*2,5,1,0x9a8a90);fr_(x+2,by+k*2,5,1,0x9a8a90);}if(f)for(int j=0;j<9;j++)fr_(x-2+j/4,by-7+j,4,1,0xffffff);if(t>5.2f&&t<6.8f)TB_("hihi",x+14,hd,1,0xfff0dc);break;}
  case I_WARM:{int d=idflip?-1:1;for(int k=0;k<5;k++){float a=fmodf(t*.7f+k*.2f,1);fp(x+d*(16+3*sinf(a*6+k)),y-14-a*20,a<.5f?0xf6b050:0xc8603a);}if(t>3&&t<5)TB_("mmm",x-14,hd-17,1,0xfff0dc);break;}
  case I_CAT:if(!ONL_&&t>.15f&&t<.2f+VOL_[HCL(71)]+.6f&&!katbij()&&roept_){if(t<.25f)vox(HCL(71));bub2(71,x,hd-17);}break;
  case I_BAL:if(!ONL_&&t<VOL_[HCL(73)]+.7f){if(t<.06f)vox(HCL(73));bub2(73,x,hd-17);}if(t<.5f)fr_(x+10,y-34-(int)(t*30),6,6,0xd0404a);break;
  case I_TOE:{if(t>1.5f&&t<2.4f)TB_("hmm...",x-16,hd-17,1,0xfff0dc);else if(t>=2.4f&&t<3.8f){int by=hd-10;fr_(x-2,by,5,5,0xfff2b0);fr_(x-3,by+1,7,3,0xf6d080);fr_(x-1,by+6,3,2,0xb89a88);for(int k=0;k<5;k++){float A=3.1416f+k*.7854f;for(int q=6;q<9;q++)fp(x+q*cosf(A),by+3+q*sinf(A),0xf6d080);}}break;}
  case I_TEA:{int z=fmodf(t,2.4f)>1.2f&&fmodf(t,2.4f)<2.0f,my=y-(sit?18:27)-(z?6:0);fr_(x-4,my,8,8,0xe8e0d0);fr_(x-4,my,8,2,0xffffff);fr_(x+4,my+2,2,4,0xd8ccb8);fr_(x-3,my+3,6,1,0xc8505a);for(int k=0;k<4;k++){float a=fmodf(t*.55f+k*.25f,1);if(a<.85f)fr_(x-2+k%2*4+2.5f*sinf(a*6+k),my-3-a*18,a<.4f?2:1,2,a<.5f?0xf4ead8:0xa89a90);}
   static const int TC_[5]={18,18,19,20,21};int c=TC_[tslot()];if(t>1.0f&&t<1.0f+VOL_[H0+c]+.9f){if(t<1.1f)vox(H0+c);bub2(c,x,hd-17);}break;}
  case I_SKY:{int c=wclip();int bx_=x+(idflip?-34:18),by=hd-14;/* a small thought: what it does outside */fr_(bx_-1,by,20,15,0x2a1c28);fr_(bx_,by-1,18,17,0x2a1c28);if(wx==WX_SUN||wx<0){if(dayl_()>.4f){for(int k=0;k<8;k++){float A=k*.785f+t;fr_(bx_+8+7*cosf(A),by+6+6*sinf(A),2,2,0xf6d080);}fr_(bx_+6,by+4,6,6,0xffe8a0);}else{fr_(bx_+6,by+3,6,8,0xfff2c0);fr_(bx_+8,by+2,6,7,0x2a1c28);}}else{fr_(bx_+4,by+3,10,5,0xc4ccd4);fr_(bx_+6,by+1,5,3,0xe4eaee);for(int k=0;k<4;k++){float a=fmodf(t*(wx==WX_SNOW?.8f:2.2f)+k*.27f,1);if(wx==WX_RAIN)fr_(bx_+4+k*3-a*2,by+8+a*6,1,2,0x8fc0e0);else if(wx==WX_SNOW)fr_(bx_+4+k*3+sinf(a*6),by+8+a*6,1,1,0xffffff);else if(wx==WX_WIND)fr_(bx_+2+a*8,by+9+k,6,1,0x9fb4c4);}}
   if(c>=0&&t>.6f&&t<.6f+VOL_[H0+c]+1.0f){if(t<.7f)vox(H0+c);bub2(c,x,hd-32);}break;}
  case I_LICHT:lichtprops(x,y,t);break;
  case I_KLETS:if(!klpose())TO("?",x+15,hd-6+(int)(2*sinf(ot*3)),1,0xf6d080);else if(klpose()==1)for(int k=0;k<4;k++){float a=fmodf(voxt*.6f+k*.25f,1);if(voxt>k*.2f&&a<.85f)heart(x-18+k*10+3*sinf(a*6+k),hd+4-a*22,k&1?0xf6d080:0xe86a86);}break;
  case I_OLIE:olie(x,y,t);if(!ONL_&&t>2.4f&&t<2.6f+VOL_[HCL(56)]+.9f){if(t<2.5f)vox(HCL(56));bub2(56,x,hd-17);}break;
  case I_ZEG:if(!ONL_&&t>.2f&&t<.3f+VOL_[HCL(zegk)]+1.0f){if(t<.3f)vox(HCL(zegk));bub2(zegk,x,hd-17);}break;
  case I_BRR:if(t>.3f&&t<.3f+VOL_[H0+16]+.8f){if(t<.4f)vox(H0+16);bub2(16,x,hd-17);}break;
  case I_CHILL:{int by=y-25;for(int j=0;j<20;j++){float w=10+j*.35f;for(int i=-w;i<=w;i++)if(abs(i)>3||j>5)fp(x+i,by+j,dk((((i+40)/5+j/5)&1)?0xe8d3a8:0xb0525a,1.05f-.015f*i));}for(int k=0;k<5;k++){float a=fmodf(t*.5f+k*.2f,1);fp(x-20+3*sinf(a*6+k),y-14-a*20,a<.5f?0xf6b050:0xc8603a);}if(fmodf(t,16)>12&&fmodf(t,16)<13.6f)TB_("mmm",x-14,hd-17,1,0xfff0dc);break;}
  case I_SLEEP:for(int k=0;k<3;k++){float a=fmodf(t*.32f+k/3.f,1);if(t<1.2f||a>.9f)continue;TB_(k==1?"Z":"z",x+10+a*14+2*sinf(a*7),hd+4-a*28,1,k&1?0xc8e4ff:0xfff0dc);}break;}}
#include "cosy.h"
#include "leven2.h"
/* ---- the chase: you move the marker, she does what she can ---- */
static float dux[24],duy[24],dua[24];static int dun=0;
static void dust(float x,float y,int n){for(int k=0;k<n;k++){int i=dun++%24;dux[i]=x+(hf(dun,1)-.5f)*12;duy[i]=y-1-hf(dun,2)*3;dua[i]=.001f;}}
static void cgo(int s_){cprev=cst;cst=s_;ct_=0;cvar=h2(++cnr*31+7,s_*7+3)&255;ch_=0;}
static float sgn(float v){return v<0?-1:1;}
static void chasestep(float dt){float d=mkx-gx,ad=fabsf(d),dy=mky-gy,run=0,walk=0;int mov=fabsf(mvx)+fabsf(mvy)>14;ct_+=dt;wig=fmaxf(0,wig-dt*.9f);
 if(fabsf(mvx)>30&&sgn(mvx)!=wigs){if(wigs)wig+=1;wigs=sgn(mvx);}
 for(int i=0;i<24;i++)if(dua[i]>0){dua[i]+=dt;if(dua[i]>.55f)dua[i]=0;}
 if(cst!=C_REST&&cst!=C_CATCH)chase+=dt;
 switch(cst){
 case C_REST:gv=0;if(ad>12||fabsf(dy)>5){int slept=wake_<.1f;chase=0;called=0;runt=0;cgo(C_NOTICE);if(slept)cvar=1;}break;
 case C_NOTICE:gv=0;{float du=cprev==C_CATCH?.55f:cvar%5==0?.75f:.26f;gdir=(cvar%5==0&&cprev==C_REST&&ct_<.42f)?-sgn(d):sgn(d);if(ct_>du)cgo(ad>70?C_RUN:C_WALK);}break;
 case C_WALK:walk=1;gdir=ad>2?sgn(d):gdir;gv=fminf(74,20+ct_*220);if(ad<4&&fabsf(dy)<4){if(chase>1.1f)cgo(C_CATCH);else cgo(C_REST);break;}
  if(oplay&&wig>3.4f&&ad<80){cgo(C_TEASE);break;}if(ad>84){cgo(C_RUN);break;}
  if(!mov&&chase>.9f&&ct_>.05f&&oplay){if(cvar%(oplay==2?2:3)==0&&ad>20&&ad<42)cgo(C_POUNCE);else if(cvar%3==1&&ad>32&&ad<70)cgo(C_SNEAK);}break;
 case C_RUN:run=1;gv=fminf(oplay==0?112:oplay==2?146:134,gv+dt*260);runt+=dt;if(d*gdir<0&&ad>4){if(gv>95&&oplay){if(cvar%(oplay==2?2:3)==0){cmiss=0;cgo(C_OOF);dust(gx,gy,6);}else cgo(C_SKID);}else gdir=sgn(d);break;}
  if(oplay&&wig>3.4f&&ad<90){cgo(C_TEASE);break;}if(runt>5.2f){cgo(C_TIRED);break;}if(ad>150&&chase>2.4f&&!called){called=1;cgo(C_CALL);break;}
  if((int)(gph/3.14f)!=(int)((gph+dt*19)/3.14f))dust(gx-gdir*6,gy,1);
  if(ad<46){if(!mov&&cvar%4==1&&ad>24)cgo(C_POUNCE);else if(cvar%4!=2||!oplay)cgo(C_WALK);}break; /* the rest comes in too fast and slides past */
 case C_SKID:gv*=expf(-dt*4.2f);if(gv>16)dust(gx+gdir*5,gy,((int)(ct_*30))%3==0);if(ct_>.62f||gx<27||gx>RW-23)cgo(C_HUH);break;
 case C_HUH:gv=0;if(ct_>1.35f){gdir=sgn(d);cgo(ad>110?C_RUN:C_WALK);chase+=1;}break;
 case C_OOF:gv*=expf(-dt*7);if(ct_>1.55f){gdir=sgn(d);cgo(ad>84?C_RUN:C_WALK);cvar=2;}break;
 case C_POUNCE:gv=0;gdir=ct_<.2f?sgn(d):gdir;if(ct_-dt<.2f&&ct_>=.2f){px0=gx;px1=cl(mkx+(mov?mvx*.1f:0),26,RW-22);py0=gy;ch_=mky;}if(ct_>=.2f){float a=cl((ct_-.2f)/.42f,0,1);gx=px0+(px1-px0)*a;gy=py0+(ch_-py0)*a;if(a>=1){dust(gx,gy,7);if(fabsf(mkx-gx)<11&&fabsf(mky-gy)<8){cgo(C_CATCH);cvar|=1;}else{cmiss=1;cgo(C_OOF);gv=0;}}}break;
 case C_CATCH:gv=0;if(ad>14){cgo(C_NOTICE);break;}if(ct_-dt<=.001f&&cvar%5==0)twt=0;if(ct_>(chase>5?2.0f:1.5f))cgo(C_REST);break;
 case C_TIRED:gv*=expf(-dt*8);if(ct_>1.8f){runt=0;cgo(ad>70?C_RUN:C_WALK);}break;
 case C_TEASE:gv=0;if(ct_<1.1f)gdir=sgn(d);if(ct_>2.1f){wig=0;cgo(ad<54?C_POUNCE:C_RUN);}break;
 case C_SNEAK:walk=.55f;gv=21;gdir=sgn(d);if(mov||ad>70){cgo(C_NOTICE);break;}if(ad<24)cgo(C_POUNCE);break;
 case C_CALL:gv=0;gdir=sgn(d);if(ct_>1.15f)cgo(ad>70?C_RUN:C_WALK);break;}
 if(cst!=C_POUNCE){float st=gv*dt*(tslot()==4?.8f:tslot()==0?.88f:1);if(cst==C_WALK||cst==C_SNEAK)st=fminf(st,ad);gx=cl(gx+gdir*st,26,RW-22);if(cst==C_WALK||cst==C_RUN||cst==C_SNEAK){float m=(cst==C_RUN?34:22)*dt;gy+=cl(dy,-m,m);}}
 gph+=dt*(run?19:walk==1?11:walk>0?6:0);float w=run?1.25f:walk;if(cst==C_SKID)w=0;mvs+=(w-mvs)*fminf(1,dt*12);if(mvs<.15f&&w==0)mvs=0;}
/* what each part of the chase looks like */
static void cpose(void){float t=ct_;switch(cst){
 case C_NOTICE:idley=t<.24f?-roundf(5*sinf(t/.24f*3.14f)):0;idtalk=t<.3f;break;
 case C_RUN:sway=2.4f;idtalk=((int)(ot*3)&3)==0;break;
 case C_SKID:arm=1;sway=-3.2f;idtalk=1;idlex=((int)(t*24)&1);break;
 case C_HUH:idflip=((int)(t/.3f))&1;arm=t>.6f?5:0;sway=idflip?-1.5f:1.5f;break;
 case C_OOF:if(t<.16f){arm=1;sway=4;idley=-3;}else if(t<1.2f){sit=1;idblink=t<.75f;sway=1.6f*sinf(t*12)*fmaxf(0,1-t);}else{idley=-roundf(4*sinf((t-1.2f)/.35f*3.14f));}break;
 case C_POUNCE:if(t<.2f){idley=3;arm=5;}else{float a=cl((t-.2f)/.42f,0,1);idley=-roundf(22*4*a*(1-a));arm=1;idtalk=1;}break;
 case C_CATCH:if(chase>5&&cvar%5!=0){arm=5;sway=1.2f*sinf(t*9);idtalk=(int)(t*5)&1;idblink=t>1;}else switch(cvar%5){case 0:break;case 1:arm=1;idley=-roundf(8*fabsf(sinf(t*7)));idtalk=1;break;case 2:idwave=1;idtalk=t<.7f;break;case 3:{float b=t*8;sway=2*sinf(b);idlex=roundf(2*sinf(b*.5f));arm=1;idblink=1;break;}default:arm=5;sway=1.5f;idtalk=t<.6f;}break;
 case C_TIRED:arm=5;idley=(int)(t*5)&1;idtalk=(int)(t*5)&1;idblink=t<1;sway=2.5f;break;
 case C_TEASE:if(t<1.1f){sway=2*gdir;idley=(int)(t*8)&1;}else{arm=5;idtalk=t<1.7f;idley=(int)(t*7)&1?-1:0;}break;
 case C_SNEAK:arm=2;idley=1;sway=1.5f;break;
 case C_CALL:idwave=1;idley=-roundf(5*fabsf(sinf(t*8)));idtalk=1;break;}}
static void say_(const char*w,int x,int y,u32 c){remark(w);if(!obub)return;TO(w,(int)cl(x-tlen(w,1)/2,2,W-2-tlen(w,1)),y,1,c);}
static void cprops(int x,int y){float t=ct_;int hd=sit?y-42:y-50;const u32 A_=0xfff0dc,Y_=0xf6d080;
 switch(cst){
 case C_NOTICE:if(cprev==C_CATCH)say_(cvar&1?"h\x65!":"alweer?",x,hd-17,A_);else say_(cvar%5==0&&t<.42f?"?":"!",x,hd-17,Y_);break;
 case C_SKID:say_("ho ho ho!",x,hd-17,Y_);break;
 case C_HUH:say_(t<.75f?"huh?":"o, daar!",x,hd-17,A_);break;
 case C_OOF:if(t>.16f&&t<1.2f){say_(cmiss?"mis!":"oef!",x,hd-24,Y_);for(int k=0;k<4;k++){float a=t*6+k*1.571f;int X=x+13*cosf(a),Y=hd-2+4*sinf(a);rect(X-1,Y,3,1,Y_);rect(X,Y-1,1,3,Y_);}}break;
 case C_CATCH:if(chase>5&&cvar%5!=0){say_(t<1?"pfoe...":"hebbes",x,hd-17,A_);for(int k=0;k<3;k++){float a=fmodf(t*1.4f+k*.33f,1);rect(x+(k&1?11:-12)+a*4*(k&1?1:-1),hd+6+a*16,2,3,0x9fc4d8);}}else{static const char*CW[5]={"tadaa!","hebbes!","hier!","jaaa!","makkie"};say_(CW[cvar%5],x,hd-17+idley,Y_);if(cvar%5!=4)for(int k=0;k<8;k++){float a=fmodf(t*.9f+hf(k,9),1);float A=k*.785f;int X=x+(12+a*20)*cosf(A),Y=y-26+(12+a*20)*sinf(A)*.8f;if(a<.8f&&Y<200)rect(X,Y,a<.5f?2:1,a<.5f?2:1,k&1?Y_:0xe08a96);}}break;
 case C_TIRED:say_(t<.9f?"pfff...":"wacht nou",x,hd-17,A_);for(int k=0;k<3;k++){float a=fmodf(t*1.4f+k*.33f,1);rect(x+(k&1?11:-12)+a*5*(k&1?1:-1),hd+6+a*16,2,3,0x9fc4d8);}break;
 case C_TEASE:if(t>1.1f)say_("ho eens!",x,hd-17,Y_);else say_("?",x,hd-17,A_);break;
 case C_SNEAK:say_("sst...",x,hd-17,A_);break;
 case C_CALL:say_("wacht op mij!",x,hd-17+idley,Y_);break;
 case C_RUN:if(((int)(chase*.45f)&1)&&fmodf(chase,1.1f)<.7f)say_("ik kom!",x,hd-17,A_);break;}}
/* ---- every thing in the hut has its own beginning ---- */
static const float AL_[N]={2.5f,2.2f,2.7f,2.0f,1.9f,2.7f,2.1f,2.7f,2.3f,2.8f,2.1f,3.4f,2.3f,0,2.5f};
static float ahop(float t,float a,float b,float h){return t>a&&t<b?-h*sinf((t-a)/(b-a)*3.1416f):0;}
static int abeat(float dt,float t){return actt>=t&&actt-dt<t;}
/* where she stands and which way she looks for it */
static float atarget(int k){static const signed char DX_[N]={12,-15,-8,-2,14,24,0,14,14,-6,-16,-14,-13,0,-6};return OX[k]+DX_[k];}
static void apose(void){float t=bkr?fmaxf(.25f,2.1f-actt):actt;static const signed char FL[N]={1,0,0,0,1,1,0,1,1,0,0,0,0,0,0};gdir=FL[act]?-1:1;float w=cl((t-.0f)/.3f,0,1);(void)w;
 switch(act){
 case 0:if(t<.75f){sit=t>.2f;arm=2;sway=-1.5f;}else{arm=3;idtalk=t>1.4f;idley=ahop(t,.75f,1.05f,5);}break;                 /* picks the paper off the mat, shakes it open */
 case 1:if(t<.5f){arm=1;idley=ahop(t,.1f,.5f,6);}else{arm=2;idley=-3;sway=2.5f;idblink=fmodf(t,1.1f)<.8f;idtalk=t>1.5f;}break; /* on her toes, one eye to the glass */
 case 2:arm=3;if(t<.9f)sway=2;else{idtalk=t>1.4f&&t<1.9f;sway=.6f*sinf(t*3);}break;                                      /* opens the envelope */
 case 3:if(t<.7f){arm=2;sit=t>.15f&&t<.5f;}else{arm=t<1.0f?1:0;sway=2.2f*sinf(t*9);idblink=1;}break;                      /* headphones on, head nods */
 case 4:if(t<.8f){arm=2;sway=1.5f;}else{arm=1;idley=ahop(fmodf(t,.42f),0,.42f,7);idlex=roundf(2*sinf(t*8));idtalk=1;}break;/* turns the knob and off it goes */
 case 5:if(t<.6f)arm=2;else{sit=1;arm=t<1.3f?3:0;idtalk=t>1.3f;sway=t>1.3f?1.5f:0;}break;                               /* pulls the blanket round her */
 case 6:if(t<.5f){idley=ahop(t,0,.5f,20);arm=1;}else{sit=1;idley=-13;arm=t>1.0f?4:0;idtalk=t>1.0f&&t<1.7f;}break;          /* jumps on the sofa, pats the seat */
 case 7:if(t<.5f)arm=2;else{arm=3;sway=1.2f*sinf(t*5);idtalk=0;idblink=t>1.6f;}break;                                     /* licks her pencil and writes */
 case 8:arm=t<1.3f?2:1;sway=t<1.3f?1.5f*sinf(t*16):0;if(t>=1.3f){twt=cl((t-1.3f)/1.0f,0,.999f);}break;                     /* winds the clock, it takes her along */
 case 9:if(t<1.1f){arm=1;idley=-4-(int)(t*7)%2;}else{arm=3;idley=ahop(t,1.1f,1.3f,3);idtalk=t>1.6f;}break;                 /* stretches for the top shelf */
 case 10:sit=1;arm=t<.9f?2:1;idtalk=t>1.0f;sway=t>1.0f?-1.5f:1;break;                                                    /* kneels, lifts the lid */
 case 11:arm=2;sway=4;idblink=t<1.7f;idtalk=t>1.8f;break;                                                                 /* ear against the door */
 case 12:arm=2;sway=t>.7f?3.4f:0;idblink=t>.8f;break;                                                                      /* the shell to her ear */
 case 14:arm=1;idley=t>.4f&&t<1.7f?-4-(int)(t*6)%2:0;idtalk=t>1.5f;break;}}                                               /* hangs one straight */
static void aprops(int x,int y){float t=bkr?fmaxf(.25f,2.1f-actt):actt;int d=gdir,hd=sit?y-42:y-50;const u32 A_=0xfff0dc,Y_=0xf6d080;int ox=OX[act]-(int)cam;
 switch(act){
 case 0:if(t>.75f){int w=t<1.0f?6+(t-.75f)*56:20;int by=y-34+(int)idley;fr_(x-w,by,w*2,17,0xe9dfc6);fr_(x-w,by,w*2,1,0xffffff);fr_(x,by,1,17,0xb8a888);for(int k=0;k<5;k++){fr_(x-w+3,by+3+k*3,w-6,1,k?0x9a8f7e:0x3a3230);fr_(x+3,by+3+k*3,w-6,1,0x9a8f7e);}if(t<1.1f)say_("fwap!",x,hd-17,A_);else if(t>1.4f)say_("eens kijken",x,hd-17,A_);}break;
 case 1:if(t>.6f){for(int k=0;k<7;k++){float a=fmodf(t*.7f+hf(k,1),1);int X=ox-18+hf(k,2)*36,Y=54+hf(k,3)*44;if(a<.5f){fr_(X-1,Y,3,1,0xffffff);fr_(X,Y-1,1,3,0xffffff);}}if(t>1.4f)say_("daar!",x,hd-17,Y_);}break;
 case 2:{int by=y-34;if(t<.9f){fr_(x-9,by+5,18,11,0xefe4c8);for(int i=0;i<9;i++){int h=t>.5f?-(int)((t-.5f)*18):5;fr_(x-9+i,by+5+(h>0?i*h/9:-i*-h/9),1,1,0xb8a888);fr_(x+8-i,by+5+(h>0?i*h/9:-i*-h/9),1,1,0xb8a888);}fr_(x-1,by+8,3,3,0xb0323a);}else{int h=cl((t-.9f)*50,4,22);fr_(x-9,by+8-h/2,18,h,0xfff6e0);for(int k=0;k<h/4;k++)fr_(x-6,by+11-h/2+k*4,11,1,0x7a6a80);if(t>1.3f)say_("o, van zee!",x,hd-17,A_);}break;}
 case 3:if(t>.65f){int hy=y-47,hx=x+(int)roundf(sway*d);for(int k=0;k<34;k++){float a=3.1416f*k/33;fr_(hx+11*cosf(a)-1,hy+3-12*sinf(a),2,2,k>8&&k<17?0x8a93a6:0x3c4352);}for(int e=-1;e<=1;e+=2)fr_(hx+e*11-2,hy+1,4,8,0xc8505a);if(t>.9f)notes(x,hd+8,t);}break;
 case 4:if(t<.8f){for(int k=0;k<6;k++){float a=t*9+k*1.047f;fp(ox+5+5*cosf(a),125+5*sinf(a),Y_);}say_("krrr...",ox,84,A_);}else{notes(ox,104,t*1.6f);notes(x,hd+6,t);}break;
 case 5:if(t>.55f){int by=y-26;for(int j=0;j<20;j++){float w=11+j*.35f;for(int i=-w;i<=w;i++)if(abs(i)>3||j>5)fp(x+i,by+j,dk((((i+40)/5+j/5)&1)?0xe8d3a8:0xb0525a,1.05f-.015f*i));}}for(int k=0;k<8;k++){float a=fmodf(t*.8f+hf(k,1),1);if(t>.4f)fp(ox-14+hf(k,2)*28+4*sinf(a*7),160-a*54,a<.5f?0xfccb62:0xe5682a);}if(t>1.3f)say_("sst, het begint",x,hd-17,Y_);break;
 case 6:if(t>1.0f){say_("kom zitten",x,hd-17+(int)idley,Y_);for(int k=0;k<3;k++){float a=fmodf(t*2+k*.33f,1);if(t<1.8f)fp(x+16+(k-1)*6*a,y-20-a*6,0xd8b898);}}break;
 case 7:{int by=y-31;if(t>.45f){fr_(x-12,by+4,24,14,0x8a3c4c);fr_(x-11,by+3,11,13,0xf4ead0);fr_(x+1,by+3,10,13,0xefe2c2);int n=(t-.5f)*26;for(int k=0;k<n&&k<34;k++)fp(x-9+(k%9)+(k/9&1)*0,by+6+k/9*3+(k&1),0x3b4a7a);int X=x-9+n%9,Y=by+5+cl(n/9,0,3)*3;for(int k=0;k<9;k++)fr_(X+k,Y-k,2,2,k<2?0x2a2030:k>7?0xe08a96:0xf0b040);}if(t>1.5f)say_("lief dagboek...",x,hd-17,A_);break;}
 case 8:{float sp_=t*t*4;for(int k=0;k<2;k++)for(int q=0;q<(k?6:8);q++)fp(ox+q*sinf(-sp_*(k?1:.3f)),79-q*cosf(sp_*(k?1:.3f)),0xb03030);if(t<1.3f)say_((int)(t*6)&1?"tik":"tak",ox,40,Y_);else{float a=(t-1.3f);for(int q=0;q<3;q++){float R=8+a*150-q*16;if(R>4)for(int k=0;k<90;k++){float A=k*.0698f;if(k%3)fp(ox+R*cosf(A),100+R*.8f*sinf(A),q&1?0xfff0dc:0xd98d3c);}}}break;}
 case 9:if(t<1.1f){int X=x+7,Y=y-70-(int)idley*0;fr_(X-4,Y-(t>.8f?2:0),6,15,0xb0525a);fr_(X-4,Y+3-(t>.8f?2:0),6,1,Y_);say_("bijna...",x,hd-32,A_);}else{int by=y-33;fr_(x-13,by,26,16,0x8a3c4c);fr_(x-12,by-1,12,15,0xf4ead0);fr_(x+1,by-1,11,15,0xefe2c2);for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++)if(i*i+j*j<18)fp(x-6+i,by+6+j,ns(i*.4f+3,j*.4f+8)>.5f?0x9ab060:0x4f86a8);for(int k=0;k<4;k++)fr_(x+3,by+3+k*3,7,1,0x9a8f7e);for(int k=0;k<10;k++){float a=(t-1.1f)*1.3f+hf(k,2)*.3f;if(a<1)fp(x+(hf(k,1)-.5f)*50*a,by-4-a*16+a*a*12,0xd8c8a8);}if(t>1.5f&&!bkr)say_("eens kijken",x,hd-17,Y_);}break;
 case 10:{float o=cl((t-.8f)/.4f,0,1);if(o>0){for(int j=0;j<13;j++)fr_(ox-21,131-(int)(o*10)-j*(1-o*.5f),42,1,dk(0x946a3c,1.2f-.05f*j));for(int k=-5;k<=5;k++)for(int q=0;q<46*o;q++)if(((q+k*3+(int)(t*20))&3)<2&&(B4[q&3][k&3]+.5f)/16<.8f-q*.014f)fp(ox+k*3+k*q*.11f,142-q,k&1?0xfff2c0:0xf6c040);say_("oooh!",x,hd-19,Y_);}else{int j=(int)(t*18)&1;fr_(ox-4+j,142,9,10,0xffe8a0);say_("krak",x,hd-17,A_);}break;}
 case 11:for(int k=0;k<3;k++){float a=fmodf(t*1.2f+k*.33f,1);if(t<1.7f)for(int m=-7;m<=7;m++)fp(ox-10-a*12*cosf(m*.12f)*1,140+m*(1+a),a<.6f?0xfff0dc:0x8a7a70);}say_(t<.6f?"sst...":t<1.7f?((int)(t*4)&1?"klik":"klak"):"hm, welke code?",x,hd-17,t<1.7f?A_:Y_);break;
 case 12:{int X=x+12*d+(int)sway,Y=y-42;if(t<.7f)Y=y-30-t*17;for(int a=0;a<120;a++){float A=a*.06f,q=6-a*.045f;fr_(X+q*.6f*cosf(A),Y+q*.6f*sinf(A),2,2,mix(0xf0b0a0,0xfff0dc,.5f+.5f*sinf(A*3)));}if(t>.8f)for(int k=0;k<4;k++){float a=fmodf(t*.7f+k*.25f,1);for(int i=-9;i<=9;i++)fp(X+14+a*46+i,Y+3*sinf(i*.6f+t*6)+k*5-8,a<.6f?0x9fc4d8:0x5f8aa6);}if(t>1.0f)say_("de zee!",x,hd-17,Y_);break;}
 case 14:{int X=ox+6,Y=84+(t<1.7f?(int)(2*sinf(t*9)):0);float tl_=t<1.7f?.35f*cosf(t*4):0;fr_(X-1,Y-1,18,15,0x8a6a48);for(int j=0;j<13;j++)for(int i=0;i<16;i++)fp(X+i,Y+j+i*tl_,(i<2||i>13||j<2||j>9)?0xf6eeda:0x4f86a0);disc(X+8,Y,2,2,(const u32[]){0x8a1c24,0xd63a3a,0xff8a80},3,1,1);say_(t<1.7f?"nog iets...":"zo, recht!",x,hd-19,t<1.7f?A_:Y_);break;}}}
/* flat ring on the floor, turning */
static void marker(int x,int y){int caught=cst==C_REST||cst==C_CATCH;float mv=cl(fabsf(mvx)/150,0,1);for(int j=-9;j<=9;j++)for(int i=-22;i<=22;i++){int X=x+i,Y=y+j;if(X<0||X>=W||Y<166||Y>=202)continue;float a=i/(12.5f+mv*3),b=j/(4.8f-mv*.5f),d=sqrtf(a*a+b*b);float th=(B4[Y&3][X&3]+.5f)/16;if(d>.80f&&d<1.06f){float an=atan2f(b,a)+ot*(caught?1:2.6f);int on=fmodf(an+12.566f,1.0472f)<.72f;put(X,Y,on?0xfff2a0:0xe0a030);}else if(d<=.80f){if(th<(caught?.30f:.52f))put(X,Y,0xf6c840);}else if(d<1.5f&&th<(1.5f-d)*.9f){u8*z=fb[Y][X];z[0]=cl(z[0]*1.25f+34,0,255);z[1]=cl(z[1]*1.2f+24,0,255);}}
 if(cst==C_CATCH&&ct_<.5f){float R=1+ct_*4;for(int k=0;k<60;k++){float a=k*.1047f;int X=x+15*R*cosf(a),Y=y+5.4f*R*sinf(a);if(X>=0&&X<W&&Y>166&&Y<202&&(k&1))put(X,Y,0xfff2a0);}}
 if(!caught)for(int j=0;j<5;j++)rect(x-4+j,y-20+j+(int)(2*sinf(ot*6)),9-2*j,1,0xfff2a0);}
#include "hut2.h"
static void vmenu(void);
#include "radio.h"
#ifdef ONLINE
static void lantaarn(void);static void bezoek(float dt);static float hvt=-1;
#else
enum{hvt=-1};
#endif
static int gop=-1,stay_=0,asked=0; /* error.online: what she does when she is there, that she stays, and that somebody asked for it */
/* leven.h in the hut: a word about the song, the last of the dust, and off to the window when the sky lights up */
static void leven_home(int v,float dt){static float stil=0;static int zm=0,zn=0,vol=0;stil=v||menu||hi>=0||act>=0||iris<1?0:stil+dt;int vrij=stil>.8f&&klq<0&&!krs&&hvt<0&&!lcall&&!groove_;
 if(wegd>=3){int n=stoffig();if(n>8)vol=1;if(vol&&n<=3&&!schoon){schoon=1;for(int i=0;i<56;i++)stv[i]=fminf(stv[i],.01f);if(cst==C_REST&&act<0&&!krs){istop();zegk=47;istart(I_ZEG);}}}
 if(vrij&&(mzei&1)&&zm!=clockday&&bgs){zm=clockday;mzei=0;istop();zegk=48;istart(I_ZEG);}
 if(vrij&&mnee&&zn!=clockday){zn=clockday;istop();zegk=49;istart(I_ZEG);}if(vrij)mnee=0;
 if(nwz&&act<0&&!krs&&iris>=1&&!menu){nwz=0;if(!ONL_){istop();hq[0]=28;hn=1;hi=0;hit=0;zeif=clockday;}}
 if(vuur_()>.3f&&stil>4&&!lokt&&!krs&&hvt<0&&stay_==0){lokt=1;if(near_()!=1){istop();mkx=OX[1]+24;mky=186;mvx=mvy=0;}}}
#include "kat.h"
#include "vogel.h"
#include "licht.h"
#include "klets.h"
static int kat_mag(void){return !kop&&fabsf(gy-ky)<24&&vuur_()<=.3f;}
static const int by_denk=100;static int denk_=0;static float denkt_=0; /* she thinks: 1 for a moment, 2 a finger at her chin, 3 a sip of tea, 4 she strokes Clover */
static int klpose(void){return klq<0||klp==KP_VRAAG?0:kla>0?1:2;}
/* she waits until he is there; the ball; and what the buttons can do with him */
static void kat_home(int v,float dt){if(idl==I_CAT){if(idt<.05f)roept_=fabsf(kx-gx)>34;if(!katbij()&&idt>2.2f&&idt<8){static float w=0;if(idt<2.25f+dt)w=0;w+=dt;idt=w>9?11:2.2f;}}if(idl==I_BAL){bal_gooi(idt,dt);if(bal==1&&idt>4.5f)idt=4.5f;if(bal==2&&idt>5.2f&&idt-dt<=5.2f&&!ONL_&&!menu){zegk=74;istart(I_ZEG);}}
 if(!v&&!ktip&&act<0&&!krs&&hi<0&&klq<0&&katdicht(46)&&!menu){ktip=1;khint=0;}}
static void home(float dt){for(int i=0;i<5;i++){float d=rw_[i]-rn_[i];rn_[i]=fabsf(d)<.01f?rw_[i]:rn_[i]+d*fminf(1,dt*1.6f);}int act_=!menu&&iris>=1&&act<0&&!krs;if(gop>=0&&act_){if(held[K_R]||held[K_L]||held[K_U]||held[K_D])gop=-1;else if(cst==C_REST&&fabsf(gx-mkx)<14){int p=gop;gop=-1;istop();asked=1;if(p>=200){stand_=1;p-=200;}if(p>=100){cozk=cozl=p-100;ictx=p<103?6:5;istart(I_COZY);}else if(p)istart(p);}}if(asked&&!idl&&gop<0)asked=0;if(krs&&!menu&&iris>=1&&dt>0)krstep(dt);{float ax=act_?held[K_R]-held[K_L]:0,ay=act_?held[K_D]-held[K_U]:0;if(lstep>0&&act_&&ax==0&&ay==0){ax=lstep*lsdir;
#ifdef ONLINE
 if(mkx<70)lsdir=1;else if(mkx>RW-70)lsdir=-1;
#endif
 }mvx+=cl(ax*158-mvx,-900*dt,900*dt);mvy+=cl(ay*46-mvy,-400*dt,400*dt);mkx=cl(mkx+mvx*dt,26,RW-22);mky=cl(mky+mvy*dt,178,196);}
 int v=fabsf(mvx)+fabsf(mvy)>3||cst!=C_REST||act>=0||krs;
 wake_+=dt;if(v||menu||iris<1||hi>=0||(lcall&&idl!=I_COZY&&!asked&&near_()!=5&&near_()!=6)||hvt>=0){if(idl&&!((idl==I_CHILL||idl==I_COZY||asked)&&!v&&hvt<0))istop();iall=igap=0;if(v){ictx=-1;stand_=0;if(cst!=C_CATCH&&act!=8)twt=-1;}}
 else if(idl){idt+=dt;iall+=dt;if(idt>IL[idl]){idl=0;igap=0;}}else{iall+=dt;igap+=dt;if(igap>(near_()==5||near_()==6?1.1f:icnt?2.4f:3.4f)&&twt<0&&klq<0)ipick(near_());}
 if(twt>=0&&act<0){twt+=dt/1.5f;if(twt>1)twt=-1;}
 if(late>0)late-=dt;
 kat_stap(dt);kat_home(v,dt);leven_home(v,dt);klets_home(dt);licht_home(dt);
 if(act>=0&&!menu&&iris>=1){if(idl)istop();float tx_=atarget(act),d=tx_-gx;if(act==13){int a=act;act=-1;gy=188;openapp(a);a_intro();return;}
  if(actt<=0&&fabsf(d)>2){gdir=sgn(d);gx+=gdir*fminf(80*dt,fabsf(d));gph+=dt*11;mvs+=(1-mvs)*fminf(1,dt*12);}
  else{mvs=0;gph=0;actt+=dt;static const float BT[N][2]={{.75f,1.4f},{.5f,1.5f},{.5f,.95f},{.65f,1},{.3f,.8f},{.6f,1.3f},{.45f,1.1f},{.5f,1.6f},{.4f,1.3f},{1.1f,1.6f},{.4f,.85f},{.7f,1.2f},{.7f,1.1f},{9,9},{.5f,1.45f}};
   if(abeat(dt,BT[act][0]))play(act==8||act==11?S_BLIP:S_PAGE);if(abeat(dt,BT[act][1]))play(act==11||act==8?S_BLIP:S_OPEN);
   if(bkr){if(actt>2.3f){act=-1;bkr=0;gdir=1;mkx=gx;}}else if(actt>AL_[act]){int a=act;act=-1;twt=-1;gdir=1;mkx=gx;if(a==0&&h2((int)(nowm*3)+DAY_NUM,icnt+7)%2){krs=1;krp=0;krt=0;krk=5+h2((int)nowm+DAY_NUM,3)%2;if(!seen[0]){seen[0]=1;nseen++;}leer_ding(0);}else go(a);}}}
 else if(act_&&!stay_)chasestep(dt);
 {float mid=fabsf(mkx-gx)<196?(mkx+gx)*.5f:mkx-sgn(mkx-gx)*98;float want=cl(mid-120+cl(mvx*.10f,-14,14)+llook,0,RW-W);cam+=(want-cam)*fminf(1,dt*5);cam=cl(cam,mkx-W+20,mkx-20);cam=cl(cam,0,RW-W);if(fabsf(want-cam)<.4f)cam=want;}
 room();int n=near_();
 for(int i=0;i<N;i++){int X=OX[i]-(int)cam;if(X<-10||X>W+10)continue;if(i==n||!seen[i]){static const int TY[N]={84,34,104,108,90,58,54,116,46,54,108,96,108,60,64};int y=TY[i]-12+(int)(2*sinf(ot*4+i));if(i==n){for(int j=0;j<6;j++)rect(X-5+j,y+j,11-2*j,1,0xfff2c0);}else{rect(X-1,y+2,3,1,0xf6d080);rect(X,y+1,1,3,0xf6d080);}}}
 int gsx=(int)gx-(int)cam,fy=(int)gy;if(act<0)marker((int)mkx-(int)cam,(int)mky);
 droomt_=fmaxf(0,droomt_-dt);momt_=fmaxf(0,momt_-dt);draait_=fmaxf(0,draait_-dt);wakt_=fmaxf(0,wakt_-dt);{float d_=beeldn_-beeld_;beeld_+=d_>0?fminf(d_,dt*.22f):fmaxf(d_,-dt*.34f);}
 int lig=cst==C_REST&&act<0&&!krs&&idl==I_COZY&&idt>0;if(!lig&&cozo>0)cozo=fmaxf(0,cozo-dt*4.5f);
 const int id0_=idl;const float it0_=idt;const int denkt=denk_>0&&cst==C_REST&&act<0&&!krs&&!lig&&!v;if(denkt){denkt_+=dt;if(denk_==3){idl=I_TEA;idt=.5f+fmodf(denkt_,2.2f);}else idl=0;}
 ipose();if(denkt&&denk_!=3){if(denk_==4&&katdicht(34)){arm=4;idflip=(kx<gx)!=(gdir<0);sit=1;}else if(denk_==1)sway=1.2f*sinf(ot*2.1f);else{arm=7;opkijk=fmodf(denkt_,3.1f)<2.2f;sway=-1.1f+.5f*sinf(ot*1.5f);}}int jump=0;if(cst!=C_REST){idlex=idley=idtalk=idwave=sway=0;sit=arm=idflip=idblink=0;cpose();}if(act>=0){idlex=idley=idtalk=idwave=sway=0;sit=arm=idflip=idblink=0;if(actt>0)apose();}if(krs)krpose();jump=idley<-2?-idley/3:0;if(!lig&&cozo>0){idlex+=cozx*cozo;idley+=cozy_*cozo-22*cozo*(1-cozo);}if(lig&&cozk<3)jump=22;
 kat_teken((int)cam,0,dt);
 for(int j=-3;j<=3;j++)for(int i=-13+jump/2;i<=13-jump/2;i++)if(i*i/169.f+j*j/9.f<1&&gsx+i>=0&&gsx+i<W&&fy+j<202&&((i+j)&1)){u8*p=fb[fy+j][gsx+i];p[0]*=.45f;p[1]*=.45f;p[2]*=.5f;}
 for(int k=0;k<24;k++)if(dua[k]>0){float a=dua[k]/.55f;int R=1+a*4,X=dux[k]-cam,Y=duy[k]-a*7;for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++)if(i*i+j*j<=R*R&&(B4[(Y+j)&3][(X+i)&3]+.5f)/16<.8f*(1-a)&&X+i>=0&&X+i<W&&Y+j<202)put(X+i,Y+j,0xd8b898);}
 int talking=hi>=0;if(lig)cozydraw(gsx,fy,fmodf(ot,3.7f)<.13f,(lcall?llvl>.05f&&sinf(ot*21)>-.55f:voxt<voxl&&sinf(ot*19)>-.2f));else{glovia(floorf(gph*2)/2,fminf(mvs,1.25f),twt,(talking&&hi==0&&!v)||idwave?1:0,fmodf(ot,3.7f)<.13f||idblink,mvs>.2f||cst==C_SKID,(llvl>.05f&&(lcall||hvt>=0)?sinf(ot*21)>-.55f:hvt>=0?0:voxt<voxl?sinf(ot*19)>-.2f:idtalk&&!osay));blit(gsx-36+idlex,fy-66+idley,1,(cst==C_REST&&idl==I_WARM?idflip:cst==C_REST&&idl==I_CAT?0:(gdir<0)^idflip),1,(int)gx);if(krs)krprops(gsx+idlex,fy+idley);else if(act>=0){if(actt>0)aprops(gsx+idlex,fy);}else if(cst==C_REST){iprops(gsx+idlex,fy);if(denkt)for(int k=0;k<3;k++){float a=fmodf(ot*1.5f-k*.22f+9,1);int u=a<.35f?(int)(3*sinf(a*8.97f)):0;fr_(gsx-6+k*5,(sit?fy-48:fy-61)-u,3,3,0x24141c);fr_(gsx-6+k*5,(sit?fy-48:fy-61)-u,2,2,a<.5f?0xfff2c0:0xd6a24a);}}else if(hi<0)cprops(gsx+idlex,fy);}sit=arm=0;sway=0;opkijk=0;if(denkt){idl=id0_;idt=it0_;}
if(lig&&denk_>0)for(int k=0;k<3;k++){float q=fmodf(ot*1.5f-k*.22f+9,1);int u=q<.35f?(int)(3*sinf(q*8.97f)):0,y=(cozk<3?by_denk:fy-48)-u;fr_(gsx-6+k*5,y,3,3,0x24141c);fr_(gsx-6+k*5,y,2,2,q<.5f?0xfff2c0:0xd6a24a);}
kat_teken((int)cam,1,dt);if(!lig)nachtlicht(gsx+idlex,fy+idley);
#ifdef ONLINE
 lantaarn();bezoek(dt);
#endif
 /* top line */
 if(krs==2&&krt<4){const char*z="A meelezen  < > pagina  B stop";TO(z,(W-tlen(z,1))/2,18,1,0xf6d080);}
 else if(khint<4.5f&&!krs){char z[64];snprintf(z,sizeof z,"Y aai Clover   X bal");TO(z,(W-tlen(z,1))/2,18,1,0xf6d080);}
 else if(bgs&&bgm<3.5f){char z[64];if(bgp)sprintf(z,"Start: %s verder",bgs==P_SONG?"lied":bgs==P_POD?"podcast":"radio");else if(bgs==P_SONG)sprintf(z,"lied speelt door, Start pauze");else snprintf(z,sizeof z,"%.40s",bgs==P_POD&&podon>=0?pod[podon]:rname());int n=strlen(z);while(n&&tlen(z,1)>226)z[--n]=0;TO(z,(W-tlen(z,1))/2,18,1,0xf6d080);}else if(bgs&&!bgp){for(int k=0;k<3;k++)fr_(113+k*5,8-(int)(5*fabsf(sinf(ot*(4+k)+k))),3,2+(int)(5*fabsf(sinf(ot*(4+k)+k))),0xf6d080);}
 if(bgs==P_SONG&&!bgp&&bgm>=3.5f&&!krs&&vvoc()>0&&!lsong)for(int i=0;i<NLY;i++)if(bgt>=LY[i].a&&bgt<LY[i].b){const char*z=LY[i].s;int n=strlen(z);char a[80];if(tlen(z,1)<230){TO(z,(W-tlen(z,1))/2,18,1,0xb8dcf0);break;}int k=n/2;while(k<n&&z[k]!=' ')k++;if(k>78)k=78;memcpy(a,z,k);a[k]=0;TO(a,(W-tlen(a,1))/2,16,1,0xb8dcf0);if(k<n)TO(z+k+1,(W-tlen(z+k+1,1))/2,33,1,0xb8dcf0);break;}
 {char s[24];TO(NAME_,5,-1,1,0xf6d080);sprintf(s,"%d/%d",nseen,N);TO(s,W-5-tlen(s,1),-1,1,0xffe8c8);}
 if(fst==F_OUD&&nowm>1439.82f){char s[8];int k=ceilf((1440-nowm)*60);snprintf(s,sizeof s,"%d",k<1?1:k);title(s,4,-1,60,0xfff2c0,1);}
 if(krs==2&&reading())cappanel(mt);else if(hi>=0)lines(hq[hi]);else if(klq>=0)klpaneel();
 else{rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);if(krs){TC(krs==1?"even gaan zitten...":"De Offline",211,1,0xf6d080);}else if(bkr){TC("Mini-documentaire",202,1,0xf6d080);TC("terug op de plank",220,1,0xb89a88);}else if(act>=0){TC(ON_[act],202,1,0xf6d080);TC("B toch niet",220,1,0x8a6a70);}else if(n>=0){int ok=there();TC(ON_[n],202,1,ok?0xfff0dc:0xa08a84);if(ok&&wegd_(n))TC("liet je thuis",220,1,0x8a6a70);else if(ok){TC(n==klaar?"ligt al voor je klaar":n==nieuw?GN_[n][gr[n]>1]:OS_[n],220,1,n==klaar||n==nieuw?0xf6c050:0xb89a88);T("A",W-15,202,1,((int)(ot*3)&1)?0xffc0c8:0xe08a96);}else TC(late>0?"wacht, ze is er nog niet!":"Glovia komt eraan...",220,1,late>0?0xf6c050:0x7a6660);}else TC("schuif de gele stip",211,1,0xb89a88);if(guide){if(cam>4)T("<",5,211,1,0xd6a24a);if(cam<RW-W-4)T(">",W-13,(n>=0)?220:211,1,0xd6a24a);}}
}
#include "vraag.h"
#include "vraag2.h"
#include "brief.h"
static const char*wvraag(int i){static char b[80];if(i<0||i>=NWQ)return "";snprintf(b,sizeof b,"%s%s%s",WQ[i].q[0],WQ[i].q[1]?" ":"",WQ[i].q[1]?WQ[i].q[1]:"");return b;}
#include "day/tm.h"
#include "day/dc.h"
static float tfree(float t){for(int i=0;TMFREE[i][0]>=0;i++)if(t>=TMFREE[i][0]&&t<TMFREE[i][1])return TMFREE[i][1];return t;}
static int cover_(int x0,int y0,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)put(x0+i,y0+j,dk(0x8a3c4c,(i<4||j<3?1.25f:i>w-4||j>h-4?.7f:1.f)+.12f*(ns(i*.3f,j*.3f)-.5f)));if(w>70){int cx=x0+w/2,cy=y0+h/2-8;for(int k=0;k<4;k++){rect(x0+7,y0+7+k*(h-15)/3*0,w-14,1,0xd6a24a);rect(x0+7,y0+h-8,w-14,1,0xd6a24a);}for(int j=-17;j<=17;j++)for(int i=-17;i<=17;i++){float d=i*i+j*j;if(d<290)put(cx+i,cy+j,d>250?0xd6a24a:ns(i*.16f+3,j*.16f+8)>.5f?0x9ab060:0x4f86a8);}T("wonderlijk",cx-tlen("wonderlijk",1)/2,cy+22,1,0xf6d080);}return 0;}
/* the end: the picture is a page of a book, she closes it and takes it away */
static void docend(float t){for(int y=0;y<202;y++)for(int x=0;x<W;x++)put(x,y,rp(BRK,7,2.6f+(ns(x*.03f,y*.4f)-.5f)*1.6f+1.4f*expf(-((x-120)*(x-120)+(y-90)*(y-90))/8000.f),x,y));
 float a=ss(0,.7f,t),c=ss(.8f,1.5f,t);int pw=106,ph=138,X=122,Y=30;if(t<1.5f){int hop=0;
  if(c<.5f){for(int j=0;j<ph;j++){int w=pw*(1-c*2);for(int i=0;i<w;i++)put(X-1-i,Y+j-(int)(c*2*i*.10f),rp(SEP,12,9.6f-(i<8?(8-i)*.35f:0)-c*3,i,j));}if(c<.05f)for(int k=0;k<9;k++)rect(X-pw+14,Y+20+k*12,60+(int)(26*hf(k,3)),2,0xb8a088);}
  rect(X-2,Y-3,pw+6,ph+6,0x6a2a38);for(int j=0;j<ph;j++)for(int i=0;i<pw;i++)put(X+i,Y+j,rp(SEP,12,9.9f-(i<8?(8-i)*.35f:0),i,j));for(int j=0;j<82;j++)for(int i=0;i<96;i++)memcpy(fb[Y+12+j][X+5+i],dsnap[j*201/81][i*239/95],3);for(int k=0;k<3;k++)rect(X+8,Y+102+k*10,k==2?50:88,2,0xb8a088);
  if(c>=.5f){int w=(pw+4)*(c*2-1);cover_(X-1,Y-3,w,ph+6);}
  if(a<1){float k=1/(1-a*.6f);int x0=(X+5)*a,y0=(Y+12)*a,w=240-(240-96)*a,h=202-(202-82)*a;(void)k;for(int j=0;j<h;j++)for(int i=0;i<w;i++)memcpy(fb[y0+j][x0+i],dsnap[(int)(j*202/h)][(int)(i*240/w)],3);}(void)hop;}
 else{float u=t-1.5f,l=ss(.7f,1.5f,u);int oy=l*190;cover_(X-1-(int)(l*40),Y-3+oy,pw+4,ph+6);if(u<.35f)for(int k=0;k<14;k++){float z=u/.35f;rect(X-10+hf(k,1)*130,Y+ph+4-z*18*hf(k,2),2,2,0xd8c8a8);}}
 {float u=t-.55f;int gx_=t<.8f?52:52+(int)(30*ss(.8f,1.4f,t));sit=arm=0;sway=0;arm=t>.7f&&t<1.6f?2:t>=1.6f?1:0;int up=t>1.5f&&t<1.9f?8*sinf((t-1.5f)/.4f*3.14f):0;if(u>0){glovia(0,0,-1,0,fmodf(ot,3)<.13f,0,t>1.7f&&t<2.4f&&sinf(ot*19)>0);blit(gx_-72,66-up+(int)(ss(2.4f,3.1f,t)*150),2,0,0,0);}arm=0;}
 rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC("Einde. Terug op de plank ermee.",203,1,0xfff0dc);TC("A nog een keer   B terug",220,1,0xd6a24a);}
/* the old page goes over; Glovia runs along with its edge */
static void docturn(float t){float u=ss(0,1,t/.95f);if(ddir<0)u=1-u;float bend=30*sinf(u*3.1416f);int e0=250-u*290;
 for(int y=0;y<202;y++){int e=e0+(int)((y-100)*.10f*sinf(u*3.1416f)),w=10+bend;for(int x=0;x<W;x++){if(x<e)memcpy(fb[y][x],ddir>0?dsnap[y][x]:fb[y][x],3);else if(x<e+w){float a=(x-e)/(float)w;put(x,y,rp(SEP,12,(a<.12f?6.5f:10.2f-3.2f*a)+((y%9)==4&&a>.2f&&a<.85f?-1.2f:0),x,y));}else{if(ddir<0)memcpy(fb[y][x],dsnap[y][x],3);if(x<e+w+12){u8*q=fb[y][x];float k=.5f+.5f*(x-e-w)/12.f;q[0]*=k;q[1]*=k;q[2]*=k;}}}}
 int X=e0+14+bend*.7f;sit=0;arm=0;sway=2.2f;glovia(floorf(ot*19)/2,1.2f,-1,0,0,1,0);blit(X-36,134,1,ddir>0,0,0);sway=0;}
static void docu(float dt){if(dend>0){float o=dend;dend+=dt;if(o<1.45f&&dend>=1.45f)play(S_BACK);docend(dend);if(dend>2.75f&&next<-1){bkr=1;act=9;actt=0;gx=mkx=atarget(9);gy=mky=188;gdir=-1;cst=C_REST;twt=-1;idl=0;go(-1);}return;}
 if(!dpau)dcat=mt>DTOT-4||mt<4?0:mt;if(mt>DTOT-.8f&&!dpau){dend=.001f;play(S_PAGE);docend(0);return;}
 int p=dpart(mt);float t=mt;if(dlastp>=0&&p!=dlastp){dturnt=0;ddir=p>dlastp?1:-1;}dlastp=p;dturnt+=dt;if(dpau&&t-DS[p]<1.7f)t=DS[p]+1.7f; /* a still that shows the part, not its fade-in */
 SIGN=1;dc_draw(t);SIGN=0;if(dturnt<.95f)docturn(dturnt);else memcpy(dsnap,fb,sizeof fb);cappanel(mt);
 float bar=dpau?1:cl((1.7f-dkey)/.4f,0,1);
 if(dpau){for(int y=0;y<202;y++)for(int x=0;x<W;x++){u8*q=fb[y][x];q[0]*=.62f;q[1]*=.62f;q[2]*=.66f;}
  for(int j=-26;j<=26;j++)for(int i=-26;i<=26;i++){int d=i*i+j*j;if(d<620)put(120+i,98+j,d>520?0xfff0dc:0x241620);}
  for(int i=0;i<22;i++)for(int j=-(11-i/2);j<=11-i/2;j++)put(112+i,98+j,0xfff2c0);
  for(int s=0;s<2;s++){if(s?p==DN-1:p==0)continue;int X=s?186:54;for(int g=0;g<2;g++)for(int i=0;i<9;i++)for(int j=-(8-i);j<=8-i;j++)put(s?X+g*8+i:X-g*8-i,98+j,0xfff0dc);}
  rect(0,202,W,34,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(DNM[p],202,1,0xfff0dc);TC("A speel   < deel >   B terug",218,1,0xd6a24a);}
 else if(bar>.05f&&mt<DTOT-.8f){int px=dkey<.55f;if(px&&mt>.3f)for(int j=-16;j<=16;j++)for(int i=-16;i<=16;i++){if(i*i+j*j<250&&(B4[j&3][i&3]+.5f)/16<1.5f-dkey*2.4f)put(120+i,98+j,(i>-7&&i<8&&abs(j)<9-abs(i)*(i>0)*0&&(j<0?-j:j)<=(7-i)*.62f+.5f)?0xfff2c0:0x241620);}}
 if(bar>.3f&&mt<DTOT-.8f){char s[8];sprintf(s,"%d/%d",p+1,DN);TO(s,W-6-tlen(s,1),dpau?1:182,1,0xf6d080);if(!dpau){rect(0,202,W,34,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(DNM[p],202,1,0xfff0dc);TC("A pauze   < deel >   B terug",218,1,0xd6a24a);}}
 for(int x=0;x<W;x++)for(int y=236;y<240;y++)put(x,y,0x263148);for(int k=0;k<DN;k++){int a=DS[k]/DTOT*240,b=DS[k+1]/DTOT*240,f=cl(mt/DTOT*240,a,b);rect(a,236,f-a,4,0xd98d3c);rect(b-1,236,1,4,0x0c0a10);if(k==p)rect(a,236,b-a-1,1,0xf6d080);}
}
static void tmach(float dt){if(tpau){AMB+=dt;float e=tfree(mt);if(tvt<e)tvt=fminf(tvt+dt,e);if(mt>TTOT-1.6f)tvt=TTOT-1.6f;}else if(tvt<mt||tvt-mt>4.2f)tvt=mt;
 SIGN=1;tm_draw(fminf(tvt,TTOT-.1f),tvt+AMB);SIGN=0;panel(mt,TTOT);int p=tpart(mt);float bar=tpau?1:cl((1.9f-dkey)/.4f,0,1);
 if(bar>.3f&&mt<TTOT-1){char c[8];sprintf(c,"%d/%d",p+1,TN_);int w=tlen(c,1);TO(c,W-6-w,1,1,0xf6d080);if(tpau){rect(W-19-w,6,3,9,0xfff0dc);rect(W-14-w,6,3,9,0xfff0dc);}rect(0,202,W,34,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(TNM[p],202,1,0xfff0dc);TC(tpau?"A verder   < deel >   B terug":"A pauze   < deel >   B terug",218,1,0xd6a24a);}
 for(int x=0;x<W;x++)for(int y=236;y<240;y++)put(x,y,0x263148);for(int k=0;k<TN_;k++){int a=TS[k]/TTOT*240,b=TS[k+1]/TTOT*240,f=cl(mt/TTOT*240,a,b);rect(a,236,f-a,4,0xd98d3c);rect(b-1,236,1,4,0x0c0a10);if(k==p)rect(a,236,b-a-1,1,0xf6d080);}}
static void sw(int x,int y,u32 c){rect(x,y,16,12,0x120a10);if(c){rect(x+1,y+1,14,10,c);rect(x+1,y+1,14,2,dk(c,1.2f));rect(x+1,y+9,14,2,dk(c,.75f));}else for(int i=2;i<13;i++){put(x+i,y+1+i*9/13,0xe05a6a);put(x+i+1,y+1+i*9/13,0xe05a6a);}}
static void arrows(int x0,int x1,int y){int b=(int)(ot*3)&1;for(int j=-4;j<=4;j++){int w=5-abs(j);rect(x0+abs(j)-b,y+j,w,1,0xf6d080);rect(x1-w+5-abs(j)+b-w+w,y+j,w-0,1,0xf6d080);}}
static void mrowd(int i,int y,int x,int w,const char*l,const char*v,int more){int on=msel==i;if(on){rect(x,y,w,20,0x6d3a52);rect(x,y,3,20,0xf6d080);}T(l,x+9,y,1,on?0xfff0dc:0xc8a8a0);if(v)T(v,x+w-8-tlen(v,1),y,1,on?0xf6d080:0xb89a88);if(more)for(int j=-4;j<=4;j++)rect(x+w-14,y+10+j,5-abs(j),1,on?0xf6d080:0x8a6a70);}
/* what plays behind it all: the first row of the options */
static const char*achterwat(char*b){static const char*L_[4]={"Ochtendlied","Middaglied","Avondlied","Nachtlied"};if(bgs==P_RAD&&rcur()>=0){rfit(b,24,rname(),130);return b;}snprintf(b,24,"%s",bgs==P_POD?"Podcast":bgs==P_RAD?"Radio":bgs==P_SONG?L_[lsong]:"Muziek");return b;}
static void achtergrond(void){if(!bgs){bgs=P_SONG;bgp=0;}else bgp^=1;if(app==13&&iv<0)rpau=bgp;bgm=9;play(S_BLIP);}
static void drawmenu(float dt){if(mpg==M_TYP){brief_teken(dt);return;}if(mpg==M_STUUR){stuur_teken(dt);return;}mt_+=dt;for(int y=0;y<H;y++)for(int x=0;x<W;x++){u8*z=fb[y][x];z[0]=z[0]*.22f+8;z[1]=z[1]*.18f+4;z[2]=z[2]*.22f+10;}
 rect(8,6,224,228,0x5a3a48);rect(10,8,220,224,0x241620);rect(10,8,220,26,0x3a2430);rect(10,34,220,1,0xd6a24a);
 static const char*TT_[12]={"Opties","Glovia","Uiterlijk","Geluid","Beeld","Voortgang","Sluit app","Volume","Licht en vuur","","Beta: geluidslink",""};T(TT_[mpg],20,11,1,0xf6d080);if(mpg==M_GLO||mpg>=M_SND)T("Opties",222-tlen("Opties",1),11,1,0x8a6a70);if(mpg==M_LOOK)T("Opties - Glovia",222-tlen("Opties - Glovia",1),11,1,0x8a6a70);
 const char*F_="A kies   B terug";
 if(mpg==M_MAIN){char ab[24];const char*aw=achterwat(ab);static const char*R_[9]={0,"Typ iets voor later","Glovia","Licht en vuur","Geluid","Beeld","Voortgang",ONL_?"Sluit app":"Beta: geluidslink","Sluit app"};static const char*D_[9]={0,"Glovia neemt het mee","uiterlijk en gedrag","lampen, kaars, haard, gordijn","aan, uit en klikjes","helderheid en gids","wat je al hebt bekeken",ONL_?"terug naar de FunKey":"alles als geluid naar je telefoon","terug naar de FunKey"};int mh=ONL_?17:15;for(int i=0;i<MN[0];i++){if(i)mrowd(i,34+i*mh,14,212,R_[i],0,1);else mrowd(0,34,14,212,aw,!bgs?"uit":bgp?"pauze":"speelt",0);}rect(14,173,212,1,0x3a2430);TC(msel?D_[msel]:!bgs?"A zet het lied op":bgp?"A laat het verder spelen":"A zet het op pauze",180,1,0xb89a88);F_="A open   B sluit";}
 if(mpg==M_GLO){static const char*P_[3]={"rustig","speels","druk"};mrowd(0,42,14,212,"Uiterlijk",0,1);mrowd(1,66,14,212,"Achter de stip aan",P_[oplay],0);mrowd(2,90,14,212,"Praatwolkjes",obub?"aan":"uit",0);mrowd(3,114,14,212,"Kletsen",klm==0?"soms":klm==1?"vaak":"uit",0);static const char*D_[4]={"haar, jurk, strik en ogen","ze loopt en vangt netjes","de woorden boven haar hoofd",ONL_?"alleen op de FunKey":"ze vraagt iets: L ja, R nee"};TC(msel==1?oplay==0?"ze loopt netjes naar je toe":oplay==1?"ze rent, glijdt en springt":"ze mist en valt veel vaker":D_[msel],176,1,0xb89a88);F_=msel?"< > wijzig   B terug":"A open   B terug";}
 if(mpg==M_LOOK){static const char*R_[7]={"Haar","Kapsel","Jurk","Stof","Strik","Ogen","Verras me"};static const char*CU[4]={"los","kort","knot","vlecht"},*PA[4]={"effen","stip","streep","ruit"};
  for(int i=0;i<7;i++){int y=40+i*23;mrowd(i,y,12,126,R_[i],i==L_CUT?CU[lk[1]]:i==L_PAT?PA[lk[3]]:0,0);if(i==0||i==2||i==4||i==5)sw(114,y+4,i==0?HC[lk[0]]:i==2?DC_[lk[2]]:i==4?BC_[lk[4]]:EC_[lk[5]]);}
  /* a small stage with her on it, she turns now and then */
  rect(142,40,86,162,0x8a5a38);for(int y=0;y<158;y++)for(int x=0;x<82;x++){float d=((x-41)*(x-41)*1.4f+(y-70)*(y-70))/3400.f;put(144+x,42+y,y>132?rp(BRK,7,3.2f-(y-132)*.05f+(ns(x*.09f,y*.8f)-.5f),x,y):rp(BRK,7,1.0f+3.0f*expf(-d)+((y%15)==0?-1:0),x,y));}
  for(int j=-5;j<=5;j++)for(int i=-26;i<=26;i++)if(i*i/676.f+j*j/25.f<1&&((i+j)&1))put(185+i,180+j,0x1a1018);
  float c=fmodf(mt_,6);sit=arm=0;sway=.5f*sinf(ot*1.4f);glovia(0,0,c>3.6f&&c<5.1f?(c-3.6f)/1.5f:-1,c<1.4f&&mpg==M_LOOK&&mt_<2,fmodf(ot,3.7f)<.13f,0,0);sway=0;static u8 kp[H][W][3];memcpy(kp,fb,sizeof fb);blit(185-72,180-132,2,0,0,0);for(int y=0;y<H;y++){for(int x=0;x<144;x++)memcpy(fb[y][x],kp[y][x],3);for(int x=226;x<W;x++)memcpy(fb[y][x],kp[y][x],3);}
  F_=msel==6?"A gooi alles om   B terug":"< > wijzig   B terug";}
 if(mpg==M_SND){mrowd(0,42,14,212,"Geluid",osnd?"aan":"uit",0);mrowd(1,66,14,212,"Losse opmerkingen",osay?"aan":"uit",0);mrowd(2,90,14,212,"Klikjes",oclk?"aan":"uit",0);mrowd(3,114,14,212,"Speelt door in de hut",obg?"aan":"uit",0);mrowd(4,138,14,212,"Volume",0,1);TC(msel==4?"lied, achtergrond en podcast":msel==3?"lied, podcast en radio":msel==1?"\"hebbes!\" en \"hatsjoe!\"":msel?"de toontjes bij de knoppen":"stemmen, muziek en regen",176,1,0xb89a88);F_="< > wijzig   B terug";}
 if(mpg==M_VOL){static const char*VN_[5]={"Lied van vandaag: zang","Muziek en clips","Op de achtergrond","Podcast","Muziek bij podcast"};static const char*VD_[5]={"0 = alleen de muziek","alle liedjes op de radio","alles wat doorspeelt in de hut","de stem van de podcast","het lied van vandaag, zonder zang"};int*V_[5]={&vso,&vsm,&vbg,&vpo,&vpm};for(int i=0;i<5;i++){int y=40+i*26,on=msel==i;if(on)rect(12,y-1,216,24,0x4a2c3c);T(VN_[i],18,y-3,1,on?0xfff0dc:0xb89a88);slbar(18,y+15,190,*V_[i],on);char b[8];sprintf(b,"%d",*V_[i]);T(b,224-tlen(b,1),y-3,1,on?0xf6d080:0x8a6a70);}TC(VD_[msel],176,1,0xb89a88);F_=mkort?"^ v kies   < > volume   B klaar":"< > zachter en harder   B terug";}
 if(mpg==M_BETA){beta_teken();F_=msel==0||msel==6?"A start   B terug":"< > wijzig   B terug";}
 if(mpg==M_LICHT){lichtmenu();F_="< > of A wijzig   B terug";}
 if(mpg==M_SCR){static const char*B2[3]={"donker","gewoon","fel"};mrowd(0,42,14,212,"Helderheid",B2[obri],0);mrowd(1,66,14,212,"Gids",guide?"aan":"uit",0);TC(msel?"pijltjes die de weg wijzen":"donker is fijn in bed",176,1,0xb89a88);F_="< > wijzig   B terug";}
 if(mpg==M_PROG){char b[48];sprintf(b,"%d van %d bekeken",nseen,N);TC(b,46,1,0xfff0dc);for(int i=0;i<N;i++){int x=24+i*13;rect(x,70,10,10,0x120a10);rect(x+1,71,8,8,seen[i]?0xf6d080:0x3a2430);}sprintf(b,answers==1?"1 antwoord voor Glovia":"%d antwoorden voor Glovia",answers);TC(b,92,1,0xe08a96);sprintf(b,"kastje: %s",cabopen?"open":"nog dicht");TC(b,114,1,0xfff0dc);int ps=0;for(int i=0;i<4;i++)ps+=solved[i]>0;sprintf(b,"puzzels: %d van 4",ps);TC(b,136,1,0xfff0dc);TC(lcall<0?"":
#ifdef ONLINE
 "Glovia krijgt ze meteen"
#else
 "Gaat mee met error.sync"
#endif
 ,172,1,0xb89a88);F_="B terug";}
 if(mpg==M_QUIT){TC(NAME_ " afsluiten?",56,1,0xfff0dc);TC("Glovia past op het hutje.",78,1,0xb89a88);btn("ja, sluit",34,116,80,msel==0);btn("nee",126,116,80,msel==1);F_="A kies   B terug";}
 rect(10,208,220,1,0x3a2430);TC(F_,211,1,0xd6a24a);}
#include "stuur.h"
#include "montage.h"
#ifdef ONLINE
static void lcap(float dt);
#include "vertrek.h"
#endif
EXP(quitting) int quitting(void){return quit>0;}
EXP(quitdone) int quitdone(void){return quit>qend+.1f;}
EXP(menuopen) int menuopen(void){return menu;}
EXP(opt) int opt(int i){if(i>=15)return i==15?vso:i==16?vsm:i==17?vbg:i==18?vpo:i==19?vpm:-1;if(i==12)return mcnt;if(i==13)return osay;if(i==14)return obg;return i<L_N?lk[i]:i==6?oplay:i==7?obub:i==8?osnd:i==9?oclk:i==10?obri:i==11?guide:-1;}
EXP(setopt) void setopt(int i,int v){if(v<0)return;if(i>=15){if(i<20&&v<=10)*(int*[]){&vso,&vsm,&vbg,&vpo,&vpm}[i-15]=v;return;}if(i<L_N)lk[i]=v%LN_[i];else if(i==6)oplay=v%3;else if(i==7)obub=v&1;else if(i==8)osnd=v&1;else if(i==9)oclk=v&1;else if(i==10)obri=v%3;else if(i==11)guide=v&1;else if(i==12)mcnt=v%40;else if(i==13)osay=v&1;else if(i==14)obg=v&1;}
EXP(paused) int paused(void){return (app==9&&dpau)||(app==8&&tpau)||(app==13&&iv>=0&&rpau);}
EXP(seekto) float seekto(void){float t=dseek;dseek=-1;return t;}
EXP(tick) void tick(float dt,float media){if(dt>.1f)dt=.1f;ot+=dt;float real=dt;nowm+=dt/60;if(nowm>=1440){nowm-=1440;clockday++;}bgm+=dt;if(menu)dt=0;appt+=dt;if(greet>=0)greet+=dt;if(media>=0)mt=media;else if(!menu&&!((app==9&&dpau)||(app==8&&tpau)||(app==13&&iv>=0&&rpau)))mt+=dt;if(app==4)mt=bgs==P_RAD?RTOT-6:bgt;if(app==3)mt=pgt;if(app==13&&iv<0)mt=rk==R_SHOW||rk==R_PART?pgt:RTOT-6;if(!menu)prog(dt);dkey+=dt;if(greet>=0&&greet<8.6f&&media>=0&&app<0)greet=media;
 if(scr==0&&quit<=0){usestep(real);if(!mon)leven_tick(real);}if(swait>0)swait-=real;if(app>=0)voxstep(real);
 if(iris<1){iris+=dt/.34f;if(iris>=1&&next>=-1){int a=next;next=-2;iris=1.0001f;if(a<0){app=-1;greet=-1;still=0;}else{greet=-1;openapp(a);}iris=1.0002f;}}
#ifdef ONLINE
 if(vl>=0){vlieg_teken(real);return;}
#endif
 if(scr<0){scene(ot+12,.4f,.95f);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(y>=202)put(x,y,0x140d10);TCO(NAME_,46,3,0xfff0dc);TC("elke ochtend iets nieuws",211,1,0xd6a24a);if(ONL_)wacht_();}
 else if(mon){voxstep(dt);montage_in(dt);}
 else if(app<0){ncap=tslot()==4;voxstep(dt);histep(dt);home(dt);ncap=0;}
 else switch(app){case 0:a_krant();break;case 1:a_ster(dt);break;case 2:a_brief();break;case 3:a_pod();break;
  case 4:a_radio(dt);break;
  case 5:a_hoor(dt);break;case 6:if(bmode)a_bank(dt);else a_vraag(dt);break;case 7:a_dag(dt);break;case 8:tmach(dt);break;case 9:docu(dt);break;case 10:a_puz(dt);break;case 11:a_kast(dt);break;case 12:a_gel();break;case 13:if(iv>=0){a_intro();if(mt>IVD.end-.12f)showstart();}else a_show();break;case 14:a_bord(dt);break;}
 if(scr==0&&app>=0){const float LEN[N]={0,0,TR_[S_BR].len,0,0,0,0,0,TTOT-1,0,0,0,0,0,0};if(LEN[app]>0&&!(app==13&&iv>=0)){if(mt>LEN[app]){rect(28,90,184,26,0x140d10);rect(28,90,184,1,0x5a3a48);rect(28,115,184,1,0x5a3a48);TC("A opnieuw    B terug",93,1,0xf6d080);}else if(appt<3.2f&&app!=9&&app!=8&&app!=13)TO("B terug",W-6-tlen("B terug",1),app==8||app==4||app==9?182:app==2?0:182,1,0xf6d080);}}
 float r=1;if(next>=-1&&iris<1)r=1-iris;else if(appt<.34f&&app>=0)r=appt/.34f;if(r<1){float R=r*175;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-120,dy=y-112;if(dx*dx+dy*dy>R*R)put(x,y,0x0a0608);}}

#ifdef ONLINE
 if(scr==0&&!mon&&quit<=0)lcap(real);
#endif
 if(menu)drawmenu(real);if(quit>0)drawquit(real);
 if(obri!=1)for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<3;c++){int v=fb[y][x][c];fb[y][x][c]=obri?cl(v*1.18f+6,0,255):v*.6f;}
}
EXP(sound) int sound(void){int s=snd;snd=0;return s;}
/* the two tracks of the song have to run now: the song itself, or its music under a podcast */
EXP(bg) int bg(void){return vmus()>0||vvoc()>0;}
static int hoor(void){return mt<TR_[S_HO].len-.3f;}
static int busy(void){if(app<0)return act==13||(krs==2&&reading())?2:voxt<voxl||hi>=0?1:0;
 switch(app){case 2:return mt<TR_[S_BR].len?2:0;case 5:return hoor()&&fzt<1.5f?3:0;case 6:return voxt<voxl?1:0;case 8:case 9:case 12:return 3;case 13:return 3;case 10:return sub==3?3:0;case 0:case 7:return flm?2:reading()?2:0;case 11:return cabopen&&mt<TR_[S_KS].len?2:0;}
 return voxt<voxl?1:0;}
EXP(fire) float fire(void){if(quit>0||menu)return 0;if(app==5)return fz<1?fz*.9f:1-(fz-1)*.6f;return app<0&&!mon&&act!=13?.4f*fminf(1.5f,rn_[0]*rn_[0]*.6f+rn_[0]*.4f)*cl(1-fabsf(cam+120-OX[5])/150,0,1):0;} /* how loud the fire crackles */
EXP(bgat) float bgat(void){return bgt;}
EXP(bgpos) void bgpos(float t){bgt=t;}
EXP(tell) void tell(float minute,int gap,int w,int temp){nowm=minute;gapm=gap;wx=w;wtemp=temp;}
/* the clock and the forecast in one go: day (0 = 1 January 2000), minute of the day, minutes since the last visit (-1 = never) */
EXP(today) void today(int day,float minute,int gap){int h=(int)(minute/60),n=h<7||h>=19,d=h<7?day-1:day,w=-1,t=9;clockday=day;for(int i=0;i<NSKY;i++)if(SKYF[i].day==d){w=n?SKYF[i].n:SKYF[i].d;t=n?SKYF[i].lo:SKYF[i].hi;}tell(minute,gap,w,t);}
EXP(vfixed) int vfixed(void){return VON;}
EXP(tracks) int tracks(void){return S_NTRK;}
EXP(again) void again(void){if(scr==0&&app<0&&act<0&&quit<=0&&!menu)hello();}
EXP(chat) int chat(void){int q=voxq;voxq=-1;return q;}
EXP(chata) float chata(int i){return i>=2000?KLA[i-2000]:i>=1000?VQA[i-1000]:VOA[i];}
EXP(chatl) float chatl(int i){return i>=2000?KLL[i-2000]:i>=1000?VQL[i-1000]:VOL_[i];}
EXP(nearobj) int nearobj(void){return near_();}
EXP(curapp) int curapp(void){return app;}
EXP(isplaying) int isplaying(void){return bgs==P_POD&&!bgp;}
static u8 rgba[H*W*4];
EXP(frame_) u8*frame_(void){for(int i=0;i<H*W;i++){rgba[i*4]=((u8*)fb)[i*3];rgba[i*4+1]=((u8*)fb)[i*3+1];rgba[i*4+2]=((u8*)fb)[i*3+2];rgba[i*4+3]=255;}return rgba;}
EXP(blobp) u8*blobp(void){return blob;}
static void unb(u8*d,int o,int n){for(int i=0;i<n;i++)d[i]=(blob[o+(i>>3)]>>(7-(i&7)))&1;}
EXP(init) void init(void){fm_init();ns_init();for(int c=0;c<112;c++){u8*p=blob+D_FONT+c*44;fw[c]=p[0];for(int j=0;j<20;j++)for(int i=0;i<16;i++)fg[c][j][i]=(p[4+j*2+(i>>3)]>>(7-(i&7)))&1;}
 unb((u8*)land,D_LAND,720*1440);unb((u8*)nl,D_NL,278*240);unb((u8*)sun,D_SUN,169*240);for(int i=0;i<5;i++){VOA[VON+i]=DVA[i];VOL_[VON+i]=DVL[i];}
 na=2400;for(int i=0;i<na;i++)aenv[i]=.35f+.15f*sinf(i*.05f);bake();cam=270;}
#ifdef ONLINE
#include "live.h"
#include "slaap.h"
#endif
