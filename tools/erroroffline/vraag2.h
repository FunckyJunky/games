/* vraag2.h - a hundred more questions, picked by the time of day, and the way to the phone: a square to scan with today's answers in it.
 * The words come from assets/vragen.json (bank.h); the page behind the square is public/funkey/a/. */
#include "qr.h"
#include "woord.h"
enum{B_ASK,B_WRITE,B_REACT};static int bq=0,bsel=0,bph=0,brep=0,blast=-1,qpage=0,bfrom=0;static float bt_=0,bpt=0;
static int bmany(void){int n=0;for(int i=0;i<NBQ;i++)n+=basked[i>>5]>>(i&31)&1;return n;}
/* the question that is on now; one of woord.h from NBQ on, his own word as the answer */
static const Bq*bqp(void){if(bq<NBQ)return BQ+bq;static Bq w;int i=bq-NBQ;w.c=WQ[i].c;w.t=WQ[i].t;w.q[0]=WQ[i].q[0];w.q[1]=WQ[i].q[1];for(int k=0;k<4;k++){w.a[k]=wbuf;w.m[k]=0;}return &w;}
static void bvraag(int i){bq=i;blast=bqp()->c;bsel=0;bph=B_ASK;bt_=bpt=0;qwob=0;wbuf[0]=0;wkx=4;wky=1;voxf(bq<NBQ?1000+bq:WV0+46+bq-NBQ);}
static int bteller=0;
static void bpick(void){int sl=tslot(),want=sl<2?1:sl==2?2:3,C[NBQ],n=0;if(bmany()>=NBQ)memset(basked,0,sizeof basked);
 if(++bteller%3==2){int w=wpick(want);if(w>=0){bvraag(NBQ+w);return;}}
 for(int pass=0;pass<4&&!n;pass++)for(int i=0;i<NBQ;i++){if(basked[i>>5]>>(i&31)&1)continue;int t=BQ[i].t;if(pass<3&&t&&t!=want)continue;if(pass==0&&(t!=want||h2(DAY_NUM+nban,3)%3==0))continue;if(pass<2&&BQ[i].c==blast)continue;C[n++]=i;}
 bvraag(C[h2(DAY_NUM*1440+(int)nowm+(int)(ot*7),nban*31+5)%n]);}
static void bopen(void){bmode=1;bpick();}
static void bphone(void){if(ONL_)return;bfrom=bmode;bmode=2;qpage=0;voxf(1131);}
static void bkey(int k,int lr,int ud){if(bmode==2){int n=qrpages();if(lr&&n>1){qpage=(qpage+lr+n)%n;play(S_PAGE);}if(k==K_A&&bfrom!=1){bopen();}else if(k==K_A){bmode=1;}return;}
 if(k==K_X){bphone();play(S_OPEN);return;}
 if(k==K_S&&bph==B_ASK&&bq<NBQ){brief_open(bq);return;}
 if(bph==B_ASK&&bq>=NBQ){if(wkey(k,lr,ud)){bph=B_WRITE;bpt=0;play(S_PEN);}return;}
 if(bph==B_ASK){if(ud||lr){bsel=(bsel+(ud?ud:lr)+4)%4;qwob=.3f;play(S_BLIP);}if(k==K_A){bph=B_WRITE;bpt=0;play(S_PEN);}return;}
 if(k==K_A)bpt=99;}
