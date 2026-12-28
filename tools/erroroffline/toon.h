/* toon.h - the sound link: what Glovia on the FunKey S knows goes to the phone as sound (error.blue/glovia listens). The FunKey has no microphone, so it is one way: the packets go round
 * until the phone has them all. This one file is on both sides: the FunKey packs and sings (main.c), the page hears and unpacks (tools/glovia/oor.c -> oor.wasm).
 * It grew out of ToneLink (November 2026): a sweep that says "now", then chords. One packet:
 *   SWEEP 50 ms 1500 -> 5500 Hz, 10 ms quiet, 22 chords of six tones (each tone one of 16 = 4 bits, so 3 bytes a chord), 20 ms quiet = 66 bytes:
 *   session, number, how many, 49 bytes of the parcel, CRC-16, 12 bytes Reed-Solomon (repairs 6 wrong bytes). Each round is scrambled another way, so a tone that a room swallows
 *   hurts other bytes the next time.
 * The parcel: version, length, CRC-32, and the text pressed small (context mixing, that already knows the words of toon_dict.h).  toon_dict.h MAY NEVER CHANGE: a newer list is a new version. */
#ifndef TOON_H
#define TOON_H
#include <stdint.h>
#include <string.h>
#include "toon_dict.h"
#define TR 22050
#define TSYM 22
#define TPK 66
#define TPAY 49
#define TPAR 12
#define TSW 1102
#define TGAP 220
#define TTAIL 441
#define TMAXB (255*TPAY)
#define TMAXT 24000
static const int TT[3]={2205,1323,882};static const float TB0[3]={900,1500,2600};
#define TDF 47.f
static int tplen(int tempo){return TSW+TGAP+TSYM*TT[tempo]+TTAIL;}
/* ---- checks */
static uint32_t tcrc32(const uint8_t*p,int n){uint32_t c=~0u;while(n--){c^=*p++;for(int k=0;k<8;k++)c=c>>1^(0xEDB88320u&-(c&1));}return ~c;}
static unsigned tcrc16(const uint8_t*p,int n){unsigned c=0xffff;while(n--){c^=*p++<<8;for(int k=0;k<8;k++)c=c&0x8000?(c<<1^0x1021)&0xffff:c<<1&0xffff;}return c;}
/* ---- Reed-Solomon over 256, twelve bytes */
static uint8_t gx_[512],gl_[256],gg_[TPAR+1];static uint8_t gm(uint8_t a,uint8_t b){return a&&b?gx_[gl_[a]+gl_[b]]:0;}
static void rs_init(void){if(gx_[0])return;int x=1;for(int i=0;i<255;i++){gx_[i]=gx_[i+255]=x;gl_[x]=i;x<<=1;if(x&256)x^=0x11d;}gg_[0]=1;for(int i=0;i<TPAR;i++){for(int j=i+1;j>0;j--)gg_[j]=gg_[j-1]^gm(gg_[j],gx_[i]);gg_[0]=gm(gg_[0],gx_[i]);}}
static void rs_enc(uint8_t*d){uint8_t r[TPAR];memset(r,0,TPAR);for(int i=0;i<TPK-TPAR;i++){uint8_t f=d[i]^r[0];for(int j=0;j<TPAR-1;j++)r[j]=r[j+1]^gm(f,gg_[TPAR-1-j]);r[TPAR-1]=gm(f,gg_[0]);}memcpy(d+TPK-TPAR,r,TPAR);}
static int rs_syn(const uint8_t*d,uint8_t*s){int b=0;for(int k=0;k<TPAR;k++){uint8_t v=0;for(int i=0;i<TPK;i++)v=gm(v,gx_[k])^d[i];s[k]=v;b|=v;}return b;}
/* repairs in place; -1 = too much is wrong, else how many bytes were */
static int rs_dec(uint8_t*d){uint8_t s[TPAR];if(!rs_syn(d,s))return 0;uint8_t C[TPAR+1]={1},B[TPAR+1]={1},T_[TPAR+1];int L=0,m=1;uint8_t b=1;
 for(int n=0;n<TPAR;n++){uint8_t e=s[n];for(int i=1;i<=L;i++)e^=gm(C[i],s[n-i]);if(!e){m++;continue;}memcpy(T_,C,sizeof C);uint8_t q=gm(e,gx_[255-gl_[b]]);for(int i=0;i+m<=TPAR;i++)C[i+m]^=gm(q,B[i]);if(2*L<=n){L=n+1-L;memcpy(B,T_,sizeof B);b=e;m=1;}else m++;}
 if(L>TPAR/2)return -1;uint8_t om[TPAR];for(int i=0;i<TPAR;i++){uint8_t v=0;for(int j=0;j<=i&&j<=L;j++)v^=gm(C[j],s[i-j]);om[i]=v;}
 int f=0;for(int i=0;i<TPK;i++){int p=TPK-1-i,xi=(255-p)%255;uint8_t v=0,w=0,z=0;for(int j=0;j<=L;j++)v^=gm(C[j],gx_[xi*j%255]);if(v)continue;for(int j=0;j<TPAR;j++)w^=gm(om[j],gx_[xi*j%255]);for(int j=1;j<=L;j+=2)z^=gm(C[j],gx_[xi*(j-1)%255]);if(!z)return -1;d[i]^=gm(gm(w,gx_[p]),gx_[255-gl_[z]]);f++;}
 return f==L&&!rs_syn(d,s)?f:-1;}
