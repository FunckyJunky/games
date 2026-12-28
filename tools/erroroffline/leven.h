/* leven.h - the hut that lives along with him: feasts and seasons, his rhythm, days that he stayed away, his taste in songs, what they did together, and a hut that slowly fills up.
 * Nothing here needs the internet. She learns from what the buttons do; what she learnt is kept by state.h and put together with the phone by public/error.online/stand.js.
 * This file decides; leven2.h draws. Her sentences are clips WV0 and up (assets/fixed.json, takes w1 and w2, pipe/vo_add.py). */
/* ---- the date */
static int dn_(int y,int m,int d){y-=m<=2;int e=y/400,yo=y-e*400,doy=(153*(m+(m>2?-3:9))+2)/5+d-1,doe=yo*365+yo/4-yo/100+doy;return e*146097+doe-730425;}
static void ymd(int n,int*y,int*m,int*d){int z=n+730425,e=z/146097,o=z-e*146097,yo=(o-o/1460+o/36524-o/146096)/365,q=o-(365*yo+yo/4-yo/100),p=(5*q+2)/153;*d=q-(153*p+2)/5+1;*m=p<10?p+3:p-9;*y=yo+e*400+(*m<=2);}
#define NG_ 10 /* as many opening gags as NG in montage.h */
enum{F_GEEN,F_SLINGER,F_OUD,F_NIEUW,F_KERST,F_VAL,F_PASEN,F_KONING,F_HALLO,F_MAARTEN,F_SINT,F_PAK};
static int fst=0,boom=0,szn=0,jaar_=0,fstd=-1; /* the feast of today, is the tree there, season 0 winter 1 spring 2 summer 3 autumn */
static int pasen(int y){int a=y%19,b=y/100,c=y%100,d=b/4,e=b%4,f=(b+8)/25,g=(b-f+1)/3,h=(19*a+b-d-g+15)%30,i=c/4,k=c%4,l=(32+2*e+2*i-h-k)%7,m=(a+11*h+22*l)/451,p=h+l-7*m+114;return dn_(y,p/31,p%31+1);}
static void datum(void){if(fstd==clockday)return;fstd=clockday;int y,m,d;ymd(clockday,&y,&m,&d);jaar_=y;szn=m==12||m<3?0:m<6?1:m<9?2:3;boom=(m==12&&d>=7)||(m==1&&d<=6);int p=clockday-pasen(y),k=dn_(y,4,27);if(k%7==1)k--;
 fst=m==12&&d==31?F_OUD:m==12&&d>=29?F_SLINGER:m==1&&d==1?F_NIEUW:m==12&&d>=24&&d<=26?F_KERST:m==2&&d==14?F_VAL:p>=-2&&p<=1?F_PASEN:clockday==k?F_KONING:m==10&&d>=29?F_HALLO:m==11&&d==11?F_MAARTEN:m==12&&d==5?F_PAK:(m==11&&d>=15)||(m==12&&d<5)?F_SINT:F_GEEN;}
/* fireworks over Den Helder, 0..1 */
static float vuur_(void){datum();if(fst==F_OUD)return nowm>=1430?.45f:nowm>=1080?.12f:0;if(fst==F_NIEUW)return nowm<45?1:nowm<120?.35f:0;return 0;}
/* ---- what she keeps */
static u8 rit[24],eer[5][N],gr[16];static int keer[N],kd[N],leerd=0,grd=0,mdag=0,zeif=0,zeis=-1;static unsigned mzf=0;
/* rit: visits by the hour; eer: what he opened first, by the part of the day; keer, kd: on how many days he used a thing, and the last one; gr: how far each corner has grown (15: little lights 1, flowers 2) */
typedef struct{unsigned h;int s,d,n;}Muz;static Muz mzk[24];static int nmz=0; /* a song by its name, how much he likes it -9..9, the day and how often it counted that day */
typedef struct{int d,k,z,a,b;char t[40];}Mem;static Mem me_[16];static int nme=0;enum{ME_KAST,ME_VRAAG,ME_RAADSEL,ME_VONDST,ME_WOORD,ME_KLETS};static const char*wvraag(int i);
/* of this visit */
static int eerst=0,klaar=-1,nieuw=-1,wegd=0,verw=0,spec=-1,lokt=0,lvi=0,ooit=0,mzei=0,mnee=0,schoon=0;static char silt[2][64];static float stv[56],nwt=0;static int nwz=0;
/* ---- songs */
static unsigned mhash(const char*s){unsigned h=2166136261u;for(;*s;s++)h=(h^(u8)*s)*16777619u;return h?h:1;}
static const char*mname(int i){return i?LIBR[i-1].n:DAY_SONG;}
static Muz*mfind(unsigned h){for(int i=0;i<nmz;i++)if(mzk[i].h==h)return mzk+i;return 0;}
static int mscore(int i){Muz*m=mfind(mhash(mname(i)));return m?m->s:0;}
static void mzadd(int i,int d){unsigned h=mhash(mname(i));Muz*m=mfind(h);if(!m){if(nmz==24){int w=0;for(int k=1;k<24;k++)if(mzk[k].d<mzk[w].d)w=k;mzk[w]=mzk[--nmz];}m=mzk+nmz++;*m=(Muz){h,0,0,0};}
 if(m->d!=clockday){m->d=clockday;m->n=0;}if(m->n>=3)return;m->n++;m->s+=d;if(m->s>9)m->s=9;if(m->s<-9)m->s=-9;}
