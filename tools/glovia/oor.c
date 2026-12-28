/* oor.c - the ear of error.blue/glovia: hears the packets of tools/erroroffline/toon.h in the microphone and puts the parcel together. -> public/glovia/oor.wasm (oor.sh).
 * With -DPROEF it is a program for the tests (oor_test.sh). */
#include <math.h>
#include "../erroroffline/toon.h"
#ifdef PROEF
#define EXP(n)
#else
#define EXP(n) __attribute__((export_name(#n)))
#endif
#define RN (TR*6)
static float rb[RN+8192];static int rn=0;static long rbase=0; /* the last seconds; rb[0] is sample rbase */
static float in_[48000];static float swc[TSW],sws[TSW],swe;static float tw[6][2205],tc[96],ts[96];static int ready=0;
static float level=0,score=0,thr=.5f,best=0;static long bestat=-1,scan=0;
static struct{long at;int done;}pend[16];static int np=0;
static uint8_t par[TMAXB+64],have[256];static int ses=-1,nn=0,got=0,heard=0,bad=0,goodp=0,rep=0,lasti=-1,mode=0,evt=0;static float snr=0;static uint8_t out_[TMAXT+4];
static void fresh(void){ses=-1;nn=got=rep=0;lasti=-1;memset(have,0,sizeof have);memset(par,255,sizeof par);}
EXP(begin) void begin(float t){rs_init();tsn_init();thr=t;rn=0;rbase=0;np=0;scan=0;best=0;bestat=-1;level=score=0;heard=bad=goodp=0;fresh();
 float p=0;swe=0;for(int a=0;a<TSW;a++){float f=1500+4000.f*a/TSW,e=a<88?a/88.f:a>TSW-88?(TSW-a)/88.f:1;p+=f/TR;if(p>=1)p-=1;swc[a]=cosf(6.2831853f*p)*e;sws[a]=sinf(6.2831853f*p)*e;swe+=e*e;}ready=1;}
EXP(leeg) void leeg(void){fresh();}
EXP(inbuf) float*inbuf(void){return in_;}
/* the tones of one chord at sample p, window n */
static void chord(const float*x,int n,int pitch,const float*win,float*E){static float y[2205];for(int i=0;i<n;i++)y[i]=x[i]*win[i];
 for(int k=0;k<96;k++){float w=6.2831853f*(TB0[pitch]+TDF*k)/TR,c=2*cosf(w);float s1=0,s2=0;for(int i=0;i<n;i++){float s=y[i]+c*s1-s2;s2=s1;s1=s;}E[k]=s1*s1+s2*s2-c*s1*s2;if(E[k]<0)E[k]=0;}}
static int take(const uint8_t*d){int i=d[1],n=d[2];if(!n||i>=n)return 0;if(d[0]!=ses||n!=nn){int s=d[0];fresh();ses=s;nn=n;}lasti=i;goodp++;if(have[i])rep++;else{have[i]=1;got++;memcpy(par+i*TPAY,d+3,TPAY);}return 1;}
/* one packet whose sweep begins at sample p: 1 = read, 0 = not in this mode */
static int reads(long p,int tempo,int pitch){int T=TT[tempo],n=T*.84f;static float win[3][2205];if(win[tempo][n/2]==0)for(int i=0;i<n;i++)win[tempo][i]=.5f-.5f*cosf(6.2831853f*i/(n-1));
 static float E[TSYM][96];static const int OF[3]={0,60,-60};for(int o=0;o<3;o++){long q=p-rbase+TSW+TGAP+(T-n)*5/8+OF[o];if(q<0||q+TSYM*T>rn)return 0;
  /* the first two chords tell whether this is the right speed and height */
  float m=0;for(int s=0;s<TSYM;s++){chord(rb+q+s*T,n,pitch,win[tempo],E[s]);if(s<4)for(int b=0;b<6;b++){float a=0,z=0;for(int v=0;v<16;v++){float e=E[s][b*16+v];z+=e;if(e>a)a=e;}m+=a/(z+1e-12f);}if(s==3&&m/24<.42f)break;}
  if(m/24<.42f){if(o==0)return 0;continue;}
  for(int al=0;al<3;al++){static const float AL[3]={0,.3f,.6f};uint8_t r[TPK];memset(r,0,TPK);for(int s=0;s<TSYM;s++)for(int b=0;b<6;b++){int bv=0;float be=-1e30f;for(int v=0;v<16;v++){float e=E[s][b*16+v]-(s?AL[al]*E[s-1][b*16+v]:0);if(e>be){be=e;bv=v;}}int z=s*6+b;r[z>>1]|=bv<<(z&1?0:4);}
   for(int w=0;w<4;w++){uint8_t d[TPK];memcpy(d,r,TPK);twhite(d,w);int f=rs_dec(d);if(f<0)continue;if(tcrc16(d,3+TPAY)!=(unsigned)(d[3+TPAY]<<8|d[4+TPAY]))continue;if(take(d)){mode=tempo*3+pitch;snr=m/24;return 1;}}}}
 return 0;}
