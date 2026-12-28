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
#define R 9
int main(int c,char**v){FILE*f=fopen(v[1],"wb");
 for(int r=0;r<R;r++)for(int k=0;k<8;k++){ot=k*3.14159265f/4;sit=arm=0;sway=0;armx=1;army=0;ncap=0;
  switch(r){
   case 0:glovia(0,0,-1,0,0,0,0);break;            /* front */
   case 1:glovia(0,0,-1,0,1,0,0);break;            /* front, eyes shut */
   case 2:glovia(0,0,-1,0,0,0,1);break;            /* front, talking */
   case 3:glovia(0,1,-1,0,0,1,0);break;            /* to the right */
   case 4:glovia(0,1,-1,0,0,1,1);break;            /* to the right, talking */
   case 5:glovia(0,0,.25f,0,0,0,0);break;          /* from behind */
   case 6:glovia(0,0,-1,1,0,0,0);break;            /* waves */
   case 7:arm=1;glovia(0,0,-1,0,0,0,k&1);break;    /* both arms up */
   case 8:arm=6;armx=.75f;army=.5f;glovia(0,0,-1,0,0,0,k&1);break; /* points */
  }
  for(int y=0;y<72;y++)for(int x=0;x<72;x++){u8 p[4]={sp[y][x]>>16,sp[y][x]>>8,sp[y][x],sm[y][x]?255:0};if(!sm[y][x])p[0]=p[1]=p[2]=0;fwrite(p,1,4,f);}}
 fclose(f);return 0;}
