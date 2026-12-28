/* Story games for the FunKey S: The Signal-Man (-Isig) and The Happy Prince (-Ipri). Made from the engine of The Sand-Man. See README.md */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <time.h>
#include <SDL/SDL.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#include "cfg.h"
#include "r3d.h"
#include "audio.h"
#include "book.h"
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"
/* ---- letters */
typedef struct{int off;u16 adv;int8_t x,y;u8 w,h,z[2];}Gl;typedef struct{int size,line,n;Gl*g;u8*b;}Font;static Font FN_[4];
static void fonts_load(void){u8*d=slurp("data/fonts.bin",0),*p=d;int n=*(int*)p;p+=4;for(int i=0;i<n&&i<4;i++){int*h=(int*)p;FN_[i].size=h[0];FN_[i].line=h[1];FN_[i].n=h[2];p+=16;FN_[i].g=(Gl*)p;p+=h[2]*12;FN_[i].b=p;p+=h[3];}}
static int gidx(const char**s){u8 c=**s;static const char*pv_;int st_=(*s!=pv_)||(*s)[-1]==' ';(*s)++;pv_=*s;if(c=='"')return st_?101:102;if(c<128)return c<32?0:c-32;u8 d=**s;if(c==0xc3){(*s)++;switch(d){case 0xa9:return 95;case 0xab:return 96;case 0xaf:return 97;case 0xb6:return 98;case 0xbc:return 99;}return 0;}return 0;}
static int tw(int f,const char*s,int n){const char*e=s+n;int w=0;while(s<e&&*s){if(s[0]=='-'&&s[1]=='-'){w+=FN_[f].g[100].adv;s+=2;continue;}w+=FN_[f].g[gidx(&s)].adv;}return (w+3)>>2;}
#define BONE 0xEF5A
#define DIMC 0x8C0E
static inline u16 mix5(u16 a,u16 b,int t){/* t 0..32 */u32 x=(a|(u32)a<<16)&0x07e0f81f,y=(b|(u32)b<<16)&0x07e0f81f;x=(x+(((y-x)*t)>>5))&0x07e0f81f;return x|x>>16;}
static void put(int f,int x,int y,const char*s,int n,u16 c,int al){const char*e=s+n;int X=x*4;while(s<e&&*s){int k;if(s[0]=='-'&&s[1]=='-'){k=100;s+=2;}else k=gidx(&s);Gl*g=&FN_[f].g[k];const u8*b=FN_[f].b+g->off;int x0=(X>>2)+g->x,y0=y+g->y;for(int j=0;j<g->h;j++){int Y=y0+j;if(Y<0||Y>=SC)continue;for(int i=0;i<g->w;i++){int Q=x0+i;if(Q<0||Q>=SC)continue;int a=b[j*g->w+i]*al>>11;if(a)fb[Y*SC+Q]=mix5(fb[Y*SC+Q],c,a>32?32:a);}}X+=g->adv;}}
/* al 0..256 */static void text(int f,int x,int y,const char*s,u16 c,int al,int cen,int sh){int n=strlen(s);if(cen)x-=tw(f,s,n)/2;if(sh)for(int k=0;k<8;k++)put(f,x+(k<3?-1:k<5?0:1),y+(k==0||k==5?-1:k==1||k==6?0:k==2||k==7?1:k==3?-1:1),s,n,0,al*3/4);put(f,x,y,s,n,c,al);}
static void darken(int y0,int y1,int a){if(y0<0)y0=0;if(y1>SC)y1=SC;for(int y=y0;y<y1;y++)for(int x=0;x<SC;x++)fb[y*SC+x]=mix5(fb[y*SC+x],0,a);}
static int wrap(int f,const char*s,int W,const char**L,int*N,int mx_){int n=0;while(*s&&n<mx_){while(*s==' ')s++;if(!*s)break;const char*e=s,*g=s;while(*e){const char*q=e;while(*q&&*q!=' ')q++;if(tw(f,s,q-s)>W&&g>s)break;g=q;e=q;while(*e==' ')e++;}L[n]=s;N[n++]=g-s;s=g;}return n;}
static void para(int f,int cx,int y,const char*s,int W,u16 c,int al,int up){const char*L[5];int N[5],n=wrap(f,s,W,L,N,5),h=FN_[f].size;if(up)y-=n*h;for(int i=0;i<n;i++){int x=cx-tw(f,L[i],N[i])/2;for(int k=0;k<8;k++)put(f,x+(k<3?-1:k<5?0:1),y+(k==0||k==5?-1:k==1||k==6?0:k==2||k==7?1:k==3?-1:1),L[i],N[i],0,al*3/4);put(f,x,y,L[i],N[i],c,al);y+=h;}}
/* names in the script: English|Nederlands, with _ for spaces */
static const char*lb(const char*s){static char o[4][90];static int k;char*q=o[k++&3];const char*b=strchr(s,'|');int n;if(lang&&b){s=b+1;n=strlen(s);}else n=b?b-s:(int)strlen(s);if(n>89)n=89;for(int i=0;i<n;i++)q[i]=s[i]=='_'?' ':s[i];q[n]=0;return q;}
#define TR(e,n) (lang?n:e)
/* ---- screen, buttons */
static SDL_Surface*screen;static int scale=1,headless;enum{B_UP,B_DOWN,B_LEFT,B_RIGHT,B_A,B_B,B_X,B_Y,B_L,B_R,B_START,B_FN,B_MENU,NBTN};static int btn[NBTN],prs[NBTN];
static int k2b(SDLKey k){switch(k){case SDLK_u:case SDLK_UP:return B_UP;case SDLK_d:case SDLK_DOWN:return B_DOWN;case SDLK_l:case SDLK_LEFT:return B_LEFT;case SDLK_r:case SDLK_RIGHT:return B_RIGHT;case SDLK_a:return B_A;case SDLK_b:return B_B;case SDLK_x:return B_X;case SDLK_y:return B_Y;case SDLK_m:return B_L;case SDLK_n:return B_R;case SDLK_s:case SDLK_RETURN:return B_START;case SDLK_k:return B_FN;case SDLK_q:case SDLK_ESCAPE:return B_MENU;default:return -1;}}
static void present(void){if(headless||!screen)return;if(SDL_MUSTLOCK(screen))SDL_LockSurface(screen);for(int y=0;y<SC*scale;y++){u16*o=(u16*)((u8*)screen->pixels+y*screen->pitch);const u16*s=fb+y/scale*SC;if(scale==1)memcpy(o,s,SC*2);else for(int x=0;x<SC*scale;x++)o[x]=s[x/scale];}if(SDL_MUSTLOCK(screen))SDL_UnlockSurface(screen);SDL_Flip(screen);}
/* ---- what is remembered */
static char sdir[300];static int set_mus=3,set_snd=3,set_fine=0,seen=0,has_auto,has_save,auto_ch,save_ch;
typedef struct{int ok,ch,seg,sc;float t,img;}Snap;
static char*spath(const char*n){static char q[2][400];static int k;char*o=q[k++&1];snprintf(o,400,"%s/%s",sdir,n);return o;}
static void put_file(const char*n,void(*w)(FILE*)){mkdir(sdir,0755);char t[420];snprintf(t,420,"%s.new",spath(n));FILE*f=fopen(t,"w");if(!f)return;w(f);int e=ferror(f);if(fclose(f)||e)return;rename(t,spath(n));}
static void w_snap(FILE*f){fprintf(f,APP " 1\nch=%d\nseg=%d\nt=%.2f\nsc=%d\nimg=%.3f\n",B.ch,B.seg,mx(0,B.t-1.5f),B.sc,B.img);if(nmine){fprintf(f,"mine=%d",nmine);for(int i=0;i<nmine;i++)fprintf(f," %d,%d,%d",(int)(mine[i][0]*999),(int)(mine[i][1]*999),minen[i]);fprintf(f,"\n");}}
static void w_set(FILE*f){fprintf(f,"mus=%d\nsnd=%d\nsub=%d\nlang=%d\nreach=%d\nfine=%d\nseen=%d\n",set_mus,set_snd,opt_sub,lang,reach_,set_fine,seen);}
static int r_snap(const char*n,Snap*s,int withmine){memset(s,0,sizeof*s);FILE*f=fopen(spath(n),"r");if(!f)return 0;static char l[12000];int ok=0;while(fgets(l,sizeof l,f)){char*e=strchr(l,'=');if(!strncmp(l,APP,strlen(APP))){ok=1;continue;}if(!e)continue;*e++=0;if(!strcmp(l,"ch"))s->ch=atoi(e);if(!strcmp(l,"seg"))s->seg=atoi(e);if(!strcmp(l,"t"))s->t=strtof(e,0);if(!strcmp(l,"sc"))s->sc=atoi(e);if(!strcmp(l,"img"))s->img=strtof(e,0);if(withmine&&!strcmp(l,"mine")){int n=strtol(e,&e,10);nmine=0;for(int i=0;i<n&&i<699&&*e;i++){int a=strtol(e,&e,10);if(*e==',')e++;int b=strtol(e,&e,10);if(*e==',')e++;int c=strtol(e,&e,10);mine[i][0]=cl(a/999.f,0,1);mine[i][1]=cl(b/999.f,0,1);minen[i]=c;nmine=i+1;}}}fclose(f);if(s->ch<0||s->ch>=NCH||s->seg<0||s->seg>7||s->t<0)ok=0;s->sc=cl(s->sc,-3,3);s->img=cl(s->img,0,1);s->ok=ok;return ok;}
static void r_set(void){FILE*f=fopen(spath("set.txt"),"r");if(!f)return;char l[80];while(fgets(l,80,f)){char*e=strchr(l,'=');if(!e)continue;*e++=0;int v=atoi(e);if(!strcmp(l,"mus"))set_mus=cl(v,0,4);if(!strcmp(l,"snd"))set_snd=cl(v,0,4);if(!strcmp(l,"sub"))opt_sub=!!v;if(!strcmp(l,"lang"))lang=!!v;if(!strcmp(l,"reach"))reach_=cl(v,0,NCH-1);if(!strcmp(l,"fine"))set_fine=cl(v,0,2);if(!strcmp(l,"seen"))seen=v;}fclose(f);}
static void vols_(void){volm=set_mus/3.f;vols=set_snd/3.f;}
static void slots_look(void);
static void look_saves(void){Snap s;has_auto=r_snap("auto.txt",&s,0);auto_ch=s.ch;slots_look();}
/* ---- where we are */
enum{S_FILM,S_TITLE,S_PLAY,S_MENU,S_END,S_OPEN};static int st=S_TITLE,quit_,mi,page,choice;static float stt,note_t,autot,after;static char note_[60];static const char*NM[NCH];static char nmb[NCH][64];
static void names_load(void){for(int i=0;i<NCH;i++){char q[420];snprintf(q,420,"%sdata/c%02d.txt",gdir,i);FILE*f=fopen(q,"r");if(f){if(fgets(nmb[i],64,f)){char*e=strchr(nmb[i],'\n');if(e)*e=0;}fclose(f);}NM[i]=nmb[i]+2;}}
static void note(const char*s){snprintf(note_,60,"%s",s);note_t=2.2f;}
static void to(int s){st=s;stt=0;mi=0;page=0;}
/* ---- the trailer: the film of the website, small */
#include "tcap.h"
static plm_t*mpg;static int mpg_ok;static void film_start(void){char q[400];/* shown once: also when it goes wrong */seen|=1;put_file("set.txt",w_set);snprintf(q,400,"%sdata/trailer.mpg",gdir);if(mpg)plm_destroy(mpg);mpg=plm_create_with_filename(q);mpg_ok=0;hush();music(0,0,.1f,0);if(mpg){plm_set_audio_enabled(mpg,0);voice("trailer",0);}to(S_FILM);}
static void home_start(void);
static void film_end(void){if(mpg){plm_destroy(mpg);mpg=0;}SDL_LockAudio();aV.on=0;SDL_UnlockAudio();seen|=1;put_file("set.txt",w_set);home_start();}
static void film_pic(plm_frame_t*f,int oy){memset(fb,0,sizeof fb);int h=f->height>SC?SC:f->height;for(int y=0;y<h;y++){u8*Y=f->y.data+y*f->y.width,*U=f->cb.data+(y>>1)*f->cb.width,*V=f->cr.data+(y>>1)*f->cr.width;u16*o=fb+(y+oy)*SC;for(int x=0;x<SC;x++){int l=(Y[x]-16)*298,u=U[x>>1]-128,v=V[x>>1]-128,r=(l+409*v+128)>>8,g=(l-100*u-208*v+128)>>8,b=(l+516*u+128)>>8;r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;o[x]=(r>>3)<<11|(g>>2)<<5|b>>3;}}}
static void film_step(float dt){(void)dt;if(!mpg){film_end();return;}float t=aV.on&&snd_ok?voice_t():stt;plm_frame_t*f=0;for(int k=0;k<10;k++){if(mpg_ok&&plm_video_get_time(mpg->video_decoder)>=t)break;plm_frame_t*g=plm_decode_video(mpg);if(!g){film_end();return;}mpg_ok=1;f=g;}if(f)film_pic(f,20);for(int y=184;y<SC;y++)memset(fb+y*SC,0,SC*2);if(opt_sub&&stt>=4)for(unsigned i=0;i<sizeof TCAP/sizeof*TCAP;i++)if(t>=TCAP[i].a&&t<TCAP[i].b)para(1,120,184,TCAP[i].s,232,BONE,256,0);if(stt<4)text(0,120,222,TR("any button: skip","elke knop: overslaan"),DIMC,stt>3?(4-stt)*256:256,1,0);}
static void home_start(void);
/* ---- playing */
static void begin(int ch,int seg,float t,int sc,float img){music(0,0,1.2f,0);B.sc=sc;B.img=img;im=img>.5f?1:0;chapter(ch,seg,t);to(S_PLAY);autot=0;after=0;look_saves();}
static void load_snap(const char*n){Snap s;if(r_snap(n,&s,1))begin(s.ch,s.seg,s.t,s.sc,s.img);}
static void stop_play(void){if(B.on&&!B.title_on)put_file("auto.txt",w_snap);put_file("set.txt",w_set);look_saves();hush();}
static int spot(float x,float y,float z,int*X,int*Y,int*edge){float sx,sy,d;float dx=x-cam.x,dy=y-cam.y,dz=z-cam.z;d=dx*f_[0]+dy*f_[1]+dz*f_[2];float rr=dx*r_[0]+dz*r_[2],foc=FOCK*SC*ZOOM,a=at2(rr,d);*edge=0;if(d<.2f||ab(a)>.55f){*edge=a>0?1:-1;*X=a>0?222:18;*Y=100;return 1;}sx=120+foc*rr/d;sy=120-foc*(dx*u_[0]+dy*u_[1]+dz*u_[2])/d;*X=cl(sx,12,228);*Y=cl(sy,30,170);if(sx<12||sx>228)*edge=sx>120?1:-1;return 1;}
static void ring(int cx,int cy,float r,float v,u16 c,float th){for(int y=cy-r-3;y<=cy+r+3;y++)for(int x=cx-r-3;x<=cx+r+3;x++){if(x<0||y<0||x>=SC||y>=SC)continue;float dx=x+.5f-cx,dy=y+.5f-cy,d=sqrtf(dx*dx+dy*dy),q=th+.5f-ab(d-r);if(q<=0)continue;float a=at2(dx,-dy);if(a<0)a+=TAU;fb[y*SC+x]=mix5(fb[y*SC+x],a<=v*TAU?c:mix5(0,c,9),mn(q,1)*32);}}
static float fold_=-9,suby_t=-9;static int sbx,sby,sbw=120,sbh=20;
static void subbox(int x0,int y0,int w,int h,int k){for(int y=y0;y<y0+h;y++)for(int x=x0;x<x0+w;x++)if(x>=0&&y>=0&&x<SC&&y<SC&&!((x==x0||x==x0+w-1)&&(y==y0||y==y0+h-1)))fb[y*SC+x]=mix5(fb[y*SC+x],0x0841,k);}
static void subsign(int al){subbox(5,5,24,18,22*al/256);for(int y=8;y<20;y++)for(int x=8;x<26;x++){int e=(x==8||x==25)!=(y==8||y==19),t=(y==13&&((x>10&&x<15)||(x>16&&x<23)))||(y==16&&((x>10&&x<18)||(x>19&&x<23)));if(e||t){u16*p=fb+y*SC+x;*p=mix5(*p,DIMC,30*al/256);}}}
static void subfold(void){opt_sub^=1;fold_=stt;tick_=.5f;tickf=.8f;put_file("set.txt",w_set);}
/* draws the fold; 1 while the words must wait */
static int subs_(void){float p=(stt-fold_)/.36f;if(p<1&&p>=0){float q=ease(p);if(opt_sub)q=1-q;subbox(mix(sbx,5,q),mix(sby,5,q),mix(sbw,24,q),mix(sbh,18,q),22);if(q>.6f)subsign((q-.6f)*640);return 1;}if(!opt_sub){subsign(256);return 1;}return 0;}
static void hud(void){if(B.title_on){if(B.title>.15f){int al=cl(B.title*1.6f,0,1)*cl((3.4f-B.title)*1.8f,0,1)*256;char q[24];snprintf(q,24,"%d / %d",B.ch+1,NCH);text(3,120,72,q,AMBT,al,1,0);const char*L[3];int N[3];const char*s=lb(CP.name);int n=wrap(2,s,220,L,N,3);for(int i=0;i<n;i++)put(2,120-tw(2,L[i],N[i])/2,108+i*28,L[i],N[i],BONE,al);if(B.ch==0&&B.title<3.2f){text(0,120,186,TR("D-pad: walk and turn","pijltjes: lopen en draaien"),DIMC,al,1,0);text(0,120,201,TR("A: act   MENU: pause","A: doen   MENU: pauze"),DIMC,al,1,0);text(0,120,216,TR("START: subtitles","START: ondertitels"),DIMC,al,1,0);}}return;}
 if(B.ask){darken(0,240,20);text(2,120,52,TR("What do you believe?","Wat geloof je?"),BONE,256,1,0);const char*o[2]={TR("It was real","Het was echt"),TR("It was imagined","Het was verbeelding")};for(int i=0;i<2;i++){int y=104+i*34;if(choice==i){for(int Y=y-4;Y<y+24;Y++)for(int x=24;x<216;x++)fb[Y*SC+x]=AMB;}text(1,120,y,o[i],choice==i?0x0841:BONE,256,1,0);}para(0,120,186,TR("The next time, the story will agree with you.","De volgende keer geeft het verhaal je gelijk."),210,DIMC,256,0);return;}
 char h[130]="";int A_=0;float v=0;if(B.w.on){const char*l=lb(B.w.l);if(WK("hold")){snprintf(h,130,TR("Hold A: %s","Houd A vast: %s"),l);A_=1;}else if(WK("tap")){snprintf(h,130,TR("Tap A: %s","Tik op A: %s"),l);A_=1;}else if(WK("fly")){snprintf(h,130,"%s",l);A_=1;}else if(WK("beat")){snprintf(h,130,"%s",TR("Dance: press A when the rings meet","Dans: druk op A als de ringen samenvallen"));A_=1;}else if(WK("draw"))snprintf(h,130,"%s",B.w.ink>.8f?TR("START: done","START: klaar"):TR("Draw him: arrows move, hold A to draw","Teken hem: pijltjes bewegen, houd A vast"));else snprintf(h,130,"%s",l);v=B.w.v;}else if(B.keepon){snprintf(h,130,"A: %s",lb(B.keep));A_=1;v=B.keepv;}
 else if(B.ch==0&&B.seg==0&&B.t>4&&B.t<13)snprintf(h,130,"%s",TR("Walk around whenever you like. Let go, and the story shows itself again.","Loop rond wanneer je wilt. Laat los, en het verhaal toont zichzelf weer."));
 int hy=opt_sub?5:27;if(opt_sub&&!B.w.on&&stt-suby_t<.1f)hy=sby+sbh+4;if(h[0])para(0,120,hy,h,228,AMBT,256,0);if(B.w.on&&WK("fly"))para(0,120,hy+16,TR("arrows: steer   A: flap","pijltjes: sturen   A: klapwiek"),228,BONE,200,0);
 if(A_){int cx=214,cy=150;float r=15;ring(cx,cy,r,cl(v,0,1),AMB,1.6f);text(0,cx+1,cy-9,"A",key.a?AMB:BONE,256,1,1);if(B.w.on&&WK("beat"))ring(cx,cy,r+18*(1-B.w.ph),1,BONE,.7f);}
 if(B.w.on&&(WK("go")||WK("find")||WK("fly"))){int X,Y,e;char**a=B.w.a;int n=B.w.n;if(WK("go")){float gy=cam.y-.6f;if(pl)floor_at(pl,N(1),N(2),&gy);spot(N(1),gy+1,N(2),&X,&Y,&e);}else spot(N(1),N(2),N(3),&X,&Y,&e);for(int i=0;i<26;i++){float p=hsh(i,1),q=hsh(i,2),r=hsh(i,3),u=p+T*(.35f+.2f*r);u-=(int)u;int x,y;if(e){x=X-e*(1-u)*40;y=Y+(q-.5f)*(1-u)*34;}else{x=X+(q-.5f)*(24-u*16);y=Y-30+u*52;}int al=(1-ab(u-.5f)*2)*32;for(int k=0;k<4;k++){int xx=x+(k&1),yy=y+(k>>1);if(xx>=0&&yy>=0&&xx<SC&&yy<SC)fb[yy*SC+xx]=mix5(fb[yy*SC+xx],AMB,al);}}if(WK("find")&&v>0)ring(120,120,105,v,AMB,1.5f);}
 if(B.w.on&&WK("draw")&&pl){for(int i=0;i<pl->h->nf;i++){Face f;memcpy(&f,pl->f+i,sizeof f);if(f.k!=2||f.pic!=6)continue;float p[3];for(int k=0;k<3;k++)p[k]=f.o[k]+f.u[k]*B.w.cx+f.w[k]*(1-B.w.cy);float dx=p[0]-cam.x,dy=p[1]-cam.y,dz=p[2]-cam.z,d=dx*f_[0]+dy*f_[1]+dz*f_[2];if(d<.1f)break;float foc=FOCK*SC*ZOOM/d;int x=120+(dx*r_[0]+dz*r_[2])*foc,y=120-(dx*u_[0]+dy*u_[1]+dz*u_[2])*foc;ring(x,y,B.w.pen?3:5,1,B.w.pen?AMB:BONE,1);break;}}
 if(!subs_()&&!B.w.on){Seg*S=&CP.s[B.seg];float t=B.t+.08f;Sub*r=0;for(int i=0;i<S->ns&&S->sb[i].a<=t;i++)r=&S->sb[i];if(r&&t<r->b+1.1f){char q[160];int n=0;for(int j=r->i0;j<=r->i1;j++){int L=strlen(S->w[j].s);if(n+L+2>158)break;if(n)q[n++]=' ';memcpy(q+n,S->w[j].s,L);n+=L;}q[n]=0;{const char*L_[5];int N_[5],k=wrap(1,q,232,L_,N_,5),w=0;for(int i=0;i<k;i++){int e=tw(1,L_[i],N_[i]);if(e>w)w=e;}sbw=w+10;sbh=k*FN_[1].size+4;sbx=120-sbw/2;sby=2;suby_t=stt;subbox(sbx,sby,sbw,sbh,15);para(1,120,4,q,232,S->w[r->i0].sp>=0?SAYC:BONE,256,0);}}}}
