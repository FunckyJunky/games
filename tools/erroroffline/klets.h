/* klets.h - she begins a little talk: a question for yes or no, now and then, when he is in the hut and nothing else goes on. L = yes, R = no, the buttons on top. She answers each in her own way, does what she
 * offered, sometimes asks on, and keeps it: for the one journal of all Glovias (glovia.tsv, main.c) and to come back to (leven.h). The words: assets/klets.json. Not on the phone: there the real Glovia talks.
 * She learns: no answer = she waits longer; "no" to an offer = not again soon; "be quiet" = quiet for hours. */
enum{KP_VRAAG,KP_VORIG,KP_ANTW};static int klq=-1,klp=0,kla=0,klna=0,kln=0,klg=0,klm=0,klhulp=0,klstil_=0;static long klst=0;static float klt=0,klw=25;static u8 klv_[NKL];
static int kd_[NKL],kn_=0,klo_[16];static u8 ka_[NKL]; /* the day and the answer of the last time; answers of now that have to go to her journal */
static int klmag(int q){const Kl*K=KLQ+q;if(!(K->s>>tslot()&1)||klv_[q])return 0;if(kd_[q]>0&&clockday>=kd_[q]){int r=K->rust;if(K->doe&&!ka_[q])r=r*3+1;if(clockday-kd_[q]<r)return 0;}
 switch(K->als){case KC_VUUR:return rw_[0]>0&&rw_[0]<1.5f;case KC_STIL:return !bgs;case KC_LICHT:return !donker();case KC_DONKER:return donker();case KC_KRANT:return !bgs||bgp;case KC_HELDER:return (wx==WX_SUN||wx==WX_WIND)&&dayl_()<.2f&&near_()!=1;case KC_DRUK:return kln>=3;case KC_WINTER:return szn==0;case KC_BOOM:return boom;}return 1;}
static int klkies(void){int C[NKL*2],n=0;for(int i=0;i<NKL;i++)if(klmag(i)){C[n++]=i;if(KLQ[i].als)C[n++]=i;}return n?C[h2(clockday*1440+(int)nowm+(int)(ot*13),kln*17+3)%n]:-1;}
static void klzeg(int c){voxf(2000+c);klt=0;}
static void klvraag(int q){klq=q;klp=KP_VRAAG;klhulp=0;klv_[q]=1;kln++;if(idl==I_COZY){if(cozk==2)cozk=0;if(cozk==4)cozk=3;idt=2;}else{istop();istart(I_KLETS);}klzeg(q*3);}
static void klwacht(void){float r=hf((int)(ot*7),kln);klw=(klm==1?26+20*r:70+50*r)*(1+klg)*(klm!=1&&kln>=6?2.5f:1);}
static void klklaar(void){klq=-1;if(idl==I_KLETS)istop();klwacht();}
static void klantw(int ja){if(klq<0||klp!=KP_VRAAG)return;const Kl*K=KLQ+klq;int vorig=kd_[klq]>0&&clockday>kd_[klq]&&!K->doe&&ka_[klq]!=ja;kla=ja;klg=0;kd_[klq]=clockday;ka_[klq]=ja;play(ja?S_OPEN:S_PAGE);
 if(!K->doe){answers++;if(kn_<16)klo_[kn_++]=klq<<1|ja;if(K->licht)me_add(ME_KLETS,klq,ja,0);}if(K->a[ja])klna=K->a[ja];if(vorig){klp=KP_VORIG;klzeg(NKL*3+(ja?1:2));}else{klp=KP_ANTW;klzeg(klq*3+(ja?1:2));}}
