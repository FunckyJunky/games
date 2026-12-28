/* kijk.c - the preview on error.blue/glovia: the screen of the FunKey S as it looks there now, letter for letter: the same C as in the OPK of this day (tools/erroroffline/app.c, not the phone's
 * ONLINE one), started from his own save. It is a picture that lives, not the game: no sound, no buttons.  Built with every day by tools/erroroffline/pipe/online.sh (tools/glovia/build.sh). */
#include "../erroroffline/app.c"
#include "../erroroffline/state.h"
#include "font.h"
static char io_[12000];
EXP(txt) char*txt(void){return io_;}
EXP(txtn) int txtn(void){return sizeof io_;}
/* day since 1 January 2000, minute of the day, n letters of the save in txt() */
EXP(kijk) void kijk(int day,float minute,int n){memcpy(blob+D_FONT,FONT_,sizeof FONT_);init();if(n>0&&n<(int)sizeof io_){FILE*f=fmemopen(io_,n,"r");if(f){state_read(f);fclose(f);}}
 long now=(long)day*1440+(long)minute,g=lastmin>=0?now-lastmin:-1;if(g<0&&lastmin>=0)g=0;if(g>1000000)g=1000000;today(day,minute,(int)g);bgp=1;opening();}
/* the screen, with the colours the FunKey has (5, 6 and 5 bits) */
EXP(beeld) u8*beeld(float dt){tick(dt,-1);sound();chat();u8*p=frame_();for(int i=0;i<W*H*4;i+=4){p[i]=(p[i]&0xf8)|p[i]>>5;p[i+1]=(p[i+1]&0xfc)|p[i+1]>>6;p[i+2]=(p[i+2]&0xf8)|p[i+2]>>5;}return p;}
/* only her, twice as big, for choosing clothes: 100 x 170 of the frame, from the left upper corner */
EXP(pas) u8*pas(float t,float dt){ot+=dt;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=((x-50)*(x-50)*1.4f+(y-76)*(y-76))/3400.f;put(x,y,y>146?rp(BRK,7,3.2f-(y-146)*.05f+(ns(x*.09f,y*.8f)-.5f),x,y):rp(BRK,7,1.0f+3.0f*expf(-d)+((y%15)==0?-1:0),x,y));}
 for(int j=-5;j<=5;j++)for(int i=-26;i<=26;i++)if(i*i/676.f+j*j/25.f<1&&((i+j)&1))put(50+i,156+j,0x1a1018);
 float c=fmodf(t,6);sit=arm=0;ncap=0;sway=.5f*sinf(ot*1.4f);glovia(0,0,c>3.6f&&c<5.1f?(c-3.6f)/1.5f:-1,c<1.4f&&t<2,fmodf(ot,3.7f)<.13f,0,0);sway=0;blit(50-72,156-132,2,0,0,0);return frame_();}
/* only her, on nothing (72 x 72, with alpha), for the corner of error.blue/logbook. k: 0 stands, 1 reads a little book, 2 points to the right, 3 sits, 4 sits and reads, 5 a finger at her chin */
static u8 pop_[72*72*4];
EXP(pop) u8*pop(int k,float dt){ot+=dt;sit=k==3||k==4;arm=k==1||k==4?3:k==2?6:k==5?7:0;armx=1;army=-.12f;ncap=0;sway=.5f*sinf(ot*1.4f);glovia(0,0,-1,0,fmodf(ot,3.7f)<.13f,0,0);sway=0;
 if(arm==3){int y=sit?53:44;for(int j=0;j<7;j++)for(int i=-6;i<=6;i++)sp1(36+i,y+j-(i<0?-i:i)/4,j==6||i==-6||i==6?0x24505a:i==0?0x173a42:0x2f6a74);}
 arm=sit=0;for(int j=0;j<72;j++)for(int i=0;i<72;i++){u8*p=pop_+(j*72+i)*4;u32 c=sp[j][i];p[0]=c>>16;p[1]=c>>8;p[2]=c;p[3]=sm[j][i]?255:0;}return pop_;}
