/* live.h - error.online: the hut on an iPhone (public/error.online). The page around it gives what the FunKey does not have: the real Glovia
 * who talks (microphone) and looks along (camera), the weather and the sun of where you are, the news of now, podcasts from the internet and her real journal.
 * Only in the web build with -DONLINE. Words come in through txt(i), in the engine's own letters. */
#include "state.h"
static char io_[24000];static float lcs=0;static int hvw=0;static int lww=0,lcal=0;
EXP(txt) char*txt(int i){return i>=0&&i<30?lt[i]:io_;}
EXP(txtn) int txtn(int i){return i>=0&&i<30?(int)sizeof lt[0]:(int)sizeof io_;}
/* ---- the paper: the news of now, behind the printed pages. One article a page: place, source, headline, text */
static void lkrant(void){static char b[1900];snprintf(b,sizeof b,"%s",lt[10+sub-NP]);char*q[4]={b,0,0,0};for(int k=1;k<4;k++){char*e=q[k-1]?strchr(q[k-1],'\n'):0;if(e){*e=0;q[k]=e+1;}}
 paperbg(3+sub);u32 K=0x2a1c16;TC("ZOJUIST",0,2,K);rect(8,39,224,1,K);rect(8,41,224,1,K);T(q[0],10,42,1,0x9a3a2a);if(q[1])T(q[1],232-tlen(q[1],1),42,1,0x5d412a);rect(8,62,224,1,K);int y=66;
 if(q[2]){int n=wrap_(q[2],0,0,216,17,0xffffffff,0,9,0);if(n>4)n=4;for(int o=0;o<2;o++)wrap_(q[2],12+o,y,216,17,K,0,4,0);y+=n*17+4;rect(12,y,46,1,0xb08a60);y+=4;}
 if(q[3])wrap_(q[3],12,y,216,16,0x4a3428,0,(206-y)/16,0);
 {char s_[48];sprintf(s_,"< %d van %d >   B terug",sub+1,NP+lnews);hint(s_);}}
/* ---- the diary (journal.h): the page hands over the whole journal, and one picture at a time */
EXP(jbuf) char*jbuf(void){return jpool;}
EXP(jset) void jset(int n){jindex(n);jsee=1;}
EXP(jimg) u8*jimg(void){return &jimg_[0][0][0];}
EXP(jgot) void jgot(int id){jimgok=id;}
/* which picture the open page wants: its number, or -1 */
EXP(jwant) int jwant(void){if(app!=7||!ndag||dpick)return -1;int k=dv-jtext();return k>=0&&k<jpics?atoi(jpic_[k]):-1;}
/* ---- what she says now, at the bottom of whatever is open */
static void lcap(float dt){if(lcs>0)lcs-=dt;if(menu||(!lcall&&hvt<0))return;if(lcs>0&&lt[0][0]&&(hvt<0||app<0)){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);int n=wrap_(lt[0],0,0,232,17,0xffffffff,0,9,0);wrap_(lt[0],4,n>1?202:211,232,17,hvt>=0&&hvw==2?0xf6c050:0xfff0dc,0,2,1);}
 else if(hvt>=0);else if(lcall==1&&app<0){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);int k=(int)(ot*3)&3;char b[40];sprintf(b,"even wachten%.*s",k,"...");T(b,82,211,1,0xf6d080);}
 else if(app<0&&act<0&&near_()<0){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC("zeg maar iets, ze luistert",211,1,0xf6d080);}}
