/* brief.h - he types something for Glovia, as long as a sentence or two, and she keeps it for later: from the options ("Typ iets voor later") and on the sofa (Start: his own answer to her question).
 * It goes to the one journal (glovia.tsv; answers_ on the phone), stays here (lines nt: day, said, words) and one day later or more she comes back to it when he comes in (leven.h, aankomst). It is a page of
 * the menu, so everything waits meanwhile. The answers of Glovia to what came home (src/glo_reply.js) travel back as lines "wr number words"; ra = the last one she gave. */
#define NTL 116
static struct{int d,s;char t[NTL+8];}nt_[8];static int nnt=0;static struct{int q;char t[NTL+8];}ntq[4];static int nntq=0; /* kept; still to go to her journal: q = the question it answers, or -1 */
static struct{int n;char t[96];}wr_[4];static int nwr=0,wrz=0;
static char nbuf[NTL+8];static int nkx=4,nky=1,npag=0,nctx=-1,nzeg=79;static float nkl=0,nrep=0,nfout=0,nin=0;static int nrk=-1;
static const char*NK_[2][3]={{"qwertyuiop","asdfghjkl\200","zxcvbnm,.?"},{"1234567890","-'!:;()+=/","\201\202\203\204\205\206\207\210\211\212"}};
static void brief_open(int ctx){menu=1;mpg=M_TYP;mkort=1;msel=0;nctx=ctx;nkl=0;nin=0;npag=0;nkx=4;nky=1;nrk=-1;nfout=0;if(ctx>=0)nbuf[0]=0;for(int i=0;i<13;i++)held[i]=0;play(S_OPEN);if(!ONL_)voxf(HCL(78));}
static void brief_dicht(void){menu=0;mkort=0;mpg=M_MAIN;nkl=0;if(nctx>=0&&app==6&&bmode==1)bpick();nctx=-1;}
static void brief_klaar(void){int n=strlen(nbuf);while(n&&nbuf[n-1]==' ')nbuf[--n]=0;if(n<2){nfout=.4f;play(S_BACK);return;}int g=1;for(char*p=nbuf;*p;p++){if(g&&*p>='a'&&*p<='z'){*p-=32;g=0;}else if(*p!=' ')g=0;if(strchr(".?!",*p))g=1;}
 if(nnt==8){int w=0;for(int i=0;i<8;i++)if(nt_[i].s){w=i;break;}memmove(nt_+w,nt_+w+1,(7-w)*sizeof*nt_);nnt=7;}nt_[nnt].d=clockday;nt_[nnt].s=0;strcpy(nt_[nnt++].t,nbuf);if(nntq<4){ntq[nntq].q=nctx;strcpy(ntq[nntq++].t,nbuf);}answers++;
 if(nctx>=0&&nctx<NBQ)basked[nctx>>5]|=1u<<(nctx&31);nzeg=79+h2(clockday*7+(int)nowm,nnt)%5;nkl=.001f;play(S_PEN);if(!ONL_)voxf(HCL(nzeg));}
static void brief_key(int k){if(nkl>0){if(nkl>.5f&&(k==K_A||k==K_B)){nbuf[0]=0;brief_dicht();}return;}if(k==K_M||k==K_B){voxl=0;brief_dicht();play(S_BACK);return;}int n=strlen(nbuf);
 if(k==K_L||k==K_R){int d=k==K_R?1:-1;if(nky<3)nkx=(nkx+d+10)%10;else{static const int S_[4]={0,3,6,8};int g=nkx<2?0:nkx<6?1:nkx<8?2:3;nkx=S_[(g+d+4)%4];}play(S_BLIP);return;}if(k==K_U||k==K_D){nky=(nky+(k==K_D?1:3))%4;play(S_BLIP);return;}
 if(k==K_LB||k==K_RB){npag^=1;play(S_PAGE);return;}int spatie=k==K_X,wis=k==K_Y;if(k==K_S){brief_klaar();return;}
 if(k==K_A&&nky==3){if(nkx<2){npag^=1;play(S_PAGE);return;}if(nkx<6)spatie=1;else if(nkx<8)wis=1;else{brief_klaar();return;}}
 if(wis){if(n)nbuf[n-1]=0;play(S_BACK);return;}int c=spatie?' ':k==K_A?(u8)NK_[npag][nky][nkx]:0;if(!c)return;if(c==' '&&(!n||nbuf[n-1]==' '))return;if(n>=NTL){nfout=.4f;play(S_BACK);return;}nbuf[n]=c;nbuf[n+1]=0;play(S_BLIP);}
