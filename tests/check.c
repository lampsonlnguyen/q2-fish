/* Host gameplay tests: drive the game through its real input parser. */
#include "fish.h"
#include <assert.h>
#include <stdio.h>
static u32 frame[WIDTH * HEIGHT];
static void ticks(struct fish *g, int n) { while (n-- > 0) fish_tick(g); }

/* play the catch meter like a person: reel when the fish is above the bar */
static void autoplay(struct fish *g, int limit) {
    while (g->state == ST_FIGHT && limit-- > 0) {
        float mid = g->bar_pos + g->bar_size / 2.0f;
        if (g->fish_pos > mid - 40 || g->bar_vel < -12) fish_input(g, "w -14"); /* clockwise */
        fish_tick(g);
    }
}

static void wait_bite(struct fish *g) {
    int n = 0;
    while (g->state == ST_WAIT && n++ < 2000) fish_tick(g);
    assert(g->state == ST_BITE);
}

int main(void) {
    struct fish g;
    render_init();
    fish_init(&g, 123);
    assert(g.state == ST_TITLE && species_count >= 8);
    fish_render(&g, frame, HEIGHT); assert(frame[0] != 0);
    /* title menu: wheel to Options and back */
    fish_input(&g, "w -40"); assert(g.title_sel == 1);
    fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "k d 218"); assert(g.wheel_speed == 2);
    fish_input(&g, "k d 218"); fish_input(&g, "k d 218"); assert(g.wheel_speed == 1);
    fish_render(&g, frame, HEIGHT);
    fish_input(&g, "k u 170"); assert(g.state == ST_TITLE);
    fish_input(&g, "w 40"); assert(g.title_sel == 0);
    fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    /* aim with the wheel: clockwise moves the cast to the right */
    int a = g.aim; fish_input(&g, "w -20"); assert(g.aim > a);
    fish_input(&g, "w 2000"); assert(g.aim == 0);
    fish_input(&g, "w -170"); assert(g.aim > 400 && g.aim < 600);
    fish_render(&g, frame, HEIGHT);
    /* cast, wait, bite, fight, catch */
    int caught = 0, escaped = 0;
    for (int round = 0; round < 12; round++) {
        assert(g.state == ST_AIM);
        fish_input(&g, "k d 218"); assert(g.state == ST_CAST);
        ticks(&g, 16); assert(g.state == ST_WAIT);
        fish_render(&g, frame, HEIGHT);
        wait_bite(&g);
        fish_render(&g, frame, HEIGHT);
        fish_input(&g, "k d 218"); fish_input(&g, "k u 218");
        assert(g.state == ST_FIGHT);
        fish_render(&g, frame, HEIGHT);
        autoplay(&g, 30 * 60);
        if (g.state == ST_LANDING) {
            fish_render(&g, frame, HEIGHT);
            fish_input(&g, "k d 218"); assert(g.state == ST_LANDING); /* leap can't be skipped */
            ticks(&g, LAND_TICKS); assert(g.state == ST_CAUGHT);
        }
        assert(g.state == ST_CAUGHT || g.state == ST_ESCAPED);
        fish_render(&g, frame, HEIGHT);
        if (g.state == ST_CAUGHT) {
            caught++;
            const struct species_info *sp = &species_table[g.catch_species];
            assert(g.catch_mm >= sp->min_mm && g.catch_mm <= sp->max_mm);
            assert(g.rec[g.catch_species].count >= 1 && g.dirty);
            assert(g.catch_coins >= sp->value * 6 / 10 - 1 && g.catch_coins <= sp->value * 15 / 10 + sp->value);
            g.dirty = 0;
            ticks(&g, 13);
        } else escaped++, ticks(&g, 9);
        fish_input(&g, "k d 218");
    }
    printf("autoplay: %d caught, %d escaped, %u coins, %d species\n", caught, escaped, g.coins, fish_species_found(&g));
    assert(caught >= 6 && g.total == (unsigned)caught && fish_species_found(&g) >= 1);
    /* doing nothing on the meter loses the fish */
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); fish_input(&g, "k d 218");
    for (int n = 0; n < 30 * 30 && g.state == ST_FIGHT; n++) fish_tick(&g);
    assert(g.state == ST_ESCAPED && g.escape == ESC_LOST);
    ticks(&g, 101); assert(g.state == ST_AIM);
    /* missing the bite */
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); ticks(&g, 40);
    assert(g.state == ST_ESCAPED && g.escape == ESC_SLOW);
    fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    /* striking during a nibble spooks the fish */
    fish_input(&g, "k d 218"); ticks(&g, 16);
    while (g.state == ST_WAIT && g.hooked < 0) fish_tick(&g);
    fish_input(&g, "k d 218"); assert(g.state == ST_ESCAPED && g.escape == ESC_EARLY);
    ticks(&g, 9); fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    /* touch: tap the water to cast, hold to reel */
    fish_input(&g, "t u 225 220"); assert(g.state == ST_CAST);
    ticks(&g, 16); wait_bite(&g); fish_input(&g, "t d 200 200"); assert(g.state == ST_FIGHT);
    fish_input(&g, "t d 200 200"); assert(g.hold); fish_input(&g, "t u 200 200"); assert(!g.hold);
    /* pause freezes the fight; resume continues */
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    int p = g.progress; ticks(&g, 20); assert(g.progress == p);
    fish_render(&g, frame, HEIGHT);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    /* bad input is ignored */
    fish_input(&g, "w"); fish_input(&g, "w x"); fish_input(&g, "t d 9999 1"); fish_input(&g, "k"); fish_input(&g, "");
    /* tackle shop: open from pause, buy with the wheel and Centre */
    fish_input(&g, "k u 170"); fish_input(&g, "w -34"); assert(g.pause_sel == 1);
    fish_input(&g, "k d 218"); assert(g.state == ST_SHOP && g.shop_back == ST_FIGHT);
    fish_render(&g, frame, HEIGHT);
    g.coins = 100;
    fish_input(&g, "k d 218"); assert(g.shop_msg == 2 && g.gear[GEAR_ROD] == 0 && g.coins == 100); /* rod costs 120 */
    fish_input(&g, "w -34"); assert(g.shop_sel == GEAR_REEL);
    fish_input(&g, "k d 218"); assert(g.shop_msg == 1 && g.gear[GEAR_REEL] == 1 && g.coins == 10);
    g.coins = 999999;
    for (int i = 0; i < 6; i++) fish_input(&g, "k d 218");
    assert(g.gear[GEAR_REEL] == GEAR_TIERS - 1 && g.shop_msg == 3);
    fish_render(&g, frame, HEIGHT);
    fish_input(&g, "w -300"); assert(g.shop_sel == GEAR_LINES);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    /* gear changes the game: rod bar size, hook bite window */
    assert(fish_buy(&g, GEAR_ROD) == 1 && fish_buy(&g, GEAR_HOOK) == 1);
    fish_input(&g, "k u 170"); fish_input(&g, "k d 218");
    for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
    ticks(&g, 120); assert(g.state == ST_AIM);
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g);
    assert(g.bite_window == 26 - species_table[g.sh[g.hooked].species].difficulty / 9 + gear_table[GEAR_HOOK][1].stat);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT && g.bar_size == gear_table[GEAR_ROD][1].stat);
    /* touch: tackle-box button opens the shop outside a fight */
    for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
    ticks(&g, 120); assert(g.state == ST_AIM);
    fish_input(&g, "t u 320 12"); assert(g.state == ST_SHOP); fish_input(&g, "k u 170"); assert(g.state == ST_AIM);
    /* tiers are priced in increasing order */
    for (int l = 0; l < GEAR_LINES; l++) for (int t = 1; t < GEAR_TIERS; t++) assert(gear_table[l][t].price > gear_table[l][t - 1].price);
    /* reset progress needs two presses */
    fish_input(&g, "k u 170"); fish_input(&g, "w -68"); fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "w -68"); assert(g.opt_sel == 2);
    fish_input(&g, "k d 218"); assert(g.total > 0 && g.reset_armed);
    fish_input(&g, "k d 218"); assert(g.total == 0 && fish_species_found(&g) == 0 && g.gear[GEAR_ROD] == 0);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    fish_input(&g, "w -300"); assert(g.pause_sel == 4); fish_input(&g, "k d 218"); assert(g.state == ST_EXIT);
    puts("Q2 Fishing gameplay and renderer tests passed");
    return 0;
}