/* ---- pressing small: seven guesses for every bit, mixed by what guessed well just now. Whole numbers only, so both sides come to the same */
#define CN 7
#ifndef CLR
#define CLR 10
#define CW 22000
#define CLIM 30
#endif
typedef struct{uint32_t t[CN][65536];int w[256][CN+1],st[CN+1],ix[CN],h[CN],c0,pr,ws;uint32_t c4,c8,fld,word;}Cm;static Cm cm;static short cstr[4096];
static int csq(int d){static const short t[33]={1,2,3,6,10,16,27,45,73,120,194,310,488,747,1101,1546,2047,2549,2994,3348,3607,3785,3901,3975,4022,4050,4068,4079,4085,4089,4092,4093,4094};if(d>2047)return 4095;if(d<-2047)return 0;int w=d&127;d=(d>>7)+16;return (t[d]*(128-w)+t[d+1]*w+64)>>7;}
static uint32_t chs(uint32_t a,uint32_t b){uint32_t h=a*0x2F0B4C47u+b*0x9E3779B1u;h^=h>>15;h*=0x85EBCA6Bu;return h^h>>13;}
static void cm_ctx(void){uint32_t c=cm.c4;cm.h[0]=0;cm.h[1]=chs(c&0xff,1);cm.h[2]=chs(c&0xffff,2);cm.h[3]=chs(c&0xffffff,3);cm.h[4]=chs(c,4);cm.h[5]=chs(c,cm.c8&0xffff);cm.h[6]=chs(cm.word,cm.fld*16+7);}
static void cm_guess(void){int s=0;cm.ws=cm.c0;int*w=cm.w[cm.ws];for(int i=0;i<CN;i++){int x=cm.ix[i]=(cm.h[i]^cm.c0*0x3D4D)&65535;uint32_t v=cm.t[i][x];int n=v&1023;cm.st[i]=n?cstr[v>>20]*(n>2?4:2+n/2)/4:0;s+=(int)(((int64_t)cm.st[i]*w[i])>>16);}cm.st[CN]=256;s+=(int)(((int64_t)256*w[CN])>>16);int p=csq(s);cm.pr=p<1?1:p>4094?4094:p;}
static void cm_learn(int y){int e=((y<<12)-cm.pr)*CLR,*w=cm.w[cm.ws];for(int i=0;i<=CN;i++)w[i]+=(cm.st[i]*e+0x2000)>>14;for(int i=0;i<CN;i++){uint32_t*q=&cm.t[i][cm.ix[i]],v=*q;int n=v&1023,p=v>>10;int g=((y<<22)-p)/(int)(n*2+3)*2;p+=g;if(p<0)p=0;if(p>4194303)p=4194303;if(n<CLIM)n++;*q=(uint32_t)p<<10|n;}
 cm.c0=cm.c0*2+y;if(cm.c0>=256){int c=cm.c0&255;cm.c0=1;cm.c8=cm.c8<<8|cm.c4>>24;cm.c4=cm.c4<<8|c;if(c=='\n'||c=='~'){cm.fld=0;cm.word=0;}else if(c==' '||c=='\t'){cm.fld++;cm.word=0;}else cm.word=chs(cm.word,c);if(cm.fld>40)cm.fld=40;cm_ctx();}cm_guess();}
