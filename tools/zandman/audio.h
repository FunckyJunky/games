/* audio.h - the mixer: one voice, music, sounds that go on and sounds that happen once. All are small mp3s that are read
 * from the card while they play (22050 Hz, mono), so that nothing has to fit in memory. */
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
#define DELAY 1105
typedef struct{char n[14];u8*d;int len;}Snd;static Snd snds[96];static int nsnd;
typedef struct{const u8*d;int len,off;mp3dec_t dec;int16_t pcm[1152];int have,at,skip;long pos;int on,loop,end;float v,to,sp,rate,ph;char n[14];}Str;
static Str aV,aM[2],aA[4],aS[7],aX,aC;/* aX the singing of the theme, aC the calm music of the menus */static volatile int sing_=0,calm_=0,xk=0;static float xv=0,cv=0;static int mcur;static float volm=1,vols=1;static volatile long acb;static volatile Uint32 acbt;static int apause=0,snd_ok=0; /* 0: no speaker, the clock runs by itself */static float pulse_=0,pulset=0;
static Snd*snd_get(const char*n){for(int i=0;i<nsnd;i++)if(!strcmp(snds[i].n,n))return &snds[i];if(nsnd>=96)return 0;char p[400];snprintf(p,sizeof p,"%sdata/a/%s.mp3",gdir,n);int f=open(p,O_RDONLY);if(f<0){fprintf(stderr,"no sound %s\n",n);return 0;}struct stat q;fstat(f,&q);u8*d=mmap(0,q.st_size,PROT_READ,MAP_PRIVATE,f,0);close(f);if(d==MAP_FAILED)return 0;Snd*s=&snds[nsnd++];snprintf(s->n,14,"%s",n);s->d=d;s->len=q.st_size;volatile u8 t=d[0];(void)t;return s;}
static int frsize(const u8*h){static const u8 K[15]={0,8,16,24,32,40,48,56,64,80,96,112,128,144,160};if(h[0]!=255||(h[1]&0xfe)!=0xf2||(h[2]>>4)==0||(h[2]>>4)==15||(h[2]&12))return 0;return 72*K[h[2]>>4]*1000/22050+((h[2]>>1)&1);}
static int fbr(const u8*d){static const u8 K[15]={0,8,16,24,32,40,48,56,64,80,96,112,128,144,160};return K[d[2]>>4];}
static void s_load(Str*s,Snd*q,float at){/* call with the sound locked */s->d=q->d;s->len=q->len;s->off=0;s->have=s->at=0;s->skip=DELAY;s->end=0;s->ph=0;s->pos=0;mp3dec_init(&s->dec);strcpy(s->n,q->n);if(at>.02f){double fr=72.*fbr(q->d)*1000/22050;long p=at*ASR,want=p+DELAY;int k=want/576-2;if(k<0)k=0;int o=(int)(k*fr+.5)-3;if(o<0)o=0;while(o+200<s->len){int z=frsize(s->d+o);if(z&&frsize(s->d+o+z))break;o++;}if(o+200<s->len){k=(int)(o/fr+.5);s->off=o;s->skip=want-(long)k*576;if(s->skip<0)s->skip=0;s->pos=p;}}}
static float s_next(Str*s){while(s->at>=s->have){int z=0;while(s->off+4<s->len&&!(z=frsize(s->d+s->off)))s->off++;if(s->off+4>=s->len||s->off+z>s->len){if(s->loop){s->pos=0;s->off=0;s->skip=DELAY;mp3dec_init(&s->dec);continue;}s->end=1;s->on=0;return 0;}
  mp3dec_frame_info_t in;int n=mp3dec_decode_frame(&s->dec,s->d+s->off,s->len-s->off,s->pcm,&in);s->off+=z;if(n<=0){n=576;memset(s->pcm,0,n*2);}s->have=n;if(s->skip>=n){s->skip-=n;s->at=n;}else{s->at=s->skip;s->skip=0;}}s->pos++;return s->pcm[s->at++];}