/* what he left at home or threw away on error.blue/glovia, Media: by the hash of its name, "#13" for the thing with that number. nie: not on the FunKey, wis: nowhere */
static unsigned nie_[40],wis_[40];static int nnie=0,nwis=0;
static int wegh(unsigned h){for(int i=0;i<nwis;i++)if(wis_[i]==h)return 1;
#ifndef ONLINE
 for(int i=0;i<nnie;i++)if(nie_[i]==h)return 1;
#endif
 return 0;}
static int weg(int p){return (nnie||nwis)&&wegh(mhash(!p?DAY_SONG:p<=nclip?clips[p-1].h.title:LIBR[p-nclip-1].n));}
static int wegd_(int n){char b[8];snprintf(b,sizeof b,"#%d",n);return (nnie||nwis)&&wegh(mhash(b));}
/* may this record be next? what he likes comes round more often, what he skips hardly ever */
static int smaak(int i){int s=mscore(i);return s<=-2?rrnd(9)==0:s<0?rrnd(3)==0:s>=3?1:s>0?rrnd(4)>0:rrnd(5)>2;}
static void muzstap(float dt){static int c=-1;static float t=0;int n=bgp||app==13&&iv>=0?-1:bgs==P_SONG&&!lsong&&vmus()>0?0:bgs==P_RAD&&rk==R_REC&&vpg()>0?ri:-1;if(quit>0||mon){c=-1;t=0;return;}
 if(n<0&&!bgp&&bgs&&c>=0)return; /* only drowned out for a moment */
 if(n!=c){int o=c;if(o>=0&&t>2&&t<25&&(bgp||!bgs||n>=0)){mzadd(o,-1);mnee=1;}c=n;t=0;if(n>=0&&mscore(n)>=3)mzei|=1;}
 if(c>=0){float q=t;t+=dt;if((int)(q/50)!=(int)(t/50))mzadd(c,1);}}
/* ---- his rhythm */
static int uur_(void){return (int)(nowm/60)%24;}
static void leer_zaai(void){if(leerd)return;leerd=1;long e=-9999;int f=0; /* the first time: from the list of what he did when, that was kept already */
 for(int i=0;i<nuse;i++){long t=use_[i].d*1440L+use_[i].m;int a=use_[i].a;if(t-e>60){rit[use_[i].m/60]++;f=1;}if(t+use_[i].s/60>e)e=t+use_[i].s/60;if(a<N){if(f){int h=use_[i].m/60;eer[h>=5&&h<8?0:h>=8&&h<12?1:h>=12&&h<18?2:h>=18&&h<23?3:4][a]++;f=0;}if(kd[a]!=use_[i].d){kd[a]=use_[i].d;keer[a]++;}}}}