EXP(live) void live(int on,float lvl){if(on&&!lcall){voxl=0;hi=-1;greet=-1;if(idl&&idl!=I_COZY)istop();else if(idl&&cozk==2)cozk=0;else if(idl&&cozk==4)cozk=3;}lcall=on;if(on||hvt<0)llvl=lvl;if(!on)lcs=0;}
EXP(denk) void denk(int k){if(k!=denk_)denkt_=0;denk_=k;if(k==4&&!katdicht(34))denk_=2;}
EXP(nohi) void nohi(int v){lnohi=v;}
EXP(capt) void capt(float sec){lcs=sec;}
EXP(setnews) void setnews(int n){lnews=n<0?0:n>20?20:n;if(app==0&&sub>=NP+lnews)sub=0;}
/* the weather outside, and the sun of the place: tan of the latitude, noon in minutes of the clock on the wall */
EXP(sky) void sky(int w,int temp){wx=w;wtemp=temp;}
EXP(place) void place(float tanlat,float noon){slat=tanlat;snoon=noon;sunday_=-999;}
EXP(pods) void pods(int n){npod=n<0?0:n>12?12:n;char*p=io_;for(int i=0;i<npod;i++){int k=0;while(*p&&*p!='\n'){if(k<95)pod[i][k++]=*p;p++;}pod[i][k]=0;if(*p)p++;}}
/* she walks to a thing and opens it, when you ask her to */
EXP(visit) int visit(int n){if(n<0||n>=N||scr<0||mon||quit>0||iris<1)return 0;if(menu)menu=0;krs=0;if(app>=0){play(S_STOP);go(n);return 1;}if(act>=0)return 0;istop();twt=-1;mvx=mvy=0;cst=C_REST;wig=0;act=n;actt=0;greet=-1;hi=-1;return 1;}
EXP(backout) void backout(void){if(app>=0){play(S_STOP);go(-1);}else act=-1;}
EXP(subpage) int subpage(void){return app==0?sub:app==7?sub*100+dv:sub;}
/* ---- the camera: the page puts the picture in fb (240 by 202), this makes it a picture of this world with her in the corner */
EXP(fbp) u8*fbp(void){return (u8*)fb;}
/* she walks over the picture to the thing she talks about, and points at it. The page follows the thing while the phone moves: x, y the middle, w, h its size */
static float vtx_,vty_,vtw_,vth_,vx_=204,vy_=198,vph=0,vlast=0,vseen=0;static int von=0,vwalk=0,vdir=-1,vside=1;
EXP(point) void point(float x,float y,float w,float h){if(!von){vseen=0;vside=x>150?-1:x<90?1:vx_<x?-1:1;}von=1;vtx_=x;vty_=y;vtw_=cl(w,14,96);vth_=cl(h,14,90);}
EXP(newpoint) void newpoint(void){von=0;}
EXP(pointx) float pointx(void){return vx_;}
static void vgirl(int bl,int talk){float dt=ot-vlast;vlast=ot;if(dt<0||dt>1){dt=0;vx_=204;vy_=198;vwalk=0;}vseen+=dt;
 float off=fminf(vtw_*.5f,30)+17,tx=von?vtx_+vside*off:204,ty=von?cl(vty_+27,68,198):198;if(von&&(tx<14||tx>226)){vside=-vside;tx=vtx_+vside*off;}tx=cl(tx,14,226);
 float dx=tx-vx_,dy=ty-vy_,d=sqrtf(dx*dx+dy*dy);int up=von&&vseen<.45f?(int)(9*sinf(cl(vseen/.4f,0,1)*3.14f)):0;if(d>(vwalk?1.5f:9))vwalk=1;else vwalk=0;
 if(vwalk&&!(von&&vseen<.45f)){float s=fminf(d,(d>70?118:78)*dt);vx_+=dx/d*s;vy_+=dy/d*s;vph+=dt*15;if(fabsf(dx)>2)vdir=dx<0?-1:1;}
 int X=vx_,Y=vy_,at=von&&!vwalk&&vseen>.45f;if(at)vdir=vtx_<vx_?-1:1;
 if(at){int a=vtx_-vtw_*.5f,b=vty_-vth_*.5f,c=vtx_+vtw_*.5f,e=vty_+vth_*.5f,g=1+(sinf(ot*6)>0);for(int k=0;k<4;k++){int x=k&1?c+g:a-g,y=k&2?e+g:b-g,sx=k&1?-1:1,sy=k&2?-1:1;for(int o=1;o>=0;o--)for(int i=0;i<7;i++){u32 q=o?0x2a1410:0xf6d080;int x1=x+sx*i+o,y1=y+o,x2=x+o,y2=y+sy*i+o;if(x1>2&&x1<W-3&&y1>2&&y1<199)put(x1,y1,q);if(x2>2&&x2<W-3&&y2>2&&y2<199)put(x2,y2,q);}}}
 for(int j=-3;j<=3;j++)for(int i=-13;i<=13;i++)if(i*i/169.f+j*j/9.f<1&&X+i>2&&X+i<W-3&&Y+j<199&&((i+j)&1)){u8*p=fb[Y+j][X+i];p[0]*=.45f;p[1]*=.45f;p[2]*=.5f;}
 sit=arm=0;sway=0;ncap=0;if(at){float sx=vx_+vdir*4.4f,sy=vy_-27,ax=vtx_-sx,ay=vty_-sy,l=sqrtf(ax*ax+ay*ay);if(l<1)l=1;arm=6;armx=fabsf(ax)/l;army=ay/l;}
 int wk=vwalk&&!(von&&vseen<.45f);glovia(wk?floorf(vph*2)/2:0,wk?1:0,-1,0,bl,wk||at,talk);int hh=Y-66-up;for(int j=0;j<72;j++)if(hh+j>200)memset(sm[j],0,sizeof sm[j]);blit(X-36,hh,1,vdir<0&&(wk||at),0,0);arm=0;if(von&&vseen<.45f)TO("!",X-3,Y-72-up,1,0xf6d080);}
