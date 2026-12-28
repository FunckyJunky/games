/* error.offline - a morning in a little hut by the sea, new every day (FunKey S, SDL 1.2, 240x240).
 * app.c draws and decides; this file is the machine around it: screen, buttons, sound, clock, card, lid. */
#include "app.c"
#include "state.h"
#include "audio.h"
#include <dirent.h>
#include <signal.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#define APP "erroroffline"
static char sdir[400],spath[460],exedir[400];static char**g_argv;static int running=1;static volatile sig_atomic_t lid;static void on_usr1(int s){(void)s;lid=1;}
static const char*ap(const char*f){static char p[2][560];static int k;k^=1;snprintf(p[k],sizeof p[k],"%s/%s",adir,f);return p[k];}
/* ---- the clock: civil time without libc's time zone files */
static int days_(int y,int m,int d){y-=m<=2;int e=y/400,yo=y-e*400,doy=(153*(m+(m>2?-3:9))+2)/5+d-1,doe=yo*365+yo/4-yo/100+doy;return e*146097+doe-730425;} /* 2000-01-01 = 0 */
static int nday=DAY_NUM;
static void clock_(void){time_t t=time(0);struct tm*m=localtime(&t);if(!m)return;nday=days_(m->tm_year+1900,m->tm_mon+1,m->tm_mday);if(getenv("EO_TIME")){int h=0,q=0,dd=0;if(sscanf(getenv("EO_TIME"),"%d:%d:%d",&dd,&h,&q)>=2){nday=DAY_NUM+dd;m->tm_hour=h;m->tm_min=q;}}clockday=nday;nmin=(long)nday*1440+m->tm_hour*60+m->tm_min;nowm=m->tm_hour*60+m->tm_min+m->tm_sec/60.f;}
static void tell_(void){clock_();long g=lastmin>=0?nmin-lastmin:-1;if(g<0&&lastmin>=0)g=0;if(g>1000000)g=1000000;today(nday,nowm,(int)g);}
/* ---- what is kept on the card */
static void save_state(void){char tmp[500];mkdir(sdir,0755);snprintf(tmp,sizeof tmp,"%s.new",spath);FILE*f=fopen(tmp,"w");if(!f)return;clock_();
 state_write(f);fflush(f);fsync(fileno(f));fclose(f);rename(tmp,spath);}
static void load_state(void){FILE*f=fopen(spath,"r");if(!f)return;state_read(f);fclose(f);}
/* what he tells her goes in one list on the card, a line for each answer: day and time, question, answer. error.sync brings it to the big Glovia
 * (src/glo_funkey.js), the QR of vraag2.h brings the same words to the phone. One file only: two would overwrite each other there. */
static void tell_her(const char*q,const char*q2,const char*a){char p[480];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);mkdir(sdir,0755);if(access(p,F_OK)){char o[480],n[480];snprintf(o,sizeof o,"%s/antwoorden.csv",sdir);snprintf(n,sizeof n,"%s/antwoorden.oud",sdir);rename(o,n);}
 FILE*f=fopen(p,"a");if(!f)return;char b[256];snprintf(b,sizeof b,"%s%s%s\t%s",q,q2?" ":"",q2?q2:"",a);fprintf(f,"%s %02d:%02d\t",DAY_DATE,(int)nowm/60%24,(int)nowm%60);
 put8(f,b);fputc('\n',f);fclose(f);}
/* how the hut stands goes along in the same file, as one line that is written anew each time you leave: error.sync brings it to error.blue, where it is put together with the phone
 * (public/error.online/stand.js). A line that starts with # is never a remark for her journal. */
static void stand_log(void){char p[480],t[500];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);snprintf(t,sizeof t,"%s/glovia.new",sdir);FILE*s=fopen(spath,"r");if(!s)return;FILE*o=fopen(t,"w");if(!o){fclose(s);return;}
 FILE*f=fopen(p,"r");static char l[12000];if(f){while(fgets(l,sizeof l,f))if(!strstr(l,"\t#stand\t"))fputs(l,o);fclose(f);}
 fprintf(o,"%s %02d:%02d\t#stand\t",DAY_DATE,(int)nowm/60%24,(int)nowm%60);int c;while((c=fgetc(s))!=EOF)if(c=='\n')fputc('~',o);else if(c>=128){fputc(0xc0|c>>6,o);fputc(0x80|(c&63),o);}else if(c>31&&c!='~')fputc(c,o);fputc('\n',o);fclose(s);fflush(o);int bad=ferror(o);fsync(fileno(o));fclose(o);if(bad)remove(t);else rename(t,p);}
