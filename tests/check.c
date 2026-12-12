/* Host gameplay tests: drive the game through its real input parser. */
#include "fish.h"
#include <assert.h>
#include <stdio.h>
/* answer a quick-time event the way a decent player would; 1 if one is running */
static int play_qte(struct fish *g) {
    switch (g->qte) {
    case QTE_JUMP: { int r = fish_jump_ring(g); if (r <= (JUMP_PERFECT_LO + JUMP_PERFECT_HI) / 2) fish_input(g, "k d 218"); break; }
    case QTE_RUN: fish_input(g, "w 4"); break;            /* ease off, give line */
    case QTE_SPRINT: fish_input(g, "w -12"); break;
    case QTE_MASH: if (g->frame % 2 == 0) fish_input(g, "k d 218"); break;
    default: return 0;
    }
    return 1;
}
static u32 frame[WIDTH * HEIGHT];
static void ticks(struct fish *g, int n) { while (n-- > 0) fish_tick(g); }
static void render(struct fish *g) { fish_render(g, frame, HEIGHT); }

/* play the catch meter like a person: reel when the fish is above the bar */
static void autoplay(struct fish *g, int limit) {
    while (g->state == ST_FIGHT && limit-- > 0) {
        float mid = g->bar_pos + g->bar_size / 2.0f;
        if (!play_qte(g) && (g->fish_pos > mid - 40 || g->bar_vel < -12)) fish_input(g, "w -14"); /* clockwise */
        fish_tick(g);
    }
}

static void wait_bite(struct fish *g) {
    int n = 0;
    while (g->state == ST_WAIT && n++ < 3000) fish_tick(g);
    assert(g->state == ST_BITE);
}

/* one full cast; returns 1 on a catch */
static int fish_once(struct fish *g) {
    assert(g->state == ST_AIM);
    fish_input(g, "k d 218"); assert(g->state == ST_CAST);
    ticks(g, 16); assert(g->state == ST_WAIT);
    wait_bite(g);
    assert(species_table[g->sh[g->hooked].species].habitat == g->scene);
    fish_input(g, "k d 218"); fish_input(g, "k u 218"); assert(g->state == ST_FIGHT);
    render(g);
    autoplay(g, 30 * 90);
    if (g->state == ST_LANDING) {
        render(g);
        fish_input(g, "k d 218"); assert(g->state == ST_LANDING); /* the leap can't be skipped */
        ticks(g, LAND_TICKS); assert(g->state == ST_CAUGHT);
        render(g);
        const struct species_info *sp = &species_table[g->catch_species];
        assert(sp->habitat == g->scene);
        assert(g->catch_mm >= sp->min_mm && g->catch_mm <= sp->max_mm);
        assert(g->catch_coins >= sp->value * 6 / 10 - 1 && g->catch_coins <= sp->value * 15 / 10 + sp->value);
        ticks(g, 13); fish_input(g, "k d 218"); assert(g->state == ST_AIM);
        return 1;
    }
    assert(g->state == ST_ESCAPED);
    ticks(g, 9); fish_input(g, "k d 218"); assert(g->state == ST_AIM);
    return 0;
}

