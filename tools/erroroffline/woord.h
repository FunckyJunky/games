/* woord.h - questions on the sofa that he answers himself, with one word, on a small keyboard. She answers, writes it down, remembers it (leven.h, ME_WOORD) and it goes to the one journal
 * of all Glovias: on the FunKey by glovia.tsv, on the phone by answers_ (live.h). Voices: take w5 in assets/fixed.json, clips WV0+46 and up. Part of vraag2.h. */
#define NWQ 24
static const struct{u8 c,t;const char*q[2];}WQ[NWQ]={
 {5,0,{"Wat is je lievelingseten?",0}},
 {9,0,{"Welk dier zou jij zijn?",0}},
 {8,3,{"Vertel je dag eens","in \200\200n woord."}},
 {11,0,{"Wat is je lievelingskleur?",0}},
 {9,0,{"Welk woord vind jij mooi?",0}},
 {1,0,{"Wat mis je nu het meest?",0}},
 {10,0,{"Welk land wil je nog zien?",0}},
 {5,0,{"Wat drink je het liefst?",0}},
 {1,3,{"Welk geluid maakt jou rustig?",0}},
 {9,0,{"Welk fruit past bij jou?",0}},
 {2,1,{"Wat zit er in je tas?",0}},
 {7,0,{"Welk instrument wil je spelen?",0}},
 {6,0,{"Wat ruikt er lekker?",0}},
 {7,0,{"Hoe zou jij een boot noemen?",0}},
 {9,0,{"En hoe zou jij mijn kat noemen?",0}},
 {6,0,{"Welk seizoen hoort bij jou?",0}},
 {11,0,{"Waar word jij blij van?",0}},
 {10,3,{"Wat ga je morgen doen?",0}},
 {8,3,{"Wat was het beste","van vandaag?"}},
 {11,0,{"Welk woord zeg jij te vaak?",0}},
 {9,0,{"Wat neem je mee","naar een eiland?"}},
 {3,0,{"Welke taal klinkt het mooist?",0}},
 {1,1,{"Waar droomde je over?",0}},
 {3,0,{"Wat geef je Harmen cadeau?",0}}};
#define WLEN 14
static int wd_[NWQ];static char ww_[NWQ][WLEN+2]; /* the day he answered it last, and his word */
static int wnw[NWQ],nwnw=0; /* answered now, not written down on the card yet */
static char wbuf[WLEN+2];static int wkx=4,wky=1,wrep=0;static float wfout=0;
static const char*WK[3]={"qwertyuiop","asdfghjkl\200","zxcvbnm\201-'"};
static int wcount(void){int n=0;for(int i=0;i<NWQ;i++)n+=wd_[i]>0&&clockday-wd_[i]<60;return n;}
static int wpick(int want){int C[NWQ],n=0;for(int p=0;p<2&&!n;p++)for(int i=0;i<NWQ;i++){if(i==14)continue; /* the cat has her name: Clover */if(wd_[i]>0&&clockday-wd_[i]<60&&clockday>=wd_[i])continue;if(!p&&WQ[i].t&&WQ[i].t!=want)continue;C[n++]=i;}return n?C[h2(clockday*31+(int)nowm+(int)(ot*5),n)%n]:-1;}
static void wsave(int i){wd_[i]=clockday;snprintf(ww_[i],sizeof ww_[i],"%s",wbuf);me_add(ME_WOORD,i,0,wbuf);if(nwnw<NWQ)wnw[nwnw++]=i;}
/* 1 = ready */
static int wkey(int k,int lr,int ud){int n=strlen(wbuf);if(lr){if(wky<3)wkx=(wkx+lr+10)%10;else wkx=wkx<5?7:2;play(S_BLIP);}if(ud){wky=(wky+ud+4)%4;play(S_BLIP);}
 int klaar_=k==K_S||(k==K_A&&wky==3&&wkx>=5),wis=k==K_Y||(k==K_A&&wky==3&&wkx<5);if(wis){if(n)wbuf[n-1]=0;play(S_BACK);return 0;}
 if(klaar_){if(n)return 1;wfout=.4f;play(S_BACK);return 0;}if(k==K_A){if(n<WLEN){wbuf[n]=WK[wky][wkx];wbuf[n+1]=0;play(S_BLIP);}else{wfout=.4f;play(S_BACK);}}return 0;}
static void wkeys(int x0,int y0,float in){int sh=wfout>0?(int)(3*sinf(wfout*50)):0;y0+=(int)((1-in)*(1-in)*150);rect(x0,y0,160,108,0x2a1814);for(int y=1;y<107;y++)for(int x=1;x<159;x++)put(x0+x,y0+y,rp(SEP,12,9.4f+(ns(x*.05f,y*.05f)-.5f)*1.1f,x,y));
 rect(x0+6+sh,y0+6,148,20,0xfffaf0);rect(x0+6+sh,y0+25,148,1,0xb08a60);T(wbuf,x0+12+sh,y0+5,1,0x2f3a66);if((int)(ot*2.5f)&1)rect(x0+13+sh+tlen(wbuf,1),y0+9,1,14,0xc8505a);{char b[8];sprintf(b,"%d",WLEN-(int)strlen(wbuf));if(strlen(wbuf)>9)T(b,x0+150-tlen(b,1)+sh,y0+5,1,0xb8a090);}
 for(int r=0;r<3;r++)for(int i=0;i<10;i++){int on=r==wky&&i==wkx,X=x0+5+i*15,Y=y0+30+r*19-(on?1:0);rect(X,Y+1,14,17,0x8a6a58);rect(X,Y,14,16,on?0xe08a96:0xf0dcc0);rect(X,Y,14,1,on?0xffc8d0:0xfff6e4);char c[2]={WK[r][i],0};T(c,X+7-tlen(c,1)/2,Y-3,1,on?0xffffff:0x4a2a30);}
 for(int e=0;e<2;e++){int on=wky==3&&(wkx>=5)==e,X=x0+5+e*75,Y=y0+87-(on?1:0);rect(X,Y+1,74,17,0x8a6a58);rect(X,Y,74,16,on?0xe08a96:e?0xd6a24a:0xd8c0a8);rect(X,Y,74,1,0xfff6e4);const char*z=e?"klaar":"wis";T(z,X+37-tlen(z,1)/2,Y-3,1,on?0xffffff:0x4a2a30);}}