static void work(void){long end=rbase+rn;
 /* where does a sweep begin? every second sample is enough, then the exact place */
 for(;scan+TSW+2<end;scan+=2){const float*x=rb+(scan-rbase);float c=0,s=0,e=0;for(int i=0;i<TSW;i++){c+=x[i]*swc[i];s+=x[i]*sws[i];e+=x[i]*x[i];}float r=e>1e-7f?sqrtf((c*c+s*s)/(e*swe))*1.0f:0;if(r>score)score=r;
  if(r>thr&&r>best){best=r;bestat=scan;}if(bestat>=0&&scan-bestat>400){if(np<16){pend[np].at=bestat;pend[np++].done=0;}heard++;evt|=1;best=0;bestat=-1;}}
 for(int k=0;k<np;k++){int end_=0;for(int t=2;t>=0;t--){if(pend[k].done>>t&1)continue;if(end<pend[k].at+tplen(t))break;pend[k].done|=1<<t;for(int p=0;p<3&&!end_;p++)if(reads(pend[k].at,t,p)){end_=1;evt|=2;}if(end_)break;}
  if(!end_&&(pend[k].done&7)==7){end_=1;bad++;evt|=4;}if(end_){pend[k]=pend[--np];k--;}}}
/* n samples at 22050 in inbuf */
EXP(hoor) int hoor(int n){if(!ready||n<=0||n>48000)return 0;evt=0;score*=.6f;float e=0;for(int a=0;a<n;){int m=n-a<4096?n-a:4096;if(rn+m>RN){int cut=rn+m-RN;if(cut<TR)cut=TR;if(cut>rn)cut=rn;memmove(rb,rb+cut,(rn-cut)*sizeof(float));rn-=cut;rbase+=cut;if(scan<rbase)scan=rbase;}for(int i=0;i<m;i++){float x=in_[a+i];rb[rn++]=x;e+=x*x;}a+=m;work();}level=sqrtf(e/n);return evt;}
/* 0 packets there, 1 how many, 2 sweeps heard, 3 not read, 4 tempo*3+height, 5 seen again, 6 last number, 7 parcel's sign, 8 read */
EXP(stand) int stand(int k){return k==0?got:k==1?nn:k==2?heard:k==3?bad:k==4?mode:k==5?rep:k==6?lasti:k==7?ses:goodp;}
EXP(sterk) float sterk(int k){return k==0?level:k==1?score:snr;}
EXP(kreeg) uint8_t*kreeg(void){return have;}
/* all there: unpack; the length of the text in tekst(), -1 when it is not whole */
EXP(klaar) int klaar(void){if(!nn||got<nn)return -2;return tunpack(par,nn*TPAY,out_);}
EXP(tekst) uint8_t*tekst(void){return out_;}
#ifdef PROEF
#include <stdio.h>
#include <stdlib.h>
static unsigned rr=1;static float rnd(void){rr=rr*1664525u+1013904223u;return (int)rr*(1.f/2147483648.f);}
static float gs(void){float s=0;for(int i=0;i<6;i++)s+=rnd();return s*.7f;}
/* what a phone hears: small speaker, room, noise, another clock, quiet */
static int room(const int16_t*a,int n,float*o,float rt,float wet,float db,float clk,float gain){float*x=calloc(n+TR,4);float l=0,h=0,h2=0,rs=0;for(int i=0;i<n;i++){float s=a[i]/32768.f;h+=(s-h)*.28f;float y=s-h;l+=(y-l)*.75f;rs=y*.6f+l*.8f;x[i]=rs;}(void)h2;
 int R=rt*TR*.7f;float*ir=calloc(R+1,4);if(wet>0){for(int k=0;k<R;k++)if(k>40)ir[k]=gs()*expf(-6.9f*k/(rt*TR));float e=0;for(int k=0;k<R;k++)e+=ir[k]*ir[k];e=wet/sqrtf(e);for(int k=0;k<R;k++)ir[k]*=e;}ir[0]=1;
 float*y=calloc(n+TR,4);for(int k=0;k<R||k<1;k++)if(ir[k]!=0)for(int i=k;i<n+TR/2;i++)y[i]+=x[i-k>=0?i-k:0]*ir[k]*(i-k<n);
 float p=0;for(int i=0;i<n;i++)p+=y[i]*y[i];p=sqrtf(p/n);float ns=p*powf(10,-db/20),pk=0;int m=0;for(double t=0;t<n+TR/3-2;t+=clk){int i=t;float f=t-i;static float pink=0;float w=gs();pink+=(w-pink)*.12f;o[m++]=(y[i]+(y[i+1]-y[i])*f+(pink*1.6f+w*.35f)*ns)*gain;}free(x);free(y);free(ir);return m;}
