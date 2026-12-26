#include <time.h>
#define daylight daylight_
#define main main_
#include "app.c"
#undef main
static double nw(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
int main(void){FILE*g=fopen("/tmp/data.bin","rb");fread(blob,1,D_LEN,g);fclose(g);double a=nw();init();printf("init %.0f\n",nw()-a);
start();for(int i=0;i<40;i++)tick(.03f,-1);a=nw();for(int i=0;i<200;i++)tick(.03f,-1);printf("hut %.2f\n",(nw()-a)/200);
for(int k=0;k<N;k++){start();for(int i=0;i<9;i++)tick(.03f,-1);openapp(k);iris=1;next=-2;float L=k==4?60:k==5?17:k==8?54:k==9?DTOT-1:k==13?RTOT-1:10;if(k==13){iv=0;double b=nw();int n=0;while(iv>=0&&n<400){tick(.05f,-1);n++;}printf("intro %.2f\n",(nw()-b)/n);iv=-1;}
 double mx=0;a=nw();for(int i=0;i<120;i++){double b=nw();dkey=9;tick(.03f,L*i/120);b=nw()-b;if(b>mx)mx=b;}printf("%d %-20s %.2f max %.2f\n",k,ON_[k],(nw()-a)/120,mx);}
return 0;}
