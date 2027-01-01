/* qr.h - a small QR maker: version 5 (37 by 37), level L, bytes, one mask (from tools/erroroffline/qr.h) */
#include <stdlib.h>
typedef uint8_t u8;
static u8 qrm[37][37]; /* bit 0 dark, bit 1 reserved */
static u8 gfm(u8 a,u8 b){int r=0;for(int i=7;i>=0;i--){r=(r<<1)^((r>>7)*0x11d);if(b>>i&1)r^=a;}return r;}
static void qset(int x,int y,int v){if(x>=0&&y>=0&&x<37&&y<37)qrm[y][x]=2|(v&1);}
static void qrcode(const char*s){u8 d[134];int nb_=0,n=strlen(s);memset(d,0,sizeof d);if(n>106)n=106;
 #define QBIT(v,c) for(int z_=(c)-1;z_>=0;z_--,nb_++)if(((v)>>z_)&1)d[nb_>>3]|=128>>(nb_&7)
 QBIT(4,4);QBIT(n,8);for(int i=0;i<n;i++)QBIT((u8)s[i],8);nb_+=4;int k=(nb_+7)>>3;for(int f=0;k<108;k++,f^=1)d[k]=f?0x11:0xec;
 {u8 g[26],r[26];memset(g,0,26);g[25]=1;u8 a=1;for(int i=0;i<26;i++){for(int j=0;j<26;j++){g[j]=gfm(g[j],a);if(j<25)g[j]^=g[j+1];}a=gfm(a,2);}memset(r,0,26);for(int i=0;i<108;i++){u8 f=d[i]^r[0];memmove(r,r+1,25);r[25]=0;for(int j=0;j<26;j++)r[j]^=gfm(g[j],f);}memcpy(d+108,r,26);}
 memset(qrm,0,sizeof qrm);for(int i=0;i<37;i++){qset(6,i,!(i&1));qset(i,6,!(i&1));}
 for(int c=0;c<3;c++){int X=c==1?33:3,Y=c==2?33:3;for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){int m=abs(i)>abs(j)?abs(i):abs(j);qset(X+i,Y+j,m!=2&&m!=4);}}
 for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int m=abs(i)>abs(j)?abs(i):abs(j);qset(30+i,30+j,m!=1);}
 {int f=1<<3|0,r=f;for(int i=0;i<10;i++)r=(r<<1)^((r>>9)*0x537);f=((f<<10)|r)^0x5412; /* level L, mask 0 */
  for(int i=0;i<6;i++)qset(8,i,f>>i);qset(8,7,f>>6);qset(8,8,f>>7);qset(7,8,f>>8);for(int i=9;i<15;i++)qset(14-i,8,f>>i);for(int i=0;i<8;i++)qset(36-i,8,f>>i);for(int i=8;i<15;i++)qset(8,22+i,f>>i);qset(8,29,1);}
 int b=0;for(int r=36;r>=1;r-=2){if(r==6)r=5;for(int v=0;v<37;v++)for(int j=0;j<2;j++){int x=r-j,y=((r+1)&2)?v:36-v;if(qrm[y][x]&2)continue;int q=b<1072?d[b>>3]>>(7-(b&7))&1:0;b++;if(!((x+y)&1))q^=1;qrm[y][x]=q;}}}