static void answers_log(void){static int done=0;if(done||qstep<QN||hist[0].date!=DAY_NUM)return;done=1;char p[480];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);FILE*f=fopen(p,"r");char l[300];int old=0;if(f){while(fgets(l,sizeof l,f))if(!strncmp(l,DAY_DATE,10)&&strstr(l,"\tHoe heb je geslapen?\t"))old=1;fclose(f);}if(old)return;
 for(int i=0;i<QN;i++){char a[80];if(i)snprintf(a,sizeof a,"%s",qlabel(i,qv[i]));else snprintf(a,sizeof a,"%d van 10, %s",qv[0],qlabel(0,qv[0]));tell_her(i<6?QT_[i][0]:DAY_Q[0],i<6?QT_[i][1]:DAY_Q[1],a);}}
static void bank_log(void){static int done=-1;if(done<0)done=nban;for(;done<nban;done++){const Bq*q=&BQ[bans[done]>>2];tell_her(q->q[0],q->q[1],q->a[bans[done]&3]);}}
/* the words he typed */
static void brief_log(void){for(int i=0;i<nntq;i++){if(ntq[i].q>=0){const Bq*q=BQ+ntq[i].q;char b[NTL+40];snprintf(b,sizeof b,"%s (zelf getypt)",ntq[i].t);tell_her(q->q[0],q->q[1],b);}else tell_her("Getypt, om te onthouden voor later",0,ntq[i].t);}nntq=0;}
static void woord_log(void){for(int i=0;i<nwnw;i++){int q=wnw[i];tell_her(WQ[q].q[0],WQ[q].q[1],ww_[q]);}nwnw=0;}
/* what he said yes or no to */
static void klets_log(void){for(int i=0;i<kn_;i++){const Kl*K=KLQ+(klo_[i]>>1);tell_her(K->t[0][0],K->t[0][1],klo_[i]&1?"ja":"nee");}kn_=0;}
/* the sound link (toon.h, stuur.h): the same text that error.sync takes from the card, as sound. Whole days, the newest ones first when it would not fit; and how the hut stands, without the journal */
static uint8_t tonp[TMAXB+64];static char tontx[TMAXT+4];static long daynum(const char*l){int y,m,d;return sscanf(l,"%d-%d-%d",&y,&m,&d)==3?days_(y,m,d):-1;}
static int ton_tekst(void){static char st[9800],l[12000];int ns=0,n=0;save_state();FILE*f=fopen(spath,"r");if(f){while(fgets(l,sizeof l,f)){if(!strncmp(l,"jd ",3)||!strncmp(l,"jr ",3)||!strncmp(l,"wf ",3)||!strncmp(l,"ws ",3)||!strncmp(l,"wr ",3))continue;for(char*p=l;*p&&ns<(int)sizeof st-4;p++){u8 c=*p;if(c=='\n')st[ns++]='~';else if(c>=128){st[ns++]=0xc0|c>>6;st[ns++]=0x80|(c&63);}else if(c>31&&c!='~')st[ns++]=c;}}fclose(f);}st[ns]=0;
 char p[480];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);long from=bt[3]==1?clockday:bt[3]==0?btd:0;for(int tries=0;tries<400;tries++){n=0;int vol=0;long first=1<<30;f=fopen(p,"r");if(f){while(fgets(l,sizeof l,f)){if(strstr(l,"\t#"))continue;long d=daynum(l);if(d<from)continue;if(d<first)first=d;int z=strlen(l);if(n+z>TMAXT-ns-60){vol=1;continue;}memcpy(tontx+n,l,z);n+=z;}fclose(f);}if(!vol)break;from=first+1;}
 if(n&&tontx[n-1]!='\n')tontx[n++]='\n';n+=snprintf(tontx+n,TMAXT-n,"%s %02d:%02d\t#stand\t%s\n",DAY_DATE,(int)nowm/60%24,(int)nowm%60,st);return n;}
