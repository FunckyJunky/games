/* error.offline - a morning in a little hut by the sea, new every day (FunKey S, SDL 1.2, 240x240).
 * app.c draws and decides; this file is the machine around it: screen, buttons, sound, clock, card, lid. */
#include "app.c"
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
static int nday=DAY_NUM;static long nmin=0;static long lastmin=-1;
static void clock_(void){time_t t=time(0);struct tm*m=localtime(&t);if(!m)return;nday=days_(m->tm_year+1900,m->tm_mon+1,m->tm_mday);if(getenv("EO_TIME")){int h=0,q=0,dd=0;if(sscanf(getenv("EO_TIME"),"%d:%d:%d",&dd,&h,&q)>=2){nday=DAY_NUM+dd;m->tm_hour=h;m->tm_min=q;}}clockday=nday;nmin=(long)nday*1440+m->tm_hour*60+m->tm_min;nowm=m->tm_hour*60+m->tm_min+m->tm_sec/60.f;}
static void tell_(void){clock_();long g=lastmin>=0?nmin-lastmin:-1;if(g<0&&lastmin>=0)g=0;if(g>1000000)g=1000000;today(nday,nowm,(int)g);}
/* ---- what is kept on the card */
static int mask(const int*a,int n){int r=0;for(int i=0;i<n;i++)if(a[i])r|=1<<i;return r;}
static void save_state(void){char tmp[500];mkdir(sdir,0755);snprintf(tmp,sizeof tmp,"%s.new",spath);FILE*f=fopen(tmp,"w");if(!f)return;clock_();
 fprintf(f,"eo1\nopt");for(int i=0;i<20;i++)fprintf(f," %d",opt(i));fprintf(f,"\nlast %ld\nset %d %d %d\n",nmin,DAY_SET,found,hung);for(int i=0;i<7;i++)fprintf(f,"pin %d %d %d\n",i,(int)BP_[i][0],(int)BP_[i][1]);
 for(int i=0;i<7;i++)if(hist[i].date){fprintf(f,"day %d",hist[i].date);for(int k=0;k<QN;k++)fprintf(f," %d",hist[i].v[k]);fprintf(f,"\n");}
 fprintf(f,"today %d %d %d %d %d %d %d %d %d\n",DAY_NUM,mask(seen,N),mask(solved,4),pz,qstep,cabopen,showseen,(int)(showat<0?-10:showat*10),answers);fprintf(f,"log %d",nlog);for(int i=0;i<nlog;i++)fprintf(f," %d",logs[i]);
 fprintf(f,"\nsong %d %d %d\nme %d %d\nhi %d\n",bgs,bgp,(int)(bgt*10),(int)gx,(int)gy,hiseen);
 fprintf(f,"bank %u %u %u %u\n",basked[0],basked[1],basked[2],basked[3]);for(int a=0;a<nban;a+=30){fprintf(f,"ans %d",DAY_NUM);for(int i=a;i<nban&&i<a+30;i++)fprintf(f," %d",bans[i]);fprintf(f,"\n");}
 if(podon>=0&&podon<npod&&pgc==PG_POD&&pgt>5){snprintf(podname,sizeof podname,"%s",pod[podon]);podold=pgt>podlen-20&&podlen>0?0:pgt;}if(podname[0])fprintf(f,"pod %d %s\n",(int)podold,podname);fflush(f);fsync(fileno(f));fclose(f);rename(tmp,spath);}
