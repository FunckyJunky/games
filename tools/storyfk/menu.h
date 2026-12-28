/* menu.h - the home screen with its living pictures, and the pages: save, load, chapters, settings. Everything is made of the logo's
 * three things: bone white letters, one small mark in the colour of the story that turns when you choose, and grains of it. */
static u8*lgd;static int lgw,lgh,lgi,lgn;static void logo_load(void){lgd=slurp("data/logo.bin",0);int*h=(int*)lgd;lgw=h[0];lgh=h[1];lgi=h[2];lgn=h[3];}
static u16*thd;static void thumbs_load(void){int n=0;thd=(u16*)slurp("data/thumbs.bin",&n);if(n<NCH*96*96*2){free(thd);thd=0;}}
static void logo(int f,int y0,int al){if(f>=lgn)f=lgn-1;if(f<0)f=0;const u8*p=lgd+16+f*(lgw*lgh/2);for(int y=0;y<lgh;y++)for(int x=0;x<lgw;x++){int v=x&1?*p++>>4:*p&15;if(v&7){u16*o=fb+(y+y0)*SC+x;*o=mix5(*o,v&8?AMB:BONE,((v&7)*32/7)*al>>8);}}}
/* a small copy of a picture */
static void shrink(const u16*s,u16*o,int st_,int n){for(int y=0;y<n;y++)for(int x=0;x<n;x++){int x0=x*SC/n,x1=(x+1)*SC/n,y0=y*SC/n,y1=(y+1)*SC/n,r=0,g=0,b=0,k=0;for(int Y=y0;Y<y1;Y++)for(int X=x0;X<x1;X++){u16 v=s[Y*SC+X];r+=v>>11;g+=(v>>5)&63;b+=v&31;k++;}o[y*st_+x]=(r/k)<<11|(g/k)<<5|b/k;}}
/* shade: a dark that is thick on the left and at the top and runs out over the picture; dithered, so that it has no steps */
static const u8 BY4[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
static void veil(float left,float top,float all){for(int y=0;y<SC;y++){float q=(y-91)/17.f,t=top*mx(cl(1-y/104.f,0,1),.85f*ex(q*q)*(all<.3f)),b=top*.5f*cl((y-200)/40.f,0,1);for(int x=0;x<SC;x++){float l=left*cl(1.15f-x/150.f,0,1);float a=1-(1-l)*(1-t)*(1-b)*(1-all);int k=a*32+BY4[(y&3)*4+(x&3)]*(1/16.f);u16*o=fb+y*SC+x;*o=mix5(*o,0,k>32?32:k);}}}
/* the mark that shows where you are; it turns over when you go to another line: a lamp (red), or a leaf of gold */
static void glass_(float cx,float cy,float r,float ang,float run,u16 c){float k=mx(.10f,ab(cs(ang)));(void)run;
#ifdef SIG
 float R=r*1.7f,fl=.85f+.15f*sn(T*5.1f)*sn(T*3.3f+1);for(int y=cy-R;y<=cy+R;y++)for(int x=cx-R;x<=cx+R;x++){if(x<0||y<0||x>=SC||y>=SC)continue;float dx=x+.5f-cx,dy=y+.5f-cy,d=sqrtf(dx*dx+dy*dy),q=sqrtf(dx*dx/(k*k)+dy*dy),in=cl(r*.62f-q+.5f,0,1),h=d<R?(1-d/R)*(1-d/R)*k*fl:0,e=cl(1-ab(d-r*.92f),0,1);u16*o=fb+y*SC+x;*o=mix5(*o,c,h*20);*o=mix5(*o,mix5(0,BONE,18),e*26);*o=mix5(*o,c,in*32*fl);}
#else
 for(int y=cy-r-1;y<=cy+r+1;y++)for(int x=cx-r-1;x<=cx+r+1;x++){if(x<0||y<0||x>=SC||y>=SC)continue;float dx=(x+.5f-cx)/k,dy=y+.5f-cy,q=ab(dx)+ab(dy),a=cl(r-q+.5f,0,1);if(a>0)fb[y*SC+x]=mix5(fb[y*SC+x],dx*.7f-dy>1?0xFEF5:dx-dy<-3?mix5(0,c,22):c,a*32);}
#endif
}
/* sand: every grain falls, slides off a heap that is too steep, and is blown aside by the arrows */
#define NG 420
static struct{float x,y,vx,vy;int s;}GRN[NG];static float hp_[SC];static int gnext;
static void sand(float dt,float wind,int pour,float sx,float sy){static float acc;acc+=dt*pour;while(acc>1){acc-=1;int i=gnext++%NG;if(GRN[i].s==2){int x=GRN[i].x;if(x>=0&&x<SC)hp_[x]=mx(0,hp_[x]-.36f);}GRN[i].x=sx+(rnd()-.5f)*2;GRN[i].y=sy;GRN[i].vx=(rnd()-.5f)*9;GRN[i].vy=8;GRN[i].s=1;}
 for(int i=0;i<NG;i++){if(!GRN[i].s)continue;int x=cl(GRN[i].x,0,SC-1);if(GRN[i].s==1){GRN[i].vy+=170*dt;GRN[i].vx+=(wind*160-GRN[i].vx*.6f)*dt;GRN[i].x+=GRN[i].vx*dt;GRN[i].y+=GRN[i].vy*dt;if(GRN[i].x<0||GRN[i].x>=SC){GRN[i].s=0;continue;}x=GRN[i].x;if(GRN[i].y>=239-hp_[x]){int d=rnd()<.5f?-1:1;for(int k=0;k<26;k++){if(x+d>=0&&x+d<SC&&hp_[x+d]<hp_[x])x+=d;else if(x-d>=0&&x-d<SC&&hp_[x-d]<hp_[x])x-=d;else break;}GRN[i].x=x+.5f;GRN[i].y=239-hp_[x];hp_[x]+=.36f;GRN[i].s=2;}}
  else if(ab(wind)>.1f&&rnd()<dt*2.2f){hp_[x]=mx(0,hp_[x]-.36f);GRN[i].s=1;GRN[i].vy=-30-rnd()*50;GRN[i].vx=wind*(40+rnd()*70);GRN[i].y-=1;}
  int X=GRN[i].x,Y=GRN[i].y;if(X>=0&&X<SC&&Y>=0&&Y<SC)fb[Y*SC+X]=i%5==0?BONE:AMB;}}
/* the picture falls to sand: q 0..1. Every pixel lets go at its own moment, the top ones first */
static u16 fall_[SC*SC];static void crumble(float q){memcpy(fall_,fb,sizeof fb);memset(fb,0,sizeof fb);for(int y=0;y<SC;y++)for(int x=0;x<SC;x++){float d=q*1.9f-y*(.55f/SC)-hsh(x>>1,y>>1)*.42f;int Y=y,X=x;if(d>0){if(d>.62f)continue;Y+=d*d*330;X+=(hsh(x,y)-.5f)*d*34;if(Y>=SC||X<0||X>=SC)continue;}fb[Y*SC+X]=fall_[y*SC+x];}}
/* ---- save slots: a place in the story and a small picture of it */
#define TH 44
typedef struct{Snap s;u16 pic[TH*TH];int haspic;}Slot;static Slot SLT[3];static u16 mypic[TH*TH];
static void slots_look(void){for(int i=0;i<3;i++){char q[16];snprintf(q,16,"save%d.txt",i+1);r_snap(q,&SLT[i].s,0);snprintf(q,16,"save%d.pic",i+1);FILE*f=fopen(spath(q),"rb");SLT[i].haspic=f&&fread(SLT[i].pic,2,TH*TH,f)==TH*TH;if(f)fclose(f);}}
static void w_pic(FILE*f){fwrite(mypic,2,TH*TH,f);}
static void slot_save(int i){char q[16];snprintf(q,16,"save%d.pic",i+1);put_file(q,w_pic);snprintf(q,16,"save%d.txt",i+1);put_file(q,w_snap);slots_look();}
/* ---- the pages */
enum{P_MAIN,P_SET,P_CHAP,P_SAVE,P_LOAD};enum{K_CONT,K_NEW,K_SAVE,K_LOAD,K_CHAP,K_SET,K_FILM,K_QUIT};
static float an_[32],turn_,pgt,wipe=-1,cp_a;static int wipek,wiped,lastmi=-1,ks[10],kn,homeseg=-1;static int slot_ask=-1;
static void go_page(int p,int sel){page=p;mi=sel;pgt=0;slot_ask=-1;for(int i=0;i<32;i++)an_[i]=0;lastmi=sel;tick_=.8f;tickf=.2f;}
static void home_start(void){to(S_TITLE);homeseg=-1;wipe=-1;page=0;mi=0;pgt=0;memset(an_,0,sizeof an_);float g=B.img;int c=B.sc;im=0;chapter(99,0,0);B.img=g;B.sc=c;T=0;if(!FAST){music("m_theme",.8f,1.6f,1);}}
/* ---- the opening, every time: the logo, through its hourglass into the silent film (data/open.mpg, whole screen), and the film
 * closes into the eye again, which is already the logo of the home screen. Any button goes straight to the home screen */
#define OP_LA 4.7f
#define OP_EYE 2.6f
#include "openlen.h" /* OP_END, the length of the film */
static void open_end(int skip){if(mpg){plm_destroy(mpg);mpg=0;}seen=(seen|1)&~4;put_file("set.txt",w_set);home_start();stt=skip?lgi/12.f:2.05f;pgt=0;}
static void open_start(void){if(seen&4){open_end(1);return;}/* went wrong the last time: not again */seen|=4;put_file("set.txt",w_set);char q[400];snprintf(q,400,"%sdata/open.mpg",gdir);mpg=plm_create_with_filename(q);if(!mpg){open_end(1);return;}plm_set_audio_enabled(mpg,0);mpg_ok=0;to(S_OPEN);music("m_theme",.8f,1.6f,1);}
/* the disc of the logo around the film: outside it is dark; am: how much it is still a disc of colour */
static void iris_(float X,float Y,float R,float am,int glow){for(int y=0;y<SC;y++){float dy=y+.5f-Y;for(int x=0;x<SC;x++){float dx=x+.5f-X,d=sqrtf(dx*dx+dy*dy),h=cl(R-d+.5f,0,1);u16*p=fb+y*SC+x,c=0;if(glow&&d<R*3.4f){float g=1-(d-R)/(R*2.4f);if(g>0)c=mix5(0,AMB,g*g*9*glow/32);}u16 in=am>0?mix5(*p,AMB,am*32):*p;*p=h>=1?in:h>0?mix5(c,in,h*32):c;}}}
/* the logo without its disc falls apart into grains */
static void namefall(int y0,float t){const u8*p=lgd+16+lgi*(lgw*lgh/2);for(int y=0;y<lgh;y++)for(int x=0;x<lgw;x++){int i=y*lgw+x,v=i&1?p[i>>1]>>4:p[i>>1]&15;if((v&7)<3||((v&8)&&y<78))continue;float r=hsh(x,y),q=t*1.7f-r*.5f-(1-(float)y/lgh)*.35f;int X=x,Y=y;if(q>1)continue;if(q>0){X=x+(r-.5f)*q*12;Y=y+q*q*(80+r*50);}Y+=y0;if(X>=0&&X<SC&&Y>=0&&Y<SC)fb[Y*SC+X]=mix5(fb[Y*SC+X],v&8?AMB:BONE,q>0?32*(1-q)*(1-q*.4f):32);}}
static void open_step(void){const int y0=68;const float r0=DISC_R;float t=stt;if(t<OP_LA){memset(fb,0,sizeof fb);int f=t*12;logo(f>lgi?lgi:f,y0,256);return;}t-=OP_LA;if(t>=OP_END-.05f){open_end(0);return;}
 static u16 pic[SC*SC];plm_frame_t*f=0;for(int k=0;k<12;k++){if(mpg_ok&&plm_video_get_time(mpg->video_decoder)>=t)break;plm_frame_t*g=plm_decode_video(mpg);if(!g){open_end(0);return;}mpg_ok=1;f=g;}if(f){film_pic(f,0);memcpy(pic,fb,sizeof pic);}else memcpy(fb,pic,sizeof pic);
 /* R from the disc (k 0) to past the corners (k 1) */static float lr=0;if(lr==0){float q=175/r0;/* ln, without libm */while(q>1.01f){q*=.990049834f;lr+=.01f;}}
#define OPR(k) (175.f*ex((1-(k))*lr))
 if(t<2){float k=ease(t/2),z=ease(t/1.2f);iris_(120,mix(y0+DISC_Y,120,z),OPR(k),1-sst(.05f,.55f,k),32*(1-k));if(t<1.5f)namefall(y0,t/1.1f+.001f);}
 else if(t>OP_END-OP_EYE){float q=(t-OP_END+OP_EYE)/OP_EYE,k=1-ease(mn(1,q/.8f)),z=ease(1-(1-k)*1.15f),e=cl((q-.8f)/.2f,0,1);iris_(120,mix(2+DISC_Y,120,z),OPR(k),1-sst(.02f,.40f,k),32*(1-k));if(e>0){for(int i=0;i<SC*SC;i++)fb[i]=mix5(fb[i],0,e*32);logo(24,2,256*e);}}}
static int keys_(void){kn=0;if(st==S_TITLE){if(has_auto)ks[kn++]=K_CONT;ks[kn++]=K_NEW;int any=SLT[0].s.ok||SLT[1].s.ok||SLT[2].s.ok;if(any)ks[kn++]=K_LOAD;ks[kn++]=K_CHAP;ks[kn++]=K_SET;ks[kn++]=K_FILM;ks[kn++]=K_QUIT;}else{ks[kn++]=K_CONT;ks[kn++]=K_SAVE;ks[kn++]=K_LOAD;ks[kn++]=K_CHAP;ks[kn++]=K_SET;ks[kn++]=K_QUIT;}return kn;}
static const char*kname(int k){switch(k){case K_CONT:return TR("Continue","Verder");case K_NEW:return has_auto?TR("New story","Nieuw verhaal"):TR("Begin the story","Begin het verhaal");case K_SAVE:return TR("Save","Opslaan");case K_LOAD:return TR("Load","Laden");case K_CHAP:return TR("Chapters","Hoofdstukken");case K_SET:return TR("Settings","Instellingen");case K_FILM:return "Trailer";default:return st==S_TITLE?TR("Quit","Stoppen"):TR("Quit to home","Naar het begin");}}
static int page_n(void){return page==P_MAIN?keys_():page==P_SET?6:page==P_CHAP?NCH:3;}
/* one line of a list: it comes in from the left, one after the other; the chosen one steps forward */
static float in_(int i){return ease((pgt-.05f*i)/.35f);}
static void line_(int i,int x,int y,const char*s,int sel,int al){float a=an_[i],e=in_(i);int X=x-18*(1-e)+9*a;u16 c=mix5(mix5(0,BONE,23),0xFF18,a*32);text(1,X,y,s,c,al*e,0,1);}
static void marker(float x,float y){turn_=mx(0,turn_-1.f/14);float q=ease(1-turn_);glass_(x,y,6.2f,turn_>0?PI*q:0,turn_>0?1-q:.2f+.75f*(T*.12f-(int)(T*.12f)),AMB);}
static void head_(const char*s){float e=ease(pgt/.4f);text(2,16-14*(1-e),8,s,BONE,256*e,0,1);int w=tw(2,s,strlen(s))*e;for(int x=0;x<w;x++)if(hsh(x,3)>.12f){int y=40+(hsh(x,5)>.8f);fb[y*SC+16+x]=mix5(fb[y*SC+16+x],AMB,20+12*hsh(x,7));}}
static void foot_(const char*s){text(0,232-tw(0,s,strlen(s)),223,s,DIMC,256*ease((pgt-.3f)/.4f),0,1);}
static void grains_bar(int x,int y,int v,int sel){/* loudness as five heaps of sand */for(int k=1;k<=4;k++){int h=3+k*2,X=x+(k-1)*13;for(int i=0;i<10;i++){int H=h-ab(i-4.5f)*.75f;for(int j=0;j<H;j++){u16*o=fb+(y+13-j)*SC+X+i;if(k<=v)*o=hsh(X+i,j)>.86f?BONE:sel?AMB:mix5(0,AMB,24);else if(j==H-1||j==0)*o=mix5(*o,DIMC,14);}}}}
static void pic_at(const u16*p,int n,int x,int y,int al,u16 edge){for(int j=-1;j<=n;j++)for(int i=-1;i<=n;i++){int X=x+i,Y=y+j;if(X<0||Y<0||X>=SC||Y>=SC)continue;u16*o=fb+Y*SC+X;if(i<0||j<0||i==n||j==n)*o=mix5(*o,edge,al>>3);else *o=mix5(*o,p?p[j*n+i]:0,al>>3);}}
static void pages_draw(void){int n=page_n();float mxx=0,my=0;for(int i=0;i<n&&i<32;i++)an_[i]+=((i==mi)-an_[i])*.35f;if(lastmi!=mi){lastmi=mi;turn_=1;cp_a=0;}cp_a=mn(1,cp_a+.12f);
 if(page==P_MAIN){int h=st==S_TITLE?(n>6?18:19):25,top=st==S_TITLE?236-n*h:58;if(st!=S_TITLE){head_(TR("Paused","Gepauzeerd"));}for(int i=0;i<n;i++){int y=top+i*h-3;line_(i,24,y,kname(ks[i]),i==mi,256);if(ks[i]==K_CONT&&i==mi&&st==S_TITLE&&auto_ch<NCH){char q[60];snprintf(q,60,"%d  %s",auto_ch+1,lb(NM[auto_ch]));int x=38+tw(1,kname(K_CONT),strlen(kname(K_CONT)))+6;text(0,x,y+4,q,DIMC,cp_a*256,0,1);}}mxx=17;my=top+mi*h+8;
  if(st==S_MENU){int al=ease((pgt-.15f)/.5f)*256;char q[24];snprintf(q,24,TR("Chapter %d","Hoofdstuk %d"),B.ch+1);/* where you are: in the free half of the picture, next to the list */const char*L[4];int N_[4],c=lb(CP.name?CP.name:"")[0]?wrap(1,lb(CP.name),98,L,N_,4):0,y=126-(c*18+22)/2,X=182;for(int Y=y-12;Y<y+c*18+32;Y++)for(int x=126;x<238;x++){float dx=(x-X)/56.f,dy=(Y-y-c*9-10)/(c*9+22.f),d=1-dx*dx-dy*dy;if(d>0&&Y>=0&&Y<SC)fb[Y*SC+x]=mix5(fb[Y*SC+x],0,mn(1,d*1.6f)*20*al/256);}text(0,X,y,q,AMB,al,1,1);int w=tw(0,q,strlen(q));for(int x=X-w/2;x<X+w/2;x++)if((x*7+x/3)%5){u16*p=fb+(y+16+((x*3)%7==0))*SC+x;*p=mix5(*p,AMB,al*3/32);}for(int i=0;i<c;i++){int x=X-tw(1,L[i],N_[i])/2;for(int s=0;s<4;s++)put(1,x+(s&1)*2-1,y+22+i*18+(s>>1)*2-1,L[i],N_[i],0,al*3/4);put(1,x,y+22+i*18,L[i],N_[i],BONE,al);}}}
 else if(page==P_SET){head_(TR("Settings","Instellingen"));const char*L[6]={TR("Music","Muziek"),TR("Sounds","Geluiden"),TR("Subtitles","Ondertitels"),TR("Version","Versie"),TR("Picture","Beeld"),TR("Language","Taal")};const char*V[6]={0,0,opt_sub?TR("on","aan"):TR("off","uit"),B.img>.5f?TR("imagined","verbeelding"):TR("real","echt"),set_fine==0?TR("automatic","automatisch"):set_fine==1?TR("fine","fijn"):TR("fast","snel"),lang?"Nederlands":"English"};
  for(int i=0;i<6;i++){int y=56+i*25;line_(i,24,y,L[i],i==mi,256);int al=in_(i)*256;if(i==0||i==1)grains_bar(172,y+2,i?set_snd:set_mus,i==mi);else{int w=tw(1,V[i],strlen(V[i]));text(1,224-w-(i==mi?9:0),y,V[i],i==mi?AMB:DIMC,al,0,1);if(i==mi){text(0,226-10,y+2,">",AMB,al,0,1);text(0,224-w-9-10,y+2,"<",AMB,al,0,1);}}}mxx=17;my=56+mi*25+11;foot_(TR("< > change   B back","< > anders   B terug"));}
 else if(page==P_CHAP){head_(TR("Chapters","Hoofdstukken"));int o=mi-3;if(o>NCH-8)o=NCH-8;if(o<0)o=0;for(int i=o;i<o+8&&i<NCH;i++){int y=50+(i-o)*21;char q[8];snprintf(q,8,"%d",i+1);float e=in_(i-o),a=an_[i];u16 c=mix5(mix5(0,BONE,i<=reach_?22:11),AMB,a*32);text(3-3+0,30-tw(0,q,strlen(q))/2-14*(1-e),y+3,q,c,256*e,0,1);char t[24];const char*nm=i<=reach_?lb(NM[i]):". . .";int k=0;/* as much of the name as fits next to the picture */snprintf(t,24,"%s",nm);k=strlen(t);while(k>3&&tw(0,t,k)>76)k--;if(k<(int)strlen(nm)&&i<=reach_){while(k>1&&t[k-1]==' ')k--;snprintf(t+k,4,"..");}text(0,46-14*(1-e),y+3,t,i==mi?BONE:mix5(0,BONE,i<=reach_?18:9),256*e,0,1);}mxx=12;my=50+(mi-o)*21+11;
  int al=ease(cp_a)*ease(pgt/.4f)*256;static u16 dk[96*96];if(mi<=reach_&&thd)pic_at(thd+mi*96*96,96,134,56,al,AMB);else{for(int i=0;i<96*96;i++){int x=i%96,y=i/96;float g=hsh(x,y+(int)(T*20)%90);dk[i]=g>.985f-(y/96.f)*.05f?AMB:0x0841;}pic_at(dk,96,134,56,al,DIMC);}
  if(mi<=reach_)para(1,182,160,lb(NM[mi]),104,BONE,al,0);else para(0,182,160,TR("not yet heard","nog niet gehoord"),104,DIMC,al,0);foot_(TR("A play   B back","A speel   B terug"));}
 else{head_(page==P_SAVE?TR("Save","Opslaan"):TR("Load","Laden"));for(int i=0;i<3;i++){int y=52+i*56;float e=in_(i),a=an_[i];int x=26-20*(1-e)+4*a;Slot*S=&SLT[i];for(int Y=y-3;Y<y+TH+3;Y++)for(int X=x-3;X<226;X++){u16*q=fb+Y*SC+X;*q=mix5(*q,a>.5f?0x20E1:0,(a>.5f?20:12)*e);}pic_at(S->s.ok&&S->haspic?S->pic:0,TH,x,y,256*e,mix5(0,i==mi?AMB:DIMC,i==mi?32:16));char q[40];if(S->s.ok){snprintf(q,40,TR("Chapter %d","Hoofdstuk %d"),S->s.ch+1);text(0,x+TH+8,y+1,q,AMB,256*e,0,1);const char*L[2];int N_[2],k=wrap(1,lb(NM[S->s.ch]),126,L,N_,2);for(int j=0;j<k;j++){for(int s=0;s<4;s++)put(1,x+TH+8+(s&1)*2-1,y+13+j*15+(s>>1)*2-1,L[j],N_[j],0,160*e);put(1,x+TH+8,y+13+j*15,L[j],N_[j],i==mi?0xFF18:BONE,256*e);}}else{text(1,x+TH+8,y+12,TR("empty","leeg"),DIMC,256*e,0,1);}
   if(slot_ask==i)text(0,x+TH+8,y+TH-9,TR("A again: replace it","A nog eens: vervang"),AMB,256,0,1);}mxx=12;my=52+mi*56+TH/2;foot_(page==P_SAVE?TR("A save   B back","A bewaar   B terug"):TR("A load   B back","A laad   B terug"));}
 if(note_t>0)text(0,16,222,note_,AMB,cl(note_t,0,1)*256,0,1);marker(mxx,my);sand(1/20.f,btn[B_RIGHT]&&page==P_MAIN?1:btn[B_LEFT]&&page==P_MAIN?-1:0,turn_>0?70:9,mxx,my+7);}
static void quality(void){RW=RH=set_fine==2?160:240;}
static void leave(int k){wipe=0;wipek=k;wiped=0;tick_=1.6f;tickf=.9f;if(st==S_TITLE&&!FAST&&k>=100)music(0,0,1.2f,0);}
static void resume(void){st=S_PLAY;stt=0;apause=0;}
static void opt(int d){int k=mi;if(k==0)set_mus=d>1?(set_mus+1)%5:cl(set_mus+d,0,4);if(k==1)set_snd=d>1?(set_snd+1)%5:cl(set_snd+d,0,4);if(k==2)opt_sub^=1;if(k==3){if(B.img>.5f){B.img=0;B.sc=-1;}else{B.img=.7f;B.sc=1;}}if(k==4){set_fine=(set_fine+(d<0?2:1))%3;quality();}if(k==5)lang^=1;turn_=1;tick_=.5f;tickf=.6f;vols_();put_file("set.txt",w_set);}
/* what happens when the picture has fallen to sand */
static void arrive(int k){memset(GRN,0,sizeof GRN);memset(hp_,0,sizeof hp_);apause=0;if(k==100)load_snap("auto.txt");else if(k==101){nmine=0;begin(0,0,0,0,0);}else if(k==102)quit_=1;else if(k==103)film_start();else if(k==104){music(0,0,.4f,0);home_start();}else if(k>=200&&k<200+NCH)begin(k-200,0,0,B.sc,B.img);else if(k>=300){char q[16];snprintf(q,16,"save%d.txt",k-299);load_snap(q);}wipe=-1;}
static void pages_step(void){if(wipe>=0)return;int n=page_n(),o=mi;if(mi>=n)mi=n-1;int rows_=1;if(prs[B_UP])mi=(mi+n-rows_)%n;if(prs[B_DOWN])mi=(mi+rows_)%n;if(page==P_CHAP){if(prs[B_L]||prs[B_LEFT])mi=mx(0,mi-5);if(prs[B_R]||prs[B_RIGHT])mi=mn(n-1,mi+5);}if(o!=mi){tick_=.7f;tickf=.5f;slot_ask=-1;}int go=prs[B_A]||prs[B_START];
 if(prs[B_B]||(prs[B_MENU]&&stt>.25f)){if(page){int k=page==P_SET?K_SET:page==P_CHAP?K_CHAP:page==P_SAVE?K_SAVE:K_LOAD,s=0;keys_();for(int i=0;i<kn;i++)if(ks[i]==k)s=i;go_page(P_MAIN,s);}else if(st==S_MENU)resume();else if(prs[B_MENU])leave(102);return;}
 if(page==P_SET){if(prs[B_LEFT])opt(-1);if(prs[B_RIGHT])opt(1);if(go)opt(2);return;}if(!go)return;
 if(page==P_CHAP){leave(200+mi);return;}
 if(page==P_LOAD){if(SLT[mi].s.ok)leave(300+mi);else note(TR("Nothing saved here","Hier is niets bewaard"));return;}
 if(page==P_SAVE){if(SLT[mi].s.ok&&slot_ask!=mi){slot_ask=mi;return;}slot_save(mi);slot_ask=-1;turn_=1;tick_=1.4f;tickf=.8f;note(SLT[mi].s.ok?TR("Saved","Opgeslagen"):TR("Could not save","Opslaan mislukt"));return;}
 switch(ks[mi]){case K_CONT:if(st==S_MENU)resume();else leave(100);break;case K_NEW:leave(101);break;case K_SAVE:go_page(P_SAVE,0);break;case K_LOAD:go_page(P_LOAD,0);break;case K_CHAP:go_page(P_CHAP,st==S_MENU?B.ch:has_auto&&auto_ch<NCH?auto_ch:0);break;case K_SET:go_page(P_SET,0);break;case K_FILM:leave(103);break;case K_QUIT:if(st==S_MENU){stop_play();leave(104);}else leave(102);break;}}
/* ---- one picture of whatever is going on */
static u16 back_[SC*SC];
/* the frozen picture under the pause menu, softened: every pixel the mean of its neighbours */
static void soften(u16*p){for(int k=0;k<2;k++){for(int y=0;y<SC;y++){u16*q=p+y*SC;u16 a=q[0];for(int x=0;x<SC-2;x++){u16 m=mix5(a,q[x+2],16);a=q[x];q[x]=mix5(q[x],m,20);}}for(int y=0;y<SC-2;y++)for(int x=0;x<SC;x++)p[y*SC+x]=mix5(p[y*SC+x],p[(y+2)*SC+x],16);}}
/* who may be heard: called with every picture */
static void music_step(float dt){static float qt=0,it=0;static int idm=0;int t=0,end=st==S_TITLE||st==S_END||st==S_OPEN,quiet=end||(st==S_PLAY&&B.on&&(B.w.on||B.ask)&&!aV.on);for(int i=0;i<NBTN;i++)t|=btn[i];if(FAST)return;if(st!=S_MENU){qt=quiet?qt+dt:0;it=t?0:it+dt;}
 calm(st==S_MENU||(st==S_TITLE&&page==P_SET));if(st==S_MENU)return;
 if(st==S_PLAY){if(!idm&&quiet&&qt>18&&it>18&&theme_()<0){idm=1;music("m_theme",.36f,3,1);}else if(idm&&(!quiet||it<=0)){idm=0;if(theme_()>=0&&strcmp(B.mus,"m_theme")){if(B.mus[0]&&B.mus[0]!='-')music(B.mus,B.musg*.95f,2,strcmp(B.mus,"m_aria"));else music(0,0,1.2f,0);}}}else idm=0;
 sing(quiet&&(end||qt>2.5f),end);int k=theme_();if(k>=0&&st==S_PLAY)aM[k].to=sing_?mx(.46f,B.musg):idm?.36f:B.musg*.95f;}
static void frame(float dt){stt+=dt;pgt+=dt;note_t=mx(0,note_t-dt);int any=0;for(int i=0;i<NBTN;i++)any|=prs[i];
 switch(st){case S_OPEN:if(any&&stt>.3f){open_end(1);break;}open_step();break;case S_FILM:if(any&&stt>.3f){film_end();break;}film_step(dt);break;
 case S_TITLE:{memset(&key,0,sizeof key);memset(&hit,0,sizeof hit);if(FAST)B.t+=dt;book_update(dt);book_draw();float p=page?1:0;static float pp=0;pp+=(p-pp)*.25f;veil(mix(.82f,.9f,pp),mix(.72f,.5f,pp),pp*.55f);int f=stt*12;if(f>=lgi)f=lgi+(int)((stt-lgi/12.f)*8)%(lgn-lgi);if(pp<.9f)logo(f,2,256*(1-pp));if(stt>2.2f||page){if(!page&&stt<2.3f)pgt=0;pages_draw();}if(stt>.4f){if(stt<2.2f&&any){stt=lgi/12.f;pgt=0;}else pages_step();}break;}
 case S_PLAY:if(prs[B_MENU]&&!B.title_on&&!B.ask){book_draw();/* without the words */memcpy(back_,fb,sizeof fb);shrink(fb,mypic,TH,TH);soften(back_);apause=1;put_file("auto.txt",w_snap);look_saves();to(S_MENU);go_page(P_MAIN,0);break;}play_step(dt);if(st==S_PLAY&&stt<.9f&&B.title_on){}break;
 case S_MENU:{T+=dt;memcpy(fb,back_,sizeof fb);float e=ease(stt/.35f);veil(.88f*e,.5f*e,(page?.62f:.34f)*e);pages_draw();pages_step();break;}
 case S_END:{memset(&key,0,sizeof key);memset(fb,0,sizeof fb);T+=dt;Tm=T;int f=lgi+(int)(stt*8)%(lgn-lgi);logo(f,10,256*ease(stt/1.5f));if(stt>1.2f){para(0,120,116,TR(MORE_EN,MORE_NL),216,DIMC,256*ease(stt-1.2f),0);const char*o[3]={TR("Again: it was real","Opnieuw: het was echt"),TR("Again: it was imagined","Opnieuw: verbeelding"),TR("To the home screen","Naar het begin")};for(int i=0;i<3;i++){text(1,120,168+i*22,o[i],mi==i?AMB:DIMC,256,1,0);}if(lastmi!=mi){lastmi=mi;turn_=1;}marker(18,168+mi*22+10);sand(1/20.f,btn[B_RIGHT]-btn[B_LEFT],20,18,186+mi*22);if(prs[B_UP]){mi=(mi+2)%3;tick_=.6f;}if(prs[B_DOWN]){mi=(mi+1)%3;tick_=.6f;}if(prs[B_A]||prs[B_START]){int k=mi;if(k==2){music(0,0,.5f,0);home_start();}else begin(0,0,0,k?1:-1,k?.7f:0);}}break;}}
 if(wipe>=0){wipe+=dt/1.05f;crumble(mn(wipe,1));if(wipe>=1.02f){memset(fb,0,sizeof fb);arrive(wipek);}}
 vols_();music_step(dt);}
