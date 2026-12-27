/* journal.h - her diary is the one journal of Glovia (public/other/glovia, brain.js page): the same days, words, title, people, places and log as in the big app. On the phone the
 * page around the hut hands it over (live.h), on the FunKey it comes along in save.txt when error.sync has been there (state.h, lines jd and jr). As long as there is none, the
 * diary keeps the made up pages of day/. One day: date, title, text; what is behind a \2 is a photo or drawing: \2number|what it is (only on the phone). */
#define JP 120000
static char jpool[JP];static const char*jday_[80];static int jlen=0,jsee=0;
/* greedy lines of at most w wide; draws the lines from..from+maxl-1 and gives back how many there are in all */
static int wrap_(const char*p,int x,int y,int w,int lh,u32 c,int from,int maxl,int mid){int n=0;while(*p){int e=0,i=0,wd=0;for(;;i++){if(!p[i]||p[i]==' '||p[i]=='\n'){if(wd<=w||!e)e=i;if(wd>w||!p[i]||p[i]=='\n')break;}wd+=fw[((u8)p[i]<32?0:(u8)p[i]-32)%112];}
  if(n>=from&&n<from+maxl&&c!=0xffffffff){char b[120];int k=e>118?118:e;memcpy(b,p,k);b[k]=0;while(k&&tlen(b,1)>w+8)b[--k]=0;T(b,mid?x+(w-tlen(b,1))/2:x,y+(n-from)*lh,1,c);}n++;p+=e;if(!e&&*p&&*p!='\n')p++;if(*p=='\n')p++;else while(*p==' ')p++;}return n;}
/* the pool was filled with n letters: days with a \1 between them, the newest first */
static void jindex(int n){jlen=n<0?0:n>=JP?JP-1:n;jpool[jlen]=0;ndag=0;if(!jlen)return;char*p=jpool;while(p&&ndag<80){jday_[ndag++]=p;p=strchr(p,1);if(p)*p++=0;}if(app==7&&sub>=ndag){sub=0;dv=0;}}
static const char*jline(const char*p,int k){while(k-->0){p=strchr(p,'\n');if(!p)return "";p++;}return p;}
#define JROWS 8
static char jbod[JP/4];static int jbs=-1;static int jpics=0;static const char*jpic_[24];
static void jbody(void){static const char*was=0;const char*d=ndag?jday_[sub<ndag?sub:0]:"";if(jbs==sub&&was==d&&strcmp(jbod,"")!=0&&!jsee)return;jbs=sub;was=d;jsee=0;const char*p=jline(d,2);int n=0;while(p[n]&&p[n]!=2&&n<(int)sizeof jbod-1){jbod[n]=p[n];n++;}while(n&&jbod[n-1]=='\n')n--;jbod[n]=0;jpics=0;for(p=strchr(p,2);p&&jpics<24;p=strchr(p+1,2))jpic_[jpics++]=p+1;}
static int jtext(void){jbody();int n=wrap_(jbod,0,0,172,19,0xffffffff,0,999,0);return n<1?1:(n+JROWS-1)/JROWS;}
static int dpages(void){return ndag?jtext()+jpics:0;}
#ifdef ONLINE
static u8 jimg_[132][172][3];static int jimgok=-1;
#endif
static void jcopy(char*o,int n,const char*p){int k=0;while(p[k]&&p[k]!='\n'&&p[k]!=2&&k<n-1){o[k]=p[k];k++;}o[k]=0;}
static void a_dagr(float dt){(void)dt;for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,rp(BRK,7,2.0f+(ns(x*.03f,y*.4f)-.5f)*1.6f,x,y));
 int tp=jtext(),n=tp+jpics,p=dv<n?dv:n-1,pic=p-tp;
 for(int s=2;s>=0;s--)for(int y=6;y<218;y++)for(int x=14;x<228;x++){if(s){if(x>220)put(x+s*2,y+s,s==2?0xb09468:0xc8ac7c);continue;}float v=9.9f+(fbm(x*.04f+sub*7+dv,y*.04f)-.5f)*1.4f-(x>224||y>214?2:0)-(x<30?(30-x)*.12f:0);u32 c=rp(SEP,12,v,x,y);if(pic<0&&(y-34)%19==17&&y>40&&x>34)c=mix(c,0x7f94b8,.5f);if(x==38)c=mix(c,0xc8505a,.6f);put(x,y,c);}
 for(int y=16;y<214;y+=13){rect(18,y,5,5,0x3b1c1a);rect(10,y+1,11,2,0xb8b8c0);}
 const char*d=jday_[sub<ndag?sub:0];char h[90];jcopy(h,sizeof h,d);int k=strlen(h);while(k&&tlen(h,1)>174)h[--k]=0;T(h,46,10,1,0x9a3a44);
 if(pic>=0){const char*b=strchr(jpic_[pic],'|');rect(45,33,174,134,0xfffdf4);rect(46,34,172,132,0xd8c49c);
#ifdef ONLINE
  if(jimgok==atoi(jpic_[pic]))for(int y=0;y<132;y++)for(int x=0;x<172;x++){u8*q=jimg_[y][x];quant(46+x,34+y,q[0],q[1],q[2]);}else TC("...",92,1,0x8f6b46);
#endif
  if(b){char c[200];jcopy(c,sizeof c,b+1);wrap_(c,46,170,172,16,0x2f3a66,0,2,0);}}
 else{jcopy(h,sizeof h,jline(d,1));k=strlen(h);while(k&&tlen(h,1)>172)h[--k]=0;T(h,46,30,1,0x7a3b6c);wrap_(jbod,46,h[0]?49:30,172,19,0x2f3a66,p*JROWS,JROWS,0);}
 if(n>1){char s[16];sprintf(s,"%d/%d",p+1,n);T(s,222-tlen(s,1),200,1,0xa88e60);}
 if(dturn<.28f){float t=dturn/.28f;int e=228-t*214;for(int y=6;y<218;y++)for(int x=14;x<e;x++){float z=(e-x)/26.f;put(x,y,rp(SEP,12,z<1?7.4f+2.6f*z:10.2f-(x&3?0:.2f),x,y));}}
 hint(!sub&&!dv&&film_er()?p+1<n?"v verder   < eerder   X film":"< eerder   A schrijf   X film":p+1<n?"v verder   < eerder   B terug":sub&&sub==ndag-1?"later >   B terug":sub?"< eerder   later >   B terug":ndag>1?"< eerder   A schrijf   B terug":"A schrijf   B terug");}