static float s_run(Str*s){if(s->rate>.97f&&s->rate<1.03f)return s_next(s);float x=0;s->ph+=s->rate;int c=0;static float last;while(s->ph>=1&&s->on){x+=s_next(s);s->ph-=1;c++;}if(c)last=x/c;return last;}
static volatile float tick_=0,tickf=0; /* a few grains of sand that fall: the sound of the menu */
static void audio_cb(void*u,Uint8*st,int len){(void)u;int16_t*o=(int16_t*)st;int n=len/2;static float lim=0,dc=0,ht=0;acb=aV.pos;acbt=SDL_GetTicks();if(apause&&tick_<=.004f&&!aC.on){memset(st,0,len);return;}
 for(int i=0;i<n;i++){float x=0;if(aV.on&&!apause)x+=s_next(&aV)*1.05f;float m=0;for(int k=0;k<2;k++)if(aM[k].on&&!apause){aM[k].v+=(aM[k].to-aM[k].v)*aM[k].sp;if(aM[k].to<=0&&aM[k].v<.002f)aM[k].on=0;else{float y=s_next(&aM[k]);if(aX.on&&k==xk)y+=s_next(&aX)*xv;m+=y*aM[k].v;}}cv+=((calm_?1:0)-cv)*(calm_?.00007f:.0002f);xv+=((sing_?1:0)-xv)*.0004f;if(!sing_&&xv<.002f)aX.on=0;x+=m*volm*(1-cv);if(aC.on){if(!calm_&&cv<.003f)aC.on=0;else x+=s_next(&aC)*cv*volm;}float q=0;for(int k=0;k<4;k++)if(aA[k].on&&!apause){aA[k].v+=(aA[k].to-aA[k].v)*.00008f;if(aA[k].to<=0&&aA[k].v<.002f)aA[k].on=0;else q+=s_next(&aA[k])*aA[k].v;}for(int k=0;k<7;k++)if(aS[k].on&&!apause)q+=s_run(&aS[k])*aS[k].v;
  if(pulse_>0&&!apause){/* a heart: two soft knocks, with enough above 200 Hz to be heard */ht+=pulse_/ASR*(pulse_>1.5f?1.05f:1.2f);if(ht>=1)ht-=1;float a=ht,b=ht-.24f;float e=(a<.12f?(.12f-a)*8:0)*sn(a*1500-a*a*4200)+(b>0&&b<.1f?(.1f-b)*7:0)*sn(b*1300-b*b*4000);q+=e*9000;}
  if(tick_>.004f){static float a=0,b=0;static u32 r=7;r=r*1664525u+1013904223u;float w=(int32_t)r*(1.f/2147483648.f);a+=(w-a)*(.25f+tickf*.3f);b+=(a-b)*.12f;q+=(a-b)*tick_*((r>>9)%7<3?16000:5200);tick_*=.99925f;}
  x+=q*vols;dc+=(x-dc)*.01f;x-=dc*.6f;{float p=ab(x);lim=p>lim?p:lim*.99992f;if(lim>29000)x*=29000/lim;}o[i]=x>32000?32000:x<-32000?-32000:(int16_t)x;}}