static void belief(int d){B.sc=cl(B.sc+(d?1:-1),-3,3);B.img=B.sc>0?.55f+.15f*B.sc:0;B.img=cl(B.img,0,1);B.ask=0;next_ch=1;}
static void next_chapter(void){next_ch=0;int c=B.ch+1;if(c>=NCH){remove(spath("auto.txt"));look_saves();put_file("set.txt",w_set);hush();music("m_theme",.8f,1.2f,0);to(S_END);return;}int sc=B.sc;float g=B.img;chapter(c,0,0);B.sc=sc;B.img=g;put_file("auto.txt",w_snap);put_file("set.txt",w_set);}
static void play_step(float dt){memset(&key,0,sizeof key);if(!B.ask){key.up=btn[B_UP];key.down=btn[B_DOWN];key.left=btn[B_LEFT];key.right=btn[B_RIGHT];key.l=btn[B_L];key.r=btn[B_R];key.a=btn[B_A];key.b=btn[B_B];key.x=btn[B_X];key.y=btn[B_Y];}hit.a=!B.ask&&prs[B_A];hit.start=prs[B_START];if(prs[B_START]&&!B.ask&&!B.title_on&&!(B.w.on&&WK("draw")))subfold();
 if(B.ask){if(prs[B_UP]||prs[B_DOWN])choice^=1;if(prs[B_A]||prs[B_START])belief(choice);B.darkT=.8f;}
 if(!next_ch)book_update(dt);if(next_ch){next_chapter();if(st!=S_PLAY)return;}autot+=dt;if(autot>20&&!B.title_on&&!B.w.on&&!B.ask&&!FAST){autot=0;put_file("auto.txt",w_snap);}book_draw();hud();}
