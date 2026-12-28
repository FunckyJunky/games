/* audio.h - the mixer: up to four mp3 streams at once (a voice or film, the music under the time machine, the song of today in two
 * tracks), short remarks out of one file, and little tones made here. Mono, 22050 Hz. */
#include <SDL/SDL.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_STDIO
#include "minimp3.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define ASR 22050
#define SKIP 1105           /* samples of silence the encoder puts in front */
typedef struct{uint8_t*d;int n;int*fr;int nf;mp3dec_t dec;int16_t pcm[1152*2];int have,at,f;long pos;int on,end,own,skip;float v,to;}Str;
static Str aM,aU,aS,aV,aR,aB;   /* main, music of the time machine, song music, song singing, remarks, the program: podcast or radio */
static const char*adir;static int asnd=1;static volatile long acb;static volatile Uint32 acbt;
static uint8_t*slurp(const char*p,int*n){FILE*f=fopen(p,"rb");if(!f)return 0;fseek(f,0,SEEK_END);long z=ftell(f);if(z<=0||z>40000000){fclose(f);return 0;}fseek(f,0,SEEK_SET);uint8_t*d=malloc(z+16);if(!d){fclose(f);return 0;}z=fread(d,1,z,f);fclose(f);memset(d+z,0,16);*n=z;return d;}
static int frsize(const uint8_t*h){static const uint8_t K1[15]={0,16,20,24,28,32,40,48,56,64,80,96,112,128,160},K2[15]={0,4,8,12,16,20,24,28,32,40,48,56,64,72,80};static const int R[4]={44100,48000,32000,0};if(h[0]!=255||(h[1]&0xe0)!=0xe0||((h[1]>>1)&3)!=1)return 0;int v=(h[1]>>3)&3,b=h[2]>>4,r=(h[2]>>2)&3;if(v==1||b==0||b==15||r==3)return 0;int hz=R[r]>>(v==3?0:v==2?1:2),br=(v==3?K1[b]:K2[b])*2000;return (v==3?144:72)*br/hz+((h[2]>>1)&1);}
static void sfree(Str*s){if(s->own==2)munmap(s->d,s->n);else if(s->own)free(s->d);free(s->fr);memset(s,0,sizeof*s);}
/* podcasts can be bigger than the memory of the FunKey: those are read from the card while they play */
static uint8_t*mapped(const char*p,int*n){int f=open(p,O_RDONLY);if(f<0)return 0;struct stat q;if(fstat(f,&q)||q.st_size<100||q.st_size>400000000){close(f);return 0;}uint8_t*d=mmap(0,q.st_size,PROT_READ,MAP_PRIVATE,f,0);close(f);if(d==MAP_FAILED)return 0;*n=q.st_size;return d;}
static int sopen_(Str*s,const char*path,int big){int n;uint8_t*d=big?mapped(path,&n):slurp(path,&n);Str z;memset(&z,0,sizeof z);if(!d)return 0;z.d=d;z.n=n;z.own=big?2:1;int o=0,cap_=4096;if(n>200&&!memcmp(d,"EOCL",4)){ClipH h;if(!clip_head(d,n,&h)){sfree(&z);return 0;}o=h.offa;} /* the song of a clip is the last thing in its file */if(n>10&&!memcmp(d,"ID3",3))o=10+((d[6]&127)<<21|(d[7]&127)<<14|(d[8]&127)<<7|(d[9]&127));z.fr=malloc(cap_*sizeof(int));
 while(z.fr&&o+4<n){int k=frsize(d+o);if(!k){o++;continue;}if(o+k+3<n&&o+k+4<=n&&!frsize(d+o+k)&&o+k<n-4){o++;continue;}if(z.nf==cap_){cap_*=2;int*q=realloc(z.fr,cap_*sizeof(int));if(!q)break;z.fr=q;}z.fr[z.nf++]=o;o+=k;}
 if(!z.nf){sfree(&z);return 0;}mp3dec_init(&z.dec);z.skip=SKIP;SDL_LockAudio();Str old=*s;*s=z;SDL_UnlockAudio();if(old.d)sfree(&old);return 1;}