static void ton_stap(void){if(tonstop){tonstop=0;ton.on=0;}if(tonvraag){int w=tonvraag;tonvraag=0;ton.on=0;int n=w==2?snprintf(tontx,TMAXT,"#test\tHallo! Hier is Glovia, op de FunKey.\n"):ton_tekst(),k=tpack((u8*)tontx,n,tonp);if(k>0){SDL_LockAudio();ton_start(tonp,k,bt[0],bt[1],bt[2],bt[4]==1?1:bt[4]==2?3:0);SDL_UnlockAudio();}tst_.fout=k<=0;tst_.len=k;tst_.een=ton_secs(k,bt[0]);}
 tst_.on=ton.on;tst_.i=ton.i;tst_.n=ton.n;tst_.r=ton.r;tst_.t=ton.i*(float)tplen(ton.tempo)/TR+ton.at/(float)TR;}
/* the song he likes best goes to Glovia once, when it is another one than before: that is what the songs of the coming days can be made after (DAILY.md) */
static void smaak_log(void){static float w=0;if(app>=0||mon||(w+=.03f)<20)return;w=0;int b=-1;for(int i=0;i<=NLIB;i++)if(mscore(i)>=4&&(b<0||mscore(i)>mscore(b)))b=i;if(b<0)return;unsigned h=mhash(mname(b));if(h==mzf)return;Muz*o=mfind(mzf);if(o&&o->s>=mscore(b))return;mzf=h;tell_her("Lied dat je het vaakst laat spelen",0,mname(b));}
/* ---- podcasts that error.sync puts on the card */
static char podp[12][300];static time_t podt[12];
static void podscan(const char*dir,int deep){DIR*d=opendir(dir);if(!d)return;struct dirent*e;while((e=readdir(d))){if(e->d_name[0]=='.')continue;char p[300];if(snprintf(p,sizeof p,"%s/%s",dir,e->d_name)>=(int)sizeof p)continue;struct stat s;if(stat(p,&s))continue;if(S_ISDIR(s.st_mode)){if(deep>0)podscan(p,deep-1);continue;}int n=strlen(p);if(n<5||strcasecmp(p+n-4,".mp3")||s.st_size>400000000)continue;
  int k=npod<12?npod++:11;if(k==11&&npod==12&&podt[11]>=s.st_mtime&&podp[11][0])continue;while(k>0&&podt[k-1]<s.st_mtime){memcpy(podp[k],podp[k-1],300);podt[k]=podt[k-1];k--;}snprintf(podp[k],300,"%s",p);podt[k]=s.st_mtime;}closedir(d);}
static void podfind(void){podscan("/mnt/Music/Podcasts",2);podscan("/mnt/FunKey/Music/Podcasts",2);if(getenv("EO_POD"))podscan(getenv("EO_POD"),2);for(int i=0;i<npod;i++){const char*b=strrchr(podp[i],'/')+1;int n=0;for(;b[n]&&b[n]!='.'&&n<95;n++)pod[i][n]=b[n]=='_'?' ':(u8)b[n]<128&&(u8)b[n]>31?b[n]:'?';pod[i][n]=0;}}
/* ---- music clips: in the app (assets/clips), and what he put on the card himself (clip.h) */
static char clpp[NCLIP][300];
static void clipscan(const char*dir){DIR*d=opendir(dir);if(!d)return;struct dirent*e;while((e=readdir(d))){int l=strlen(e->d_name);if(e->d_name[0]=='.'||l<8||strcasecmp(e->d_name+l-7,".eoclip")||nclip>=NCLIP)continue;char p[300];if(snprintf(p,sizeof p,"%s/%s",dir,e->d_name)>=(int)sizeof p)continue;
  int n;uint8_t*m=mapped(p,&n);if(!m)continue;int k=nclip,two=0;ClipH h;if(clip_head(m,n,&h))for(int i=0;i<k;i++)two|=!strcmp(clips[i].h.title,h.title);if(two||!clipadd(m,n)){munmap(m,n);continue;}snprintf(clpp[k],300,"%s",p);}closedir(d);}
