/* state.h - what is kept from one visit to the next, as text: on the card of the FunKey (main.c) and on the phone (live.h, error.online) */
#include "journal.h"
static long nmin=0,lastmin=-1;
static int mask(const int*a,int n){int r=0;for(int i=0;i<n;i++)if(a[i])r|=1<<i;return r;}
/* the journal, as error.blue put it in this file: jd begins a day, jr goes on with it, | is a new line */
static void jwrite(FILE*f){
#ifndef ONLINE
 for(int d=0;d<ndag;d++){const char*p=jday_[d];int first=1;while(*p||first){fputs(first?"jd ":"jr ",f);first=0;for(int k=0;k<200&&*p;k++,p++)fputc(*p=='\n'?'|':*p,f);fputc('\n',f);}}
#endif
}
static void state_write(FILE*f){
 fprintf(f,"eo1\nopt");for(int i=0;i<20;i++)fprintf(f," %d",opt(i));fprintf(f,"\nlast %ld\nset %d %d %d\n",nmin,DAY_SET,found,hung);for(int i=0;i<7;i++)fprintf(f,"pin %d %d %d\n",i,(int)BP_[i][0],(int)BP_[i][1]);
 for(int i=0;i<7;i++)if(hist[i].date){fprintf(f,"day %d",hist[i].date);for(int k=0;k<QN;k++)fprintf(f," %d",hist[i].v[k]);fprintf(f,"\n");}
 fprintf(f,"today %d %d %d %d %d %d %d %d %d\n",DAY_NUM,mask(seen,N),mask(solved,4),pz,qstep,cabopen,showseen,(int)(showat<0?-10:showat*10),answers);fprintf(f,"log %d",nlog);for(int i=0;i<nlog;i++)fprintf(f," %d",logs[i]);
 fprintf(f,"\nsong %d %d %d\nme %d %d\nhi %d\n",bgs,bgp,(int)(bgt*10),(int)gx,(int)gy,hiseen);
 for(int i=0;i<nuse;i++)fprintf(f,"use %d %d %d %d %d\n",use_[i].d,use_[i].m,use_[i].a,use_[i].s,use_[i].v);fprintf(f,"doc %d %d\n",DAY_NUM,(int)dcat);fprintf(f,"bank %u %u %u %u\n",basked[0],basked[1],basked[2],basked[3]);for(int a=0;a<nban;a+=30){fprintf(f,"ans %d",DAY_NUM);for(int i=a;i<nban&&i<a+30;i++)fprintf(f," %d",bans[i]);fprintf(f,"\n");}
 if(podon>=0&&podon<npod&&pgc==PG_POD&&pgt>5){snprintf(podname,sizeof podname,"%s",pod[podon]);podold=pgt>podlen-20&&podlen>0?0:pgt;}if(podname[0])fprintf(f,"pod %d %s\n",(int)podold,podname);jwrite(f);}