EXP(camview) void camview(float flash){for(int y=0;y<202;y++)for(int x=0;x<W;x++){u8*p=fb[y][x];quant(x,y,p[0]*1.04f+4,p[1],p[2]*.94f);}
 for(int e=0;e<3;e++){u32 c=e==1?0xd6a24a:0x3a2414;rect(e,e,W-2*e,1,c);rect(e,201-e,W-2*e,1,c);rect(e,e,1,202-2*e,c);rect(W-1-e,e,1,202-2*e,c);}
 int bl=fmodf(ot,3.7f)<.13f;vgirl(bl,llvl>.05f&&sinf(ot*21)>-.55f);
 if(flash>0)for(int y=0;y<202;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16<flash)put(x,y,0xfff8e8);
 rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);if(lcs>0&&lt[0][0]&&lcall){int n=wrap_(lt[0],0,0,232,17,0xffffffff,0,9,0);wrap_(lt[0],4,n>1?202:211,232,17,0xfff0dc,0,2,1);}else{TC(lcall>1?"Glovia kijkt met je mee":lcall?"ze komt eraan...":"de camera staat aan",202,1,0xfff0dc);TC("A foto   X draai   B uit",220,1,0xd6a24a);}}
/* ---- kept on the phone, and what goes to the big Glovia: every answer of today, one line each */
EXP(save) int save(void){nmin=(long)clockday*1440+(long)nowm;FILE*f=fmemopen(io_,sizeof io_-1,"w");if(!f)return 0;state_write(f);long n=ftell(f);fclose(f);if(n<0||n>=(long)sizeof io_)n=0;io_[n]=0;return n;}
EXP(load) int load(int n){if(n<=0||n>=(int)sizeof io_)return 0;FILE*f=fmemopen(io_,n,"r");if(!f)return 0;state_read(f);fclose(f);return 1;}
EXP(lastseen) float lastseen(void){return lastmin;}
static void tline(FILE*f,const char*q,const char*q2,const char*a){char b[256];fprintf(f,"%s\t",DAY_DATE);snprintf(b,sizeof b,"%s%s%s\t%s",q,q2?" ":"",q2?q2:"",a);put8(f,b);fputc('\n',f);}
EXP(answers_) int answers_(void){FILE*f=fmemopen(io_,sizeof io_-1,"w");if(!f)return 0;
 if(qstep>=QN&&hist[0].date==DAY_NUM)for(int i=0;i<QN;i++){char a[80];if(i)snprintf(a,sizeof a,"%s",qlabel(i,qv[i]));else snprintf(a,sizeof a,"%d van 10, %s",qv[0],qlabel(0,qv[0]));tline(f,i<6?QT_[i][0]:DAY_Q[0],i<6?QT_[i][1]:DAY_Q[1],a);}
 for(int i=0;i<NWQ;i++)if(wd_[i]==clockday)tline(f,WQ[i].q[0],WQ[i].q[1],ww_[i]);
 for(int i=0;i<nban;i++){const Bq*q=&BQ[bans[i]>>2];tline(f,q->q[0],q->q[1],q->a[bans[i]&3]);}
 for(int i=0;i<nnt;i++)if(nt_[i].d==clockday)tline(f,"Getypt, om te onthouden voor later",0,nt_[i].t);
 for(int i=0;i<nlog;i++)tline(f,"In het dagboek van het hutje:",0,LOGS[logs[i]]);
 long n=ftell(f);fclose(f);if(n<0)n=0;io_[n]=0;return n;}
