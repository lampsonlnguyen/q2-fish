/* Host gameplay tests: drive the game through its real input parser. */
#include "fish.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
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
    assert((species_table[g->sh[g->hooked].species].habitat_mask & (1u << g->scene)));
    fish_input(g, "k d 218"); fish_input(g, "k u 218"); assert(g->state == ST_FIGHT);
    render(g);
    autoplay(g, 30 * 90);
    if (g->state == ST_LANDING) {
        render(g);
        fish_input(g, "k d 218"); assert(g->state == ST_LANDING); /* the leap can't be skipped */
        ticks(g, LAND_TICKS); assert(g->state == ST_CAUGHT);
        render(g);
        const struct species_info *sp = &species_table[g->catch_species];
        assert((sp->habitat_mask & (1u << g->scene)));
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
    assert(g.lures[0] == 5 && g.rod_dur == rod_durability[0]);
    for (int i = 0; i < species_count; i++) assert(species_table[i].bait);
    /* Appended catch records must not shift existing save indices. */
    assert(species_count == 160 && MAX_SPECIES == 256 && SCENE_COUNT == 5);
    for (int i = 88; i < species_count; i++) {
        assert(species_table[i].sprite->w && species_table[i].sprite->h);
        assert(species_table[i].habitat_mask & (1u << species_table[i].habitat));
        assert(species_table[i].min_mm <= species_table[i].max_mm);
    }
    assert(species_table[88].habitat_mask & (1u << HABITAT_SWAMP));
    assert(species_table[127].habitat == HABITAT_SEA);
    assert(!strcmp(species_table[118].id, "NESSY"));
    assert(!strcmp(species_table[44].id, "TUNA"));
    assert(species_table[118].rarity == 4 && species_table[118].weight == 0);
    assert(species_table[118].habitat_mask == (1u << HABITAT_LAKE));
    assert(species_table[118].shadow == SHADOW_MASSIVE);
    /* Sample unboosted lake spawns with deterministic, dispersed seeds.
       Nessy must occur but less often than every other eligible lake catch. */
    {
        unsigned seed = 13579u, counts[MAX_SPECIES] = {0};
        struct fish sample;
        for (int k = 0; k < 50000; k++) {
            seed = seed * 1664525u + 1013904223u;
            fish_init(&sample, seed);
            int nessy = 0;
            for (int j = 0; j < MAX_SHADOWS; j++) {
                if (sample.sh[j].mode == SH_EMPTY) continue;
                int si = sample.sh[j].species;
                counts[si]++;
                nessy += si == 118;
            }
            assert(nessy <= 1);
        }
        assert(counts[118] > 0);
        for (int i = 0; i < species_count; i++)
            if (i != 118 && (species_table[i].habitat_mask & (1u << HABITAT_LAKE)))
                assert(counts[118] < counts[i]);
        printf("Nessy: %u of 150000 initial lake shadows\n", counts[118]);
    }
    { struct fish old = {0};
      old.rec[44] = (struct record){5, 1700};
      old.rec[118] = (struct record){3, 2100};
      old.rec[119] = (struct record){1, 600};
      old.total = 9;
      fish_migrate_legacy_tuna(&old);
      assert(old.rec[44].count == 8 && old.rec[44].best_mm == 2100);
      assert(!old.rec[118].count && !old.rec[118].best_mm);
      assert(old.rec[119].count == 1 && old.total == 9);
      old.rec[44].count = 65534; old.rec[118].count = 3;
      fish_migrate_legacy_tuna(&old);
      assert(old.rec[44].count == 65535 && !old.rec[118].count);
    }
    assert(species_table[128].habitat_mask & (1u << HABITAT_POND));
    assert(species_table[131].habitat_mask & (1u << HABITAT_POND));
    assert(species_table[159].habitat == HABITAT_SWAMP);
    assert(species_table[0].habitat_mask & (1u << HABITAT_POND));
    assert(species_table[0].habitat_mask & (1u << HABITAT_SWAMP));
    assert(species_table[54].habitat == HABITAT_SEA && species_table[54].rarity == 2);
    assert(species_table[55].habitat == HABITAT_LAKE && species_table[55].rarity == 4);
    assert(species_table[55].weight == 1);
    assert(!strcmp(species_table[55].id, "MAGICALCARP"));
    assert(!strcmp(species_table[55].name, "MAGICAL CARP"));
    assert(species_table[55].habitat_mask == (1u << HABITAT_LAKE));
    assert(species_table[55].value == 1800);
    for (int i = 54; i < 64; i++) {
        assert(species_table[i].sprite->w && species_table[i].sprite->h);
        assert(species_table[i].weight > 0);
    }
    for (int i = 61; i < 64; i++) {
        assert(species_table[i].habitat == i - 61);
        assert(species_table[i].value == 1 && species_table[i].weight <= 3);
    }
    for (int h = 0; h < HABITAT_COUNT; h++) {   /* every spot has fish that take a plain hook, and one mythic */
        int plain = 0, myth = 0;
        for (int i = 0; i < species_count; i++) if ((species_table[i].habitat_mask & (1u << h))) { plain += species_table[i].bait & 1; myth += species_table[i].rarity == 5; }
        assert(plain >= 3 && myth >= 1);
    }
    /* catalogue sanity: every location has fish of several shadow sizes */
    for (int h = 0; h < HABITAT_COUNT; h++) {
        int total, sizes = 0, seen[10] = {0};
        fish_habitat_found(&g, h, &total);
        assert(total >= 12);
        for (int i = 0; i < species_count; i++)
            if ((species_table[i].habitat_mask & (1u << h)) && !seen[species_table[i].shadow]++) sizes++;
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
    fish_input(&g, "w -136"); assert(g.pause_sel == PAUSE_TRAVEL);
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
    fish_input(&g, "k u 170"); fish_input(&g, "w -68"); assert(g.pause_sel == PAUSE_DEX);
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
    fish_input(&g, "w -900"); assert(g.shop_sel == SHOP_BACK);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT);
    for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
    ticks(&g, 120); if (g.state != ST_AIM) { ticks(&g, LAND_TICKS + 20); fish_input(&g, "k d 218"); }
    assert(g.state == ST_AIM);
    /* gear changes the game: rod bar size, hook bite window */
    assert(fish_buy(&g, GEAR_ROD) == 1 && fish_buy(&g, GEAR_HOOK) == 1);
    assert(g.rod_dur == rod_durability[1]);
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g);
    assert(g.bite_window == 26 - species_table[g.sh[g.hooked].species].difficulty / 9 + gear_table[GEAR_HOOK][1].stat);
    fish_input(&g, "k d 218"); assert(g.state == ST_FIGHT && g.bar_size == gear_table[GEAR_ROD][1].stat);
    /* rods wear out; a broken rod fishes like a stick until repaired */
    { int before = g.rod_dur;
      for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
      assert(g.rod_dur < before);
      ticks(&g, 120); if (g.state != ST_AIM) { ticks(&g, LAND_TICKS + 20); fish_input(&g, "k d 218"); }
      g.rod_dur = 1;
      fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); fish_input(&g, "k d 218");
      for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
      assert(g.rod_dur == 0 && g.rod_broke);
      render(&g);
      ticks(&g, 120); if (g.state != ST_AIM) { ticks(&g, LAND_TICKS + 20); fish_input(&g, "k d 218"); }
      assert(g.state == ST_AIM && !g.rod_broke);
      fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g); fish_input(&g, "k d 218");
      assert(g.bar_size == BROKEN_BAR);
      render(&g);
      for (int n = 0; n < 3000 && g.state == ST_FIGHT; n++) fish_tick(&g);
      ticks(&g, 120); if (g.state != ST_AIM) { ticks(&g, LAND_TICKS + 20); fish_input(&g, "k d 218"); }
      g.coins = 1000;
      assert(fish_shop_activate(&g, SHOP_REPAIR) == 4 && g.rod_dur == fish_rod_max(&g) && g.coins == 1000u - (unsigned)rod_repair[1]);
      assert(fish_shop_activate(&g, SHOP_REPAIR) == 5); }
    for (int l = 0; l < GEAR_LINES; l++) for (int t = 1; t < GEAR_TIERS; t++) assert(gear_table[l][t].price > gear_table[l][t - 1].price);
    /* lures: buy, equip in the tackle box, only some fish bite, used up on the bite */
    g.coins = 5000;
    assert(fish_shop_activate(&g, SHOP_LURE0 + 3) == 1 && g.lures[3] == 1);         /* spinner */
    assert(fish_shop_activate(&g, SHOP_LURE0 + 3) == 1 && g.lures[3] == 2);
    fish_input(&g, "k u 170"); fish_input(&g, "w -34"); assert(g.pause_sel == PAUSE_BOX);
    fish_input(&g, "k d 218"); assert(g.state == ST_BOX);
    render(&g);
    g.box_sel = BOX_LURE0 + 3; fish_input(&g, "k d 218"); assert(g.lure_eq == 4 && g.box_msg == 1);
    g.box_sel = BOX_LURE0 + 5; fish_input(&g, "k d 218"); assert(g.lure_eq == 4 && g.box_msg == 3);    /* none owned */
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    for (int i = 0; i < species_count; i++) if (fish_accepts(&g, i)) assert((species_table[i].bait >> BAIT_SPINNER) & 1);
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g);
    assert((species_table[g.sh[g.hooked].species].bait >> BAIT_SPINNER) & 1);
    assert(g.lures[3] == 1 && g.lure_eq == 4);
    fish_input(&g, "k d 218"); autoplay(&g, 30 * 90);
    ticks(&g, LAND_TICKS + 120); if (g.state != ST_AIM) fish_input(&g, "k d 218");
    assert(g.state == ST_AIM);
    fish_input(&g, "k d 218"); ticks(&g, 16); wait_bite(&g);
    assert(g.lures[3] == 0 && g.lure_eq == 0 && g.lure_ran_out);                        /* last one gone */
    fish_input(&g, "k d 218"); autoplay(&g, 30 * 90);
    ticks(&g, LAND_TICKS + 120); if (g.state != ST_AIM) fish_input(&g, "k d 218");
    /* bait ball: thrown from the box, more fish for 90 s */
    assert(fish_shop_activate(&g, SHOP_BALL0 + 1) == 1 && g.balls[1] == 1);
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "w -34"); fish_input(&g, "k d 218");
    g.box_sel = BOX_BALL0 + 1; fish_input(&g, "k d 218"); assert(g.ball_on == 2 && g.balls[1] == 0 && g.box_msg == 2);
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "k d 218"); assert(g.state == ST_AIM);
    render(&g);
    ticks(&g, 400);
    { int alive = 0; for (int i = 0; i < MAX_SHADOWS; i++) alive += g.sh[i].mode != SH_EMPTY; assert(alive >= 4); }
    ticks(&g, 90 * TICK_HZ); assert(!g.ball_on);
    /* mythic fish: a golden lure plus golden ball eventually brings one */
    g.lures[LURE_GOLDEN] = 1; g.lure_eq = LURE_GOLDEN + 1; g.balls[2] = 1; g.ball_on = 3; g.ball_left = 999999;
    { int seen = 0; for (int n = 0; n < 60000 && !seen; n++) { fish_tick(&g); for (int i = 0; i < MAX_SHADOWS; i++) seen |= g.sh[i].mode != SH_EMPTY && species_table[g.sh[i].species].rarity == 5; }
      assert(seen); render(&g); }
    g.ball_on = 0; g.lure_eq = 0;
    /* the sea opens later and has its own fish */
    g.coins = 0;
    for (int i = 0; i < species_count && !fish_scene_unlocked(&g, SCENE_SEA); i++) if (species_table[i].habitat != HABITAT_SEA) g.rec[i].count = 1;
    assert(fish_scene_unlocked(&g, SCENE_SEA));
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); for (int i = 0; i < PAUSE_TRAVEL; i++) fish_input(&g, "w -34");
    fish_input(&g, "k d 218"); fish_input(&g, "w -34"); assert(g.travel_sel == SCENE_SEA);
    render(&g);
    fish_input(&g, "k d 218"); assert(g.scene == SCENE_SEA && g.state == ST_AIM);
    render(&g);
    for (int i = 0; i < 4; i++) fish_once(&g);
    for (int i = 0; i < 30; i++) g.rec[i].count = 1;
    for (int h = SCENE_POND; h <= SCENE_SWAMP; h++) {
        assert(fish_scene_unlocked(&g, h));
        g.state = ST_TRAVEL; g.travel_sel = h; render(&g);
        fish_input(&g, "k d 218"); assert(g.scene == h && g.state == ST_AIM);
        render(&g);
        for (int i = 0; i < MAX_SHADOWS; i++) if (g.sh[i].mode != SH_EMPTY)
            assert(species_table[g.sh[i].species].habitat_mask & (1u << h));
    }
    /* bad input is ignored */
    fish_input(&g, "w"); fish_input(&g, "w x"); fish_input(&g, "k"); fish_input(&g, ""); fish_input(&g, "k d"); fish_input(&g, "q d 218");
    /* reset progress needs two presses, and sends you back to the lake */
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "w -170"); assert(g.pause_sel == PAUSE_OPTIONS);
    fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "w -68"); assert(g.opt_sel == 2);
    fish_input(&g, "k d 218"); assert(g.total > 0 && g.reset_armed);
    fish_input(&g, "k d 218"); assert(g.total == 0 && fish_species_found(&g) == 0 && g.gear[GEAR_ROD] == 0 && g.scene == 0 && g.lures[0] == 5);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    fish_input(&g, "w -300"); assert(g.pause_sel == PAUSE_TITLE);
    fish_input(&g, "k d 218"); assert(g.state == ST_TITLE);
    fish_input(&g, "k u 170"); assert(g.state == ST_EXIT);
    puts("Q2 Fishing gameplay and renderer tests passed");
    return 0;
}