static void kldoe(int a){static const float V[4]={1,1,1,1};switch(a){case KD_HOOG:tw_[0]=1.6f;break;case KD_LIED:bgs=P_SONG;bgp=0;bgm=0;break;case KD_UIT:for(int i=0;i<4;i++)tw_[i]=0;leer_licht(1);break;case KD_AAN:for(int i=0;i<4;i++)tw_[i]=V[i];leer_licht(0);break;
 case KD_DANS:istop();istart(I_DANCE);break;case KD_THEE:istop();istart(I_TEA);break;case KD_DRAAI:istop();istart(I_SPIN);break;case KD_RAAM:istop();mkx=OX[1]+24;mky=186;break;case KD_BANK:if(idl!=I_COZY){istop();mkx=OX[6]-8;mky=190;}break;
 case KD_KRANT:istop();krs=1;krp=0;krt=0;krk=5+h2((int)nowm+DAY_NUM,3)%2;if(!seen[0]){seen[0]=1;nseen++;}leer_ding(0);break;case KD_STIL:klst=nu_()+240;break;case KD_PAUZE:klst=nu_()+30;break;}}
static void klets_kom(void){klq=-1;klna=0;kln=0;klg=0;klw=klm==1?12:24;memset(klv_,0,sizeof klv_);}
static void klets_home(float dt){if(ONL_)return;if(klq>=0&&(act>=0||krs||iris<1||hi>=0)){voxl=0;klna=0;klklaar();return;}if(menu||dt<=0)return;
 if(klq<0){if(klm==2||nu_()<klst||act>=0||krs||hi>=0||iris<1||mon||cst!=C_REST||idl==I_ZEG||idl==I_LICHT||lk_i>=0||voxt<voxl||nwt>0)return;klw-=dt;if(klw<=0){int q=klkies();if(q<0){klw=60;return;}klvraag(q);}return;}
 klt+=dt;if(cst==C_REST&&!idl&&twt<0)istart(I_KLETS);const Kl*K=KLQ+klq;
 if(klp==KP_VRAAG){int nieuw_=1;for(int i=0;i<NKL;i++)if(kd_[i])nieuw_=0;if(!klhulp&&klt>voxl+(nieuw_?.5f:9)){klhulp=1;klzeg(NKL*3);}if(klt>(klhulp?16:22)){if(!klg++){klp=KP_ANTW;kla=-1;klzeg(NKL*3+3);}else klklaar();}return;}
 if(klt<voxl+.55f)return;if(klp==KP_VORIG){klp=KP_ANTW;klzeg(klq*3+(kla?1:2));return;}
 int n=kla<0?-1:K->na[kla],d=klna;if(d==KD_MEER){klna=0;klv_[klq]=1;n=klkies();if(n==klq)n=-1;}else if(n<0&&kla>=0&&!d&&(klm==1||kln<3)&&h2(clockday+kln*7,(int)nowm)%3==0&&nu_()>=klst)n=klkies();
 if(n>=0){klvraag(n);return;}klna=0;klklaar();if(d)kldoe(d);}
static void klpil(int x,int y,const char*k,const char*w,int rechts){int a=tlen(k,1)+8,b=tlen(w,1)+12,W_=a+b;if(rechts)x-=W_;int o=klp==KP_VRAAG&&fmodf(ot,1.2f)<.6f;rect(x-1,y-1,W_+2,20,0x1a1014);rect(x,y,W_,18,0x4a2a3a);int kx=rechts?x+b:x,wx_=rechts?x+6:x+a+6;rect(kx,y,a,18,o?0xfff0c0:0xf6d080);rect(kx,y+16,a,2,0xa87a38);T(k,kx+4,y-1,1,0x3a1826);T(w,wx_,y-1,1,0xfff0dc);}
static void klpaneel(void){const char*const*t=klp==KP_VRAAG?klhulp&&klt<voxl?KLX[0]:KLQ[klq].t[0]:klp==KP_VORIG?KLX[kla?1:2]:kla<0?KLX[3]:KLQ[klq].t[kla?1:2];rect(0,202,W,38,0x140d10);rect(0,202,W,1,klp==KP_VRAAG?0xd6a24a:0x4a2a1c);u32 c=klp==KP_VRAAG?0xfff0dc:0xf6d9b0;TC(t[0],t[1]?202:211,1,c);if(t[1])TC(t[1],219,1,c);
 if(klp==KP_VRAAG){klpil(4,179,"L","ja",0);klpil(W-4,179,"R","nee",1);}}