/* the sound that the FunKey build really made (tst leven DIR toon), through the room */
static int echt(char**v){static uint8_t s[40000];FILE*f=fopen(v[3],"rb");int n=fread(s,1,40000,f);fclose(f);f=fopen(v[2],"rb");fseek(f,0,2);int L=ftell(f)/2;rewind(f);int16_t*a=malloc(L*2);fread(a,2,L,f);fclose(f);float*o=malloc((L+TR)*4);int m=room(a,L,o,.4f,.35f,15,1.0004f,.2f);begin(.5f);for(int at=0;at<m;){int z=m-at<1024?m-at:1024;memcpy(in_,o+at,z*4);hoor(z);at+=z;}int k=klaar(),ok=k==n&&!memcmp(out_,s,n);printf("%d of %d packets, %d letters: %s\n",got,nn,k,ok?"the same as on the FunKey":"WRONG");return !ok;}
int main(int c,char**v){if(c>3&&!strcmp(v[1],"echt"))return echt(v);static uint8_t s[40000],p[TMAXB+99];FILE*f=fopen(v[1],"rb");int n=fread(s,1,40000,f);fclose(f);int k=tpack(s,n,p);printf("%d letters -> %d bytes, %d packets\n",n,k,tcount(k));
 static const struct{const char*n;float rt,wet,db,clk,g;}C[]={{"clean",0,0,60,1,1},{"near, 20 cm",.4f,.35f,20,1.0003f,.3f},{"noisy",.4f,.35f,6,.9997f,.3f},{"loud echo, 1 m",.6f,1.0f,14,1.0005f,.06f},{"very quiet",.4f,.5f,10,1.0002f,.004f}};int fail=0;
 for(int t=0;t<3;t++)for(int h=0;h<3;h++)for(int q=0;q<5;q++){if(c>2&&(t!=atoi(v[2])))continue;int L=(tcount(k)*3)*tplen(t)+TR;int16_t*a=malloc(L*2);float*o=malloc((L+TR)*4);ton_start(p,k,t,h,8,3);ton_fill(a,L);int m=room(a,L,o,C[q].rt,C[q].wet,C[q].db,C[q].clk,C[q].g);begin(.5f);int at=0,ok=-9,one=tcount(k)*tplen(t)+TR/2,g1=-1;while(at<m){int z=m-at<1024?m-at:1024;memcpy(in_,o+at,z*4);hoor(z);at+=z;if(g1<0&&at>one)g1=got;if(nn&&got==nn){ok=klaar();break;}}
   int right=ok==n&&!memcmp(out_,s,n);if(g1<0)g1=got;printf("tempo %d hoog %d %-15s round one %d/%d, %s after %.1f s (unread %d)\n",t,h,C[q].n,g1,tcount(k),right?"complete":"NOT complete",(float)at/TR,bad);fail+=!right;free(a);free(o);}
 /* a minute of noise, whistles and gliding voices: nothing may be read */
 begin(.5f);float ph=0,fr=800;for(int b=0;b<60*TR/1024;b++){for(int i=0;i<1024;i++){fr+=rnd()*6;if(fr<200)fr=200;if(fr>6000)fr=6000;ph+=fr/TR;ph-=(int)ph;in_[i]=.2f*tsine(ph)+.1f*tsine(ph*3-(int)(ph*3))+.05f*gs();}hoor(1024);}printf("a minute of other sounds: %d sweeps, %d packets\n",heard,goodp);fail+=goodp;printf(fail?"%d WRONG\n":"all good\n",fail);return fail;}
#endif