static void clipfind(void){clipscan(adir);clipscan("/mnt/Clips");clipscan("/mnt/Music/Clips");clipscan("/mnt/Music");clipscan("/mnt/FunKey/Clips");clipscan("/mnt");if(getenv("EO_CLIP"))clipscan(getenv("EO_CLIP"));}
/* ---- sound follows what app.c asks for */
static int cur=0,hasau=0;
static void snd_(void){int s=sound();if(!s)return;asnd=osnd;
 if(s>S_NONE&&s<S_NTRK){tone(300,.12f,oclk?.05f:0,520,0);cur=0;SDL_LockAudio();aM.on=0;SDL_UnlockAudio();int ok=0;aM_hz=ASR;if(TR_[s].f)ok=sopen(&aM,ap(TR_[s].f));if(ok&&hasau){cur=s;SDL_LockAudio();aM.on=1;aM.end=0;SDL_UnlockAudio();}return;}
 if(!oclk&&(s==S_BLIP||s==S_OPEN||s==S_BACK||s==S_PAGE))return;
 switch(s){case S_BLIP:tone(660,.07f,.10f,0,0);break;case S_OPEN:tone(440,.22f,.12f,990,0);break;case S_BACK:tone(520,.16f,.10f,260,0);break;case S_PAGE:tone(300,.12f,.10f,520,0);break;case S_N0:case S_N1:case S_N2:case S_N3:tone((const float[]){659,523,392,294}[s-S_N0],.38f,.2f,0,0);break;case S_WIN:for(int i=0;i<4;i++)tone((const float[]){523,659,784,1047}[i],.3f,.14f,0,i*.11f);break;case S_PEN:scratch=ASR*1.1f;break;}
 if(s==S_STOP){cur=0;SDL_LockAudio();aM.on=0;SDL_UnlockAudio();}}
static float media(void){if(!cur)return -1;if(aM.end)return TR_[cur].len+30;return apos();}
static void mix_(void){float t=seekto();if(cur){if(cur==S_WALK&&aM.end){sseek(&aM,0);aM.on=1;}if(t>=0){sseek(&aM,t);aM.on=1;}int p=paused()||menuopen();SDL_LockAudio();if(!aM.end)aM.on=!p;SDL_UnlockAudio();}
 /* music under the time machine */
 int w=cur==S_TM&&app==8&&!menu&&!aM.end;if(w&&!aU.d)sopen(&aU,ap("TMM.mp3"));aU.to=w?1.f:0;if(w)aU.on=1;else if(aU.v<.01f&&aU.d&&app!=8){SDL_LockAudio();aU.on=0;SDL_UnlockAudio();sfree(&aU);}else if(menu)aU.to=.0f;
 /* the song of today: music and singing run side by side, so they stay together however they fade */
 float vm=vmus(),vv=vvoc();int b=vm>0||vv>0;if(b&&!aS.on){if(!aS.d){sopen(&aS,ap("SOM.mp3"));sopen(&aV,ap("SOV.mp3"));}sseek(&aS,bgt);sseek(&aV,bgt);SDL_LockAudio();aS.v=0;aV.v=0;aS.on=aS.d!=0;aV.on=aV.d!=0;SDL_UnlockAudio();}
 aS.to=vm;aV.to=vv;if(aS.on){if(!b&&aS.v<.012f&&aV.v<.012f){SDL_LockAudio();aS.on=aV.on=0;SDL_UnlockAudio();}else if(b)bgpos((float)aS.pos/ASR);}
 /* the program: a podcast from the card, or the radio */
 {static int file=-1,ser=-1,who=-1;int c=pgcode();if(c&&pgser()!=ser){ser=pgser();int w=c==PG_POD||c==PG_CLIP?pgwhich():0;if(c!=file||w!=who||!aB.d){char q[24];snprintf(q,sizeof q,c==PG_SHOW?"SH.mp3":c==PG_TALK?"rb.mp3":c==PG_REC?"SO.mp3":"L%d.mp3",c-PG_REC-1);
   SDL_LockAudio();aB.on=0;SDL_UnlockAudio();int ok=c==PG_POD?(w>=0&&w<npod&&sopen_(&aB,podp[w],1)):c==PG_CLIP?(w>=0&&w<nclip&&sopen_(&aB,clpp[w],1)):sopen(&aB,ap(q));file=ok?c:-1;who=w;if(ok){aB.v=0;aB_hz=frate(&aB);aB_kind=c==PG_POD?1:c>=PG_REC||c==PG_CLIP?2:0;agc_e=LEV_*LEV_;agc_g=1;}else if(c==PG_POD){bgs=P_NONE;podon=-1;}}}
  float t=pgseek();if(aB.d&&file==c&&c&&hasau){if(t>=0)sseek(&aB,t);float v=vpg();aB.to=v;if(v>0&&!aB.on&&!aB.end)aB.on=1;if(v<=0&&aB.v<.006f)aB.on=0;pgpos(ser,(float)aB.pos/aB_hz,slen_(&aB),aB.end);if(aB.end&&c!=PG_POD)aB.on=0;}
  else if(aB.d){aB.to=0;if(aB.v<.006f){SDL_LockAudio();aB.on=0;SDL_UnlockAudio();if(!c){Str o;SDL_LockAudio();o=aB;memset(&aB,0,sizeof aB);SDL_UnlockAudio();sfree(&o);file=ser=-1;}}}}
 vfire=fire();
 int c=chat();if(c>=0&&osnd){static int f=-1;int d=c>=2000?3:c>=1000?2:c>=VON;if(f!=d||!aR.d){if(sopen(&aR,ap(d==3?"kl.mp3":d==2?"vq.mp3":d?"dv.mp3":"vo.mp3")))f=d;}if(aR.d){float a=chata(c)-.02f;if(a<0)a=0;sseek(&aR,a);SDL_LockAudio();aR.to=(a+chatl(c)+.1f)*ASR;aR.on=1;SDL_UnlockAudio();}}
 asnd=osnd;}