static int sopen(Str*s,const char*p){return sopen_(s,p,0);}
static int fsam(Str*s){return (s->d[s->fr[0]+1]>>3&3)==3?1152:576;}
static int frate(Str*s){static const int R[4]={44100,48000,32000,44100};const uint8_t*h=s->d+s->fr[0];int v=(h[1]>>3)&3;return R[(h[2]>>2)&3]>>(v==3?0:v==2?1:2);}
static float slen_(Str*s){return s->nf?(float)s->nf*fsam(s)/frate(s):0;}
static void sseek(Str*s,float t){if(!s->d)return;SDL_LockAudio();int F_=fsam(s);long p=(long)(t*frate(s));if(p<0)p=0;long q=p+SKIP;s->f=q/F_;if(s->f>=s->nf)s->f=s->nf-1;int sk=q-(long)s->f*F_;if(s->f){s->f--;sk+=F_;}s->skip=sk;s->pos=p;s->have=s->at=0;s->end=0;mp3dec_init(&s->dec);SDL_UnlockAudio();}
/* one sample at 22050; streams at another rate (podcasts) are stepped through */
static float snext(Str*s,int loop,float*step){for(;;){if(s->at<s->have)break;if(s->f>=s->nf){if(loop){s->f=0;s->pos=0;s->skip=SKIP;mp3dec_init(&s->dec);}else{s->end=1;s->on=0;return 0;}}
  mp3dec_frame_info_t in;int o=s->fr[s->f],k=(s->f+1<s->nf?s->fr[s->f+1]:s->n)-o,n=mp3dec_decode_frame(&s->dec,s->d+o,k,s->pcm,&in);s->f++;if(n<=0){n=fsam(s);memset(s->pcm,0,sizeof s->pcm);in.channels=1;in.hz=frate(s);}if(in.channels==2)for(int i=0;i<n;i++)s->pcm[i]=(s->pcm[i*2]+s->pcm[i*2+1])>>1;s->have=n;s->at=0;if(s->skip>=n){s->skip-=n;s->at=n;}else{s->at=s->skip;s->skip=0;}}
 (void)step;s->pos++;return s->pcm[s->at++];}