static const u32 BC2_[12][3]={{0x4a2030,0xa04a5a,0xf0a890},{0x2a2450,0x6a5a98,0xb8a0d8},{0x1c3a4a,0x3f7a8a,0xb8e0d0},{0x4a2c48,0x9a4c60,0xf0a878},{0x24303e,0x4a6a80,0xc0c8b0},{0x4a3018,0xa86a30,0xf6d080},{0x1c4038,0x4a8a68,0xd0e0a0},{0x3a2450,0x9a5a90,0xf6b8b0},{0x101a3a,0x3a4a80,0xc8a0b0},{0x2a1848,0x7a3a88,0x70c0c8},{0x20406a,0x6fa4d0,0xffe0a8},{0x3a2028,0x7a5048,0xe8c8a0}};
static const char*BCN[12]={"je lijf","je hoofd","je plannen","mensen","je werk","eten","buiten","maken","terugkijken","fantasie","morgen","jijzelf"};
static void bicon(int c,float x,float y,float k){static const u8 S_[12]={3,1,5,5,5,4,4,5,0,1,0,3},V_[12]={5,2,1,5,0,1,0,3,2,1,9,3};if(c==0){heart((int)x-4,(int)y-4+(int)(1.5f*sinf(ot*4)),0xe86a86);return;}if(c==3){qicon(5,5,x,y,k);return;}qicon(S_[c],V_[c],x,y,k);}
#define BX_ 74
#define BY_ 62
#define BW_ 160
#define BH_ 108
static void bcards(void){if(bq>=NBQ){wkeys(BX_,BY_,cl((bt_-.25f)/.3f,0,1));return;}const Bq*Q=bqp();const u32*G=BC2_[Q->c];float q=floorf(ot*12)/12,wb=qwob>0?sinf(qwob*30)*qwob*7:0;
 for(int y=0;y<BH_;y++)for(int x=0;x<BW_;x++){float a=y/(float)BH_+(B4[y&3][x&3]-7.5f)*.012f+.05f*sinf(x*.05f+q*.7f+Q->c);float b=floorf(cl(a,0,.99f)*8)/8;put(BX_+x,BY_+y,b<.5f?mix(G[0],G[1],b*2):mix(G[1],G[2],b*2-1));}
 for(int k=0;k<14;k++){float a=fmodf(q*(.05f+.05f*hf(k,4))+hf(k,1),1);int x=BX_+4+hf(k,2)*(BW_-8)+6*sinf(a*7+k),y=BY_+BH_-4-a*(BH_-10);rect(x,y,k%3?1:2,k%3?1:2,mix(G[2],0xffffff,.4f));}
 for(int i=0;i<4;i++){float in=cl((bt_-.25f-i*.09f)/.22f,0,1);int on=i==bsel,o=(int)(on?5+wb*.5f:0)+(int)((1-in)*(1-in)*170),Y=BY_+6+i*25;if(in<=0)continue;static const u32 PC[4]={0xf6d080,0x9fd0c0,0xf0a0a8,0xb8b0e0};int X=BX_+3+o,w=BW_-9-(o>0&&in<1?o:0);if(w<8)continue;
  rect(X+2,Y+2,w,21,0x1a1420);rect(X,Y,w,21,on?0xfff8e4:dk(PC[i],.80f));rect(X,Y,4,21,PC[i]);if(on)rect(X,Y,w,1,0xffffff);if(in>=1)T(Q->a[i],X+8,Y,1,0x3a2430);}
 for(int e=0;e<3;e++){u32 c=e==0?0x2a1814:e==1?0xd6a24a:0x7a4a28;int a=e+1;rect(BX_-a,BY_-a,BW_+2*a,1,c);rect(BX_-a,BY_+BH_+a-1,BW_+2*a,1,c);rect(BX_-a,BY_-a,1,BH_+2*a,c);rect(BX_+BW_+a-1,BY_-a,1,BH_+2*a,c);}}
/* the page she writes on */
static void bpaper(float in,float wr){const Bq*Q=bqp();int y0=BY_-4+(int)((1-in)*(1-in)*150),X=BX_-3;for(int j=0;j<116;j++){int Y=y0+j;if(Y>201)break;for(int i=0;i<166;i++){float v=9.8f+(ns(i*.05f,j*.05f)-.5f)*1.2f-(i<10?(10-i)*.12f:0)-(j>112?2:0);u32 c=rp(SEP,12,v,i,j);if(j>14&&(j-14)%18==16)c=mix(c,0x7f94b8,.55f);if(i==14)c=mix(c,0xc8505a,.6f);put(X+i,Y,c);}}
 for(int j=8;j<110;j+=11){if(y0+j>197)break;rect(X-3,y0+j,8,3,0xb8b8c0);rect(X-3,y0+j,8,1,0xf0f0f4);}
 if(in<1)return;char b[40];sprintf(b,"%s",BCN[Q->c]);T(b,X+20,y0+4,1,0x9a3a4c);bicon(Q->c,X+148,y0+16,.7f);
 int y=y0+24;{char L_[96],b2[96];snprintf(L_,sizeof L_,"%s%s%s",Q->q[0],Q->q[1]?" ":"",Q->q[1]?Q->q[1]:"");char*p=L_;while(*p){int k=0,e=0;for(int i=0;;i++){if(p[i]==' '||!p[i]){memcpy(b2,p,i);b2[i]=0;if(tlen(b2,1)<=138||!e)e=i;else break;}if(!p[i])break;}k=e;memcpy(b2,p,k);b2[k]=0;T(b2,X+20,y,1,0x8a84a0);y+=17;p+=k;while(*p==' ')p++;}}
 const char*a=Q->a[bsel];int n=cl(wr*24,0,strlen(a)),x=X+22;y+=6;for(int i=0;i<n;i++){char c[2]={a[i],0};T(c,x,y+((h2(i,bq+3)%5)==0),1,0x2f3a66);x+=fw[(u8)a[i]-32];}
 if(bph==B_WRITE){int w=(int)(ot*14)&1;for(int k=0;k<15;k++)rect(x+3+k*.6f,y+12-k-w*2,3,1,k<3?0x2a2028:k<12?0xf0b030:0xe08a96);}
 else{for(int i=0;i<tlen(a,1)*cl(bpt*4,0,1);i++)rect(X+22+i,y+18+(int)(1.2f*sinf(i*.35f)),1,2,0xe08a96);}}