/* ---- buttons and screen */
static int key_to(SDLKey k){switch(k){case SDLK_u:case SDLK_UP:return K_U;case SDLK_d:case SDLK_DOWN:return K_D;case SDLK_l:case SDLK_LEFT:return K_L;case SDLK_r:case SDLK_RIGHT:return K_R;case SDLK_a:return K_A;case SDLK_b:case SDLK_SPACE:return K_B;case SDLK_x:return K_X;case SDLK_y:return K_Y;case SDLK_m:return K_LB;case SDLK_n:return K_RB;case SDLK_s:case SDLK_RETURN:return K_S;case SDLK_k:return K_F;case SDLK_q:case SDLK_ESCAPE:return K_M;default:return -1;}}
static SDL_Surface*screen;static int scale=1;
static void present(void){if(SDL_MUSTLOCK(screen))SDL_LockSurface(screen);for(int y=0;y<240*scale;y++){uint16_t*r=(uint16_t*)((uint8_t*)screen->pixels+y*screen->pitch);const u8*s=fb[y/scale][0];if(scale==1)for(int x=0;x<240;x++,s+=3)r[x]=(s[0]>>3)<<11|(s[1]>>2)<<5|s[2]>>3;else for(int x=0;x<240*scale;x++){const u8*q=s+x/scale*3;r[x]=(q[0]>>3)<<11|(q[1]>>2)<<5|q[2]>>3;}}if(SDL_MUSTLOCK(screen))SDL_UnlockSurface(screen);SDL_Flip(screen);}
static int loadday(void){int n;uint8_t*d=slurp(ap("day.bin"),&n);if(!d)return 0;int ok=n==D_LEN;if(ok)memcpy(blob,d,n);free(d);return ok;}
/* the lid falls, or he keeps Menu down: about three seconds until the power goes. In the first one she calls something (brief.h), already unpacked in memory; meanwhile everything is saved */
static int16_t lidpcm[ASR*3/2];static int lidn=0,lidw=0,lidslot=-1;
static void lid_klaar(void){int sl=tslot();if(sl==lidslot&&lidn)return;lidslot=sl;static Str z;memset(&z,0,sizeof z);lidn=0;if(!sopen_(&z,ap("vo.mp3"),1))return;lidw=lidk(clockday*1440+(int)nowm+(int)(ot*3));int c=LIDC(lidw);sseek(&z,VOA[c]-.01f);int n=(VOL_[c]+.06f)*ASR;if(n>(int)(sizeof lidpcm/2))n=sizeof lidpcm/2;for(int i=0;i<n&&!z.end;i++)lidpcm[i]=snext(&z,0,0);sfree(&z);lidn=n;}
static float lid_roep(void){if(lidn<100||!osnd||!osay||quit>0)return 0;SDL_LockAudio();lidat=0;lidlen=lidn;lidsnd=lidpcm;SDL_UnlockAudio();zin(LIDC(lidw));return (float)lidn/ASR;}
static void quit_for_lid(void){Uint32 t0=SDL_GetTicks();float du=lid_roep();
#ifdef FUNKEY
 if(system("powerdown handle")){}
#endif
 if(du>0){rect(0,0,W,H,0x0c080c);sit=0;ncap=0;arm=1;glovia(0,0,-1,1,0,0,1);blit(120-72,190-132,2,0,0,0);TCO(LID_[lidw],204,tlen(LID_[lidw],2)<232?2:1,0xfff0dc);present();}
 save_state();stand_log();{char p[480];snprintf(p,sizeof p,"%s/resume",sdir);FILE*f=fopen(p,"w");if(f){fprintf(f,"%d %ld\n",DAY_NUM,nmin);fclose(f);}}{int w=(int)(du*1000)+90-(int)(SDL_GetTicks()-t0);if(w>0&&w<1500)SDL_Delay(w);}SDL_CloseAudio();SDL_Quit();
#ifdef FUNKEY
 if(system("keymap default")){}
 execlp("instant_play","instant_play","save",g_argv[0],(char*)NULL);execlp("powerdown","powerdown","now",(char*)NULL);
#endif
 exit(0);}
