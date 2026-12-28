// foot.c: Glovia on her own feet, next to him on the ground: 8 poses a row of 72 x 72 RGBA, drawn by her own code (her.h, see bake.sh)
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
int main(int c,char**v){FILE*f=fopen(v[1],"wb");
 for(int r=0;r<12;r++)for(int k=0;k<8;k++){float p=k*3.14159265f/4;ot=p;sit=arm=0;sway=0;armx=1;army=0;
  switch(r){
   case 0:glovia(0,0,-1,0,k==6,0,0);break;       /* stands, to you */
   case 1:glovia(0,0,-1,0,0,0,k&1);break;        /* talks */
   case 2:glovia(0,0,-1,1,0,0,0);break;          /* waves */
   case 3:glovia(p,1,-1,0,0,1,0);break;          /* walks to the right */
   case 4:glovia(p,1,-1,0,0,1,k&1);break;        /* the same, talking */
   case 5:glovia(p,.8f,-1,0,0,0,0);break;        /* walks to you */
   case 6:glovia(p,.8f,.857f,0,0,0,0);break;     /* walks away */
   case 7:glovia(0,0,-1,0,k==6,1,0);break;       /* stands, looks right: at him */
   case 8:glovia(0,0,-1,0,0,1,k&1);break;        /* the same, talking */
   case 9:sit=1;glovia(0,0,-1,0,k==6,0,0);break;  /* sits on the ground */
   case 10:sit=1;glovia(0,0,-1,0,0,0,k&1);break;  /* the same, talking */
   case 11:sit=1;glovia(0,0,-1,0,k==6,1,0);break;} /* sits, looks up at him */
  for(int y=0;y<72;y++)for(int x=0;x<72;x++){u8 q[4]={sp[y][x]>>16,sp[y][x]>>8,sp[y][x],sm[y][x]?255:0};if(!sm[y][x])q[0]=q[1]=q[2]=0;fwrite(q,1,4,f);}}
 fclose(f);return 0;}