static void cm_start(void){if(!cstr[4095]){int pi=0;for(int x=-2047;x<=2047;x++){int v=csq(x);for(int i=pi;i<=v;i++)cstr[i]=x;pi=v+1>pi?v+1:pi;}for(int i=pi;i<4096;i++)cstr[i]=2047;}
 memset(&cm,0,sizeof cm);for(int i=0;i<CN;i++)for(int k=0;k<65536;k++)cm.t[i][k]=2097152u<<10;for(int i=0;i<256;i++)for(int k=0;k<CN;k++)cm.w[i][k]=CW;cm.c0=1;cm_ctx();cm_guess();
 for(const char*p=TDICT;*p;p++)for(int b=7;b>=0;b--)cm_learn((uint8_t)*p>>b&1);}
/* text -> parcel; 0 when it does not fit */
static int tpack(const uint8_t*s,int n,uint8_t*o){if(n<0||n>TMAXT)return 0;uint32_t c=tcrc32(s,n);o[0]=1;o[1]=n>>8;o[2]=n;for(int i=0;i<4;i++)o[3+i]=c>>(24-8*i);int k=7;uint32_t a=0,b=~0u;cm_start();
 for(int i=0;i<n;i++)for(int q=7;q>=0;q--){int y=s[i]>>q&1;uint32_t m=a+(uint32_t)(((uint64_t)(b-a)*cm.pr)>>12);if(y)b=m;else a=m+1;cm_learn(y);while(!((a^b)>>24)){if(k>=TMAXB-4)return 0;o[k++]=b>>24;a<<=8;b=b<<8|255;}}
 for(int i=0;i<4;i++){o[k++]=a>>24;a<<=8;if(i==0){a=0xffffffffu;}}while(k>8&&o[k-1]==0xff)k--;return k;}
/* parcel (padded with 0xff) -> text; -1 = not whole */
static int tunpack(const uint8_t*p,int len,uint8_t*o){if(len<7||p[0]!=1)return -1;int n=p[1]<<8|p[2],k=7;if(n>TMAXT)return -1;uint32_t c=0,a=0,b=~0u,x=0;for(int i=0;i<4;i++)c=c<<8|p[3+i];for(int i=0;i<4;i++)x=x<<8|(k<len?p[k]:255),k++;cm_start();
 for(int i=0;i<n;i++){int v=0;for(int q=0;q<8;q++){uint32_t m=a+(uint32_t)(((uint64_t)(b-a)*cm.pr)>>12);int y=x<=m;if(y)b=m;else a=m+1;v=v*2+y;cm_learn(y);while(!((a^b)>>24)){a<<=8;b=b<<8|255;x=x<<8|(k<len?p[k]:255);k++;}}o[i]=v;}
 return tcrc32(o,n)==c?n:-1;}