/* ---- the phone itself: tilt it and you look round, walk with it and she walks too, knock on the glass and she comes */
EXP(look) void look(float dx){llook=dx;}
EXP(steps) void steps(float r){lstep=r<0?0:r>1?1:r;}
EXP(knock) int knock(int win){if(app>=0||act>=0||mon||menu||quit>0||krs||cst!=C_REST)return 0;istop();greet=-1;hi=-1;if(win){mkx=cl(OX[1]+26,44,RW-44);mvx=mvy=0;}istart(win&&fabsf(gx-mkx)<30?I_SKY:I_WAVE0);iall=0;return 1;}
EXP(camx) float camx(void){return cam;}
/* her own song is on: what plays in the hut waits, and goes on after it. 2 = they put something on in the hut again themselves */
EXP(vluid) void vluid(float r){vogel_luid(r);} /* how loud the music is at this moment */
static int hush_=0;EXP(hush) int hush(int on){if(on&&!groove_){groove_=1;hush_=bgs&&!bgp;if(bgs)bgp=1;if(app==13)rpau=1;if(app==9)dpau=1;if(idl)istop();return 0;}if(!on&&groove_){groove_=0;if(hush_&&bgs)bgp=0;hush_=0;if(idl==I_DANCE)istop();return 0;}if(on&&((bgs&&!bgp)||(app==13&&!rpau)||(app==9&&!dpau)||app==5)){hush_=0;return 2;}return 0;}
/* for the real Glovia, so that she knows it: which thing she stands at (-1 = under way), and what she wears, a digit each: hair, cut, dress, pattern, bow, eyes, nightcap */
EXP(nearby) int nearby(void){return app<0&&act<0&&cst==C_REST&&!krs?near_():-1;}
EXP(wear) int wear(void){int v=0;for(int i=0;i<L_N;i++)v=v*10+lk[i];return v*10+(tslot()==4);}
/* they tell her to go somewhere (x in the room, 26 to 864; below 0 = where she is), and what to do there: 0 nothing, 1 to 18 a move of her own, 100 to 105 the sofa and the fire */
EXP(goto_) int goto_(float x,int pose){if(app>=0||mon||menu||quit>0||iris<1||hvt>=0)return 0;act=-1;bkr=0;krs=0;istop();stay_=0;stand_=0;greet=-1;hi=-1;mvx=mvy=0;if(x>=0){mkx=cl(x,30,RW-26);mky=188;}else{mkx=gx;mky=gy;cst=C_REST;}gop=pose;return 1;}
EXP(stay) void stay(int on){stay_=on;}
/* what plays in the hut, for her ears: kind (0 nothing 1 the song 2 a podcast 3 the radio), paused, which, name */
EXP(plays) int plays(void){char b[200];snprintf(b,sizeof b,"%d\t%d\t%d\t%s",bgs,bgp,bgs==P_POD?podon:rk,bgs==P_RAD?rname():bgs==P_POD&&podon>=0&&podon<npod?pod[podon]:"");FILE*f=fmemopen(io_,sizeof io_-1,"w");if(!f)return 0;put8(f,b);long n=ftell(f);fclose(f);if(n<0)n=0;io_[n]=0;return n;}
/* and for her hands: 0 off 1 pause 2 go on 3 next 4 back 5 the song 6 the radio, 10 and up a podcast. 0 back = there was nothing to do it with */
/* the media list of the one app: song p of the radio on, with its picture. The radio has to be open (visit 4) */
EXP(rkies) int rkies(int p,int b){if(app!=4||iris<1)return 0;if(p<0||p>=ralles())return -1;if(rcur()!=p)rzet(p);rsel=p;bgp=rpau=0;rbeeld=b;return 1;}
EXP(wegin) void wegin(int n){if(n<=0||n>2000)return;io_[n]=0;char*p=(char*)io_;while(p&&*p){weg_read(p);p=strchr(p,'\n');if(p)p++;}if(app==4&&weg(rcur()<0?0:rcur())){int c=rnx(0,1);rzet(c);rsel=c;}}
EXP(sounds) int sounds(int c){if(c>=5){if(c==5)bgs=P_SONG;else if(c==6)radio();else{if(c-10>=npod)return 0;podon=podsel=c-10;podlen=0;bgs=P_POD;pgload(PG_POD,podwhere(podon));}bgp=0;rpau=0;hush_=0;bgm=0;return 1;}
 if(!bgs){hush_=0;return 0;}
 if(c==0){bgs=P_NONE;bgp=rpau=hush_=0;podon=-1;bgm=9;}else if(c==1){bgp=1;hush_=0;if(app==13)rpau=1;}else if(c==2){bgp=rpau=0;bgm=0;}
 else if(bgs==P_POD){if(npod<2)return 0;podon=podsel=(podon+(c==3?1:npod-1))%npod;podlen=0;bgp=0;bgm=0;pgload(PG_POD,podwhere(podon));}
 else if(rlst&&rcur()>=0){int o=rcur();rzet(o+(c==3?1:-1));if(app==4)rsel=rcur();}
 else{if(bgs==P_SONG)radio();bgp=rpau=0;swait=0;bgm=0;if(c==3){if(rk==R_SHOW)showat=-1;for(int i=0;i<4;i++){rnext();if(rk==R_REC||rk==R_CLIP)break;}}else rback();}
 return 1;}