static void state_read(FILE*f){char l[256];int a[16],q=0,had=0,jr=-1;for(int i=0;i<16;i++)a[i]=0;
 while(fgets(l,sizeof l,f)){
  if(!strncmp(l,"opt",3)){char*p=l+3,*e;for(int i=0;i<20;i++){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>=0&&v<100)setopt(i,v);}}
  else if(sscanf(l,"last %ld",&lastmin)==1);
  else if(sscanf(l,"set %d %d %d",a,a+1,a+2)==3){if(a[0]==DAY_SET){found=a[1]&((1<<(TRN+1))-1);hung=a[2]&1;had=1;}}
  else if(sscanf(l,"pin %d %d %d",a,a+1,a+2)==3){if(had&&a[0]>=0&&a[0]<7){BP_[a[0]][0]=cl(a[1],8,182);BP_[a[0]][1]=cl(a[2],10,133);}}
  else if(sscanf(l,"day %d %d %d %d %d %d %d %d",a,a+1,a+2,a+3,a+4,a+5,a+6,a+7)==8){if(q<7&&a[0]<=DAY_NUM&&a[0]>DAY_NUM-7){if(!q&&a[0]!=DAY_NUM)q=1;if(q<7){hist[q].date=a[0];for(int k=0;k<QN;k++)hist[q].v[k]=a[k+1]<0?0:a[k+1]>=QM[k]?QM[k]-1:a[k+1];q++;}}}
  else if(sscanf(l,"today %d %d %d %d %d %d %d %d %d",a,a+1,a+2,a+3,a+4,a+5,a+6,a+7,a+8)==9){if(a[0]==DAY_NUM){had|=2;for(int i=0;i<N;i++)if(a[1]>>i&1){seen[i]=1;nseen++;}for(int i=0;i<4;i++)solved[i]=a[2]>>i&1;pz=a[3]<0||a[3]>2?0:a[3];qstep=a[4]<0?0:a[4]>QN?QN:a[4];cabopen=a[5]&1;if(cabopen){cabt=100;dig[0]=CODE_A;dig[1]=CODE_B;dig[2]=CODE_C;}showseen=a[6]&1;showat=a[7]*.1f;answers=a[8];if(hist[0].date==DAY_NUM)for(int k=0;k<QN;k++)qv[k]=hist[0].v[k];}else if(a[0]==DAY_NUM-1&&(a[2]&1))pzy=a[3];}
  else if(!strncmp(l,"log ",4)&&(had&2)){char*p=l+4;int n=strtol(p,&p,10);for(int i=0;i<n&&i<4;i++){long v=strtol(p,&p,10);if(v>=0&&v<4)logs[nlog++]=v;}}
  else if((had&2)&&sscanf(l,"song %d %d %d",a,a+1,a+2)==3){bgs=a[0]==P_SONG?P_SONG:P_NONE;bgp=a[1]&1;bgt=a[2]*.1f;if(bgt<0||bgt>SOLEN)bgt=0;}
  else if((had&2)&&sscanf(l,"me %d %d",a,a+1)==2){gx=mkx=cl(a[0],44,RW-44);gy=mky=cl(a[1],170,198);}
  else if((had&2)&&sscanf(l,"hi %d",a)==1)hiseen=a[0]&1;
  else if(sscanf(l,"bank %u %u %u %u",basked,basked+1,basked+2,basked+3)==4)basked[3]&=15;
  else if(sscanf(l,"use %d %d %d %d %d",a,a+1,a+2,a+3,a+4)==5){if(a[1]>=0&&a[1]<1440&&a[2]>=0&&a[2]<16&&a[3]>0)useput(a[0],a[1],a[2],a[3],a[4]&1);}
  else if(sscanf(l,"doc %d %d",a,a+1)==2){if(a[0]==DAY_NUM&&a[1]>0&&a[1]<DTOT-4)dcat=a[1];}
  else if(!strncmp(l,"ans ",4)){char*p=l+4,*e;if(strtol(p,&p,10)==DAY_NUM)while(nban<128){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>=0&&v<NBQ*4)bans[nban++]=v;}}
  else if(!strncmp(l,"jd ",3)||(jr>=0&&!strncmp(l,"jr ",3))){if(l[1]=='d'){if(jr<0)jr=0;else if(jr<JP-300)jpool[jr++]=1;}for(char*p=l+3;*p&&*p!='\n'&&jr<JP-2;p++)jpool[jr++]=*p=='|'?'\n':*p;}
  else if(!strncmp(l,"pod ",4)){char*p=l+4;podold=strtol(p,&p,10);if(*p==' ')p++;p[strcspn(p,"\n")]=0;snprintf(podname,sizeof podname,"%s",p);}}
 if(jr>0)jindex(jr);
 if(found>>TRN&1&&!(had&2))found&=~(1<<TRN);}
/* a word of the engine's own letters (128 and up) as UTF-8 */
static void put8(FILE*f,const char*b){static const char*U="\u00e9\0\u00eb\0\u00ef\0\u00f6\0\u00fc\0\u00e8\0\u00e1\0\u00f3\0\u00e7\0\u00ea\0\u00e0\0\u00c9\0\u20ac\0\u00ed\0\u00fa\0\u00f1";for(const char*c=b;*c;c++){if((u8)*c<128){fputc(*c,f);continue;}const char*u=U;for(int n=(u8)*c-128;n>0&&n<16;n--)u+=strlen(u)+1;fputs(u,f);}}