typedef struct{float f,to,p,v,dv;int n,wait;}Tone;static Tone tn[8];static int tni=0;static float tsin[257];static int aM_hz=ASR,aB_hz=ASR,aB_kind=0; /* kind: 0 as it is, 1 podcast: brought to one level, 2 music: brighter, like the song */
static float agc_e=0,agc_g=1;
#define LEV_ 4200.f /* the level (rms) of every podcast */
static void tone(float f,float t,float v,float slide,float wait){if(!asnd)return;SDL_LockAudio();Tone*z=&tn[tni++&7];z->f=f/ASR;z->to=slide>0?(slide-f)/ASR/(t*ASR):0;z->p=0;z->v=v;z->n=t*ASR;z->dv=v/(t*ASR);z->wait=wait*ASR;SDL_UnlockAudio();}
static int scratch=0;static unsigned rs_=1;static float vfire=0; /* the fire: a soft rush and little cracks, made here */
static float crackle(void){static float v=0,lo=0,pop=0,hp=0;v+=(vfire-v)*.0001f;if(v<.004f)return 0;rs_=rs_*1664525u+1013904223u;float w=(int32_t)rs_*(1.f/2147483648.f);lo+=(w-lo)*.09f;if((rs_>>8)%5200==0)pop=1.f+((rs_>>20)&3);pop*=.985f;hp=w*pop;return v*(lo*1500+hp*1500);}
static const int16_t*lidsnd=0;static int lidat=0,lidlen=0; /* her last words at the lid: only that, and loud */
#include "toon.h"   /* the sound link: while she sings to the phone nothing else is heard */
static float vg_e=0;static int vg_c=0; /* how loud the music is now, for the bird by the window (vogel.h) */
static void vg_hoor(float a){a=fabsf(a)*(1.f/32768);vg_e+=(a-vg_e)*(a>vg_e?.02f:.0012f);if(++vg_c>=735){vg_c=0;vogel_luid(vg_e);}}
static void audio_cb(void*u,Uint8*st,int len){int16_t*o=(int16_t*)st;int n=len/2;if(ton.on){ton_fill(o,n);return;}if(lidsnd){for(int i=0;i<n;i++){float x=lidat<lidlen?lidsnd[lidat++]*1.5f:0;o[i]=x>31000?31000:x<-31000?-31000:(int16_t)x;}return;}static float lp=0,lq=0,lr=0,dc=0,lim=0,l2=0,l3=0;(void)u;acb=aM.pos;acbt=SDL_GetTicks();
 for(int i=0;i<n;i++){float x=0;
  #define RUN(S,LOOP) (S.on?snext(&S,LOOP,0):0)
  #define FAD(S,sp) S.v+=(S.to-S.v)*sp
  if(aM.on){if(aM_hz==ASR)x+=snext(&aM,0,0);else{static int ph=0;static float hold_=0;ph+=aM_hz;float a=0;int c=0;while(ph>=ASR&&aM.on){a+=snext(&aM,0,0);c++;ph-=ASR;}if(c)hold_=a/c;x+=hold_;}}
  if(aU.on||aU.v>.004f){FAD(aU,.00012f);if(aU.on)x+=snext(&aU,1,0)*aU.v;}
  if(aS.on){FAD(aS,.0002f);FAD(aV,.00015f);float a=snext(&aS,1,0);vg_hoor(a);a*=aS.v;float b=aV.d?snext(&aV,1,0)*aV.v:0;/* the little speaker gives almost nothing of the low half: what lies above it is brought forward */
   lp+=(a-lp)*.16f;lq+=(b-lq)*.16f;l2+=(a-l2)*.07f;l3+=(b-l3)*.05f;x+=(a-l2*.85f)*1.25f+(a-lp)*1.9f+b-l3*.8f+(b-lq)*1.3f;}
  if(aB.on||aB.v>.004f){FAD(aB,.0004f);if(aB.on){float a=0;int hz=aB_hz;if(hz==ASR)a=snext(&aB,0,0);else{static int ph=0;static float hold_=0;ph+=hz;int c=0;while(ph>=ASR&&aB.on){a+=snext(&aB,0,0);c++;ph-=ASR;}if(c)hold_=a/c;a=hold_;}
    if(aB_kind==1){float s=a*a;if(s>90000)agc_e+=(s-agc_e)*.00002f;if(!(i&255)){float g=LEV_/sqrtf(agc_e+1);agc_g+=((g<.25f?.25f:g>4?4:g)-agc_g)*.1f;}a*=agc_g;}else if(aB_kind==2){vg_hoor(a);lr+=(a-lr)*.16f;a+=(a-lr)*.8f;}x+=a*aB.v;}}
  x+=crackle();
  if(aR.on){x+=snext(&aR,0,0)*1.1f;if(aR.pos>=aR.to)aR.on=0;}
  for(int k=0;k<8;k++){Tone*z=&tn[k];if(z->n<=0)continue;if(z->wait>0){z->wait--;continue;}z->p+=z->f;z->f+=z->to;if(z->p>=1)z->p-=1;float w=z->p<.5f?z->p*4-1:3-z->p*4;x+=w*z->v*22000*((float)z->n*z->dv/(z->v+1e-6f));z->n--;}
  if(scratch>0){scratch--;rs_=rs_*1664525u+1013904223u;float w=(int32_t)rs_*(1.f/2147483648.f);int q=scratch%3300;if(q<1900)x+=w*1500*(q<400?q/400.f:1);}
  dc+=(x-dc)*.012f;x-=dc*.7f; /* the little speaker gives nothing under 200 Hz */
  x*=asnd?.86f:0;{float p=fabsf(x);lim=p>lim?p:lim*.99994f;if(lim>27000)x*=27000/lim;} /* a limiter: loud things push the rest down a little, nothing cracks */
  o[i]=x>32000?32000:x<-32000?-32000:(int16_t)x;}}
static float apos(void){long p;Uint32 t;SDL_LockAudio();p=acb;t=acbt;SDL_UnlockAudio();if(!aM.on)return aM.d?(float)aM.pos/frate(&aM):0;float e=(SDL_GetTicks()-t)*.001f;if(e>.06f)e=.06f;float r=(float)p/frate(&aM)-1024.f/ASR+e;return r<0?0:r;}
