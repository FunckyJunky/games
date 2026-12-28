/* prog.h - what plays on in the hut: nothing, the morning song, a podcast or the radio, one at a time. This file decides what and how loud;
 * the machine around it (main.c, web.html) has two players for it: the song in two tracks, and one "program" player for podcast and radio. */
enum{P_NONE,P_SONG,P_POD,P_RAD};
enum{PG_NONE,PG_SHOW,PG_TALK,PG_POD,PG_CLIP=5,PG_REC=10}; /* what the program player has to load; PG_REC+0 = the song of today, PG_REC+k = record k-1 */
static int vso=8,vsm=8,vbg=6,vpo=9,vpm=5; /* sliders 0..10: singing, music of the song, everything in the background, podcast, music under the podcast */
static float pgt=0,pgs=-1,pglen_=0,pgfed=0;static int pgc=PG_NONE,pgn=0; /* place, wanted place, length, somebody plays it for real; code and serial number */
static void pgload(int c,float at){pgc=c;pgn++;pgt=at;pgs=at;pglen_=0;}
/* ---- the radio that never stops */
enum{R_SHOW,R_REC,R_TALK,R_PART,R_CLIP};
static int rk=R_SHOW,ri=0,rl=0,rcn=0,rlast[3]={-1,-1,-1};static unsigned rused=0,rparts=0,rseed=1;static float rtl=0; /* kind, which, line of the talk */
typedef struct{signed char k,i;}Ritem;static Ritem rhist[9];static int rhn=0;static int rcl=99,rcln=0;/* records since the last clip, which one is next */
static int rrnd(int n){rseed=rseed*1103515245u+12345u;return (rseed>>16)%n;}
static void rput(int k,int i){rk=k;ri=i;rl=0;rtl=0;if(k==R_SHOW)pgload(PG_SHOW,0);else if(k==R_REC)pgload(PG_REC+i,0);else if(k==R_CLIP)pgload(PG_CLIP,0);else if(k==R_TALK){for(int j=0;j<5&&BAN[i][j]>=0;j++)if(zt_[3][(int)BAN[i][j]]<9999)zt_[3][(int)BAN[i][j]]++;pgload(PG_TALK,RBA[(int)BAN[i][0]]);}else pgload(PG_SHOW,RP[i]);}
static int smaak(int i),weg(int p),wegd_(int n); /* leven.h: does he like it; did he leave it at home (error.blue/glovia, Media) */
static int rnx(int p,int d){int n=1+nclip+NLIB;p=(p%n+n)%n;for(int g=0;g<n&&weg(p);g++)p=(p+(d<0?-1:1)+n)%n;return p;}
static void rnext(void){if(rk!=R_SHOW){if(rhn==8){memmove(rhist,rhist+1,7*sizeof(Ritem));rhn--;}rhist[rhn].k=rk;rhist[rhn++].i=ri;}
 if(rk==R_CLIP&&showat>.5f){float t=showat;rput(R_SHOW,0);pgt=pgs=t;return;}
 rcn++;if(rcn&1){if(nclip&&++rcl>8){int c=rcln++%nclip;rcl=0;if(!weg(1+c)){rput(R_CLIP,c);return;}}int i,g=0;do i=rrnd(NLIB+1);while(g++<200&&(weg(i?nclip+i:0)||i==rlast[0]||(NLIB>2&&i==rlast[1])||(NLIB>4&&i==rlast[2])||!smaak(i)));rlast[2]=rlast[1];rlast[1]=rlast[0];rlast[0]=i;rput(R_REC,i);return;}
 if(rcn%6==0){if((rparts&62)==62)rparts=0;int i;do i=1+rrnd(5);while(rparts>>i&1);rparts|=1u<<i;rput(R_PART,i);return;}
 if(rused==(1u<<NBN)-1)rused=0;int i;do i=rrnd(NBN);while(rused>>i&1);rused|=1u<<i;rput(R_TALK,i);}
/* a clip at once; when it cuts into the show, the show goes on after it */
static void rclip(void){if(!nclip)return;int i=rk==R_CLIP?(ri+1)%nclip:rcln++%nclip;if(weg(1+i))return;if(rk!=R_SHOW&&rk!=R_CLIP){if(rhn==8){memmove(rhist,rhist+1,7*sizeof(Ritem));rhn--;}rhist[rhn].k=rk;rhist[rhn++].i=ri;}rcl=0;rput(R_CLIP,i);}
/* left and right on the radio: through all the songs in one order: today's, the clips, the mornings before. Left in the middle of a song = from its start */
static void rstep(int d){int n=1+nclip+NLIB,p=rk==R_CLIP?1+ri:rk==R_REC?(ri?nclip+ri:0):-1;if(p>=0&&d<0&&pgt>3){rput(rk,ri);return;}if(p<0)p=rlast[0]>0?nclip+rlast[0]:0;else p=(p+d+n)%n;p=rnx(p,d);if(rk!=R_SHOW){if(rhn==8){memmove(rhist,rhist+1,7*sizeof(Ritem));rhn--;}rhist[rhn].k=rk;rhist[rhn++].i=ri;}
 if(p>=1&&p<=nclip){rcl=0;rput(R_CLIP,p-1);}else{int i=p?p-nclip:0;rlast[2]=rlast[1];rlast[1]=rlast[0];rlast[0]=i;if(!(rcn&1))rcn++;rput(R_REC,i);}}