/* the film of the week (film.h), handed over by the page: the lines that the site made, in io_ */
EXP(filmin) int filmin(int n){if(n<=0||n>4000||flm)return nfs;io_[n]=0;for(char*p=(char*)io_;p&&*p;){if(p[0]=='w'&&(p[1]=='f'||p[1]=='s'))film_read(p);p=strchr(p,'\n');if(p)p++;}return nfs;}
/* the cat, for the real Glovia: where she is and what she does, in words; and what Glovia asks of her (kat.h, KW_): 1 come 2 the ball 3 sleep 4 the window 5 down 6 on the sofa. 0 back = she does not want to */
EXP(katwaar) int katwaar(void){static const char*D_[8]={"sits","walks","sleeps","washes herself","jumps","lies in wait","is being stroked by you","hides, afraid of the fireworks,"};float d=kx-gx;char b[240];const char*w=kop==KO_BANK?"on your sofa":kop==KO_RAAM?"on the window sill":kop==KO_KAST?"on top of the secret cabinet":0;int o=0;for(int i=1;i<N;i++)if(fabsf(OX[i]-kx)<fabsf(OX[o]-kx))o=i;static const char*P_[N]={"the door","the window","the writing desk","the stool","the radio","the fire","the sofa","the diary table","the clock","the bookcase","the puzzle chest","the cabinet","the shell table","the microphone","the pin board"};
 if(w)snprintf(b,sizeof b,"%s %s, %s of you.",D_[kst&7],w,d<0?"to the left":"to the right");else snprintf(b,sizeof b,"%s on the floor by %s, %s%s.",D_[kst&7],P_[o],fabsf(d)<34?"right beside you":fabsf(d)<110?"close to you, ":"further away, ",fabsf(d)<34?"":d<0?"to your left":"to your right");
 FILE*f=fmemopen(io_,sizeof io_-1,"w");if(!f)return 0;put8(f,b);long k=ftell(f);fclose(f);if(k<0)k=0;io_[k]=0;return k;}
EXP(katdoe) int katdoe_(int w){if(app>=0||mon||quit>0||act>=0)return 0;if(idl==I_CAT||idl==I_BAL)istop();if(w!=KW_BAL)bal=0;if(kst==KS_AAI)kstil(KS_ZIT,3);if(w==KW_BAL&&cst==C_REST&&vuur_()<=.3f){istop();istart(I_BAL);iall=0;return 1;}return katdoe(w);}
/* the fire, the lamps, the little lights, the candle, the curtains: see rw_ in app.c. now: at once, when the hut opens */
EXP(setroom) void setroom(int i,float v,int now){if(i<0||i>4)return;rw_[i]=tw_[i]=cl(v,0,1.6f);lic[i]=rw_[i];lit_=nu_();if(now)rn_[i]=rw_[i];}
EXP(getroom) float getroom(int i){return i<0||i>4?0:rw_[i];}
EXP(herx) float herx(void){return gx;}
EXP(rests) int rests(void){return app<0&&act<0&&cst==C_REST&&fabsf(gx-mkx)<14&&gop<0?idl?idl:99:0;} /* 0 she walks, else what she does: a move of her own, 99 stands */
/* where she lies: 0 nowhere, 1 to 3 the sofa, 4 to 6 the fire */
EXP(cosy) int cosy(void){return app<0&&act<0&&cst==C_REST&&!krs&&idl==I_COZY?cozk+1:0;}
#ifdef WEB
EXP(cosyat) void cosyat(int k){gx=mkx=k<3?OX[6]-8:OX[5]+18;gy=mky=190;cst=C_REST;mvx=mvy=0;greet=-1;hi=-1;cozk=k;istart(I_COZY);cam=cl(gx-120,0,RW-W);}
#endif
EXP(inhome) int inhome(void){return app<0&&act<0&&!mon&&!menu&&quit<=0&&scr==0;}
/* the photo that Glovia drew after: 48 by 36 colours in io_, in a frame above the stool with the headphones */
EXP(wall) void wall(void){wandf=1;int x=OX[3]-28,y=62;wbox(x,y,56,44,0xc08a3c,6);bx(x+3,y+3,50,38,0xf6ecd8);emis=1;for(int j=0;j<36;j++)for(int i=0;i<48;i++){u8*p=(u8*)io_+(j*48+i)*3;pr(x+4+i,y+4+j,dk(p[0]<<16|p[1]<<8|p[2],.80f));}emis=0;bx(x+27,y-6,2,6,0x3a241c);}
/* the song of this part of the day, when it is not the morning song */
EXP(songis) void songis(int n){static const char*A[4]={"Ochtendlied","Middaglied","Avondlied","Nachtlied"};lsong=n>0&&n<4?n:0;(void)A;ON_[4]="Radio";OS_[4]="alle liedjes en clips";}
static void lsongcap(void){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);const char*z=lt[7][0]?lt[7]:lt[8];int n=wrap_(z,0,0,232,17,0xffffffff,0,9,0);wrap_(z,4,n>1?202:211,232,17,lt[7][0]?0xfff0dc:0xb8dcf0,0,2,1);if(bgt<6){{static const char*A[4]={"Ochtendlied","Middaglied","Avondlied","Nachtlied"};TCO(A[lsong],20,1,0xf6d080);}TCO(lt[8],38,1,0xfff2c0);}}
/* ---- the old lantern under the ceiling: green = phone and FunKey know the same, orange = something waits for the other one, out = no internet */
static int lamp_=0;EXP(lantern) void lantern(int s){lamp_=s;}
static void lantaarn(void){int x=158-(int)cam,y=30;if(x<-24||x>W+24)return;u32 c=lamp_==1?0x8fe07a:lamp_==2?0xf6a640:0x3a3030;float k=.86f+.14f*sinf(ot*2.3f);x+=(int)(1.2f*sinf(ot*.8f));
 if(lamp_)for(int j=-20;j<=20;j++)for(int i=-20;i<=20;i++){float d=sqrtf(i*i+j*j);int X=x+i,Y=y+7+j;if(d<20&&X>=0&&X<W&&Y>=0&&Y<202&&(B4[Y&3][X&3]+.5f)/16<.42f*k*(1-d/20)){u8*p=fb[Y][X];u32 m=mix(p[0]<<16|p[1]<<8|p[2],c,.5f);put(X,Y,m);}}
 fr_(x,11,1,y-15,0x2a1a16);fr_(x-3,y-4,7,1,0x8a6a34);fr_(x-3,y-4,1,4,0x8a6a34);fr_(x+3,y-4,1,4,0x8a6a34);fr_(x-5,y,11,2,0xc8913c);fr_(x-5,y,11,1,0xf0c870);fr_(x-4,y+2,9,10,dk(c,lamp_?.75f*k:.8f));fr_(x-2,y+4,5,7,dk(c,lamp_?1.1f*k:1));if(lamp_)fr_(x-1,y+6,3,4,0xfffbe0);for(int e=-4;e<=4;e+=4)fr_(x+e,y+2,1,10,0x6a4a20);fr_(x-5,y+12,11,2,0x9a6a2c);fr_(x-3,y+14,7,1,0x5a3a1c);}
