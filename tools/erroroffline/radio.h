/* radio.h - the wooden radio in the hut (app 4): all songs and clips in one list. Up and down choose, A puts one on (once more: its picture), left and right = the one before and the next, Y = the volume,
 * Start = pause. After a song comes the next of the list, until he closes it with another program; the song of today goes round. The radio show stays at the microphone (app 13). */
static float rnaald=-1;
static int ralles(void){return 1+nclip+NLIB;}
static int rcur(void){return bgs==P_SONG?0:bgs!=P_RAD?-1:rk==R_CLIP?1+ri:rk==R_REC?(ri?nclip+ri:0):-1;}
static const char*rtit(int p){
#ifdef ONLINE
 if(!p&&lsong)return lt[8];
#endif
 return !p?DAY_SONG:p<=nclip?clips[p-1].h.title:LIBR[p-nclip-1].n;}
static float rduur(int p){return !p?SOLEN:p<=nclip?clips[p-1].h.len:LIBR[p-nclip-1].len;}
static void rzet(int p){int n=ralles();p=(p%n+n)%n;rpau=bgp=0;swait=0;bgm=9;dkey=0;iv=-1;if(!p){if(bgs!=P_SONG)bgt=0;bgs=P_SONG;}else{bgs=P_RAD;if(p<=nclip){rcl=0;rput(R_CLIP,p-1);}else{int i=p-nclip;rlast[2]=rlast[1];rlast[1]=rlast[0];rlast[0]=i;rput(R_REC,i);}}rlst=1;}
static void ropen(void){loadcap(TB(S_SO));play(S_STOP);iv=-1;rbeeld=0;rnaald=-1;dkey=9;int c=rcur();if(c<0||weg(c)){c=rnx(0,1);rzet(c);}bgp=rpau=0;rlst=1;bgm=9;rsel=c;mt=bgt;}
static void rkey(int k,int lr,int ud){int c=rcur();if(k==K_Y){vmenu();return;}if(k==K_S||(rbeeld&&k==K_A)){bgp^=1;rpau=bgp;dkey=0;play(S_BLIP);return;}
 if(lr){if(lr<0&&c>0&&pgt>3){rput(rk,ri);bgp=rpau=0;dkey=0;}else{rzet(rnx((c<0?0:c)+lr,lr));rsel=rcur();}play(S_PAGE);return;}
 if(ud&&!rbeeld){int n=ralles();rsel=rnx(rsel+ud+n,ud);play(S_BLIP);return;}
 if(k==K_A){if(rsel!=c){rzet(rsel);play(S_OPEN);}else if(bgp){bgp=rpau=0;play(S_BLIP);}else{rbeeld=1;dkey=0;play(S_OPEN);}}}