/* the words on the paper; gives where the pen is */
static void nregels(const char*s,int x,int y,int w,int max,u32 c,int*px,int*py){char L_[8][128];int n=0;const char*p=s;while(*p||!n){int e=0,i=0;char b[128];for(;;i++){if(!p[i]||p[i]==' '){memcpy(b,p,i);b[i]=0;if(tlen(b,1)<=w)e=i;else{if(!e){while(i>1&&tlen(b,1)>w)b[--i]=0;e=i;}break;}}if(!p[i])break;if(i>120)break;}
   if(n==8)break;int k=e;if(p[k]==' '&&!p[k+1])k++;memcpy(L_[n],p,k);L_[n][k]=0;n++;p+=k;while(*p==' ')p++;if(!*p)break;}
 int f=n>max?n-max:0;for(int i=f;i<n;i++)T(L_[i],x,y+(i-f)*17,1,c);*px=x+tlen(L_[n-1],1);*py=y+(n-1-f)*17;}
static void brief_teken(float dt){nin+=dt;nfout=fmaxf(0,nfout-dt);if(app<0)voxt+=dt;
 if(nkl<=0){int h=-1;static const int H_[5]={K_L,K_R,K_U,K_D,K_Y};for(int i=0;i<5;i++)if(held[H_[i]])h=H_[i];if(h!=nrk){nrk=h;nrep=.38f;}else if(h>=0){nrep-=dt;if(nrep<=0){nrep=.09f;brief_key(h);}}}
 int y1=118;for(int y=0;y<y1;y++)for(int x=0;x<W;x++){float v=9.8f+(fbm(x*.04f,y*.04f)-.5f)*1.4f-(y>y1-3?2:0);u32 c=rp(SEP,12,v,x,y);if(y>22&&(y-22)%17==16)c=mix(c,0x7f94b8,.5f);if(x==14)c=mix(c,0xc8505a,.6f);put(x,y,c);}
 int px,py,y=22;if(nctx>=0){char q[120];const Bq*Q=BQ+nctx;snprintf(q,sizeof q,"%s%s%s",Q->q[0],Q->q[1]?" ":"",Q->q[1]?Q->q[1]:"");int a,b;nregels(q,20,4,212,2,0x9a3a4c,&a,&b);y=b>4?39:22;}else T("Voor later",20,3,1,0x9a3a4c);
 if(nkl<=0){char b[8];snprintf(b,sizeof b,"%d",NTL-(int)strlen(nbuf));if(strlen(nbuf)>70)T(b,232-tlen(b,1),3,1,0xb8a090);}
 int sh=nfout>0?(int)(3*sinf(nfout*50)):0;nregels(nbuf,20+sh,y,212,y>22?4:5,0x2f3a66,&px,&py);
 if(!nbuf[0]&&nkl<=0){if(nctx<0&&nnt){T("eerder schreef je:",20,y+17,1,0xb8a488);for(int i=0;i<3&&i<nnt;i++){char b[64];rfit(b,sizeof b,nt_[nnt-1-i].t,206);T(b,20,y+34+i*17,1,0xb0a0a0);}}else T("Typ hier wat je wilt.",20,y+17,1,0xb8a488);}
 if(nkl<=0){if((int)(ot*2.5f)&1)rect(px+1,py+3,1,14,0xc8505a);}else{int w=(int)(ot*14)&1;for(int k=0;k<15;k++)rect(px+4+k*.6f,py+12-k-w*2,3,1,k<3?0x2a2028:k<12?0xf0b030:0xe08a96);}
 for(int j=y1;j<H;j++)for(int x=0;x<W;x++)put(x,j,rp(BRK,7,1.8f+(ns(x*.03f+j/21*9,j*.35f)-.5f)*1.5f-(j==y1),x,j));
 if(nkl>0){nkl+=dt;sit=0;arm=nkl<1.2f?3:1;sway=1.2f*sinf(ot*6);ncap=0;int pr=voxt<voxl;glovia(0,0,-1,0,fmodf(ot,1.3f)<.4f&&nkl<1.2f,0,pr?sinf(ot*19)>-.2f:0);blit(62-72,240-132+6,2,0,0,0);arm=0;sway=0;if(nkl<1.2f){rect(48,190,30,22,0x7a2f3a);rect(49,191,28,20,0xa8404c);rect(60,197,7,7,0xf6d080);}
  const char*a=hw(nzeg,0),*b=hw(nzeg,1);if(nkl>.25f){T(a,232-tlen(a,1)<104?104:112,b?158:167,1,0xfff0dc);if(b)T(b,112,176,1,0xfff0dc);}if(nkl>fmaxf(2.2f,VOL_[HCL(nzeg)]+.7f)){nbuf[0]=0;brief_dicht();}return;}
 int in=(int)((1-cl(nin/.22f,0,1))*90);for(int r=0;r<3;r++)for(int i=0;i<10;i++){int on=r==nky&&i==nkx,X=6+i*23,Y=y1+6+r*22-(on?1:0)+in;rect(X,Y+1,21,20,0x241418);rect(X,Y,21,19,on?0xe08a96:0xf0dcc0);rect(X,Y,21,1,on?0xffc8d0:0xfff6e4);char c[2]={NK_[npag][r][i],0};T(c,X+11-tlen(c,1)/2,Y-1,1,on?0xffffff:0x4a2a30);}
 static const int X_[5]={0,2,6,8,10};static const u32 C_[4]={0xc8b8d8,0xf0dcc0,0xd8c0a8,0xd6a24a};for(int g=0;g<4;g++){int on=nky==3&&nkx>=X_[g]&&nkx<X_[g+1],X=6+X_[g]*23,w=(X_[g+1]-X_[g])*23-2,Y=y1+72-(on?1:0)+in;rect(X,Y+1,w,20,0x241418);rect(X,Y,w,19,on?0xe08a96:C_[g]);rect(X,Y,w,1,0xfff6e4);const char*z=g==0?npag?"abc":"123":g==1?"spatie":g==2?"wis":"klaar";T(z,X+w/2-tlen(z,1)/2,Y-1,1,on?0xffffff:0x4a2a30);}
 rect(0,214,W,26,0x140d10);TC("X spatie  Y wis  Start klaar  B weg",217,1,0xd6a24a);}