/* ---- packets */
static void twhite(uint8_t*d,int r){uint32_t x=0x6C078965u*(unsigned)((r&3)+1);for(int i=0;i<TPK;i++){x^=x<<13;x^=x>>17;x^=x<<5;d[i]^=x>>11;}}
static int tcount(int len){return (len+TPAY-1)/TPAY;}
static void tpacket(const uint8_t*p,int len,int i,int r,uint8_t*d){rs_init();d[0]=p[6]^p[5]*3;d[1]=i;d[2]=tcount(len);for(int k=0;k<TPAY;k++)d[3+k]=i*TPAY+k<len?p[i*TPAY+k]:255;unsigned c=tcrc16(d,3+TPAY);d[3+TPAY]=c>>8;d[4+TPAY]=c;rs_enc(d);twhite(d,r);}
/* ---- singing. ton.on: the sound callback plays only this */
typedef struct{const uint8_t*p;int len,n,tempo,pitch,vol,rounds;volatile int on,i,r,at;uint8_t d[TPK];float ph[6],in[6],sp;}Ton;static Ton ton;static float tsn[1025];
static void tsn_init(void){if(tsn[256]>0)return;double s=0,c=1,a=6.283185307179586/1024,a2=a*a,ds=a*(1-a2/6*(1-a2/20)),dc=1-a2/2*(1-a2/12);for(int i=0;i<1025;i++){tsn[i]=s;double t=s*dc+c*ds;c=c*dc-s*ds;s=t;}}
static float tsine(float p){p-=(int)p;float x=p*1024;int i=(int)x;return tsn[i]+(tsn[i+1]-tsn[i])*(x-i);}
static float tfreq(int pitch,int b,int v){return TB0[pitch]+TDF*(b*16+v);}
static void ton_start(const uint8_t*p,int len,int tempo,int pitch,int vol,int rounds){ton.on=0;tsn_init();ton.p=p;ton.len=len;ton.n=tcount(len);ton.tempo=tempo;ton.pitch=pitch;ton.vol=vol;ton.rounds=rounds;ton.i=ton.r=0;ton.at=-TR/4;ton.sp=0;tpacket(p,len,0,0,ton.d);if(ton.n>0&&ton.n<256)ton.on=1;}
static void ton_fill(int16_t*o,int n){int T=TT[ton.tempo],L=tplen(ton.tempo);float g=32000.f*(.1f+.09f*ton.vol)*(ton.vol>0);for(int k=0;k<n;k++){float x=0;if(ton.on){int a=ton.at;
  if(a>=0&&a<TSW){float f=1500+4000.f*a/TSW,e=a<88?a/88.f:a>TSW-88?(TSW-a)/88.f:1;ton.sp+=f/TR;if(ton.sp>=1)ton.sp-=1;x=tsine(ton.sp)*e*.8f;}
  else if(a>=TSW+TGAP&&a<TSW+TGAP+TSYM*T){int q=a-TSW-TGAP,s=q/T,u=q%T;if(!u)for(int b=0;b<6;b++){int z=s*6+b,v=ton.d[z>>1]>>(z&1?0:4)&15;ton.in[b]=tfreq(ton.pitch,b,v)/TR;if(!s)ton.ph[b]=b*b*.083f+.05f;}
   float e=u<77?u/77.f:u>=T-77?(T-u)/77.f:1;for(int b=0;b<6;b++){ton.ph[b]+=ton.in[b];if(ton.ph[b]>=1)ton.ph[b]-=1;x+=tsine(ton.ph[b]);}x*=e*.24f;}
  if(++ton.at>=L){ton.at=0;ton.sp=0;if(++ton.i>=ton.n){ton.i=0;ton.r++;if(ton.rounds&&ton.r>=ton.rounds)ton.on=0;}tpacket(ton.p,ton.len,ton.i,ton.r,ton.d);}}
  x*=g;o[k]=x>31500?31500:x<-31500?-31500:(int16_t)x;}}
/* seconds for one round */
static float ton_secs(int len,int tempo){return tcount(len)*(float)tplen(tempo)/TR;}
#endif