static void load_state(void){FILE*f=fopen(spath,"r");char l[256];int a[16],q=0,had=0;if(!f)return;for(int i=0;i<16;i++)a[i]=0;
 while(fgets(l,sizeof l,f)){
  if(!strncmp(l,"opt",3)){char*p=l+3,*e;for(int i=0;i<20;i++){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>=0&&v<100)setopt(i,v);}}
  else if(sscanf(l,"last %ld",&lastmin)==1);
  else if(sscanf(l,"set %d %d %d",a,a+1,a+2)==3){if(a[0]==DAY_SET){found=a[1]&((1<<(TRN+1))-1);hung=a[2]&1;had=1;}}
  else if(sscanf(l,"pin %d %d %d",a,a+1,a+2)==3){if(had&&a[0]>=0&&a[0]<7){BP_[a[0]][0]=cl(a[1],8,182);BP_[a[0]][1]=cl(a[2],10,133);}}
  else if(sscanf(l,"day %d %d %d %d %d %d %d %d",a,a+1,a+2,a+3,a+4,a+5,a+6,a+7)==8){if(q<7&&a[0]<=DAY_NUM&&a[0]>DAY_NUM-7){if(!q&&a[0]!=DAY_NUM)q=1;if(q<7){hist[q].date=a[0];for(int k=0;k<QN;k++)hist[q].v[k]=a[k+1]<0?0:a[k+1]>=QM[k]?QM[k]-1:a[k+1];q++;}}}
  else if(sscanf(l,"today %d %d %d %d %d %d %d %d %d",a,a+1,a+2,a+3,a+4,a+5,a+6,a+7,a+8)==9){if(a[0]==DAY_NUM){had|=2;for(int i=0;i<N;i++)if(a[1]>>i&1){seen[i]=1;nseen++;}for(int i=0;i<4;i++)solved[i]=a[2]>>i&1;pz=a[3]<0||a[3]>2?0:a[3];qstep=a[4]<0?0:a[4]>QN?QN:a[4];cabopen=a[5]&1;if(cabopen){cabt=100;dig[0]=CODE_A;dig[1]=CODE_B;dig[2]=CODE_C;}showseen=a[6]&1;showat=a[7]*.1f;answers=a[8];if(hist[0].date==DAY_NUM)for(int k=0;k<QN;k++)qv[k]=hist[0].v[k];}else if(a[0]==DAY_NUM-1&&(a[2]&1))pzy=a[3];}
  else if(!strncmp(l,"log ",4)&&(had&2)){char*p=l+4;int n=strtol(p,&p,10);for(int i=0;i<n&&i<4;i++){long v=strtol(p,&p,10);if(v>=0&&v<4)logs[nlog++]=v;}}
  else if((had&2)&&sscanf(l,"song %d %d %d",a,a+1,a+2)==3){bgs=a[0]==P_SONG?P_SONG:P_NONE;bgp=a[1]&1;bgt=a[2]*.1f;if(bgt<0||bgt>SOLEN)bgt=0;}
  else if((had&2)&&sscanf(l,"me %d %d",a,a+1)==2){gx=mkx=cl(a[0],44,RW-44);gy=mky=cl(a[1],170,198);}
  else if((had&2)&&sscanf(l,"hi %d",a)==1)hiseen=a[0]&1;
  else if(sscanf(l,"bank %u %u %u %u",basked,basked+1,basked+2,basked+3)==4)basked[3]&=15;
  else if(!strncmp(l,"ans ",4)){char*p=l+4,*e;if(strtol(p,&p,10)==DAY_NUM)while(nban<128){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>=0&&v<NBQ*4)bans[nban++]=v;}}
  else if(!strncmp(l,"pod ",4)){char*p=l+4;podold=strtol(p,&p,10);if(*p==' ')p++;p[strcspn(p,"\n")]=0;snprintf(podname,sizeof podname,"%s",p);}}
 fclose(f);if(found>>TRN&1&&!(had&2))found&=~(1<<TRN);}
/* what he tells her goes in one list on the card, a line for each answer: day and time, question, answer. error.sync brings it to the big Glovia
 * (src/glo_funkey.js), the QR of vraag2.h brings the same words to the phone. One file only: two would overwrite each other there. */
static void tell_her(const char*q,const char*q2,const char*a){char p[480];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);mkdir(sdir,0755);if(access(p,F_OK)){char o[480],n[480];snprintf(o,sizeof o,"%s/antwoorden.csv",sdir);snprintf(n,sizeof n,"%s/antwoorden.oud",sdir);rename(o,n);}
 FILE*f=fopen(p,"a");if(!f)return;char b[256];snprintf(b,sizeof b,"%s%s%s\t%s",q,q2?" ":"",q2?q2:"",a);fprintf(f,"%s %02d:%02d\t",DAY_DATE,(int)nowm/60%24,(int)nowm%60);
 static const char*U="\u00e9\0\u00eb\0\u00ef\0\u00f6\0\u00fc\0\u00e8\0\u00e1\0\u00f3\0\u00e7\0\u00ea\0\u00e0\0\u00c9\0\u20ac\0\u00ed\0\u00fa\0\u00f1";for(const char*c=b;*c;c++){if((u8)*c<128){fputc(*c,f);continue;}const char*u=U;for(int n=(u8)*c-128;n>0&&n<16;n--)u+=strlen(u)+1;fputs(u,f);}fputc('\n',f);fclose(f);}
static void answers_log(void){static int done=0;if(done||qstep<QN||hist[0].date!=DAY_NUM)return;done=1;char p[480];snprintf(p,sizeof p,"%s/glovia.tsv",sdir);FILE*f=fopen(p,"r");char l[300];int old=0;if(f){while(fgets(l,sizeof l,f))if(!strncmp(l,DAY_DATE,10)&&strstr(l,"\tHoe heb je geslapen?\t"))old=1;fclose(f);}if(old)return;
 for(int i=0;i<QN;i++){char a[80];if(i)snprintf(a,sizeof a,"%s",qlabel(i,qv[i]));else snprintf(a,sizeof a,"%d van 10, %s",qv[0],qlabel(0,qv[0]));tell_her(i<6?QT_[i][0]:DAY_Q[0],i<6?QT_[i][1]:DAY_Q[1],a);}}
