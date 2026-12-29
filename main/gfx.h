// Lucky Little Lottery: drawing, ported from the preview (same fonts, same rounded cards)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define VW 128
#define VH 64
extern uint8_t fb[1024];
void cls(void);
void clip_on(int x,int y,int w,int h);
void clip_off(void);
void box(int x,int y,int w,int h,int c);
void dot(int x,int y,int c);
void line(int x0,int y0,int x1,int y1,int c);
int  J(const char *s,int x,int y,int c,int k);   // Jersey 10, k = scale; returns x after the text
int  S(const char *s,int x,int y,int c);         // Tiny5
int  Jw(const char *s,int k);
int  Sw(const char *s);
int  Jm(const char *s,int y,int c,int k);
int  Sm(const char *s,int y,int c);
int  Jr(const char *s,int x,int y,int c,int k);
int  Sr(const char *s,int x,int y,int c);
void card(int x,int y,int w,int h,int fill,int c);
void sel1(int x,int y,int w,int h);
int  mono(const char *s,int x,int y,int c,int cur);
void title(const char *s,const char *step);
void sig(int x,int y,int n,int c);

#ifdef GFX_LOG
typedef struct{char k;int x0,y0,x1,y1;char s[40];}gfx_item_t;extern gfx_item_t gfx_log[256];extern int gfx_n;
#endif

// the talking font
int  T(const char *s,int x,int y,int c);
int  Tw(const char *s);
int  Twn(const char *s,int n);
int  Tm(const char *s,int cx,int y,int c);
// Karen herself
typedef struct{int8_t lookx,looky;uint8_t eyes,brow,mouth,hand;}face_t;
enum{EYE_OPEN,EYE_SHUT,EYE_NARROW,EYE_WIDE,EYE_SIDE,EYE_WINK}; enum{BROW_FLAT,BROW_UP,BROW_MAD,BROW_ONE,BROW_SAD}; enum{MO_SMIRK,MO_SHUT,MO_A,MO_O,MO_E,MO_FROWN,MO_GRIN,MO_GASP};
void karen(int x,int y,const face_t *f);
