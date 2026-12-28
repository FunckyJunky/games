/* state.h - what is kept from one visit to the next, as text: on the card of the FunKey (main.c) and on the phone (live.h, error.online) */
static long nmin=0,lastmin=-1,wob=0; /* wob: the mark of the settings that were chosen on error.blue/glovia; it goes back as it came (src/glo_app.js) */
static int mask(const int*a,int n){int r=0;for(int i=0;i<n;i++)if(a[i])r|=1<<i;return r;}
/* the journal, as error.blue put it in this file: jd begins a day, jr goes on with it, | is a new line */
static void jwrite(FILE*f){
#ifndef ONLINE
 /* the whole file stays under the 9000 letters that error.sync and the site take */
 for(int d=0;d<ndag;d++){const char*p=jday_[d];int first=1;{long n=strlen(p);if(ftell(f)+n+(n/200+1)*4>8700)break;}while(*p||first){fputs(first?"jd ":"jr ",f);first=0;for(int k=0;k<200&&*p;k++,p++)fputc(*p=='\n'?'|':*p,f);fputc('\n',f);}}
#endif
}
/* what she learnt (leven.h), in lines that stand.js can put together: rit, eer, keer, gr, zei, muz, mem */
static void leven_write(FILE*f){if(!leerd)return;fprintf(f,"rit");for(int i=0;i<24;i++)fprintf(f," %d",rit[i]);for(int s=0;s<5;s++){fprintf(f,"\neer %d",s);for(int i=0;i<N;i++)fprintf(f," %d",eer[s][i]);}
 fprintf(f,"\nkeer");for(int i=0;i<N;i++)fprintf(f," %d %d",keer[i],kd[i]);fprintf(f,"\ngr");for(int i=0;i<16;i++)fprintf(f," %d",gr[i]);fprintf(f," %d\nzei %d %d %d %u\n",grd,zeif,zeis,mdag,mzf);
 fprintf(f,"licht %ld %d %d %d %d %d\nlu",lit_,(int)(lic[0]*10+.5f),(int)(lic[1]*10+.5f),(int)(lic[2]*10+.5f),(int)(lic[3]*10+.5f),(int)(lic[4]*10+.5f));for(int i=0;i<24;i++)fprintf(f," %d",lu[i]);fprintf(f,"\n");
 fprintf(f,"kat %d %d %d %d %d %d %d %d\n",(int)kx,(int)ky,kop,kst==KS_SLAAP,(int)(kmoe*100),(int)(kspl*100),(int)(kaan*100),(int)ktr);fprintf(f,"klm %d %ld\n",klm,klst);for(int i=0;i<NKL;i++)if(kd_[i]>0)fprintf(f,"kl %d %d %d\n",i,kd_[i],ka_[i]);
 for(int i=0;i<NWQ;i++)if(wd_[i]>0){fprintf(f,"wrd %d %d ",i,wd_[i]);for(const char*p=ww_[i];*p;p++)fputc(*p,f);fputc('\n',f);}
 for(int i=0;i<nmz;i++)fprintf(f,"muz %u %d %d %d\n",mzk[i].h,mzk[i].s,mzk[i].d,mzk[i].n);for(int i=0;i<nme;i++)fprintf(f,"mem %d %d %d %d %d %s\n",me_[i].d,me_[i].k,me_[i].z,me_[i].a,me_[i].b,me_[i].t);}
static int ints(const char*p,int*o,int n){int k=0;char*e;while(k<n){long v=strtol(p,&e,10);if(e==p)break;p=e;o[k++]=v;}return k;}
static int klem(int v,int m){return v<0?0:v>m?m:v;}
static int leven_read(char*l){int o[32];
 if(!strncmp(l,"rit ",4)){if(ints(l+4,o,24)==24){for(int i=0;i<24;i++)rit[i]=klem(o[i],99);leerd=1;nmz=nme=0;}return 1;}
 if(!strncmp(l,"eer ",4)){if(ints(l+4,o,N+1)==N+1&&o[0]>=0&&o[0]<5)for(int i=0;i<N;i++)eer[o[0]][i]=klem(o[i+1],99);return 1;}
 if(!strncmp(l,"keer ",5)){if(ints(l+5,o,N*2)==N*2)for(int i=0;i<N;i++){keer[i]=klem(o[i*2],99);kd[i]=o[i*2+1];}return 1;}
 if(!strncmp(l,"gr ",3)){if(ints(l+3,o,17)==17){for(int i=0;i<16;i++)gr[i]=klem(o[i],i==15?3:2);grd=o[16];}return 1;}
 if(!strncmp(l,"zei ",4)){sscanf(l,"zei %d %d %d %u",&zeif,&zeis,&mdag,&mzf);return 1;}
 if(!strncmp(l,"licht ",6)){if(ints(l+6,o,6)==6){lit_=o[0];for(int i=0;i<5;i++)lic[i]=klem(o[i+1],16)*.1f;}return 1;}
 if(!strncmp(l,"lu ",3)){if(ints(l+3,o,24)==24)for(int i=0;i<24;i++)lu[i]=o[i]>9?9:o[i]<-9?-9:o[i];return 1;}
 if(!strncmp(l,"kat ",4)){if(ints(l+4,o,8)==8){kop=klem(o[2],3);kx=kop?KOP[kop][0]:cl(o[0],30,RW-26);ky=kop?KOP[kop][1]:cl(o[1],174,196);kst=o[3]?KS_SLAAP:KS_ZIT;kt=0;kdu=8;kmoe=klem(o[4],100)*.01f;kspl=klem(o[5],100)*.01f;kaan=klem(o[6],100)*.01f;ktr=klem(o[7],99);}return 1;}
 if(!strncmp(l,"klm ",4)){if(ints(l+4,o,2)==2){klm=klem(o[0],2);klst=o[1];}return 1;}
 if(!strncmp(l,"kl ",3)){if(ints(l+3,o,3)==3&&o[0]>=0&&o[0]<NKL){kd_[o[0]]=o[1];ka_[o[0]]=o[2]&1;}return 1;}
 if(!strncmp(l,"wrd ",4)){int q,d,n=0;if(sscanf(l,"wrd %d %d %n",&q,&d,&n)==2&&n&&q>=0&&q<NWQ){int j=0;for(char*p=l+n;*p&&*p!='\n'&&*p!='\r'&&j<WLEN;p++)if((u8)*p>32&&(u8)*p<144)ww_[q][j++]=*p;ww_[q][j]=0;wd_[q]=d;}return 1;}
 if(!strncmp(l,"muz ",4)){Muz m;if(nmz<24&&sscanf(l,"muz %u %d %d %d",&m.h,&m.s,&m.d,&m.n)==4&&m.h){m.s=m.s>9?9:m.s<-9?-9:m.s;mzk[nmz++]=m;}return 1;}
 if(!strncmp(l,"mem ",4)){Mem m;int n=0;if(nme<16&&sscanf(l,"mem %d %d %d %d %d %n",&m.d,&m.k,&m.z,&m.a,&m.b,&n)==5&&m.k>=0&&m.k<6&&m.d<=clockday+400){int j=0;if(n)for(char*p=l+n;*p&&*p!='\n'&&j<39;p++)m.t[j++]=(u8)*p<32||(u8)*p>126?' ':*p;m.t[j]=0;me_[nme++]=m;}return 1;}
 return 0;}