/* ---- Harmen comes by, with a fish or a story. The page says who talks (1 Glovia, 2 Harmen) and when he goes home */
static float hvx=0,hvout=-1;static int hvk=0,hvs=1;
EXP(harmenin) int harmenin(int k){if(hvt>=0||app>=0||act>=0||mon||menu||quit>0||krs)return 0;hvt=0;hvk=k;hvout=-1;hvs=gx>RW/2?-1:1;hvx=gx+hvs*170;istop();greet=-1;hi=-1;return 1;}
EXP(harmensays) void harmensays(int w){hvw=w;}
EXP(harmenout) void harmenout(void){if(hvt>=0&&hvout<0)hvout=0;}
EXP(harmenis) int harmenis(void){return hvt<0?0:hvout>=0?3:fabsf(hvx-(gx+hvs*58))<6?2:1;}
static void bezoek(float dt){if(hvt<0)return;hvt+=dt;if(hvt<2.2f){if(fmodf(hvt,.38f)<.24f&&hvt<1.1f)TO("klop klop!",hvs>0?W-6-tlen("klop klop!",1):6,96,1,0xfff0dc);return;}
 float to=hvout>=0?gx+hvs*190:gx+hvs*58,d=to-hvx;int go_=fabsf(d)>3;if(hvout>=0)hvout+=dt;if(go_)hvx+=sgn(d)*fminf(fabsf(d),46*dt);if(hvout>=0&&!go_){hvt=-1;hvw=0;llvl=0;return;}
 int x=(int)(hvx-cam),st=go_?((int)(ot*5)&1):0,by=186;if(x<-50||x>W+50)return;llvl=hvw==1?1:0;
 for(int j=-3;j<=3;j++)for(int i=-15;i<=15;i++)if(i*i/225.f+j*j/9.f<1&&x+i>=0&&x+i<W&&((i+j)&1)){u8*p=fb[by+12+j][x+i];p[0]*=.45f;p[1]*=.45f;p[2]*=.5f;}
 for(int s=0;s<2;s++){int X=x-8+s*9,l=go_&&st==s?2:0;fr_(X,by-4-l,7,12,0x2a3448);fr_(X,by-4-l,1,12,0x44506a);fr_(X-1,by+7-l,9,5,0x1c1418);fr_(X-1,by+7-l,9,1,0x4a3830);}
 sit=arm=0;sway=0;harmen(hvw==2&&sinf(ot*18)>-.3f,fmodf(ot+1.3f,4.3f)<.14f,0,go_?.6f*sinf(ot*8):0);blit(x-36,by-58-(go_&&st?1:0),1,(go_?d>0:hvs<0)?0:1,1,(int)hvx);
 if(!hvk){int X=x-hvs*24,Y=by-26+(int)(1.5f*sinf(ot*3));for(int i=0;i<17;i++)for(int j=0;j<9;j++){float a=(i-7)/7.f,b=(j-4)/4.f;int tail=i>12&&abs(j-4)<=(i-11);if(a*a+b*b<1||tail)fr_(X-8+j,Y+i,1,1,b<-.3f?0xd8e4ea:b>.4f?0x4a6478:0x86a4b4);}fr_(X-6,Y+3,1,1,0x140d10);fr_(X-4,Y-8,1,9,0xd8c8a8);}
 {const char*n="Harmen";if(hvt>2.4f&&hvt<7&&go_)TO(n,(int)cl(x-tlen(n,1)/2,2,W-2-tlen(n,1)),by-78,1,0xf6c050);}}