/* ---- later */
static int brief_later(void){if(ONL_)return -1;for(int i=0;i<nwr;i++)if(wr_[i].n>wrz)return 100+i;if(mdag==clockday)return -1;for(int i=0;i<nnt;i++)if(!nt_[i].s&&nt_[i].d<clockday)return i;return -1;}
static void silt2(const char*s){int e=0,i=0;char b[128];for(;;i++){if(!s[i]||s[i]==' '){memcpy(b,s,i<120?i:120);b[i<120?i:120]=0;if(tlen(b,1)<=228&&i<62)e=i;else break;}if(!s[i])break;}if(!e)e=20;snprintf(silt[0],64,"%.*s",e,s);while(s[e]==' ')e++;silt[1][0]=0;if(s[e])past_(silt[1],s+e);}
static int brief_zeg(int i){if(i>=100){wrz=wr_[i-100].n;silt2(wr_[i-100].t);return 86+wrz%3;}nt_[i].s=1;mdag=clockday;char b[NTL+12];snprintf(b,sizeof b,"Jij schreef: %s",nt_[i].t);silt2(b);return 84+(nt_[i].d&1);}
static void brief_write(FILE*f){if(wrz)fprintf(f,"ra %d\n",wrz);for(int i=0;i<nnt;i++)fprintf(f,"nt %d %d %s\n",nt_[i].d,nt_[i].s,nt_[i].t);
#ifndef ONLINE
 for(int i=0;i<nwr;i++)if(wr_[i].n>wrz)fprintf(f,"wr %d %s\n",wr_[i].n,wr_[i].t);
#endif
}
static int brief_read(const char*l){int a,b,n=0;if(!strncmp(l,"ra ",3)){a=atoi(l+3);if(a>wrz)wrz=a;return 1;}
 if(!strncmp(l,"nt ",3)){if(sscanf(l,"nt %d %d %n",&a,&b,&n)==2&&n&&a>0&&a<=clockday+1){char t[NTL+8];fcopy(t,NTL+1,l+n);if(!t[0])return 1;for(int i=0;i<nnt;i++)if(nt_[i].d==a&&!strcmp(nt_[i].t,t)){nt_[i].s|=b&1;return 1;}if(nnt==8){memmove(nt_,nt_+1,7*sizeof*nt_);nnt=7;}nt_[nnt].d=a;nt_[nnt].s=b&1;strcpy(nt_[nnt++].t,t);}return 1;}
 if(!strncmp(l,"wr ",3)){if(sscanf(l,"wr %d %n",&a,&n)==1&&n&&a>0&&nwr<4){fcopy(wr_[nwr].t,sizeof wr_[0].t,l+n);wr_[nwr].n=a;if(wr_[nwr].t[0])nwr++;}return 1;}return 0;}
/* ---- the lid falls: in the second that is left she calls something, fast (main.c, quit_for_lid) */
#define NLID 14
static const char*LID_[NLID]={"Hou van je!","Ga je missen!","Tot straks!","Kom gauw terug!","Doei doei!","Oei, donker!","Au! Mijn neus!","Zwaai zwaai!","Ik pas op Clover!","Pas goed op jezelf!","Wacht, ik...","Welterusten!","Slaap zacht!","Tot morgen!"};
#define LIDC(i) (WV0+85+(i))
static int lidk(int zaad){int s=tslot(),laat=s==4||nowm>1290||nowm<240;if(laat)return h2(zaad,5)%3?11+h2(zaad,3)%3:h2(zaad,9)%3;return h2(zaad,3)%11;}
