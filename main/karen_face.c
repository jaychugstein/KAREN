// Karen's face. The hair and shoulders are a picture, the rest is drawn so she can talk, blink and give you a look.
#include "gfx.h"
#include "font_t.h"
#include "art_face.h"
int Twn(const char *s,int n){int w=0;for(;*s&&n--;s++){int c=(unsigned char)*s-32;if(c>=0&&c<95)w+=FT_W[c];}return w?w-1:0;}
int Tw(const char *s){return Twn(s,9999);}
int T(const char *s,int x,int y,int c){for(;*s;s++){int k=(unsigned char)*s-32;if(k<0||k>=95)continue;for(int i=0;i<FT_W[k]-1;i++)for(int b=0;b<8;b++)if(FT_COLS[FT_OFF[k]+i]>>b&1)dot(x+i,y+b,c);x+=FT_W[k];}return x;}
int Tm(const char *s,int cx,int y,int c){return T(s,cx-Tw(s)/2,y,c);}
static void eye(int x,int y,int k,int lx,int ly,bool right)
{
    // 9 wide. a thick dark upper lid with a lash at the outer end, and a big dark iris that moves
    if(k==EYE_SHUT){dot(x,y+3,0);line(x+1,y+4,x+7,y+4,0);dot(x+8,y+3,0);dot(right?x+9:x-1,y+2,0);line(x+3,y+5,x+5,y+5,0);return;}
    const int top=k==EYE_WIDE?0:k==EYE_NARROW||k==EYE_SIDE?2:1,bot=k==EYE_WIDE?7:6;
    line(x+1,y+top,x+7,y+top,0);dot(x,y+top+1,0);dot(x+8,y+top+1,0);dot(right?x+9:x-1,y+top,0);dot(right?x+10:x-2,y+top-1,0);
    if(k==EYE_NARROW||k==EYE_SIDE)line(x,y+top+1,x+8,y+top+1,0);
    line(x+2,y+bot,x+6,y+bot,0);
    int ix=x+3+lx;if(ix<x+1)ix=x+1;if(ix>x+5)ix=x+5;int iy=y+top+(k==EYE_WIDE?2:1)+(k==EYE_WIDE?ly:0),ih=k==EYE_WIDE?3:y+bot-iy;box(ix,iy,3,ih,0);if(k!=EYE_NARROW&&k!=EYE_SIDE)dot(ix+(lx<0?0:1),iy+(k==EYE_WIDE?0:1),1);
}
void karen(int X,int Y,const face_t *f)
{
    for(int y=0;y<FACE_H;y++)for(int x=0;x<FACE_W;x++)if(FACE_MASK[y]>>x&1)dot(X+x,Y+y,FACE_ROWS[y]>>x&1);
    const int e=f->eyes,lx=e==EYE_SIDE?2:f->lookx,ey=Y+23;
    eye(X+13,ey,e==EYE_WINK?EYE_NARROW:e,lx,f->looky,false);eye(X+24,ey,e==EYE_WINK?EYE_SHUT:e,lx,f->looky,true);      // a wink: one eye shut, the other one knowing
    // brows: thin and high, she disapproves for a living
    switch(f->brow){
    case BROW_UP: line(X+15,Y+20,X+18,Y+19,0);line(X+18,Y+19,X+21,Y+20,0);line(X+25,Y+19,X+28,Y+18,0);line(X+28,Y+18,X+32,Y+20,0);break;
    case BROW_MAD: line(X+15,Y+20,X+21,Y+23,0);line(X+25,Y+23,X+32,Y+19,0);break;
    case BROW_ONE: line(X+15,Y+22,X+21,Y+22,0);line(X+25,Y+19,X+28,Y+17,0);line(X+28,Y+17,X+32,Y+19,0);break;
    case BROW_SAD: line(X+15,Y+22,X+21,Y+20,0);line(X+25,Y+20,X+32,Y+22,0);break;
    default: line(X+15,Y+21,X+21,Y+21,0);line(X+25,Y+21,X+32,Y+21,0);
    }
    line(X+23,Y+29,X+24,Y+31,0);dot(X+22,Y+32,0);dot(X+23,Y+32,0);      // nose
    const int mx=X+18,my=Y+36;
    switch(f->mouth){
    case MO_SHUT: line(mx,my,mx+9,my,0);line(mx+3,my+2,mx+6,my+2,0);break;
    case MO_A: line(mx+1,my-1,mx+8,my-1,0);box(mx+1,my,8,3,0);line(mx+3,my+3,mx+6,my+3,0);line(mx+3,my,mx+6,my,1);break;
    case MO_O: box(mx+3,my-1,4,4,0);dot(mx+2,my,0);dot(mx+2,my+1,0);dot(mx+7,my,0);dot(mx+7,my+1,0);break;
    case MO_E: box(mx,my-1,10,3,0);line(mx+1,my,mx+8,my,1);break;
    case MO_FROWN: line(mx+1,my+1,mx+2,my,0);line(mx+2,my,mx+7,my,0);line(mx+7,my,mx+8,my+1,0);dot(mx,my+2,0);dot(mx+9,my+2,0);break;
    case MO_GRIN: line(mx,my-2,mx,my-1,0);line(mx+9,my-2,mx+9,my-1,0);box(mx,my-1,10,2,0);line(mx+1,my-1,mx+8,my-1,1);line(mx,my-2,mx+9,my-2,0);line(mx+1,my+1,mx+8,my+1,0);line(mx+3,my+2,mx+6,my+2,0);break;
    case MO_GASP: box(mx+3,my-2,4,6,0);line(mx+2,my-1,mx+2,my+2,0);line(mx+7,my-1,mx+7,my+2,0);line(mx+4,my+2,mx+5,my+2,1);break;
    default: line(mx,my,mx+7,my,0);line(mx+7,my,mx+10,my-2,0);line(mx+3,my+2,mx+6,my+2,0);
    }
}
