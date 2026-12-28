#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
typedef unsigned u32; typedef unsigned char u8;
static float cl(float x,float a,float b){return x<a?a:x>b?b:x;}
static u32 mk(float r,float g,float b){return ((u32)cl(r,0,255)<<16)|((u32)cl(g,0,255)<<8)|(u32)cl(b,0,255);}
static u32 dk(u32 c,float k){return mk(((c>>16)&255)*k,((c>>8)&255)*k,(c&255)*k);}
static u32 mix(u32 a,u32 b,float t){return mk(((a>>16)&255)*(1-t)+((b>>16)&255)*t,((a>>8)&255)*(1-t)+((b>>8)&255)*t,(a&255)*(1-t)+(b&255)*t);}
static float ot=0;static int ncap=0;
#include "her.h"
#include "harmen.h"

int main(int c,char**v){FILE*f=fopen(v[1],"wb");for(int r=0;r<3;r++)for(int k=0;k<8;k++){ot=k*3.14159265f/4;int go=r==2,st=go?k>>1&1:0;harmen(r==1&&k&1,r==0&&k==6,0,go?.6f*sinf(ot*2):0);
 u32 o[72][72];u8 m[72][72];memset(m,0,sizeof m);int up=go&&st;for(int y=0;y<72;y++)for(int x=0;x<72;x++)if(sm[y][x]&&y-up>=0){o[y-up][x]=sp[y][x];m[y-up][x]=1;}
 #define B_(X,Y,w,h,c) for(int j=0;j<h;j++)for(int i=0;i<w;i++)if((Y)+j<72&&!m[(Y)+j][(X)+i]){o[(Y)+j][(X)+i]=c;m[(Y)+j][(X)+i]=1;}
 for(int s=0;s<2;s++){int X=28+s*9,l=go&&st==s?2:0;B_(X-1,65-l,9,1,0x4a3830);B_(X-1,65-l,9,5,0x1c1418);B_(X,54-l,1,12,0x44506a);B_(X,54-l,7,12,0x2a3448);}
 for(int y=0;y<72;y++)for(int x=0;x<72;x++){u8 p[4]={0,0,0,0};if(m[y][x]){p[0]=o[y][x]>>16;p[1]=o[y][x]>>8;p[2]=o[y][x];p[3]=255;}fwrite(p,1,4,f);}}return 0;}