/* ---- something fresh, made at this moment: kind 1 a radio show, 2 a documentary (the page put the picture in fb), 3 a story of Harmen, 5 you sing.
 * who: 0 nobody 1 Glovia 2 Harmen; mode 0 she is making it 1 it plays 2 pause; p: how far, 0..1 */
EXP(waitall) void waitall(void){if(app==13){rpau=bgp=1;}if(app==9)dpau=1;if(app==5){mt=TR_[S_HO].len+9;}curcap=-1;}
EXP(lpview) void lpview(int kind,int who,int mode,float t,float p){
 if(mode==0||kind==5){for(int y=0;y<202;y++)for(int x=0;x<W;x++){float v=2.2f+(ns(x*.03f+y/21*9,y*.35f)-.5f)*1.5f+2.6f*expf(-((x-120)*(x-120)*.7f+(y-120)*(y-120))/3600.f)+(y%21<2?-1.1f:0);put(x,y,rp(BRK,7,v,x,y));}
  sit=0;ncap=0;arm=kind==5?0:3;sway=1.2f*sinf(ot*(kind==5?2.4f:6));glovia(0,0,-1,0,kind==5?fmodf(ot,3)<.13f:fmodf(ot,1.1f)<.7f,0,kind==5&&who>0&&sinf(ot*9)>0);blit(48,50,2,0,0,0);arm=0;sway=0;
  if(kind==5){for(int k=0;k<24;k++){int h=2+fminf(1,p*(.4f+.9f*hf(k,(int)(ot*12))))*40;rect(24+k*8,196-h,6,h,h>30?0xe08a96:0xf6d080);}}
  wrap_(lt[8],4,4,232,17,0xf6d080,0,3,1);
  if(kind!=5){rect(40,186,160,6,0x2a1418);rect(41,187,158*cl(p,0,1),4,0xf6d080);}}
 else if(kind==1){int r0=rk,i0=iv,p0=rpau,ri0=ri,rl0=rl;float m0=mt,g0=pgt,k0=dkey,l0=rtl;iv=-1;rk=R_TALK;ri=rl=0;pgt=-99;mt=RTOT-6;dkey=9;rtl=9;rpau=0;lpm=mode==1&&sinf(ot*19)>-.35f?who:0;a_show();lpm=-1;iv=i0;rk=r0;rpau=p0;ri=ri0;rl=rl0;mt=m0;pgt=g0;dkey=k0;rtl=l0;
  if(t<4.5f){title("RADIO ONLINE",1,-1,2,0xfff2c0,cl(t*2,0,1));}else if(lt[8][0]){int n=wrap_(lt[8],0,0,168,16,0xffffffff,0,9,0);n=n>3?3:n;rect(62,2,176,n*16+7,0x2a1418);rect(63,3,174,n*16+5,0x7a2430);wrap_(lt[8],66,3,168,16,0xfff0dc,0,3,1);}}
 else if(kind==2){for(int y=0;y<202;y++)for(int x=0;x<W;x++){u8*q=fb[y][x];float e=1-.45f*powf(fabsf(x-120)/130.f,4)-.35f*powf(fabsf(y-100)/110.f,4);quant(x,y,q[0]*e*1.03f,q[1]*e,q[2]*e*.92f);}
  if(t<5){int n=wrap_(lt[8],0,0,220,17,0xffffffff,0,3,0);rect(0,84,W,n*17+8,0x140d10);wrap_(lt[8],10,86,220,17,0xfff2c0,0,3,1);}
  sit=arm=0;sway=0;ncap=0;glovia(0,0,-1,0,fmodf(ot,3.7f)<.13f,1,mode==1&&who&&sinf(ot*19)>-.3f);blit(168,132,1,1,0,0);}
 else if(kind==3){play_draw(fmodf(t,TR_[S_HO].len-1));if(t<5){TCO("Harmen vertelt",2,1,0xd6a24a);wrap_(lt[8],10,20,220,17,0xfff2c0,0,2,1);}}
 if(mode==2){for(int y=0;y<202;y++)for(int x=0;x<W;x++){u8*q=fb[y][x];q[0]*=.55f;q[1]*=.55f;q[2]*=.6f;}TCO("even pauze",88,2,0xf6d080);}
 rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);
 if(kind==5)TC("A klaar   B toch niet",211,1,0xd6a24a);else if(mode==0)TC("B terug",211,1,0xd6a24a);else if(mode==2)TC("A verder   < deel >   B terug",211,1,0xd6a24a);
 else{int n=wrap_(lt[0],0,0,232,16,0xffffffff,0,9,0);wrap_(lt[0],4,n>1?201:209,232,16,who==2?0xf6c050:0xfff0dc,0,2,1);}
 if(mode&&kind!=5){rect(0,237,W,3,0x263148);rect(0,237,W*cl(p,0,1),3,0xd98d3c);}}