static void rfit(char*o,int n,const char*s,int w){snprintf(o,n,"%s",s);int k=strlen(o);if(tlen(o,1)<=w)return;while(k>1&&tlen(o,1)>w-10)o[--k]=0;while(k>1&&o[k-1]==' ')o[--k]=0;snprintf(o+k,n-k,"...");}
static void a_radio(float dt){int c=rcur(),n=ralles(),lv_[64],nv=0,sv=0;for(int i=0;i<n&&nv<64;i++)if(!weg(i)||i==c){if(i<=rsel)sv=nv;lv_[nv++]=i;}if(rbeeld){if(c<0)rbeeld=0;else{if(!c)a_lied();else a_show();return;}}
 /* the front of the radio: cloth on the left, the dial on the right, the needle goes to what he points at */
 for(int y=0;y<76;y++)for(int x=0;x<W;x++){int e=x<4||x>=W-4||y<4||y>=72;float v=e?1.4f:3.6f+(ns(x*.035f,y*.5f)-.5f)*2.2f+(y<8)*.8f-(y>66)*.8f;put(x,y,rp(BRK,7,v,x,y));}
 rect(12,11,72,54,0x1c1014);for(int y=13;y<63;y++)for(int x=14;x<82;x++){float p=c>=0&&!bgp?.5f+.5f*sinf(ot*9+sqrtf((x-48)*(x-48)+(y-38)*(y-38))*.35f):0;put(x,y,((x+y)&3)==0?0x5a3a28:((x-y)&3)==0?0x7a5638:mix(0x9a7448,0xd8a860,(1-sqrtf((x-48)*(x-48)+(y-38)*(y-38))/42)*.7f+p*.12f));}
 rect(94,11,134,33,0x1c1014);for(int y=13;y<42;y++)for(int x=96;x<226;x++){float d=fabsf(x-161)/90.f+fabsf(y-27)/60.f;put(x,y,rp((const u32[]){0x7a3a18,0xb0602a,0xe09040,0xf6c561,0xffe8a8},5,(bgp||c<0?1.2f:3.4f)-d*1.8f,x,y));}
 for(int i=0;i<n;i++)if(!weg(i)){int x=104+(n>1?i*114/(n-1):57);rect(x,15,1,i==c?9:6,0x3a1a10);if(i>0&&i<=nclip){rect(x-1,24,3,3,0x9a2a2a);}}for(int i=0;i<23;i++)rect(104+i*5,37,1,i%4?2:4,0x5a2a18);
 {float z=104+(n>1?rsel*114.f/(n-1):57);if(rnaald<0)rnaald=z;rnaald+=(z-rnaald)*(1-expf(-dt*9));rect((int)rnaald,14,2,27,0xc82a2a);rect((int)rnaald-1,14,1,27,0xf08a60);}
 for(int e=0;e<2;e++){int x=e?212:108;disc(x,57,9,9,(const u32[]){0x2a1814,0x5a3a28,0x9a7048,0xe0b878},4,1.8f,1.3f);float a=e?rnaald*.08f:(vsm-5)*.28f-1.57f;limb(x,57,x+7*cosf(a),57+7*sinf(a),1.2f,0xfff0c0,0xfff0c0);}
 {char b[48];rfit(b,sizeof b,c<0?"Radio":rtit(c),78);TO(b,160-tlen(b,1)/2,48,1,0xf6d080);}
 /* the list */
 for(int y=76;y<202;y++)for(int x=0;x<W;x++)put(x,y,rp((const u32[]){0x140d10,0x1e1218,0x281820,0x32202a},4,1.2f+(ns(x*.04f,y*.12f)-.5f),x,y));rect(0,76,W,1,0x5a3a28);
 int R=6,t0=sv-2;if(t0>nv-R)t0=nv-R;if(t0<0)t0=0;for(int j=t0;j<nv&&j<t0+R;j++){int i=lv_[j],y=80+(j-t0)*20,on=i==rsel;if(on){rect(6,y-1,228,20,0x6d3a52);rect(6,y-1,3,20,0xf6d080);}
  if(i==c){for(int b=0;b<3;b++){int h=bgp?3:3+(int)(5*(.5f+.5f*sinf(ot*(7+b*2.3f)+b*2)));rect(15+b*4,y+14-h,3,h,0x7fe0c0);}}else if(i>0&&i<=nclip){rect(14,y+4,13,10,0xb89a88);rect(17,y+6,7,6,0x281820);for(int b=0;b<3;b++){rect(15,y+5+b*3,1,1,0x281820);rect(25,y+5+b*3,1,1,0x281820);}}else{rect(17,y+11,4,3,0xb89a88);rect(20,y+3,1,9,0xb89a88);rect(20,y+3,5,2,0xb89a88);}
  char b[48],d[12];int s=(int)(rduur(i)+.5f);snprintf(d,sizeof d,"%d:%02d",s/60,s%60);const char*z=!i?"vandaag":i<=nclip?"clip":d;rfit(b,sizeof b,rtit(i),146);T(b,32,y,1,on?0xfff0dc:i==c?0x9fe8d0:0xc8a8a0);T(z,228-tlen(z,1),y,1,on?0xf6d080:0x8a6a70);}
 if(nv>R){int h=118*R/nv,y=80+(118-h)*t0/(nv-R);rect(236,80,2,118,0x32202a);rect(236,y,2,h,0xd6a24a);}
 {float f=c<0?0:!c?bgt/SOLEN:pgt/rduur(c);rect(0,200,W,2,0x32202a);rect(0,200,(int)(cl(f,0,1)*W),2,0xd98d3c);}
 rect(0,202,W,38,0x140d10);TC(rsel==c?bgp?"A verder   Y volume   B hut":"A beeld   Y volume   B hut":"A zet op   Y volume   B hut",203,1,0xf6d080);TC(bgp?"< > ander lied   Start verder":"< > ander lied   Start pauze",220,1,0x9a7a68);}