static void state_write(FILE*f){
 fprintf(f,"eo1\nopt");for(int i=0;i<20;i++)fprintf(f," %d",opt(i));fprintf(f,"\nlast %ld\nset %d %d %d\n",nmin,DAY_SET,found,hung);if(wob>0)fprintf(f,"wo %ld\n",wob);for(int k=0;k<2;k++){int n=k?nwis:nnie;if(n||wob>0){fprintf(f,k?"wis 0":"nie 0");for(int i=0;i<n;i++)fprintf(f," %u",k?wis_[i]:nie_[i]);fprintf(f,"\n");}}for(int i=0;i<7;i++)fprintf(f,"pin %d %d %d\n",i,(int)BP_[i][0],(int)BP_[i][1]);
 for(int i=0;i<7;i++)if(hist[i].date){fprintf(f,"day %d",hist[i].date);for(int k=0;k<QN;k++)fprintf(f," %d",hist[i].v[k]);fprintf(f,"\n");}
 fprintf(f,"today %d %d %d %d %d %d %d %d %d\n",DAY_NUM,mask(seen,N),mask(solved,4),pz,qstep,cabopen,showseen,(int)(showat<0?-10:showat*10),answers);fprintf(f,"log %d",nlog);for(int i=0;i<nlog;i++)fprintf(f," %d",logs[i]);
 fprintf(f,"\nsong %d %d %d\nme %d %d\nhi %d\n",bgs,bgp,(int)(bgt*10),(int)gx,(int)gy,hiseen);
 for(int i=0;i<nuse;i++)fprintf(f,"use %d %d %d %d %d\n",use_[i].d,use_[i].m,use_[i].a,use_[i].s,use_[i].v);fprintf(f,"doc %d %d\n",DAY_NUM,(int)dcat);fprintf(f,"bank %u %u %u %u\n",basked[0],basked[1],basked[2],basked[3]);for(int a=0;a<nban;a+=30){fprintf(f,"ans %d",DAY_NUM);for(int i=a;i<nban&&i<a+30;i++)fprintf(f," %d",bans[i]);fprintf(f,"\n");}
 if(podon>=0&&podon<npod&&pgc==PG_POD&&pgt>5){snprintf(podname,sizeof podname,"%s",pod[podon]);podold=pgt>podlen-20&&podlen>0?0:pgt;}if(podname[0])fprintf(f,"pod %d %s\n",(int)podold,podname);leven_write(f);film_write(f);brief_write(f);stuur_write(f);zin_write(f);jwrite(f);}
static int weg_read(const char*l){if(strncmp(l,"nie ",4)&&strncmp(l,"wis ",4))return 0;int k=l[0]=='w',n=0;const char*p=l+4;char*e;while(n<40){unsigned v=strtoul(p,&e,10);if(e==p)break;p=e;if(v)(k?wis_:nie_)[n++]=v;}if(k)nwis=n;else nnie=n;return 1;}
static void state_read(FILE*f){char l[520];int a[16],q=0,had=0,jr=-1;for(int i=0;i<16;i++)a[i]=0;
 while(fgets(l,sizeof l,f)){
  if(!strncmp(l,"opt",3)){char*p=l+3,*e;for(int i=0;i<20;i++){long v=strtol(p,&e,10);if(e==p)break;p=e;if(v>=0&&v<100)setopt(i,v);}}
  else if(sscanf(l,"last %ld",&lastmin)==1);
  else if(sscanf(l,"wo %ld",&wob)==1);
  else if(weg_read(l));
  else if(leven_read(l)||film_read(l)||brief_read(l)||stuur_read(l)||zin_read(l));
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