/* the save of the other device came in: forget the counts first, then read it all again */
EXP(reload) int reload(int n){static char b[24000];if(n<=0||n>=(int)sizeof b)return 0;memcpy(b,io_,n);float x=gx,y=gy,s=bgt;int p=bgs,q=bgp,po=podon;for(int i=0;i<N;i++)seen[i]=0;nseen=0;nlog=0;nban=0;memset(hist,0,sizeof hist);memset(basked,0,sizeof basked);memcpy(io_,b,n);int r=load(n);gx=mkx=x;gy=mky=y;bgt=s;bgs=p;bgp=q;podon=po;tooi();return r;}
/* what is different this visit (leven.h), in words for the real Glovia: on the phone she says it herself. "" = nothing */
EXP(weet) int weet(void){static const char*F_[12]={"","paper chains hang in the hut for New Year","it is New Year's Eve: paper chains, and you are baking oliebollen at the fire","it is New Year's Day: confetti on the floor","it is Christmas: the little tree has presents under it","it is Valentine's Day: a chain of paper hearts","it is Easter: seven painted eggs are hidden in the hut","it is King's Day: everything is orange","it is Halloween: a pumpkin with a light, and bats","it is Sint-Maarten: your lantern hangs lit","Sinterklaas is near: your shoe with a carrot stands at the fire","it is pakjesavond: a sack of presents stands at the door"};char b[600];int n=0;b[0]=0;datum();
 #define ZG(...) n+=snprintf(b+n,sizeof b-n,__VA_ARGS__)
 if(wegd>=3)ZG("They stayed away for %d days; there is dust and there are cobwebs in the hut, and you chalked a line on the wall for every day. Walking through the hut together sweeps it clean. ",wegd);
 else if(nieuw>=0)ZG("Something new stands in your hut today, because they come here so often: %s (%s). ",silt[1],silt[0]);
 else if(silt[0][0])ZG("Something from before that you would like to come back to: %s: %s. ",silt[0],silt[1]);
 else if(klaar>=0)ZG("You put ready what they always open first at this hour: %s. ",ON_[klaar]);
 else if(verw>0)ZG("You expected them: they often come at this hour. ");else if(verw<0)ZG("They never come at this hour. ");
 if(fst&&n<400)ZG("In the hut %s. ",F_[fst]);
 FILE*f=fmemopen(io_,sizeof io_-1,"w");if(!f)return 0;put8(f,b);long k=ftell(f);fclose(f);if(k<0)k=0;io_[k]=0;return k;}
/* a clip on the phone: the page asks for room, puts the file there and hands it in. It stays on that phone. */
EXP(cliproom) uint8_t*cliproom(int n){return n>0&&n<80000000?malloc(n):0;}
EXP(clipin) int clipin(uint8_t*d,int n){ClipH h;if(!clip_head(d,n,&h)){free(d);return 0;}for(int i=0;i<nclip;i++)if(!strcmp(h.title,clips[i].h.title)){free(d);return 2;}if(clipadd(d,n))return 1;free(d);return 0;}
