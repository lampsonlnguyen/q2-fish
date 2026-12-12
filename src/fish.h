#pragma once
typedef unsigned int u32;
enum { WIDTH=375, HEIGHT=320 };
enum phase { AIM, WAIT, BITE, REEL, CAUGHT, LOST, PAUSE, TITLE, TITLE_OPTIONS, EXIT };
struct fish {
    enum phase phase, previous;
    u32 rng, coins, caught, record, frame;
    int target, timer, tension, progress, species, weight, wheel, choice, dirty, save_failed;
};
void fish_init(struct fish *,u32);
void fish_tick(struct fish *);
void fish_center(struct fish *);
void fish_back(struct fish *);
void fish_turn(struct fish *,int);
void fish_input(struct fish *,const char *);
void fish_set_title(const unsigned short *);
void fish_render(const struct fish *,u32 *,unsigned);
const char *fish_name(int);
