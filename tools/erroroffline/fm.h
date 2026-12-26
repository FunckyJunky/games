/* fm.h - the FunKey's libm is broken (sin, floor, exp, pow, lround): every bit of maths the app uses is here.
 * Only sqrtf (one VFP instruction) and fabsf (a compiler builtin) are taken from outside. */
#ifndef FM_H
#define FM_H
#include <math.h>
#include <stdint.h>
static float fm_sin[1026];
static inline float fm_floor(float x){int i=(int)x;return (float)(i-(x<(float)i));}
static inline int fm_fi(float x){int i=(int)x;return i-(x<(float)i);}
static void fm_init(void){double s=0,c=1,a=6.283185307179586/1024,a2=a*a,ds=a*(1-a2/6*(1-a2/20)),dc=1-a2/2*(1-a2/12*(1-a2/30));for(int i=0;i<1026;i++){fm_sin[i]=(float)s;double t=s*dc+c*ds;c=c*dc-s*ds;s=t;}}
static inline float fm_sn(float a){float p=a*162.97466f;int i=fm_fi(p);float f=p-(float)i;i&=1023;return fm_sin[i]+(fm_sin[i+1]-fm_sin[i])*f;}
static inline float fm_exp(float x){if(x<-87)return 0;if(x>88)x=88;float y=x*1.44269504f;int n=fm_fi(y);float f=(y-(float)n)*.69314718f;float p=1+f*(1+f*(.5f+f*(.16666667f+f*(.04166667f+f*(.00833333f+f*.00138889f)))));union{float f;int32_t i;}u;u.f=p;u.i+=n<<23;return u.f;}
static inline float fm_log(float x){if(x<=1e-30f)return -69;union{float f;int32_t i;}u;u.f=x;int e=((u.i>>23)&255)-127;u.i=(u.i&0x7fffff)|0x3f800000;float m=u.f;if(m>1.41421356f){m*=.5f;e++;}float z=(m-1)/(m+1),q=z*z;return 2*z*(1+q*(.33333333f+q*(.2f+q*(.14285714f+q*.11111111f))))+(float)e*.69314718f;}
static inline float fm_pow(float a,float b){if(__builtin_constant_p(b)){if(b==2)return a*a;if(b==3)return a*a*a;if(b==.5f)return __builtin_sqrtf(a);if(b==1.5f)return a*__builtin_sqrtf(a);}if(b==2)return a*a;if(b==3)return a*a*a;return a<=0?0:fm_exp(b*fm_log(a));}
static inline float fm_mod(float a,float b){int n=(int)(a/b);float r=a-(float)n*b;return r;}
static inline double fm_modd(double a,double b){long long n=(long long)(a/b);return a-(double)n*b;}
static inline float fm_round(float x){return x<0?-(float)(int)(.5f-x):(float)(int)(x+.5f);}
static inline float fm_min(float a,float b){return a<b?a:b;}
static inline float fm_max(float a,float b){return a>b?a:b;}
static inline float fm_atan(float x){float s=1,k=0;if(x<0){x=-x;s=-1;}if(x>1){x=1/x;k=1.57079633f;}float z=x*x,r=x*(.99997726f+z*(-.33262347f+z*(.19354346f+z*(-.11643287f+z*(.05265332f-z*.01172120f)))));return s*(k>0?k-r:r);}
static inline float fm_atan2(float y,float x){if(x==0)return y>0?1.57079633f:y<0?-1.57079633f:0;float r=fm_atan(y/x);return x>0?r:y>=0?r+3.14159265f:r-3.14159265f;}
static inline float fm_asin(float x){if(x>=1)return 1.57079633f;if(x<=-1)return -1.57079633f;return fm_atan2(x,__builtin_sqrtf(1-x*x));}
#undef sinf
#undef cosf
#define sinf(x) fm_sn(x)
#define cosf(x) fm_sn((x)+1.57079633f)
#define tanf(x) (fm_sn(x)/fm_sn((x)+1.57079633f))
#define floorf(x) fm_floor(x)
#define expf(x) fm_exp(x)
#define powf(a,b) fm_pow(a,b)
#define fmodf(a,b) fm_mod(a,b)
#define fmod(a,b) fm_modd(a,b)
#define roundf(x) fm_round(x)
#define fminf(a,b) fm_min(a,b)
#define fmaxf(a,b) fm_max(a,b)
#define atan2f(a,b) fm_atan2(a,b)
#define asinf(x) fm_asin(x)
#define acosf(x) (1.57079633f-fm_asin(x))
#undef fabsf
#define fabsf(x) __builtin_fabsf(x)
#endif
