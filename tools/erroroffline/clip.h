/* clip.h - music clips on the radio: *.eoclip files, in the app (assets/clips, build.sh puts them in the OPK every day) or put on the card by himself.
 * pipe/clip.py makes one: small MPEG-1 pictures of 240x160, a key picture every second, then the words, then the song as mp3. A clip is the first record of the day on the radio and
 * comes round now and then after that; up on the radio plays it at once. The hut goes on hearing it when he walks away, the picture is found again by the time of the song. */
#define PLM_NO_STDIO
#define PLM_MALLOC(z) cl_get(z)
#define PLM_FREE(p) ((void)(p))
#define PLM_REALLOC(p,z) ((void)(p),(void*)0)
static uint8_t clar[640*1024];static size_t cltop=0;static void*cl_get(size_t z){z=(z+31)&~(size_t)31;if(cltop+z>sizeof clar)return 0;void*p=clar+cltop;cltop+=z;return p;}
#define PL_MPEG_IMPLEMENTATION
/* the compiler of the FunKey makes a wrong pointer in this reader at -O3 (a crash on the third picture), so it gets -O2 */
#if defined(FUNKEY)
#pragma GCC push_options
#pragma GCC optimize("O2","no-tree-vectorize")
#endif
#include "pl_mpeg.h"
#if defined(FUNKEY)
#pragma GCC pop_options
#endif
#define NCLIP 6
typedef struct{unsigned ver,fps,frames,gop,w,h,lines,offl,offi,offv,offa,lena;float len;char title[64];}ClipH; /* after the four letters EOCL; numbers little endian */
typedef struct{float a,b;char s[88];}ClipL;
typedef struct{const uint8_t*d;int n;ClipH h;}Clip;
static Clip clips[NCLIP];static int nclip=0,clg=-1,clf=-1,clw=-1;static plm_video_t*clv=0;static plm_frame_t*clp=0;
static int clip_head(const uint8_t*d,int n,ClipH*h){if(n<(int)sizeof*h+4||memcmp(d,"EOCL",4))return 0;memcpy(h,d+4,sizeof*h);unsigned z_=n;if(h->ver!=1||h->w!=240||h->h!=160||!h->gop||!h->fps||!h->frames||h->lines>400||h->offl>z_||h->lines*sizeof(ClipL)>z_-h->offl||h->offi>z_||(h->frames/h->gop+2)*4ull>z_-h->offi||h->offa>z_||h->lena>z_-h->offa||!(h->len>1&&h->len<3600))return 0;h->title[63]=0;return 1;}
static int clipadd(const uint8_t*d,int n){ClipH h;if(nclip>=NCLIP||!clip_head(d,n,&h))return 0;clips[nclip].d=d;clips[nclip].n=n;clips[nclip].h=h;nclip++;return 1;}
static unsigned clip_u(const uint8_t*p){unsigned v;memcpy(&v,p,4);return v;}
/* the picture at t seconds, at row y0 */
static int clippic(int c,float t,int y0){Clip*C=&clips[c];int f=t*C->h.fps;if(f<0)f=0;if(f>=(int)C->h.frames)f=C->h.frames-1;int g=f/C->h.gop,k=f%C->h.gop;
 if(c!=clw||g!=clg||k<clf){unsigned a=clip_u(C->d+C->h.offi+g*4),b=clip_u(C->d+C->h.offi+g*4+4);clw=c;clg=g;clf=-1;clp=0;clv=0;if(b<=a||C->h.offv+(size_t)b>(size_t)C->n)return 0;cltop=0;
  uint8_t*m=cl_get(b-a);if(!m)return 0;memcpy(m,C->d+C->h.offv+a,b-a);plm_buffer_t*B=plm_buffer_create_with_memory(m,b-a,0); /* a copy: the reader shifts what it has read */
  clv=B?plm_video_create_with_buffer(B,0):0;if(!clv)return 0;plm_video_set_no_delay(clv,1);if(plm_video_get_width(clv)!=240||plm_video_get_height(clv)!=160){clv=0;return 0;}}
 while(clv&&clf<k){plm_frame_t*q=plm_video_decode(clv);clf++;if(!q){clf=k;break;}clp=q;}
 if(!clp)return 0;const uint8_t*Y=clp->y.data,*U=clp->cr.data,*V=clp->cb.data;int sy=clp->y.width,sc=clp->cr.width;
 for(int y=0;y<160;y++){u8*o=fb[y0+y][0];const uint8_t*p=Y+y*sy,*u=U+(y>>1)*sc,*v=V+(y>>1)*sc;for(int x=0;x<240;x+=2){int r=*u++-128,b=*v++-128,R=(r*104597)>>16,G=(b*25674+r*53278)>>16,B=(b*132201)>>16;for(int i=0;i<2;i++,o+=3){int l=((*p++-16)*76309)>>16,a_=l+R,g_=l-G,b_=l+B;o[0]=a_<0?0:a_>255?255:a_;o[1]=g_<0?0:g_>255?255:g_;o[2]=b_<0?0:b_>255?255:b_;}}}
 return 1;}
static const char*clipline(int c,float t){Clip*C=&clips[c];static ClipL l;for(unsigned i=0;i<C->h.lines;i++){memcpy(&l,C->d+C->h.offl+i*sizeof l,sizeof l);l.s[87]=0;if(t>=l.a&&t<l.b)return l.s;}return 0;}