static void bank_log(void){static int done=-1;if(done<0)done=nban;for(;done<nban;done++){const Bq*q=&BQ[bans[done]>>2];tell_her(q->q[0],q->q[1],q->a[bans[done]&3]);}}
/* ---- podcasts that error.sync puts on the card */
static char podp[12][300];static time_t podt[12];
static void podscan(const char*dir,int deep){DIR*d=opendir(dir);if(!d)return;struct dirent*e;while((e=readdir(d))){if(e->d_name[0]=='.')continue;char p[300];if(snprintf(p,sizeof p,"%s/%s",dir,e->d_name)>=(int)sizeof p)continue;struct stat s;if(stat(p,&s))continue;if(S_ISDIR(s.st_mode)){if(deep>0)podscan(p,deep-1);continue;}int n=strlen(p);if(n<5||strcasecmp(p+n-4,".mp3")||s.st_size>400000000)continue;
  int k=npod<12?npod++:11;if(k==11&&npod==12&&podt[11]>=s.st_mtime&&podp[11][0])continue;while(k>0&&podt[k-1]<s.st_mtime){memcpy(podp[k],podp[k-1],300);podt[k]=podt[k-1];k--;}snprintf(podp[k],300,"%s",p);podt[k]=s.st_mtime;}closedir(d);}
static void podfind(void){podscan("/mnt/Music/Podcasts",2);podscan("/mnt/FunKey/Music/Podcasts",2);if(getenv("EO_POD"))podscan(getenv("EO_POD"),2);for(int i=0;i<npod;i++){const char*b=strrchr(podp[i],'/')+1;int n=0;for(;b[n]&&b[n]!='.'&&n<95;n++)pod[i][n]=b[n]=='_'?' ':(u8)b[n]<128&&(u8)b[n]>31?b[n]:'?';pod[i][n]=0;}}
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
 {static int file=-1,ser=-1,who=-1;int c=pgcode();if(c&&pgser()!=ser){ser=pgser();int w=c==PG_POD?pgwhich():0;if(c!=file||w!=who||!aB.d){char q[24];snprintf(q,sizeof q,c==PG_SHOW?"SH.mp3":c==PG_TALK?"rb.mp3":c==PG_REC?"SO.mp3":"L%d.mp3",c-PG_REC-1);
   SDL_LockAudio();aB.on=0;SDL_UnlockAudio();int ok=c==PG_POD?(w>=0&&w<npod&&sopen_(&aB,podp[w],1)):sopen(&aB,ap(q));file=ok?c:-1;who=w;if(ok){aB.v=0;aB_hz=frate(&aB);aB_kind=c==PG_POD?1:c>=PG_REC?2:0;agc_e=LEV_*LEV_;agc_g=1;}else if(c==PG_POD){bgs=P_NONE;podon=-1;}}}
  float t=pgseek();if(aB.d&&file==c&&c&&hasau){if(t>=0)sseek(&aB,t);float v=vpg();aB.to=v;if(v>0&&!aB.on&&!aB.end)aB.on=1;if(v<=0&&aB.v<.006f)aB.on=0;pgpos(ser,(float)aB.pos/aB_hz,slen_(&aB),aB.end);if(aB.end&&c!=PG_POD)aB.on=0;}
  else if(aB.d){aB.to=0;if(aB.v<.006f){SDL_LockAudio();aB.on=0;SDL_UnlockAudio();if(!c){Str o;SDL_LockAudio();o=aB;memset(&aB,0,sizeof aB);SDL_UnlockAudio();sfree(&o);file=ser=-1;}}}}
 vfire=fire();
 int c=chat();if(c>=0&&osnd){static int f=-1;int d=c>=1000?2:c>=VON;if(f!=d||!aR.d){if(sopen(&aR,ap(d==2?"vq.mp3":d?"dv.mp3":"vo.mp3")))f=d;}if(aR.d){float a=chata(c)-.02f;if(a<0)a=0;sseek(&aR,a);SDL_LockAudio();aR.to=(a+chatl(c)+.1f)*ASR;aR.on=1;SDL_UnlockAudio();}}
 asnd=osnd;}