int main(void) {
    struct fish g;
    render_init();
    fish_init(&g, 123);
    assert(g.state == ST_TITLE && species_count >= 45 && species_count <= MAX_SPECIES);
    /* catalogue sanity: every location has fish of several shadow sizes */
    for (int h = 0; h < HABITAT_COUNT; h++) {
        int total, sizes = 0, seen[9] = {0};
        fish_habitat_found(&g, h, &total);
        assert(total >= 12);
        for (int i = 0; i < species_count; i++)
            if (species_table[i].habitat == h && !seen[species_table[i].shadow]++) sizes++;
        assert(sizes >= 5);
    }
    for (int i = 0; i < species_count; i++) {      /* Fishpedia lists every fish once */
        int hits = 0;
        for (int k = 0; k < species_count; k++) hits += fish_dex_order(k) == i;
        assert(hits == 1);
    }
    render(&g); assert(frame[0] != 0);
    /* title menu: wheel to Options and back */
    fish_input(&g, "w -40"); assert(g.title_sel == 1);
    fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "k d 218"); assert(g.wheel_speed == 2);
    fish_input(&g, "k d 218"); fish_input(&g, "k d 218"); assert(g.wheel_speed == 1);
    render(&g);
    fish_input(&g, "k u 170"); assert(g.state == ST_TITLE);
    fish_input(&g, "w 40"); assert(g.title_sel == 0);
    /* Start opens Travel; locked spots refuse */
    fish_input(&g, "k d 218"); assert(g.state == ST_TRAVEL && g.travel_sel == 0);
    render(&g);
    fish_input(&g, "w -40"); assert(g.travel_sel == 1);
    fish_input(&g, "k d 218"); assert(g.state == ST_TRAVEL && g.travel_msg_t == 0); /* river locked */
    render(&g);
    fish_input(&g, "k u 170"); assert(g.state == ST_TITLE);
    fish_input(&g, "k d 218"); fish_input(&g, "k d 218"); assert(g.state == ST_AIM && g.scene == SCENE_LAKE);
    /* aim with the wheel: clockwise moves the cast to the right */
    int a = g.aim; fish_input(&g, "w -20"); assert(g.aim > a);
    fish_input(&g, "w 2000"); assert(g.aim == 0);
    fish_input(&g, "w -170"); assert(g.aim > 400 && g.aim < 600);
    render(&g);
    /* touch and the music keys do nothing */
    fish_input(&g, "t u 225 220"); fish_input(&g, "t d 200 200"); fish_input(&g, "k d 171"); fish_input(&g, "k u 171");
    fish_input(&g, "k d 222"); fish_input(&g, "k u 223"); assert(g.state == ST_AIM);
    /* fish the lake until the river opens */
    int caught = 0, casts = 0;
    while (!fish_scene_unlocked(&g, SCENE_RIVER) && casts++ < 200) caught += fish_once(&g);
    printf("lake: %d caught in %d casts, %u coins, %d species\n", caught, casts, g.coins, fish_species_found(&g));
    assert(fish_scene_unlocked(&g, SCENE_RIVER) && g.total == (unsigned)caught);
    /* travel from the pause menu */
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    fish_input(&g, "w -102"); assert(g.pause_sel == PAUSE_TRAVEL);
    fish_input(&g, "k d 218"); assert(g.state == ST_TRAVEL);
    fish_input(&g, "w -34"); fish_input(&g, "k d 218"); assert(g.state == ST_AIM && g.scene == SCENE_RIVER && g.dirty);
    render(&g);
    for (int i = 0; i < 6; i++) fish_once(&g);
    /* doing nothing on the meter loses the fish */
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); fish_input(&g, "k d 218");
    for (int n = 0; n < 30 * 30 && g.state == ST_FIGHT; n++) fish_tick(&g);
    assert(g.state == ST_ESCAPED && g.escape == ESC_LOST);
    ticks(&g, 101); assert(g.state == ST_AIM);
    /* missing the bite */
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); ticks(&g, 60);
    assert(g.state == ST_ESCAPED && g.escape == ESC_SLOW);
    ticks(&g, 9); fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    /* striking during a nibble spooks the fish */
    fish_input(&g, "k d 218"); ticks(&g, 16);
    while (g.state == ST_WAIT && g.hooked < 0) fish_tick(&g);
    fish_input(&g, "k d 218"); assert(g.state == ST_ESCAPED && g.escape == ESC_EARLY);
    ticks(&g, 9); fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    /* pause freezes the fight; resume continues */
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    int p = g.progress; ticks(&g, 20); assert(g.progress == p);
    render(&g);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    /* Fishpedia: browse with the wheel, Centre or Return closes */
    fish_input(&g, "k u 170"); fish_input(&g, "w -34"); assert(g.pause_sel == PAUSE_DEX);
    fish_input(&g, "k d 218"); assert(g.state == ST_DEX);
    render(&g);
    fish_input(&g, "w -60"); assert(g.dex_sel == 3);
    for (int i = 0; i < 4; i++) fish_input(&g, "w -4000");
    assert(g.dex_sel == species_count - 1);
    render(&g);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    /* tackle shop */
    fish_input(&g, "w -34"); assert(g.pause_sel == PAUSE_SHOP);
    fish_input(&g, "k d 218"); assert(g.state == ST_SHOP && g.shop_back == ST_FIGHT);
    render(&g);
    g.coins = 100;
    fish_input(&g, "k d 218"); assert(g.shop_msg == 2 && g.gear[GEAR_ROD] == 0 && g.coins == 100);
    fish_input(&g, "w -34"); assert(g.shop_sel == GEAR_REEL);
    fish_input(&g, "k d 218"); assert(g.shop_msg == 1 && g.gear[GEAR_REEL] == 1 && g.coins == 10);
    g.coins = 999999;
    for (int i = 0; i < 6; i++) fish_input(&g, "k d 218");
    assert(g.gear[GEAR_REEL] == GEAR_TIERS - 1 && g.shop_msg == 3);
    fish_input(&g, "w -300"); assert(g.shop_sel == GEAR_LINES);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
    ticks(&g, 120); if (g.state != ST_AIM) { ticks(&g, LAND_TICKS + 20); fish_input(&g, "k d 218"); }
    assert(g.state == ST_AIM);
    /* gear changes the game: rod bar size, hook bite window */
    assert(fish_buy(&g, GEAR_ROD) == 1 && fish_buy(&g, GEAR_HOOK) == 1);
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g);
    assert(g.bite_window == 26 - species_table[g.sh[g.hooked].species].difficulty / 9 + gear_table[GEAR_HOOK][1].stat);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT && g.bar_size == gear_table[GEAR_ROD][1].stat);
    for (int l = 0; l < GEAR_LINES; l++) for (int t = 1; t < GEAR_TIERS; t++) assert(gear_table[l][t].price > gear_table[l][t - 1].price);
    /* the sea opens later and has its own fish */
    g.coins = 0;
    for (int i = 0; i < species_count && !fish_scene_unlocked(&g, SCENE_SEA); i++) if (species_table[i].habitat != HABITAT_SEA) g.rec[i].count = 1;
    assert(fish_scene_unlocked(&g, SCENE_SEA));
    fish_input(&g, "k u 170"); for (int i = 0; i < PAUSE_TRAVEL; i++) fish_input(&g, "w -34");
    fish_input(&g, "k d 218"); fish_input(&g, "w -200"); assert(g.travel_sel == SCENE_SEA);
    render(&g);
    fish_input(&g, "k d 218"); assert(g.scene == SCENE_SEA && g.state == ST_AIM);
    render(&g);
    for (int i = 0; i < 4; i++) fish_once(&g);
    /* bad input is ignored */
    fish_input(&g, "w"); fish_input(&g, "w x"); fish_input(&g, "k"); fish_input(&g, ""); fish_input(&g, "k d"); fish_input(&g, "q d 218");
    /* reset progress needs two presses, and sends you back to the lake */
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "w -136"); assert(g.pause_sel == PAUSE_OPTIONS);
    fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "w -68"); assert(g.opt_sel == 2);
    fish_input(&g, "k d 218"); assert(g.total > 0 && g.reset_armed);
    fish_input(&g, "k d 218"); assert(g.total == 0 && fish_species_found(&g) == 0 && g.gear[GEAR_ROD] == 0 && g.scene == 0);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    fish_input(&g, "w -300"); assert(g.pause_sel == PAUSE_TITLE);
    fish_input(&g, "k d 218"); assert(g.state == ST_TITLE);
    fish_input(&g, "k u 170"); assert(g.state == ST_EXIT);
    puts("Q2 Fishing gameplay and renderer tests passed");
    return 0;
}