#include "menu.h"
/* ---- lid close: save at once, the power goes about 3 seconds later */
static volatile sig_atomic_t lid;static char**g_argv;static void on_lid(int s){(void)s;lid=1;}
static void lid_quit(void){
#ifdef FUNKEY
 if(system("powerdown handle")){}
#endif
 if(st==S_PLAY||st==S_MENU){put_file("auto.txt",w_snap);seen|=2;}else seen&=~6;put_file("set.txt",w_set);SDL_CloseAudio();SDL_Quit();
#ifdef FUNKEY
 if(system("keymap default")){}
 execlp("instant_play","instant_play","save",g_argv[0],(char*)0);execlp("powerdown","powerdown","now",(char*)0);
#endif
 exit(0);}
static void init(void){math_init();tex_load();figs_load();pics_load();fonts_load();logo_load();thumbs_load();names_load();post_init();book_init();for(int i=0;i<12;i++)memset(pics[i],0,49152);}
#ifdef TEST
#include "test.h"
#endif
/* test hook for the real program: ZKEYS="3.0:s 5.5:d 6:P" presses keys at those seconds, P saves the picture to $ZSHOT<n>.raw */
static void keyscript(Uint32 now){static const char*p;static int on,n;static Uint32 t0,up;static SDLKey k;if(!on){on=1;p=getenv("ZKEYS");t0=now;}if(!p)return;SDL_Event e;memset(&e,0,sizeof e);
 if(up){if(now>=up){up=0;e.type=SDL_KEYUP;e.key.keysym.sym=k;SDL_PushEvent(&e);}return;}while(*p==' ')p++;if(!*p){p=0;return;}char*q;double t=strtod(p,&q);if(q==p||*q!=':'){p=0;return;}if((now-t0)<t*1000)return;int c=q[1];p=q+2;
 if(c=='P'){char f[300];snprintf(f,300,"%s%d.raw",getenv("ZSHOT")?getenv("ZSHOT"):"/tmp/zshot",n++);FILE*o=fopen(f,"wb");if(o){fwrite(fb,1,sizeof fb,o);fclose(o);}return;}
 k=(SDLKey)c;e.type=SDL_KEYDOWN;e.key.keysym.sym=k;SDL_PushEvent(&e);up=now+120;}