static float voice_t(void){SDL_LockAudio();long p=acb;Uint32 t=acbt;int on=aV.on&&!apause;SDL_UnlockAudio();float e=on?(SDL_GetTicks()-t)*.001f:0;if(e>.06f)e=.06f;float r=(float)p/ASR-(on?1536.f/ASR:0)+e;return r<0?0:r;}
static void voice(const char*n,float at){Snd*q=snd_get(n);SDL_LockAudio();if(q){s_load(&aV,q,at);aV.on=1;acb=aV.pos;acbt=SDL_GetTicks();}else aV.on=0;SDL_UnlockAudio();}
/* two sounds for the long pieces: cello and double bass, or the music box */
static int set_cel=1,boxed=0;static const char*alt(const char*n){if(!n||!set_cel||boxed)return n;return !strcmp(n,"m_theme")?"m_themec":!strcmp(n,"m_walk")?"m_walkc":!strcmp(n,"m_doll")?"m_dollc":n;}
static void music(const char*n,float v,float fade,int loop){n=alt(n);SDL_LockAudio();Str*c=&aM[mcur];float sp=1/(mx(fade,.05f)*ASR*.4f);if(n&&c->on&&c->to>0&&!strcmp(c->n,n)){c->to=v;c->sp=sp;SDL_UnlockAudio();return;}c->to=0;c->sp=sp;SDL_UnlockAudio();if(!n)return;Snd*q=snd_get(n);if(!q)return;SDL_LockAudio();mcur^=1;c=&aM[mcur];s_load(c,q,0);c->loop=loop;c->v=0;c->to=v;c->sp=sp;c->on=1;SDL_UnlockAudio();}
static void amb_(const char*n,float v){if(n[0]=='-'){SDL_LockAudio();for(int k=0;k<4;k++)aA[k].to=0;SDL_UnlockAudio();return;}for(int k=0;k<4;k++)if(aA[k].on&&!strcmp(aA[k].n,n)){aA[k].to=v;return;}if(v<=0)return;Snd*q=snd_get(n);if(!q)return;int j=-1;for(int k=0;k<4;k++)if(!aA[k].on)j=k;if(j<0)j=0;SDL_LockAudio();s_load(&aA[j],q,0);aA[j].loop=1;aA[j].v=0;aA[j].to=v;aA[j].on=1;SDL_UnlockAudio();}
/* the singing of the theme: only when nobody speaks and the story waits, and from the beginning of a sung line. It is a second
 * file (m_vox) next to the instruments (m_theme), started at the same place */
static const float SUNG[]={12.49f,14.76f,18.67f,22.3f,24.77f,31.13f,35.74f,56.07f,68.48f,72.01f,76.24f,93.56f,95.87f};
static int theme_(void){for(int k=0;k<2;k++)if(aM[k].on&&aM[k].to>0&&!strncmp(aM[k].n,"m_theme",7))return k;return -1;}
static void sing(int want,int now){int k=theme_();if(k<0||!want){sing_=0;return;}if(sing_&&k==xk&&aX.on)return;Snd*q=snd_get("m_vox");if(!q)return;SDL_LockAudio();float p=(float)aM[k].pos/ASR;int ok=now;for(unsigned i=0;i<sizeof SUNG/sizeof*SUNG;i++)if(p>SUNG[i]-.4f&&p<SUNG[i]-.02f)ok=1;if(ok){s_load(&aX,q,p);aX.loop=1;aX.on=1;xk=k;xv=0;sing_=1;}else sing_=0;SDL_UnlockAudio();}
static void calm(int on){if(on&&!calm_&&!aC.on){Snd*q=snd_get("m_calm");if(!q)return;SDL_LockAudio();s_load(&aC,q,0);aC.loop=1;aC.on=1;SDL_UnlockAudio();}calm_=on;}
/* the pen: a few soft strokes, then silence */
static void pen_rest(float dt){static float t=0;int on=0;for(int k=0;k<4;k++)if(aA[k].on&&aA[k].to>0&&!strcmp(aA[k].n,"s_pen")){on=1;t+=dt;if(t>2.6f)aA[k].to=0;}if(!on)t=0;}
static void sfx(const char*n,float v,float r){Snd*q=snd_get(n);if(!q)return;int j=0;long m=-1;for(int k=0;k<7;k++){if(!aS[k].on){j=k;break;}if(aS[k].pos>m){m=aS[k].pos;j=k;}}SDL_LockAudio();s_load(&aS[j],q,0);aS[j].loop=0;aS[j].v=v*.85f;aS[j].rate=r;aS[j].on=1;SDL_UnlockAudio();}
static void hush(void){SDL_LockAudio();aV.on=0;for(int k=0;k<4;k++)aA[k].on=0;for(int k=0;k<7;k++)aS[k].on=0;pulse_=0;SDL_UnlockAudio();}