#ifdef TEST
#include "test.h"
#endif
int main(int argc,char**argv){g_argv=argv;(void)argc;snprintf(exedir,sizeof exedir,"%s",argv[0]);{char*s=strrchr(exedir,'/');if(s)*s=0;else strcpy(exedir,".");}adir=getenv("EO_DATA")?getenv("EO_DATA"):exedir;
#ifdef FUNKEY
 {char c[64];snprintf(c,sizeof c,"pid record %d",(int)getpid());if(system(c)){}}snprintf(sdir,sizeof sdir,"/mnt/FunKey/.%s",APP);
#else
 scale=getenv("SDL_VIDEODRIVER")?1:3;snprintf(sdir,sizeof sdir,".%s",APP);
#endif
 if(getenv("EO_DIR"))snprintf(sdir,sizeof sdir,"%s",getenv("EO_DIR"));snprintf(spath,sizeof spath,"%s/save.txt",sdir);signal(SIGUSR1,on_usr1);
 if(!loadday()){if(access("day.bin",R_OK)==0){adir=".";}if(!loadday()){fprintf(stderr,"no day.bin\n");return 1;}}
 init();load_state();podfind();clipfind();
#ifdef TEST
 return test_main(argc,argv);
#endif
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
#ifdef FUNKEY
 screen=SDL_SetVideoMode(240,240,16,SDL_HWSURFACE|SDL_DOUBLEBUF);
#else
 screen=SDL_SetVideoMode(240*scale,240*scale,16,SDL_SWSURFACE);SDL_WM_SetCaption("Glovia",NULL);
#endif
 if(!screen)return 1;SDL_ShowCursor(SDL_DISABLE);{SDL_AudioSpec w;memset(&w,0,sizeof w);w.freq=ASR;w.format=AUDIO_S16SYS;w.channels=1;w.samples=1024;w.callback=audio_cb;if(SDL_OpenAudio(&w,NULL)==0){hasau=1;SDL_PauseAudio(0);}}
 sopen(&aR,ap("vo.mp3"));tell_();opening();
 Uint32 last=SDL_GetTicks(),sv=last;int maxf_=getenv("EO_FRAMES")?atoi(getenv("EO_FRAMES")):0,n=0;
 while(running){Uint32 now=SDL_GetTicks();float dt=(now-last)*.001f;last=now;if(dt>.1f)dt=.1f;if(dt<.001f)dt=.001f;SDL_Event e;
  while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)running=0;else if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){int k=key_to(e.key.keysym.sym);if(k>=0){if(e.type==SDL_KEYDOWN&&app>=0&&app!=6)aR.on=0;key(k,e.type==SDL_KEYDOWN);snd_();}}}
  if(lid)quit_for_lid();
#ifndef FUNKEY
  {static const char*ks;static int in=0;if(!in){in=1;ks=getenv("EO_KEYS");}/* for tests: "12.5:A 14:B" = seconds and button; @N puts her at thing N */
   while(ks&&*ks){float t=atof(ks);if(SDL_GetTicks()*.001f<t)break;const char*q=strchr(ks,':');if(!q){ks=0;break;}if(q[1]=='@'){gx=mkx=OX[atoi(q+2)%N];cst=C_REST;hi=-1;}else{const char*A_="LRUDABSMXYFjn";const char*w=strchr(A_,q[1]);if(w){key(w-A_,1);snd_();key(w-A_,0);}}ks=strchr(q,' ');if(ks)ks++;}}
#endif
  tick(dt,media());ton_stap();snd_();mix_();present();answers_log();bank_log();woord_log();brief_log();klets_log();smaak_log();if(quitdone())running=0;if(maxf_&&n>=maxf_)running=0;
   if(n++%200==20)lid_klaar();
  if(now-sv>30000){sv=now;save_state();lastmin=nmin;}
  {Uint32 d=SDL_GetTicks()-now;if(d<30)SDL_Delay(30-d);}}
 save_state();stand_log();SDL_CloseAudio();SDL_Quit();
#ifdef FUNKEY
 if(system("keymap default")){}
#endif
 return 0;}