int main(int argc,char**argv){g_argv=argv;{char*s=strrchr(argv[0],'/');if(s){int n=s-argv[0]+1;if(n<280){memcpy(gdir,argv[0],n);gdir[n]=0;}}if(getenv("ZDIR"))snprintf(gdir,300,"%s",getenv("ZDIR"));}
#ifdef FUNKEY
 snprintf(sdir,300,"/mnt/FunKey/.%s",APP);{char c[64];snprintf(c,64,"pid record %d",(int)getpid());if(system(c)){}}
#else
 snprintf(sdir,300,"%s/.%s",getenv("HOME")?getenv("HOME"):".",APP);scale=argc>1?atoi(argv[1]):3;if(scale<1)scale=1;
#endif
 if(getenv("ZSAVE"))snprintf(sdir,300,"%s",getenv("ZSAVE"));mkdir(sdir,0755);
 signal(SIGUSR1,on_lid);
#ifdef TEST
 if(argc>1&&!(argv[1][0]>='0'&&argv[1][0]<='9')){headless=1;return test_main(argc,argv);}
#endif
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
#ifdef FUNKEY
 scale=1;screen=SDL_SetVideoMode(240,240,16,SDL_HWSURFACE|SDL_DOUBLEBUF);
#else
 screen=SDL_SetVideoMode(240*scale,240*scale,16,SDL_SWSURFACE);SDL_WM_SetCaption(TITLE,0);
#endif
 if(!screen){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}SDL_ShowCursor(0);init();{SDL_AudioSpec w;memset(&w,0,sizeof w);w.freq=ASR;w.format=AUDIO_S16SYS;w.channels=1;w.samples=1024;w.callback=audio_cb;if(SDL_OpenAudio(&w,0)==0){snd_ok=1;SDL_PauseAudio(0);}}
 r_set();quality();vols_();look_saves();if((seen&2)&&has_auto){seen&=~2;put_file("set.txt",w_set);load_snap("auto.txt");}else open_start();
 Uint32 last=SDL_GetTicks(),slow=0;int sn_=0;while(!quit_){Uint32 now=SDL_GetTicks();keyscript(now);float dt=(now-last)*.001f;last=now;if(dt>.1f)dt=.1f;memset(prs,0,sizeof prs);SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)quit_=1;else if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){int b=k2b(e.key.keysym.sym);if(b>=0){if(e.type==SDL_KEYDOWN&&!btn[b])prs[b]=1;btn[b]=e.type==SDL_KEYDOWN;}}}
  if(lid)lid_quit();rnd();frame(dt);present();Uint32 sp=SDL_GetTicks()-now;/* when the picture cannot keep up, it is drawn a little coarser */if(st==S_PLAY&&set_fine==0&&B.dark<.9f){slow+=sp;if(++sn_==24){int m=slow/24;if(m>58&&RW>160){RW-=40;RH=RW;}else if(m<24&&RW<240){RW+=40;RH=RW;}sn_=slow=0;}}if(sp<25)SDL_Delay(25-sp);}
 if(st==S_PLAY||st==S_MENU)stop_play();else put_file("set.txt",w_set);SDL_CloseAudio();SDL_Quit();
#ifdef FUNKEY
 if(system("keymap default")){}
#endif
 return 0;}