/* 1 she expects him at this hour, -1 he never comes now, 0 she does not know */
static int verwacht(void){int s=0,h=uur_();for(int i=0;i<24;i++)s+=rit[i];int r=rit[h]+rit[(h+1)%24]+rit[(h+23)%24];return s<4?0:r>=3&&r*4>=s?1:r==0&&s>=10?-1:0;}
static int lievst(void){int s=0,b=0;const u8*e=eer[tslot()];for(int i=0;i<N;i++){s+=e[i];if(e[i]>e[b])b=i;}return e[b]>=3&&e[b]*5>=s*2?b:-1;}
static void leer_ding(int a){if(a<0||a>=N)return;if(eerst){eerst=0;u8*e=eer[tslot()];if(++e[a]>40)for(int i=0;i<N;i++)e[i]/=2;}if(kd[a]!=clockday){kd[a]=clockday;if(keer[a]<99)keer[a]++;}if(a==klaar)klaar=-1;}
/* ---- the hut fills up: one new thing a day at most, there where he comes most */
static const char*GN_[17][2]={{"een stapel oude kranten","mijn mok, bij de kranten"},{"sterren aan een draadje","een maan van papier"},{"een doos voor je brieven","twee kaartjes aan de muur"},{"mijn cassettes","een tweede speaker"},{"een stoel bij de radio","een krat vol platen"},{"een kussen bij het vuur","een lantaarn"},{"nog een kussen op de bank","een poef voor je voeten"},{"alle volle dagboeken","een pot met potloden"},{"een zakhorloge","een foto van vroeger"},{"nog meer boeken","een bootje op de kast"},{"een draaikubus","een beker, gewonnen!"},{"drie oude sleutels","een draakje dat waakt"},{"een emmer met schelpen","een slinger van schelpen"},{"een kruk bij de microfoon","iets tegen de galm"},{"een rood draadje","een lijn met foto's"},{"meer lampjes",0},{"bloemen bij het raam",0}};
static const char*GW_[N]={"bij de krant","bij de sterren","bij de brief","bij de podcasts","bij het lied","bij het hoorspel","bij de vragen","bij het dagboek","bij de klok","bij de boeken","bij de puzzels","bij het kastje","bij de schelp","bij de radioshow","bij het prikbord"};
static int groei_kies(void){if(grd==clockday)return -1;int b=-1,av=0,oc=0;for(int i=0;i<24;i++){if(i>=18)av+=rit[i];if(i>=5&&i<12)oc+=rit[i];}
 for(int i=0;i<N;i++){int w=keer[i]>=8?2:keer[i]>=3?1:0;if(w>gr[i]&&(b<0||keer[i]>keer[b]))b=i;}
 if(b>=0)gr[b]++;else if(av>=6&&!(gr[15]&1)){gr[15]|=1;b=15;}else if(oc>=6&&!(gr[15]&2)){gr[15]|=2;b=16;}if(b>=0)grd=clockday;return b;}
/* ---- what they did together, to come back to later */
static void me_add(int k,int a,int b,const char*t){int n=0;for(int i=0;i<nme;i++)if(me_[i].d==clockday&&me_[i].k==k)n++;if(n>=(k==ME_VRAAG||k==ME_WOORD?2:1))return;if(nme==16){memmove(me_,me_+1,15*sizeof(Mem));nme--;}Mem*m=me_+nme++;*m=(Mem){clockday,k,0,a,b,""};
 int j=0;if(t)for(;*t&&j<39;t++){u8 c=*t;if(c>=128&&c<144)c="eeiouaeaoceaE?iun"[c-128+(c>131)];m->t[j++]=c<32||c>126?' ':c;}m->t[j]=0;}
static int me_kies(void){if(mdag==clockday)return -1;for(int i=0;i<nme;i++){int g=clockday-me_[i].d;if(!me_[i].z&&g>=4&&g<=60)return i;}return -1;}
static void past_(char*o,const char*s){snprintf(o,64,"%s",s);int n=strlen(o);if(tlen(o,1)<=232)return;while(n>3&&tlen(o,1)>220)o[--n]=0;snprintf(o+n,64-n,"...");}
static int me_zeg(int i){Mem*m=me_+i;m->z=1;mdag=clockday;int g=clockday-m->d;char s[160];if(g<14)snprintf(s,sizeof s,"%d dagen terug",g);else snprintf(s,sizeof s,"%d weken terug",g/7);
 if(m->k==ME_VRAAG&&m->a>=0&&m->a<NBQ){const Bq*q=BQ+m->a;snprintf(s,sizeof s,"%s%s%s",q->q[0],q->q[1]?" ":"",q->q[1]?q->q[1]:"");past_(silt[0],s);snprintf(s,sizeof s,"Jij zei: %s",q->a[m->b&3]);past_(silt[1],s);return 51;}
 if(m->k==ME_KLETS&&m->a>=0&&m->a<NKL){const Kl*K=KLQ+m->a;snprintf(s,sizeof s,"%s%s%s",K->t[0][0],K->t[0][1]?" ":"",K->t[0][1]?K->t[0][1]:"");past_(silt[0],s);snprintf(silt[1],64,"Jij zei: %s",m->b?"ja":"nee");return 51;}
 if(m->k==ME_WOORD){past_(silt[0],wvraag(m->a));snprintf(s,sizeof s,"Jij koos: %s",m->t);past_(silt[1],s);return 70;}
 past_(silt[0],s);if(m->k==ME_VONDST){snprintf(s,sizeof s,"%s",m->t);past_(silt[1],s);return 53;}snprintf(silt[1],64,"%s",m->k==ME_KAST?"ging het kastje open":"wist jij het antwoord");return m->k==ME_KAST?50:52;}
