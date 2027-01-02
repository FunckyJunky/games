/* set 2: what belongs to the hatch (2 - 8 January 2027). Seven finds tell one story: under the hut there is a little harbour, and somebody keeps a boat ready.
 * plan: 1 copper ring, 2 stub of a candle in a sardine tin, 3 coffee cup without a name, 4 brush with sea blue paint, 5 rowlock (the iron fork of an oar), 6 page of a logbook, 7 the name plate of the boat
 * bitem(k,x,y) draws find k in a 40x28 picture */
static void kopring(float cx,float cy,float R,float d,float sq,float ro){static const u32 KP[8]={0x2a100c,0x5a2414,0x8e4420,0xbe6c30,0xe09648,0xf4bc70,0xfde0a4,0xffffff};int n=R*9;for(int i=0;i<n;i++){float a=i*6.2832f/n,c=cosf(a+ro),s=sinf(a+ro);for(float k=-d;k<=d;k+=.7f){float v=3.6f-2.4f*(k/d)*(c*.5f+s*.85f)-1.2f*(k/d)*(k/d)+.5f*sinf(a*3);int X=cx+(R+k)*c*sq,Y=cy+(R+k)*s;put(X,Y,rp(KP,8,v+(hf((int)(a*30),(int)k+9)>.93f?-1.4f:0),X,Y));}}}
static void bitem(int k,int x,int y){static const u32 bg[7]={0x3a2c26,0x24384a,0x6a4a3a,0x2c5a66,0x4a3a4e,0xb8a078,0x2a4438};for(int j=0;j<26;j++)for(int i=0;i<38;i++)put(x+i,y+j,dk(bg[k],1.12f-.008f*i-.008f*j+.14f*(ns(i*.4f,j*.4f)-.5f)));int cx=x+19;
 if(k==0){for(int i=0;i<4;i++)rect(x,y+5+i*6,38,1,0x241a16);rect(cx-5,y+2,11,5,0x8e4420);rect(cx-5,y+2,11,1,0xf4bc70);kopring(cx,y+14,8,2,1,0);}}
/* threads on the pin board: which finds belong together */
static const u8 SG[7][2]={{0,1},{0,4},{1,2},{2,5},{3,6},{4,6},{5,6}};
#define TRSN 7
/* today's find (1: a copper ring of a hatch), big, on the velvet cushion: x = middle, y = top of the cushion. It lifts itself a little and falls back: tok */
static void treasure_big(int x,int y){float a=fmodf(ot,4.2f),l=a<1.4f?ss(0,1.4f,a):a<1.55f?1-(a-1.4f)/.15f:0,b=a>1.55f&&a<2?.10f*sinf((a-1.55f)*28)*(2-a)*2:0;for(int j=0;j<8;j++)for(int i=-33;i<34;i++)if(((i+j)&1)&&fabsf(i)<33-j*2)put(x+i,y-2+j,0x140a10);
 /* the plate with four screws, a shell of green on it */for(int j=0;j<15;j++)for(int i=-27;i<=27;i++){float v=3.4f-j*.16f-i*.03f+(ns(i*.3f,j*.5f)-.5f)*2;static const u32 KP[8]={0x2a100c,0x5a2414,0x8e4420,0xbe6c30,0xe09648,0xf4bc70,0xfde0a4,0xffffff};u32 c=rp(KP,8,v+(j==0?2:j==14?-1.6f:0),x+i,y-14+j);if(ns(i*.16f+4,j*.3f)>.66f)c=mix(c,0x5aa890,.55f);put(x+i,y-14+j,c);}for(int s=-1;s<2;s+=2){po(x+s*21,y-7,3,3,0xfde0a4,0xbe6c30,0x5a2414);pl(x+s*21-2,y-8,x+s*21+1,y-5,1,0x2a100c);}
 {float Y=y-34+3*(1-l)+b*9;po(x,Y,17,17,0x3a1c30,0x2c1426,0x1e0e1c);kopring(x,Y,20,4.4f,1,0);}rect(x-7,y-17,15,8,0x8e4420);rect(x-7,y-17,15,2,0xfde0a4);rect(x-7,y-10,15,1,0x2a100c);
 if(a>1.55f&&a<2.4f){title("tok",1,x+26,y-58,0xfde0a4,1-(a-1.55f));for(int i=0;i<6;i++){float g=(a-1.55f)*30;pb(x-24+i*9,y-16-g*(.5f+.1f*i),2,2,0xd8c8a8);}}{float g=ot*.8f;int GX=x+20*cosf(g),GY=y-34+20*sinf(g);rect(GX,GY-3,1,7,0xffffff);rect(GX-3,GY,7,1,0xffffff);}}