/* to the phone */
static void bqr(void){int n=qrpages();for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,0xffffff);
 if(!n){for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,rp(BRK,7,2.4f,x,y));TC("Nog niets om te sturen.",80,1,0xfff0dc);TC("Geef eerst een antwoord,",104,1,0xd8b8a8);TC("dan maak ik een vierkantje.",122,1,0xd8b8a8);hint("A een vraag   B terug");return;}
 qrmake(qpage);for(int y=0;y<37;y++)for(int x=0;x<37;x++)if(qrm[y][x]&1)rect(27+x*5,13+y*5,5,5,0x000000);
 rect(0,210,W,30,0x1c1014);char b[48];if(n>1)sprintf(b,"scan %d van %d met je telefoon",qpage+1,n);else sprintf(b,"scan dit met je telefoon");TC(b,207,1,0xfff0dc);TC(n>1?"< > volgende   A vraag   B terug":"A nog een vraag   B terug",222,1,0xd6a24a);}
static void a_bank(float dt){qwob=fmaxf(0,qwob-dt);if(bmode==2){bqr();return;}bt_+=dt;bpt+=dt;wfout=fmaxf(0,wfout-dt);const Bq*Q=bqp();
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){int r=y%21;float v=2.4f+(r<2?-1.1f:r<4?.6f:0)+(ns(x*.03f+y/21*9,y*.35f)-.5f)*1.5f+2.2f*expf(-((x-44)*(x-44)*1.2f+(y-120)*(y-120))/3600.f);if(y>186)v=3.4f-(y-186)*.05f+(ns(x*.06f,y*.9f)-.5f);if(y==186)v=.4f;put(x,y,rp(BRK,7,v,x,y));}
 {char b[40];sprintf(b,"vraag %d van %d",bmany()+wcount()+(bph!=B_REACT),NBQ+NWQ);T(b,8,0,1,0xf6d080);const char*z=BCN[Q->c];T(z,W-30-tlen(z,1),0,1,0xd8b8a8);bicon(Q->c,W-14,9,.42f);}
 float sc=voxt<voxl?(sinf(ot*19)>-.2f):0;int bl=fmodf(ot,3.4f)<.13f,mo=Q->m[bsel],r=bph==B_REACT;sit=arm=0;sway=0;float up=0;
 if(bph==B_WRITE){arm=3;sway=1.2f*sinf(ot*6);bl=fmodf(ot,1.1f)<.7f;}else if(r){arm=mo==0||mo==4?1:mo==1?0:5;if(mo==0||mo==4)up=6*fabsf(sinf(bpt*7))*(bpt<1.4f);if(mo==1)sway=2;if(mo==2)bl=((int)(bpt*4)&1);}else{arm=bt_<1?0:bt_<4?5:0;sway=qwob>0?2:.7f*sinf(ot*1.3f);}
 for(int j=-4;j<=4;j++)for(int i=-26;i<=26;i++)if(i*i/676.f+j*j/16.f<1&&((i+j)&1))put(36+i,196+j,0x1a0c0c);
 glovia(0,0,-1,0,bl,0,sc);blit(36-72,64-(int)up,2,0,0,0);
 if(bph!=B_ASK){int bx=22,by=132-(int)up;if(bph==B_WRITE){rect(bx,by,30,22,0x7a2f3a);rect(bx+1,by+1,28,20,0xa8404c);rect(bx+12,by+7,7,7,0xf6d080);}
  if(r&&arm==1)for(int k=0;k<6;k++){float a=fmodf(bpt*.7f+k*.17f,1);if(bpt>k*.12f&&a<.9f)heart(12+hf(k,3)*46+4*sinf(a*7+k),84-a*30,k&1?0xf6d080:0xe86a86);}}
 arm=0;sway=0;float in=bph==B_ASK?0:cl(bpt/.3f,0,1);if(bph==B_ASK||in<1)bcards();if(in>0)bpaper(bph==B_REACT?1:in,r?99:bpt-.35f);
 if(r)qbubble(bq<NBQ?BR[brep][0]:HT[brep][0],bq<NBQ?BR[brep][1]:HT[brep][1],bpt*34,1);else qbubble(Q->q[0],Q->q[1],bt_*30,0);
 if(bph==B_ASK&&bq>=NBQ){const char*K_[6]={"A","letter","Y","wis","Start","klaar"};qkeys(K_,3);}else if(bph==B_ASK){const char*K_[8]={"A","kies","Start","typ","B","stop","X","mobiel"};qkeys(K_,3);}else{const char*K_[2]={"A",r?"volgende":"..."};qkeys(K_,1);}
 if(bph==B_WRITE){if(bpt>.7f+strlen(Q->a[bsel])/24.f){bph=B_REACT;bpt=0;if(bq>=NBQ){wsave(bq-NBQ);brep=64+(wrep=(wrep+1+h2(clockday+bq,strlen(wbuf))%5)%6);voxf(HCL(brep));answers++;return;}brep=mo*6+h2(nban*7+bq,DAY_NUM)%6;voxf(1100+brep);basked[bq>>5]|=1u<<(bq&31);if(nban<128)bans[nban++]=bq<<2|bsel;answers++;}}
 else if(r&&bpt>voxl+.7f&&(bpt>50||voxt>=voxl))bpick();}
EXP(qrtext) const char*qrtext(void){static char t[160];t[0]=0;if(app==6&&bmode==2&&qrpages())qrlink(qpage,t);return t;}
