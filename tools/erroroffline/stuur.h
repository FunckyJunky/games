/* stuur.h - Opties > Beta: the sound link (toon.h). His wish of 28 December 2026: everything that goes home with error.sync can also go as sound, to the listening page error.blue/glovia, and a
 * developer page where all of it can be set. main.c makes the text and sings; here are the pages. bt: tempo, height, loudness, what, how often; btd: the last day that surely arrived. */
static int bt[5]={1,1,8,0,0},btd=0;static const int BT_N[5]={3,3,11,3,3};
static int tonvraag=0,tontest=0,tonstop=0; /* asked of main.c: 1 = everything, 2 = a small test */
static struct{int on,i,n,r,len,fout;float t,een;}tst_; /* what main.c says back */
static float stut=0,stgoed=0;
static void stuur_open(int test){mopen(M_STUUR);tontest=test;tonvraag=test?2:1;memset(&tst_,0,sizeof tst_);stut=stgoed=0;}
static void stuur_weg(void){tonstop=1;mpg=M_BETA;msel=mback[M_BETA];mt_=0;}
static void stuur_key(int k){if(k==K_A&&!stgoed){stgoed=.01f;tonstop=1;if(!tontest)btd=clockday;play(S_WIN);return;}if(k==K_B||k==K_M||k==K_A){stuur_weg();play(S_BACK);}}
static void beta_key(int d,int a){if(msel==0||msel==6){if(a){stuur_open(msel==6);play(S_OPEN);}return;}int i=msel-1;if(i==2){slider(&bt[2],a?0:d);return;}bt[i]=(bt[i]+(a?1:d)+BT_N[i])%BT_N[i];play(S_BLIP);}
static void beta_teken(void){static const char*R_[7]={"Stuur naar je telefoon","Tempo","Toonhoogte","Volume","Wat","Herhalen","Test: een kort stukje"},*V_[5][3]={{"zeker","gewoon","snel"},{"laag","midden","hoog"},{0,0,0},{"nieuw","vandaag","alles"},{"tot je stopt","een keer","drie keer"}};
 static const char*D_[7]={"alles wat Glovia bewaart, als geluid","zeker is langzaam, voor een galmende kamer","lukt het niet? probeer een andere","hoe hard de FunKey zingt","nieuw = vanaf de laatste die gelukt is","telkens opnieuw, tot je telefoon alles heeft","om te proberen, er gaat niets mee"};
 for(int i=0;i<7;i++){char b[8];const char*v=0;if(i==3){sprintf(b,"%d",bt[2]);v=b;}else if(i>0&&i<6)v=V_[i-1][bt[i-1]];mrowd(i,38+i*19,14,212,R_[i],v,i==0||i==6);}
 int n=tlen(D_[msel],1);if(n<214)TC(D_[msel],184,1,0xb89a88);else wrap_(D_[msel],18,175,206,16,0xb89a88,0,2,1);}
static void stuur_teken(float dt){stut+=dt;if(stgoed>0)stgoed+=dt;for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,y>190?0x140d10:rp(BRK,7,1.2f+2.6f*expf(-((x-52)*(x-52)+(y-96)*(y-96))/3200.f)+((y%19)==0?-1:0)+(ns(x*.05f,y*.4f)-.5f)*.7f,x,y));
 int zing=tst_.on&&!stgoed;for(int j=-4;j<=4;j++)for(int i=-24;i<=24;i++)if(i*i/576.f+j*j/16.f<1&&((i+j)&1))put(52+i,170+j,0x1a1018);sit=arm=0;ncap=0;sway=zing?1.4f*sinf(ot*5):.4f*sinf(ot*1.4f);if(stgoed>0)arm=1;glovia(0,0,-1,stgoed>0,fmodf(ot,3.7f)<.13f,0,zing&&sinf(ot*17)>-.3f);sway=0;blit(52-72,172-132,2,0,0,0);
 if(zing)for(int k=0;k<5;k++){float u=fmodf(ot*.55f+k*.2f,1);int x=78+u*34+5*sinf(u*9+k),y=92-u*66;u32 c=k&1?0xf6d080:0xe08a96;rect(x-2,y-1,5,3,c);rect(x-1,y-2,3,5,c);rect(x+2,y-8,1,8,c);if(k%3)rect(x+2,y-8,4,2,c);}
 T(tontest?"Test":"Naar je telefoon",120,10,1,0xf6d080);
 if(stgoed>0){wrap_(tontest?"Mooi, het werkt!":"Fijn! Nu weet ik het overal.",120,38,112,18,0xfff0dc,0,4,0);}
 else if(tst_.fout){wrap_("Dit lukt nu niet. Probeer het zo nog eens.",120,38,112,18,0xfff0dc,0,4,0);}
 else{int y=wrap_("Leg ons naast je telefoon. Open",120,34,112,17,0xfff0dc,0,3,0);y=34+y*17;T("error.blue/glovia",120,y,1,0x9fd4e8);wrap_("en tik op Luister.",120,y+17,112,17,0xfff0dc,0,2,0);
  int n=tst_.n;if(n>0){int c=n<=14?14:n<=40?20:n<=90?30:52,w=104/c;if(w<2)w=2;for(int i=0;i<n&&i/c<9;i++){int x=120+i%c*w,yy=112+i/c*(w<5?5:w+1);u32 q=i<tst_.i||tst_.r>0?0x6fae6a:0x4a2c3c;if(i==tst_.i&&zing)q=((int)(ot*6)&1)?0xfff0dc:0xf6d080;rect(x,yy,w-1,w<5?4:w,q);}
   char b[40];int s=(int)(tst_.een-tst_.t+.9f);if(s<0)s=0;if(tst_.r>0)sprintf(b,"rondje %d",tst_.r+1);else if(s<100)sprintf(b,"nog %d seconden",s);else sprintf(b,"nog %d minuten",(s+30)/60);if(!tst_.on&&!tonvraag)sprintf(b,"klaar");T(b,172-tlen(b,1)/2,164,1,0xb89a88);}}
 rect(0,190,W,1,0x4a2a1c);if(stgoed>0){TC("A verder",206,1,0xf6d080);}else{TC("Zegt je telefoon dat alles er is?",194,1,0xfff0dc);TC("A gelukt   B stop",214,1,0xf6d080);}}
static int stuur_read(const char*l){int o[6];if(strncmp(l,"bt ",3))return 0;if(sscanf(l,"bt %d %d %d %d %d %d",o,o+1,o+2,o+3,o+4,o+5)==6){for(int i=0;i<5;i++)if(o[i]>=0&&o[i]<BT_N[i])bt[i]=o[i];btd=o[5]>0?o[5]:0;}return 1;}
static void stuur_write(FILE*f){fprintf(f,"bt %d %d %d %d %d %d\n",bt[0],bt[1],bt[2],bt[3],bt[4],btd);}