static void rback(void){if((rk==R_REC||rk==R_CLIP)&&pgt>3){rput(rk,ri);return;}if(rhn){rhn--;rput(rhist[rhn].k,rhist[rhn].i);}else rput(rk,ri);}
static const char*rname(void){return rk==R_REC?(ri?LIBR[ri-1].n:DAY_SONG):rk==R_CLIP?clips[ri].h.title:rk==R_TALK?"Glovia en Harmen":rk==R_PART?RNM[ri]:"Radioshow";}
static float rlen(void){return rk==R_CLIP?clips[ri].h.len:ri?LIBR[ri-1].len:SOLEN;}
/* ---- how busy the rest is: 0 free, 1 a short remark, 2 somebody reads or tells, 3 something with a sound of its own */
static int busy(void);
static float vol_(int v){float x=v/10.f;return x*sqrtf(x);}
/* podcast and the music under it: equal steps for the ear, 3.2 dB each, and both on 10 = about equally loud on the little speaker (a podcast is brought to one level first, see audio.h) */
static float vdb(int v){return v?expf(-.3684f*(10-v)):0;}
static float bgl(void){float b=vol_(vbg)*1.25f;return (app<0?b:b*.72f)*(menu?.6f:1);}
/* in the hut podcast and music go down together, so their balance stays as it was set; the menu does not touch it, so the sliders can be heard */
static float hutl(void){return fminf(1,vol_(vbg)*1.7f)*(app<0?1:.72f);}
static int radlive(void){return app==13&&iv<0;}
static float env_(void){ /* soft edges for a piece cut out of the show */
 if(rk!=R_PART)return 1;return cl(fminf((pgt-RP[ri])/.3f+.1f,(RP[ri+1]-pgt)/.5f),0,1);}
/* wanted loudness of: the song's music, its singing, the program; 0 = fade out and wait */
EXP(vmus) float vmus(void){if(quit>0||mon||!bgs)return 0;float m=vol_(vsm)/vol_(8);if(bgs==P_SONG){if(bgp)return 0;if(app==4)return m*.9f*(menu&&mpg!=M_VOL?.8f:1);int b=busy();return b==3?0:bgl()*m*(b?.75f:1);}
 if(bgs==P_POD&&!bgp&&vpm){float u=vdb(vpm)*1.7f;if(app==3||menu)return u*(app==3?1:hutl());int b=busy();return b==3?0:u*hutl()*(b==2?.5f:1);}return 0;}
EXP(vvoc) float vvoc(void){if(quit>0||mon||bgs!=P_SONG||bgp)return 0;float m=vol_(vso)/vol_(8);if(app==4)return m*.9f*(menu?.8f:1);return busy()||app==6?0:bgl()*m;}
EXP(vpg) float vpg(void){if(quit>0||mon||bgp||bgs<P_POD||!pgc)return 0;
 if(bgs==P_RAD){if(app==4)return 1.1f*vol_(vsm)/vol_(8)*(menu&&mpg!=M_VOL?.8f:1);if(radlive())return swait>0?0:1.1f*env_()*(menu?.6f:1);if(app==13)return 0;}else if(app==3)return vdb(vpo)*1.4f;
 int b=busy();if(b>1)return 0;return (bgs==P_POD?hutl()*vdb(vpo)*1.4f:bgl()*1.05f*env_()*(rk==R_REC||rk==R_CLIP?vol_(vsm)/vol_(8):1))*(b?.32f:1);}
EXP(pgcode) int pgcode(void){return bgs>=P_POD?pgc:PG_NONE;}
EXP(pgser) int pgser(void){return pgn;}
EXP(pgseek) float pgseek(void){float t=pgs;pgs=-1;return t;}
EXP(pgwhich) int pgwhich(void){return pgc==PG_CLIP?ri:podon;}
EXP(pgpos) void pgpos(int n,float t,float len,int end){if(n!=pgn)return;pgfed=.4f;pglen_=len;if(pgs<0)pgt=t;if(bgs==P_POD)podlen=len;if(end){if(bgs==P_POD){if(len>0&&t>len-3){bgs=P_NONE;podon=-1;}}else pgt=1e6f;}}
static void prog(float dt){ /* every frame */
 pgfed-=dt;int run=bgs>=P_POD&&vpg()>0;if(run&&pgfed<=0)pgt+=dt;
 if(bgs==P_SONG&&!bgp){static float o=-1;if(o==bgt&&vmus()+vvoc()>0)bgt+=dt;if(bgt>=SOLEN)bgt-=SOLEN;o=bgt;}
 if(bgs!=P_RAD||bgp||!pgc)return;if(radlive()&&swait>0)return;rtl+=dt;
 if(rk==R_SHOW){showat=pgt;if(pgt>RTOT-.5f){showat=-1;rnext();bgm=0;}}
 else if(rk==R_REC||rk==R_CLIP){if(pgt>rlen()-(rk==R_CLIP?.1f:.3f)){if(rlst){int o=rcur();rzet(rnx(o+1,1));if(rsel==o)rsel=rcur();dkey=9;}else rnext();}}
 else if(rk==R_TALK){int c=BAN[ri][rl];if(pgt>RBA[c]+RBL[c]+.18f){if(rl<4&&BAN[ri][rl+1]>=0){rl++;c=BAN[ri][rl];pgt=pgs=RBA[c]-.05f;}else rnext();}}
 else if(pgt>RP[ri+1]-.05f)rnext();
 if(rtl==0&&(rk==R_REC||rk==R_CLIP))bgm=0;}
/* the radio goes on: from the start of the show, from where you left it, or into the endless part */
static void radio(void){rlst=0;bgs=P_RAD;bgp=0;bgm=0;rseed=(unsigned)(nowm*61)+DAY_NUM*977u+ot*31;if(showat<0){rk=R_SHOW;rcn=rrnd(2)*2;rnext();}else{rput(R_SHOW,0);if(showat>.5f){pgt=pgs=showat;}}}
