#include "fish.h"
typedef struct {u32 *p;unsigned stride;} canvas;
static void rect(canvas c,int x,int y,int w,int h,u32 color) {
    int x2=x+w,y2=y+h; if(x<0)x=0;if(y<0)y=0;if(x2>WIDTH)x2=WIDTH;if(y2>HEIGHT)y2=HEIGHT;
    for(int i=x;i<x2;i++) for(int j=y;j<y2;j++) c.p[i*c.stride+HEIGHT-1-j]=color;
}
static int absn(int n){return n<0?-n:n;}
static void line(canvas c,int x,int y,int x2,int y2,u32 color) {
    int dx=absn(x2-x),dy=-absn(y2-y),sx=x<x2?1:-1,sy=y<y2?1:-1,e=dx+dy;
    for(;;){rect(c,x,y,1,1,color);if(x==x2&&y==y2)break;int d=2*e;if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}
}
static const unsigned char glyphs[36][7]={
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static void text(canvas c,int x,int y,const char *s,int scale,u32 color) {
    for(;*s;s++,x+=6*scale) {
        int k=*s>='0'&&*s<='9'?*s-'0':*s>='A'&&*s<='Z'?*s-'A'+10:-1;
        if(k>=0) for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(glyphs[k][j]&(16>>i))rect(c,x+i*scale,y+j*scale,scale,scale,color);
        if(*s=='!'){rect(c,x+2*scale,y,scale,5*scale,color);rect(c,x+2*scale,y+6*scale,scale,scale,color);}
    }
}
static void number(canvas c,int x,int y,u32 n,int scale,u32 color) {
    char a[12];int i=10;a[11]=0; do{a[i--]=(char)('0'+n%10);n/=10;}while(n&&i>=0);text(c,x,y,a+i+1,scale,color);
}
static void mountain(canvas c,int x,int y,int w,int h,u32 color) {
    for(int j=0;j<h;j++){int half=w*j/(2*h);rect(c,x-half,y+j,2*half+1,1,color);}
}
static void tree(canvas c,int x,int y,int h,u32 col) {
    rect(c,x-2,y+h-12,4,16,0x674a3b);
    mountain(c,x,y,h*2/3,h*2/3,col);mountain(c,x,y+h/4,h,h*3/4,col);
}
static void fish_sprite(canvas c,int x,int y,u32 col,int dir) {
    rect(c,x-8,y-4,16,8,col);rect(c,x-5,y-6,10,12,col);rect(c,x-10,y-2,20,4,col);
    rect(c,x-dir*12-2,y-6,5,12,col);rect(c,x+dir*5,y-2,2,2,0x12313c);
}
static void bar(canvas c,int x,int y,int val,u32 col) {
    rect(c,x,y,202,12,0xb8d4cf);rect(c,x+1,y+1,200,10,0x183741);rect(c,x+1,y+1,val*2,10,col);
}
static const unsigned short *title_pixels;
void fish_set_title(const unsigned short *p) { title_pixels=p; }
static void title_screen(canvas c,const struct fish *g) {
    const u32 white=0xfff2d8, gold=0xffce62;
    if(g->phase==TITLE_OPTIONS) {
        rect(c,0,0,WIDTH,HEIGHT,0x143b50);
        text(c,116,26,"OPTIONS",3,white);
        text(c,22,78,"CENTRE  CAST OR HOOK",2,white);
        text(c,22,106,"CLOCKWISE  REEL",2,white);
        text(c,22,134,"REVERSE  RELEASE",2,white);
        text(c,22,162,"BACK  PAUSE OR RETURN",2,white);
        text(c,22,202,"RECORD G",2,gold);number(c,145,202,g->record,2,white);
        rect(c,g->choice?190:14,240,170,40,0x3d817d);
        text(c,72,253,"BACK",2,white);text(c,250,253,"EXIT",2,white);
        return;
    }
    if(title_pixels) {
        for(int x=0;x<WIDTH;x++) for(int y=0;y<HEIGHT;y++) {
            unsigned v=title_pixels[y*WIDTH+x],r=(v>>11)&31,b=v&31,gg=(v>>5)&63;
            c.p[x*c.stride+HEIGHT-1-y]=((r<<3|r>>2)<<16)|((gg<<2|gg>>4)<<8)|(b<<3|b>>2);
        }
        if(g->choice) {rect(c,145,282,85,2,gold);rect(c,145,301,85,2,gold);}
        return;
    }
    rect(c,0,0,WIDTH,HEIGHT,0x6c92ce);
    mountain(c,90,62,190,98,0x577b9a);mountain(c,275,54,220,108,0x426a83);
    rect(c,0,156,WIDTH,164,0x216e91);
    for(int i=0;i<18;i++)rect(c,(i*47)%WIDTH,162+(i*17)%80,24,2,0x80c6cc);
    rect(c,0,208,110,12,0xb47b44);rect(c,15,220,8,37,0x845536);
    fish_sprite(c,254,202,gold,-1);
    text(c,34,26,"Q2 FISHING",5,0x132f50);
    text(c,32,24,"Q2 FISHING",5,gold);
    rect(c,60,251,255,29,g->choice?0x15364c:0x386f81);
    text(c,79,258,"CENTRE TO START",2,white);
    rect(c,131,282,113,22,g->choice?0x386f81:0x15364c);
    text(c,146,286,"OPTIONS",2,white);
}
void fish_render(const struct fish *g,u32 *p,unsigned stride) {
    canvas c={p,stride}; const u32 white=0xfff2d8;
    if(g->phase==TITLE||g->phase==TITLE_OPTIONS) { title_screen(c,g); return; }
    rect(c,0,0,WIDTH,140,0x75b7d8);
    rect(c,282,38,30,30,0xffdc9a);rect(c,44,42,40,8,0xf7e6cf);rect(c,54,36,22,8,0xf7e6cf);
    mountain(c,92,43,210,108,0x7294ae);mountain(c,250,30,240,120,0x557e9c);
    mountain(c,250,30,65,33,0xe3f1e9);mountain(c,92,43,60,31,0xd9e7e5);
    rect(c,0,118,WIDTH,27,0x355e58);
    for(int i=0;i<19;i++)tree(c,i*22,88+(i*17)%23,27+(i*7)%21, i%2?0x285b50:0x397b58);
    rect(c,0,138,WIDTH,80,0x428eae);
    rect(c,0,218,WIDTH,74,0x195e73);
    for(int i=0;i<17;i++){int x=(i*79+(int)(g->frame%90))%375;rect(c,x,144+(i*19)%68,20+i%4*7,2,0x7cc0c4);}
    for(int i=0;i<12;i++){int x=(i*47+5)%375;line(c,x,276,x+5,249+i%3*8,0x388b75);line(c,x,276,x-7,258,0x388b75);}
    for(int i=0;i<5;i++){int x=(i*87+(int)(g->frame%375)*(i%2?1:2))%375;fish_sprite(c,x,233+i%3*12,0x17495e,1);}
    rect(c,0,169,101,13,0x99663e);rect(c,0,169,101,3,0xd4a465);
    rect(c,8,181,8,40,0x704c37);rect(c,84,181,8,40,0x704c37);
    rect(c,30,137,27,13,0xa84d38);rect(c,33,150,23,15,0x304863);rect(c,30,165,36,4,0x283744);
    rect(c,32,124,19,14,0xf1bb83);rect(c,28,119,28,7,0xe8b55c);rect(c,34,112,16,8,0xb98543);
    rect(c,49,135,18,6,0xf1bb83);line(c,65,137,91,99,0x5d3828);line(c,91,99,115,91,0xe0b478);
    int bx=g->phase==REEL?g->target-(g->target-112)*g->progress/100:g->target;
    int by=165+(int)(g->frame/4%3);if(g->phase==BITE)by+=5;
    if(g->phase!=AIM&&g->phase!=CAUGHT&&g->phase!=LOST) {line(c,115,91,bx,by,white);rect(c,bx-4,by-4,8,8,white);rect(c,bx-4,by,8,4,0xe85b4a);if(g->phase==REEL)fish_sprite(c,bx,by+13,0xd9ba74,-1);}
    else if(g->phase==AIM){line(c,g->target-8,165,g->target+8,165,white);line(c,g->target,157,g->target,173,white);}
    rect(c,0,0,375,28,0x183642);text(c,8,7,"Q2 FISH",2,white);text(c,136,7,"COINS",1,white);number(c,174,7,g->coins,1,0xffd069);text(c,248,7,"FISH",1,white);number(c,282,7,g->caught,1,white);
    rect(c,0,268,375,52,0x183642);
    if(g->phase==REEL){text(c,8,273,"TENSION",1,white);bar(c,72,271,g->tension,g->tension>80?0xf0664e:g->tension>65?0xf5c74d:0x72cc83);text(c,8,287,"REELED",1,white);bar(c,72,285,g->progress,0x68c9d6);text(c,8,306,"TURN TO REEL OR RELEASE",1,white);}
    else {const char *hint=g->phase==AIM?"TURN TO AIM  CENTRE TO CAST":g->phase==WAIT?"WAIT FOR A BITE":g->phase==BITE?"BITE! PRESS CENTRE":g->phase==CAUGHT?"CENTRE TO FISH AGAIN":g->phase==LOST?"FISH ESCAPED  CENTRE TO RETRY":"PAUSED";text(c,8,278,hint,2,white);}
    text(c,322,306,"MENU",1,white);if(g->save_failed)text(c,8,42,"SAVE ERROR",1,0xffaa87);
    if(g->phase==CAUGHT){rect(c,70,73,235,110,0x153e4a);text(c,104,86,"NICE CATCH!",2,white);fish_sprite(c,187,122,0xffca79,1);text(c,86,145,fish_name(g->species),2,white);number(c,210,166,(u32)g->weight,1,white);text(c,245,166,"G",1,white);}
    if(g->phase==PAUSE){rect(c,80,75,215,145,0x153e4a);text(c,145,90,"PAUSED",2,white);const char *items[]={"RESUME","NEW CAST","EXIT"};for(int i=0;i<3;i++){if(i==g->choice)rect(c,90,115+i*30,195,26,0x3e827d);text(c,105,121+i*30,items[i],2,white);}}
}