static int brief_later(void),brief_zeg(int i);static void tooi(void);static void licht_kom(void);static void klets_kom(void);static void kat_kom(void);static int donker(void);
/* ---- he comes in: decide what is different this time. Before the camera is inside */
static int aankomst(void){datum();int ver=gapm<0||gapm>=240;leer_zaai();spec=nieuw=klaar=-1;silt[0][0]=0;verw=0;schoon=0;int g=-1;
 if(gapm<0||gapm>=60){verw=verwacht();eerst=1;if(++rit[uur_()]>60)for(int i=0;i<24;i++)rit[i]/=2;}
 if(ver){wegd=gapm>=4320?gapm/1440:0;lokt=0;for(int i=0;i<56;i++)stv[i]=wegd>=3?fminf(1,.45f+wegd*.05f):0;int p=lievst(),m=-1,sl=tslot();
  if(wegd>=3)spec=wegd>=7?46:45;else if((nieuw=groei_kies())>=0){spec=nieuw==15?55:54;if(nieuw<N)snprintf(silt[0],64,"%s",GW_[nieuw]);else snprintf(silt[0],64,nieuw==15?"overal":"voor de ochtend");snprintf(silt[1],64,"%s",GN_[nieuw][nieuw<N?gr[nieuw]-1:0]);}
  else if((m=brief_later())>=0)spec=brief_zeg(m);else if((m=me_kies())>=0)spec=me_zeg(m);else if(p>=0){klaar=p;spec=44;}else if(verw>0)spec=41+(clockday&1);else if(verw<0)spec=43;
  int w=nieuw>=0&&nieuw<N?nieuw:p>=0?p:-1;if(w>=0){klaar=nieuw>=0?-1:w;gx=mkx=cl(OX[w]-(w==5?26:12),44,RW-44);gy=mky=188;}
  if(verw>0&&!ONL_&&wegd<3&&spec!=54&&spec!=55&&(clockday+uur_())%3){if(sl>=3){g=NG_;gx=mkx=OX[6]-8;klaar=-1;}else{g=NG_+1;}gy=mky=190;if(spec==44||spec==41||spec==42)spec=-1;}}
 klets_kom();kat_kom();licht_kom();if(donker()&&spec<0)spec=63;tooi();return g;}
/* ---- every moment */
static void leven_tick(float dt){static int oc,os,ob,of=-1;datum();if(!lvi){lvi=1;oc=cabopen;os=solved[0];ob=nban;}
 if(cabopen&&!oc){me_add(ME_KAST,0,0,0);me_add(ME_VONDST,DAY_SET,TRN,BN[TRN]);}oc=cabopen;if(solved[0]&&!os&&pz==RIDG)me_add(ME_RAADSEL,0,0,0);os=solved[0];
 if(ob>nban)ob=nban;for(;ob<nban;ob++){int q=bans[ob]>>2,a=bans[ob]&3,m=q<NBQ?BQ[q].m[a]:1;if(m==0||m==2||m==4)me_add(ME_VRAAG,q,a,0);} /* only what was light; a heavy answer she keeps to herself */
 muzstap(dt);
 if(of>=0&&fst!=of){if(fst==F_NIEUW){nwt=.01f;zeif=0;nwz=1;}tooi();}of=fst;if(nwt>0){nwt+=dt;if(nwt>40)nwt=0;}
 for(int i=0;i<56;i++)if(stv[i]>0&&app<0&&act<0&&cst!=C_POUNCE&&fabsf(gx-(i*16+8))<20)stv[i]=fmaxf(0,stv[i]-dt*2.2f);}
static int stoffig(void){int n=0;for(int i=1;i<55;i++)n+=stv[i]>.05f;return n;}
