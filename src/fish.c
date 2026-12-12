#include "fish.h"
static int clamp(int n,int lo,int hi) { return n<lo?lo:n>hi?hi:n; }
static u32 rnd(struct fish *g) { u32 x=g->rng; x^=x<<13; x^=x>>17; x^=x<<5; return g->rng=x; }
const char *fish_name(int n) { static const char *names[]={"BLUEGILL","BASS","TROUT","GOLDEN KOI"}; return names[clamp(n,0,3)]; }
void fish_init(struct fish *g,u32 seed) { *g=(struct fish){0}; g->rng=seed?seed:1; g->target=225; g->phase=TITLE; }
static void aim(struct fish *g) { g->phase=AIM; g->timer=0; g->wheel=0; g->progress=0; g->tension=0; }
static void lost(struct fish *g) { g->phase=LOST; g->timer=0; g->wheel=0; }
static void catch_fish(struct fish *g) {
    g->phase=CAUGHT; g->wheel=0;
    u32 reward=(u32)(10+g->species*15+g->weight/100);
    g->coins=g->coins>999999u-reward?999999u:g->coins+reward;
    if(g->caught<999999u) g->caught++;
    if((u32)g->weight>g->record) g->record=(u32)g->weight;
    g->dirty=1;
}
void fish_tick(struct fish *g) {
    if(g->phase==PAUSE||g->phase==TITLE||g->phase==TITLE_OPTIONS||g->phase==EXIT) return;
    g->frame++;
    if(g->phase==WAIT && --g->timer<=0) { g->phase=BITE; g->timer=32; }
    else if(g->phase==BITE && --g->timer<=0) lost(g);
    else if(g->phase==REEL) {
        if(--g->timer<=0) { lost(g); return; }
        if(g->frame%4==0) g->tension=clamp(g->tension-2,0,100);
        if(g->frame%13==0) g->tension=clamp(g->tension+2+g->species,0,100);
        if(g->frame%10==0 && g->tension<15) g->progress=clamp(g->progress-2,0,100);
        if(g->tension>=100) lost(g);
    }
}
void fish_center(struct fish *g) {
    switch(g->phase) {
    case TITLE: if(g->choice==0) aim(g); else {g->phase=TITLE_OPTIONS;g->choice=0;g->wheel=0;} break;
    case TITLE_OPTIONS: if(g->choice==0) {g->phase=TITLE;g->choice=0;} else g->phase=EXIT; g->wheel=0; break;
    case AIM: {
        u32 r=rnd(g)%100;
        g->species=r<50?0:r<78?1:r<96?2:3;
        g->weight=150+g->species*300+(int)(rnd(g)%450);
        g->phase=WAIT; g->timer=30+(int)(rnd(g)%90); g->wheel=0; break;
    }
    case BITE: g->phase=REEL; g->timer=400; g->tension=30; g->progress=0; g->wheel=0; break;
    case CAUGHT: case LOST: aim(g); break;
    case PAUSE: if(g->choice==0) g->phase=g->previous; else if(g->choice==1) aim(g); else g->phase=EXIT; g->wheel=0; break;
    default: break;
    }
}
void fish_back(struct fish *g) {
    if(g->phase==EXIT) return;
    if(g->phase==TITLE) g->phase=EXIT;
    else if(g->phase==TITLE_OPTIONS) {g->phase=TITLE;g->choice=0;}
    else if(g->phase==PAUSE) g->phase=g->previous;
    else { g->previous=g->phase; g->phase=PAUSE; g->choice=0; }
    g->wheel=0;
}
void fish_turn(struct fish *g,int steps) {
    steps=clamp(steps,-4,4);
    if((g->phase==TITLE||g->phase==TITLE_OPTIONS)&&steps) g->choice=steps>0?1:0;
    else if(g->phase==AIM) g->target=clamp(g->target+steps*8,130,350);
    else if(g->phase==PAUSE && steps) g->choice=clamp(g->choice+(steps>0?1:-1),0,2);
    else if(g->phase==REEL) {
        while(steps>0 && g->phase==REEL) {
            steps--; g->tension+=5+g->species;
            if(g->tension>=100) { lost(g); break; }
            g->progress=clamp(g->progress+(g->tension>=20&&g->tension<=80?5:2),0,100);
            if(g->progress==100) catch_fish(g);
        }
        while(steps<0 && g->phase==REEL) { steps++; g->tension=clamp(g->tension-8,0,100); }
    }
}
static int num(const char **s) {
    const char *p=*s; while(*p==' ') p++;
    int sign=1,n=0; if(*p=='-') {sign=-1;p++;}
    if(*p<'0'||*p>'9') return 10000;
    while(*p>='0'&&*p<='9') { if(n>999) return 10000; n=n*10+*p++-'0'; }
    *s=p; return n*sign;
}
void fish_input(struct fish *g,const char *s) {
    if(!s[0]||s[1]!=' ') return;
    if(s[0]=='w') {
        const char *p=s+2; int v=num(&p); if(v<-2000||v>2000) return;
        g->wheel-=v; int step=g->wheel/13; g->wheel%=13; fish_turn(g,step); return;
    }
    if(!s[2]||s[3]!=' '||s[2]!='u') return;
    const char *p=s+4; int x=num(&p);
    if(s[0]=='k') { if(x==218) fish_center(g); else if(x==170) fish_back(g); }
    if(s[0]=='t') {
        int y=num(&p); if(x<0||x>=WIDTH||y<0||y>=HEIGHT) return;
        if(g->phase==TITLE) { if(y>=250&&y<305) {g->choice=y>=282;fish_center(g);} }
        else if(g->phase==TITLE_OPTIONS) {if(y>=240&&y<280) {g->choice=x>=WIDTH/2;fish_center(g);} }
        else if(g->phase==PAUSE) { if(y>=115&&y<205) {g->choice=(y-115)/30; fish_center(g);} }
        else if(y>=292 && x>=315) fish_back(g);
        else if(g->phase==REEL) fish_turn(g,x<WIDTH/2?-1:1);
        else if(g->phase==AIM&&y>=85&&y<225) {g->target=clamp(x,130,350); fish_center(g);}
        else fish_center(g);
    }
}