/* ---- buttons and screen */
static int key_to(SDLKey k){switch(k){case SDLK_u:case SDLK_UP:return K_U;case SDLK_d:case SDLK_DOWN:return K_D;case SDLK_l:case SDLK_LEFT:return K_L;case SDLK_r:case SDLK_RIGHT:return K_R;case SDLK_a:return K_A;case SDLK_b:case SDLK_SPACE:return K_B;case SDLK_x:return K_X;case SDLK_y:return K_Y;case SDLK_s:case SDLK_RETURN:return K_S;case SDLK_k:return K_F;case SDLK_q:case SDLK_ESCAPE:return K_M;default:return -1;}}
static SDL_Surface*screen;static int scale=1;
static void present(void){if(SDL_MUSTLOCK(screen))SDL_LockSurface(screen);for(int y=0;y<240*scale;y++){uint16_t*r=(uint16_t*)((uint8_t*)screen->pixels+y*screen->pitch);const u8*s=fb[y/scale][0];if(scale==1)for(int x=0;x<240;x++,s+=3)r[x]=(s[0]>>3)<<11|(s[1]>>2)<<5|s[2]>>3;else for(int x=0;x<240*scale;x++){const u8*q=s+x/scale*3;r[x]=(q[0]>>3)<<11|(q[1]>>2)<<5|q[2]>>3;}}if(SDL_MUSTLOCK(screen))SDL_UnlockSurface(screen);SDL_Flip(screen);}
static int loadday(void){int n;uint8_t*d=slurp(ap("day.bin"),&n);if(!d)return 0;int ok=n==D_LEN;if(ok)memcpy(blob,d,n);free(d);return ok;}
static void quit_for_lid(void){
#ifdef FUNKEY
 if(system("powerdown handle")){}
#endif
 save_state();{char p[480];snprintf(p,sizeof p,"%s/resume",sdir);FILE*f=fopen(p,"w");if(f){fprintf(f,"%d %ld\n",DAY_NUM,nmin);fclose(f);}}SDL_CloseAudio();SDL_Quit();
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
 init();load_state();podfind();
#ifdef TEST
 return test_main(argc,argv);
#endif
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
#ifdef FUNKEY
 screen=SDL_SetVideoMode(240,240,16,SDL_HWSURFACE|SDL_DOUBLEBUF);
#else
 screen=SDL_SetVideoMode(240*scale,240*scale,16,SDL_SWSURFACE);SDL_WM_SetCaption("error.offline",NULL);
#endif
 if(!screen)return 1;SDL_ShowCursor(SDL_DISABLE);{SDL_AudioSpec w;memset(&w,0,sizeof w);w.freq=ASR;w.format=AUDIO_S16SYS;w.channels=1;w.samples=1024;w.callback=audio_cb;if(SDL_OpenAudio(&w,NULL)==0){hasau=1;SDL_PauseAudio(0);}}
 sopen(&aR,ap("vo.mp3"));tell_();opening();
 Uint32 last=SDL_GetTicks(),sv=last;int maxf_=getenv("EO_FRAMES")?atoi(getenv("EO_FRAMES")):0,n=0;
 while(running){Uint32 now=SDL_GetTicks();float dt=(now-last)*.001f;last=now;if(dt>.1f)dt=.1f;if(dt<.001f)dt=.001f;SDL_Event e;
  while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)running=0;else if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){int k=key_to(e.key.keysym.sym);if(k>=0){if(e.type==SDL_KEYDOWN&&app>=0&&app!=6)aR.on=0;key(k,e.type==SDL_KEYDOWN);snd_();}}}
  if(lid)quit_for_lid();
#ifndef FUNKEY
  {static const char*ks;static int in=0;if(!in){in=1;ks=getenv("EO_KEYS");}/* for tests: "12.5:A 14:B" = seconds and button; @N puts her at thing N */
   while(ks&&*ks){float t=atof(ks);if(SDL_GetTicks()*.001f<t)break;const char*q=strchr(ks,':');if(!q){ks=0;break;}if(q[1]=='@'){gx=mkx=OX[atoi(q+2)%N];cst=C_REST;hi=-1;}else{const char*A_="LRUDABSMXYF";const char*w=strchr(A_,q[1]);if(w){key(w-A_,1);snd_();key(w-A_,0);}}ks=strchr(q,' ');if(ks)ks++;}}
#endif
  tick(dt,media());snd_();mix_();present();answers_log();bank_log();if(quitdone())running=0;if(maxf_&&++n>=maxf_)running=0;
  if(now-sv>30000){sv=now;save_state();lastmin=nmin;}
  {Uint32 d=SDL_GetTicks()-now;if(d<30)SDL_Delay(30-d);}}
 save_state();SDL_CloseAudio();SDL_Quit();
#ifdef FUNKEY
 if(system("keymap default")){}
#endif
 return 0;}
