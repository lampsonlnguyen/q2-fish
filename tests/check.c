#include "fish.h"
#include <assert.h>
#include <stdio.h>
static u32 frame[WIDTH*HEIGHT];
int main(void) {
    struct fish g;fish_init(&g,123);assert(g.phase==TITLE);
    fish_render(&g,frame,HEIGHT);assert(frame[0]!=0);
    static unsigned short art[WIDTH*HEIGHT];art[0]=0xf800;
    fish_set_title(art);fish_render(&g,frame,HEIGHT);assert(frame[HEIGHT-1]==0xff0000);
    fish_set_title(0);
    fish_input(&g,"w -13");assert(g.choice==1);fish_center(&g);assert(g.phase==TITLE_OPTIONS);
    fish_back(&g);assert(g.phase==TITLE&&g.choice==0);
    fish_input(&g,"t u 187 290");assert(g.phase==TITLE_OPTIONS);
    fish_input(&g,"t u 80 260");assert(g.phase==TITLE);
    fish_center(&g);assert(g.phase==AIM);
    fish_input(&g,"w -26");assert(g.target==241);
    fish_input(&g,"k u 218");assert(g.phase==WAIT);
    fish_back(&g);int t=g.timer;fish_tick(&g);assert(g.timer==t);fish_back(&g);
    while(g.phase==WAIT)fish_tick(&g);
    assert(g.phase==BITE);fish_center(&g);assert(g.phase==REEL);
    while(g.phase==REEL){if(g.tension>60)fish_turn(&g,-3);else fish_turn(&g,1);}
    assert(g.phase==CAUGHT&&g.caught==1&&g.coins>0&&g.dirty);
    fish_render(&g,frame,HEIGHT);assert(frame[0]!=0);
    fish_center(&g);fish_center(&g);while(g.phase==WAIT)fish_tick(&g);
    while(g.phase==BITE)fish_tick(&g);
    assert(g.phase==LOST);fish_center(&g);fish_center(&g);while(g.phase==WAIT)fish_tick(&g);
    fish_center(&g);g.tension=99;fish_turn(&g,1);assert(g.phase==LOST);
    fish_back(&g);fish_turn(&g,1);fish_turn(&g,1);fish_center(&g);assert(g.phase==EXIT);
    puts("Fishing gameplay and renderer tests passed");return 0;
}
