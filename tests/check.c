/* Host gameplay tests: drive the game through its real input parser. */
#include "fish.h"
#include "clock.h"
#include "mixer.h"
#include "wav.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Most tests cast with one Centre press, as before two-step aiming: while
 * aiming the distance, a Centre press here also confirms the spot. The aiming
 * tests set raw_aim to press one step at a time. */
static int raw_aim;
static void input(struct fish *g, const char *msg) {
    if (!raw_aim && g->state == ST_AIM && g->aim_step == 0 && !strcmp(msg, "k d 218")) fish_input(g, msg);
    fish_input(g, msg);
}
#define fish_input input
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
    if (g->state != ST_BITE) {
        fprintf(stderr, "no bite: scene %d hook %d depth %d/%d reach %d lure %d hooked %d\n", g->scene, g->hook_eq, g->hook_depth, g->depth_set, fish_depth_reach(g), g->bite_lure, g->hooked);
        for (int i = 0; i < MAX_SHADOWS; i++) fprintf(stderr, "  sh %d mode %d sp %s depth %d acc %d\n", i, g->sh[i].mode, species_table[g->sh[i].species].name, g->sh[i].depth, fish_accepts(g, g->sh[i].species));
    }
    assert(g->state == ST_BITE);
    {   /* the bot always strikes with the right hook (the hook tests are below) */
        int cls = fish_size_class(g->sh[g->hooked].species), k = cls <= SIZE_MEDIUM ? 1 : cls == SIZE_HEAVY ? 2 : 3;
        if (g->hooks[k] < 20) g->hooks[k] = 50;
        g->hook_eq = k;
    }
}

/* one full cast; returns 1 on a catch (a fish, not trash) */
static int fish_once(struct fish *g) {
    static unsigned turn;
    assert(g->state == ST_AIM);
    g->depth_set = (int)(turn++ * 377u % 1001u);   /* fish at every depth the weight reaches */
    g->hooks[1] = 50; g->hook_eq = 1;               /* small hooks: something always fits */
    fish_input(g, "k d 218"); assert(g->state == ST_CAST);
    ticks(g, 16); assert(g->state == ST_WAIT);
    wait_bite(g);
    assert((species_table[g->sh[g->hooked].species].habitat_mask & (1u << g->scene)));
    {   /* the bot always has the right hook ready (the hook tests are below) */
        int cls = fish_size_class(g->sh[g->hooked].species), k = cls <= SIZE_MEDIUM ? 1 : cls == SIZE_HEAVY ? 2 : 3;
        g->hooks[k] = 50; g->hook_eq = k;
    }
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
        if (sp->trash) assert(g->catch_coins <= 0 && -g->catch_coins <= sp->value * 12 / 10);
        else assert(g->catch_coins >= sp->value * 6 / 10 - 1 && g->catch_coins <= sp->value * 15 / 10 + sp->value);
        ticks(g, 13); fish_input(g, "k d 218"); assert(g->state == ST_AIM);
        return !sp->trash;   /* trash isn't a catch */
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
    assert(species_count == 168 && fish_dex_total() == 157 && MAX_SPECIES == 256 && SCENE_COUNT == 5);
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
    assert(species_table[55].weight == 0 && species_table[55].legendary);   /* the roaming legendary */
    assert(!strcmp(species_table[55].id, "MAGICALCARP"));
    assert(!strcmp(species_table[55].name, "MAGICAL CARP"));
    assert(species_table[55].habitat_mask == (1u << HABITAT_COUNT) - 1);    /* every location */
    assert(species_table[55].value == 2500);
    /* six legendaries: one 5-star per location and the 4-star Magical Carp */
    {
        int n5[HABITAT_COUNT] = {0}, all = 0;
        for (int i = 0; i < species_count; i++) {
            if (!species_table[i].legendary) { assert(species_table[i].rarity < 5); continue; }
            all++;
            if (species_table[i].rarity == 5) n5[species_table[i].habitat]++;
        }
        assert(all == 6);
        for (int h = 0; h < HABITAT_COUNT; h++) assert(n5[h] == 1);
        for (int i = 0; i < species_count; i++) if (!strcmp(species_table[i].id, "MOBYDICK")) assert(species_table[i].rarity == 4 && species_table[i].weight > 0 && !species_table[i].legendary);
    }
    for (int i = 54; i < 64; i++) {
        assert(species_table[i].sprite->w && species_table[i].sprite->h);
        assert(species_table[i].weight > 0 || species_table[i].legendary);
    }
    for (int i = 61; i < 64; i++) {                 /* the first trash: boot, can, bottle (the old indexes) */
        assert(species_table[i].habitat == i - 61 && species_table[i].trash);
        assert(species_table[i].value >= 10 && species_table[i].weight > 0);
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
    for (int i = 0; i < species_count; i++) {      /* Fishpedia lists every fish once, and no trash */
        int hits = 0;
        for (int k = 0; k < fish_dex_total(); k++) hits += fish_dex_order(k) == i;
        assert(hits == !species_table[i].trash);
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
    /* aim in two turns: clockwise casts farther, Centre, clockwise moves right */
    {
        raw_aim = 1;
        struct fish a = g;
        for (int i = 0; i < MAX_SHADOWS; i++) a.sh[i].mode = SH_EMPTY;
        int d = a.aim_dist; fish_input(&a, "w -20"); assert(a.aim_dist > d && a.aim_step == 0);
        fish_input(&a, "w 2000"); assert(a.aim_dist == 0);
        float x0, y0, x1, y1;
        fish_aim_point(&a, &x0, &y0);
        fish_input(&a, "w -2000"); assert(a.aim_dist == 1000);
        fish_aim_point(&a, &x1, &y1); assert(y1 < y0 - 60);              /* the far water */
        fish_input(&a, "k d 218"); assert(a.state == ST_AIM && a.aim_step == 1);
        fish_input(&a, "w 2000"); assert(a.aim_side == 0 && a.aim_dist == 1000);
        fish_aim_point(&a, &x0, &y0);
        fish_input(&a, "w -2000"); fish_aim_point(&a, &x1, &y1); assert(x1 > x0 + 140 && y1 == y0);
        render(&a);
        fish_input(&a, "k u 170"); assert(a.state == ST_AIM && a.aim_step == 0);   /* Return: back a step */
        fish_input(&a, "k d 218"); fish_input(&a, "k d 218"); assert(a.state == ST_CAST);
        fish_aim_point(&a, &x0, &y0); assert(a.cast_x == x0 && a.cast_y == y0);
        /* the cursor slows over a fish */
        struct fish b = g;
        for (int i = 0; i < MAX_SHADOWS; i++) b.sh[i].mode = SH_EMPTY;
        b.aim_step = 1; b.aim_side = 500;
        float bx, by; fish_aim_point(&b, &bx, &by);
        b.sh[0].mode = SH_WANDER; b.sh[0].x = bx; b.sh[0].y = by;
        fish_input(&b, "w -20"); assert(b.aim_side > 500 && b.aim_side <= 525 && b.aim_snap == 0);   /* a third of the usual 60 */
        raw_aim = 0;
    }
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
    fish_input(&g, "w -170"); assert(g.pause_sel == PAUSE_TRAVEL);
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
    fish_input(&g, "k u 170"); fish_input(&g, "w -102"); assert(g.pause_sel == PAUSE_DEX);
    fish_input(&g, "k d 218"); assert(g.state == ST_DEX);
    render(&g);
    fish_input(&g, "w -60"); assert(g.dex_sel == 3);
    for (int i = 0; i < 4; i++) fish_input(&g, "w -4000");
    assert(g.dex_sel == fish_dex_total() - 1);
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
    fish_input(&g, "k u 170"); fish_input(&g, "w -68"); assert(g.pause_sel == PAUSE_BOX);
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
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "w -68"); fish_input(&g, "k d 218");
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
    fish_input(&g, "k u 170"); fish_input(&g, "w 1020"); fish_input(&g, "w -204"); assert(g.pause_sel == PAUSE_OPTIONS);
    fish_input(&g, "k d 218"); assert(g.state == ST_OPTIONS);
    fish_input(&g, "w -102"); assert(g.opt_sel == OPT_RESET);
    fish_input(&g, "k d 218"); assert(g.total > 0 && g.reset_armed);
    fish_input(&g, "k d 218"); assert(g.total == 0 && fish_species_found(&g) == 0 && g.gear[GEAR_ROD] == 0 && g.scene == 0 && g.lures[0] == 5);
    fish_input(&g, "k u 170"); assert(g.state == ST_PAUSE);
    fish_input(&g, "w -300"); assert(g.pause_sel == PAUSE_TITLE);
    fish_input(&g, "k d 218"); assert(g.state == ST_TITLE);
    fish_input(&g, "k u 170"); assert(g.state == ST_EXIT);
    /* ---- clock: Q2 Pod time zone index -> local day ---- */
    {
        long long d1212 = clock_days_from_civil(2026, 12, 12), utc = d1212 * 86400 + 21 * 3600 + 28 * 60;   /* 13:28 PST */
        int day, sec, y, m, dd;
        clock_civil_from_days(d1212, &y, &m, &dd); assert(y == 2026 && m == 12 && dd == 12);
        assert(clock_offset_min(4, utc) == -480);                       /* Los Angeles, winter */
        clock_local_day(4, utc, &day, &sec); assert(day == d1212 && sec == 13 * 3600 + 28 * 60);
        clock_local_day(4, d1212 * 86400 + 3 * 3600, &day, &sec); assert(day == d1212 - 1);   /* 7 pm the day before */
        long long mar8 = clock_days_from_civil(2026, 3, 8) * 86400;     /* US DST: 02:00 PST = 10:00 UTC */
        assert(clock_offset_min(4, mar8 + 10 * 3600 - 1) == -480 && clock_offset_min(4, mar8 + 10 * 3600) == -420);
        long long nov1 = clock_days_from_civil(2026, 11, 1) * 86400;    /* ends 02:00 PDT = 09:00 UTC */
        assert(clock_offset_min(4, nov1 + 9 * 3600 - 1) == -420 && clock_offset_min(4, nov1 + 9 * 3600) == -480);
        long long jul = clock_days_from_civil(2026, 7, 1) * 86400 + 12 * 3600, jan = clock_days_from_civil(2026, 1, 15) * 86400;
        assert(clock_offset_min(7, jul) == -240 && clock_offset_min(39, jul) == -420);   /* New York EDT, Phoenix no DST */
        long long mar29 = clock_days_from_civil(2026, 3, 29) * 86400;   /* EU: 01:00 UTC */
        assert(clock_offset_min(12, mar29 + 3600 - 1) == 0 && clock_offset_min(12, mar29 + 3600) == 60);
        assert(clock_offset_min(13, jul) == 120 && clock_offset_min(13, jan) == 60);       /* Amsterdam */
        assert(clock_offset_min(25, jan) == 660 && clock_offset_min(25, jul) == 600);      /* Sydney */
        assert(clock_offset_min(42, jan) == 780 && clock_offset_min(42, jul) == 720);      /* Auckland */
        assert(clock_offset_min(33, jan) == 660 && clock_offset_min(33, jul) == 630);      /* Lord Howe: half an hour */
        assert(clock_offset_min(22, jul) == 480 && clock_offset_min(99, jul) == 480 && clock_offset_min(-1, jul) == 480);
        assert(clock_offset_min(30, jul) == 345);                                          /* Kathmandu */
        const char *ini = "LIGHT=1\nTIMEZONE=4\nVOLUME=50\n", *bad = "XTIMEZONE=5\n", *big = "TIMEZONE=99\n";
        assert(clock_parse_timezone(ini, 31) == 4 && clock_parse_timezone(bad, 12) == TZ_DEFAULT);
        assert(clock_parse_timezone(big, 12) == TZ_DEFAULT && clock_parse_timezone("", 0) == TZ_DEFAULT);
        assert(clock_parse_timezone("TIMEZONE=42", 11) == 42);
    }
    /* ---- daily challenges ---- */
    {
        struct fish a, b;
        fish_init(&a, 1); fish_init(&b, 999);
        assert(a.daily_day == -1);
        fish_set_day(&a, 20434, 3600); fish_set_day(&b, 20434, 50);
        for (int i = 0; i < DAILY_COUNT; i++) {          /* the same set whatever the seed or time of day */
            assert(a.daily[i].kind && a.daily[i].kind == b.daily[i].kind && a.daily[i].param == b.daily[i].param);
            assert(a.daily[i].need > 0 && !a.daily[i].done);
            for (int k = 0; k < i; k++) assert(a.daily[k].kind != a.daily[i].kind);
        }
        struct daily keep = a.daily[0];
        fish_set_day(&a, 20434, 7200); assert(a.daily[0].kind == keep.kind && a.day_sec == 7200);
        /* a new player gets challenges only for the spots open to them, for any day */
        int open_mask = 0;
        for (int sc = 0; sc < SCENE_COUNT; sc++) if (fish_scene_unlocked(&a, sc)) open_mask |= 1 << sc;
        assert(open_mask & (1 << SCENE_LAKE) && !(open_mask & (1 << SCENE_SEA)));
        for (int day = 20000; day < 20400; day++) {
            fish_set_day(&a, day, 0);
            for (int i = 0; i < DAILY_COUNT; i++) {
                const struct daily *c = &a.daily[i];
                char t[64], r[48]; fish_daily_text(c, t); fish_daily_reward_text(c, r); assert(t[0] && r[0]);
                if (c->kind == DAY_CATCH_AT) assert((open_mask >> c->param) & 1);
                if (c->kind == DAY_SPECIES) assert(species_table[c->param].habitat_mask & open_mask);
                if (c->kind == DAY_ON_LURE) {
                    int ok = 0;
                    for (int k = 0; k < species_count; k++) ok |= (species_table[k].habitat_mask & open_mask) && ((species_table[k].bait >> lure_table[c->param].bait) & 1);
                    assert(ok);
                }
                if (c->reward == REWARD_LURE) assert(c->reward_item < LURE_KINDS);
            }
        }
        /* progress, rewards and the bonus */
        fish_set_day(&a, 20500, 0);
        a.daily[0] = (struct daily){ DAY_CATCH_AT, REWARD_COINS, 0, 0, SCENE_LAKE, 2, 0, 150 };
        a.daily[1] = (struct daily){ DAY_DIFFERENT, REWARD_LURE, 3, 0, 0, 2, 0, 3 };
        a.daily[2] = (struct daily){ DAY_PERFECT, REWARD_BALL, 1, 0, 0, 1, 0, 1 };
        a.scene = SCENE_LAKE; a.coins = 0;
        int sp0 = -1, sp1 = -1;
        for (int i = 0; i < species_count && sp1 < 0; i++) if (!species_table[i].trash && ((species_table[i].habitat_mask >> SCENE_LAKE) & 1)) { if (sp0 < 0) sp0 = i; else sp1 = i; }
        fish_daily_catch(&a, sp0, 300, 10); assert(a.daily[0].have == 1 && a.daily[1].have == 1 && !a.daily[0].done);
        fish_daily_catch(&a, sp0, 300, 10); assert(a.daily[0].done && a.coins == 150 && a.toast == 0 && a.toast_t == DAILY_TOAST_TICKS);
        assert(a.daily[1].have == 1);                                    /* same kind twice doesn't count */
        fish_daily_catch(&a, sp1, 300, 10); assert(a.daily[1].done && a.lures[3] == 3);
        unsigned before = a.coins; unsigned char gl = a.lures[LURE_GOLDEN], gb = a.balls[2];
        fish_daily_perfect(&a); assert(a.daily[2].done && a.balls[1] == 1 && a.daily_bonus_done && a.toast == 3);
        switch (fish_daily_bonus_kind(20500)) {
        case 0: assert(a.lures[LURE_GOLDEN] == gl + 1); break;
        case 1: assert(a.balls[2] == gb + 1); break;
        default: assert(a.coins == before + 500); break;
        }
        fish_daily_catch(&a, sp1, 300, 10); assert(a.daily[1].have == a.daily[1].need);   /* done stays done */
        a.state = ST_DAILY; render(&a);
        a.state = ST_AIM; render(&a);                                    /* with the banner up */
        for (int i = 0; i < DAILY_TOAST_TICKS; i++) fish_tick(&a);
        assert(a.toast_t == 0 && a.toast == -1);
        fish_set_day(&a, 20501, 0); assert(!a.daily_bonus_done && !a.daily[0].done && !a.caught_today[0]);
        /* a repair reward on a worn rod fixes it, on a fine rod pays coins */
        a.daily[0] = (struct daily){ DAY_RARE, REWARD_REPAIR, 0, 0, 0, 1, 0, 1 };
        a.gear[GEAR_ROD] = 2; a.rod_dur = 3;
        int rare = -1; for (int i = 0; i < species_count && rare < 0; i++) if (species_table[i].rarity >= 2) rare = i;
        fish_daily_catch(&a, rare, 300, 10); assert(a.rod_dur == fish_rod_max(&a));
        /* the pause menu reaches it */
        a.state = ST_AIM; fish_input(&a, "k u 170"); fish_input(&a, "w 1020"); fish_input(&a, "w -34");
        assert(a.pause_sel == PAUSE_DAILY); fish_input(&a, "k d 218"); assert(a.state == ST_DAILY);
        fish_input(&a, "k u 170"); assert(a.state == ST_PAUSE);
    }
    /* sound effects: queue, Options toggle, Play hands the sound back */
    {
        struct fish f; fish_init(&f, 7);
        assert(f.sound_mode == SOUND_JINGLES && f.sfx_n == 0);   /* default: music, with jingles */
        fish_sfx(&f, SFX_CAST); fish_sfx(&f, SFX_REEL);
        assert(f.sfx_n == 0);                                     /* not worth pausing the music for */
        fish_sfx(&f, SFX_CATCH); fish_sfx(&f, SFX_DAILY);
        assert(f.sfx_n == 2 && f.sfx_q[0] == SFX_CATCH && f.sfx_q[1] == SFX_DAILY);
        f.sfx_n = 0; f.sound_mode = SOUND_TAKE;
        fish_sfx(&f, SFX_CAST); fish_sfx(&f, SFX_NONE); fish_sfx(&f, SFX_COUNT);
        assert(f.sfx_n == 1 && f.sfx_q[0] == SFX_CAST);
        for (int i = 0; i < 40; i++) fish_sfx(&f, SFX_MOVE);
        assert(f.sfx_n == (int)sizeof f.sfx_q);                  /* full queue drops, never overruns */
        f.sfx_n = 0; f.sound_mode = SOUND_JINGLES;
        fish_input(&f, "k u 171"); assert(f.sound_mode == SOUND_JINGLES && !f.music_toast_t);  /* the music's key */
        f.sound_mode = SOUND_TAKE;
        fish_input(&f, "k u 171");
        assert(f.sound_mode == SOUND_JINGLES && f.music_toast_t > 0);  /* Play hands the music back */
        f.sound_mode = SOUND_OFF;
        fish_sfx(&f, SFX_CAST); assert(f.sfx_n == 0);             /* off: nothing queued */
        /* GAME MUSIC: everything, and Play hands the music back too */
        f.sound_mode = SOUND_MUSIC; f.sfx_n = 0;
        fish_sfx(&f, SFX_AIM_TICK); assert(f.sfx_n == 1);
        fish_input(&f, "k u 171"); assert(f.sound_mode == SOUND_JINGLES);
        /* Options order: JINGLES, GAME MUSIC, ALL EFFECTS, OFF */
        int m = SOUND_JINGLES, seen = 0;
        for (int i = 0; i < SOUND_MODES; i++) { seen |= 1 << m; m = fish_sound_next(m); }
        assert(m == SOUND_JINGLES && seen == (1 << SOUND_MODES) - 1 && fish_sound_next(SOUND_JINGLES) == SOUND_MUSIC);
        for (int id = 1; id < SFX_COUNT; id++) assert(!sfx_is_jingle(id) == !fish_sfx_jingle(id));
    }
    /* every effect is used by the game: its name is in the game's sources */
    {
        static const char *ids[] = { "",
#define SFX_ID(id, file) "SFX_" #id,
            SFX_LIST(SFX_ID)
#undef SFX_ID
        };
        static char src[400000];
        size_t n = 0;
        const char *files[] = { "src/game.c", "src/daily.c", "src/dexreward.c" };
        for (int k = 0; k < 3; k++) { FILE *fp = fopen(files[k], "rb"); assert(fp); n += fread(src + n, 1, sizeof src - 1 - n, fp); fclose(fp); }
        src[n] = 0;
        for (int id = 1; id < SFX_COUNT; id++) {
            char want[48]; const char *p = src; int found = 0;
            snprintf(want, sizeof want, "%s", ids[id]);
            size_t len = strlen(want);
            while ((p = strstr(p, want))) { char c = p[len]; if (!(c == '_' || (c >= 'A' && c <= 'Z'))) { found = 1; break; } p += len; }
            if (!found) fprintf(stderr, "no game code plays %s\n", want);
            assert(found);
        }
    }
    /* the sound files: every effect and track is a WAV the reader takes */
    {
        for (int id = 1; id < SFX_COUNT; id++) {
            char path[256]; short *pcm; int ch;
            snprintf(path, sizeof path, "sound/sfx/%s.wav", sfx_files[id]);
            long n = wav_load(path, SFX_RATE, &pcm, &ch);
            if (n <= 0) fprintf(stderr, "missing or unreadable: %s\n", path);
            assert(n > SFX_RATE / 200 && n < SFX_RATE * 6 && ch == 1);
            int peak = 0;
            for (long i = 0; i < n; i++) { int v = abs(pcm[i]); if (v > peak) peak = v; }
            assert(peak > 3000 && peak < 32767);
            free(pcm);
        }
        for (int t = 1; t < MUS_COUNT; t++) {
            char path[256]; struct wav w;
            snprintf(path, sizeof path, "sound/music/%s.wav", music_files[t]);
            assert(!wav_open(&w, path));
            assert(w.rate == 22050 && w.channels == 1 && w.bits == 16);
            assert(w.frames > w.rate * 15 && w.frames < w.rate * 90);       /* a 15-90 s loop */
            float lr[2 * 1024]; double sum = 0; long got = 0; int k;
            while ((k = wav_read(&w, lr, 1024)) > 0) { for (int i = 0; i < k; i++) sum += lr[2 * i] * lr[2 * i]; got += k; }
            assert(got == w.frames);
            double rms = sqrt(sum / (double)got);
            assert(rms > 0.05 && rms < 0.3);
            wav_close(&w);
        }
        /* other formats a replacement might come in: 8-bit stereo, 24-bit, float; any rate */
        {
            const char *tmp = "build/test-tone.wav";
            for (int fmt = 0; fmt < 3; fmt++) {
                int bits = fmt == 0 ? 8 : fmt == 1 ? 24 : 32, ch = fmt == 0 ? 2 : 1, rate = fmt == 0 ? 11025 : 48000;
                int frames = rate / 2, bpf = ch * bits / 8;
                FILE *fp = fopen(tmp, "wb"); assert(fp);
                unsigned data = (unsigned)(frames * bpf), riff = 4 + 26 + 8 + 8 + data + 12, fmtsize = 18;
                unsigned short tag = fmt == 2 ? 3 : 1, c16 = (unsigned short)ch, align = (unsigned short)bpf, b16 = (unsigned short)bits, ext = 0;
                unsigned r32 = (unsigned)rate, br = (unsigned)(rate * bpf);
                fwrite("RIFF", 1, 4, fp); fwrite(&riff, 4, 1, fp); fwrite("WAVE", 1, 4, fp);
                fwrite("LIST", 1, 4, fp); unsigned four = 4; fwrite(&four, 4, 1, fp); fwrite("INFO", 1, 4, fp);   /* a chunk to skip */
                fwrite("fmt ", 1, 4, fp); fwrite(&fmtsize, 4, 1, fp); fwrite(&tag, 2, 1, fp); fwrite(&c16, 2, 1, fp);
                fwrite(&r32, 4, 1, fp); fwrite(&br, 4, 1, fp); fwrite(&align, 2, 1, fp); fwrite(&b16, 2, 1, fp); fwrite(&ext, 2, 1, fp);
                fwrite("data", 1, 4, fp); fwrite(&data, 4, 1, fp);
                for (int i = 0; i < frames; i++) {
                    double v = 0.5 * sin(2 * 3.14159265 * 441 * i / rate);
                    for (int c = 0; c < ch; c++) {
                        double cv = c ? -v : v;
                        if (bits == 8) { unsigned char b = (unsigned char)(128 + cv * 127); fwrite(&b, 1, 1, fp); }
                        else if (bits == 24) { int x = (int)(cv * 8388607); fwrite(&x, 3, 1, fp); }
                        else { float x = (float)cv; fwrite(&x, 4, 1, fp); }
                    }
                }
                fclose(fp);
                short *pcm; int got_ch;
                long n = wav_load(tmp, SFX_RATE, &pcm, &got_ch);
                assert(n >= SFX_RATE / 2 - 2 && n <= SFX_RATE / 2 + 2 && got_ch == ch);
                int peak = 0, peak_r = 0;
                for (long i = 0; i < n; i++) {
                    int v = pcm[i * ch]; if (abs(v) > peak) peak = abs(v);
                    if (ch == 2 && i > 10 && i < n - 10) { assert((v > 0) != (pcm[i * 2 + 1] > 0) || abs(v) < 600); if (abs(pcm[i * 2 + 1]) > peak_r) peak_r = abs(pcm[i * 2 + 1]); }
                }
                assert(peak > 15000 && peak < 17500);                         /* 0.5 of full scale */
                if (ch == 2) assert(peak_r > 15000);
                free(pcm);
            }
            /* not a WAV: refused, not crashed */
            FILE *fp = fopen(tmp, "wb"); fputs("RIFF....WAVEjunk", fp); fclose(fp);
            short *pcm; int ch; assert(wav_load(tmp, SFX_RATE, &pcm, &ch) < 0);
            assert(wav_load("sound/sfx/no-such.wav", SFX_RATE, &pcm, &ch) < 0);
        }
    }
    /* the mixer: effects, jingles one after another, the soundtrack */
    {
        static short out[SFX_RATE * 2 * 2];
        mixer_init("sound/", 1);
        mixer_settings(1.0f, 0, 0);
        for (int id = 1; id < SFX_COUNT; id++) assert(mixer_loaded(id) > 0);
        assert(!mixer_busy());
        mixer_render(out, 4410);
        for (int i = 0; i < 4410 * 2; i++) assert(out[i] == 0);                /* silence */
        mixer_event(SFX_CAST); assert(mixer_busy());
        mixer_render(out, 4410);
        int peak = 0; for (int i = 0; i < 4410 * 2; i++) if (abs(out[i]) > peak) peak = abs(out[i]);
        assert(peak > 3000);
        for (int i = 0; i < 2 * 4410; i += 2) assert(out[i] == out[i + 1]);      /* mono effects, both sides */
        mixer_render(out, SFX_RATE); assert(!mixer_busy());
        mixer_event(SFX_CATCH); mixer_event(SFX_RECORD);                         /* queued, not stacked */
        int catch_n = mixer_loaded(SFX_CATCH), rec_n = mixer_loaded(SFX_RECORD);
        mixer_render(out, catch_n - 10); assert(mixer_busy());
        mixer_render(out, 20); assert(mixer_busy());                             /* the record jingle now */
        for (int left = rec_n; left > 0; left -= SFX_RATE) mixer_render(out, left < SFX_RATE ? left : SFX_RATE);
        mixer_render(out, 10); assert(!mixer_busy());
        mixer_event(200); mixer_event(0); assert(!mixer_busy());                 /* junk ignored */
        /* music: fades in, switches, loops past its end, stops */
        mixer_event(WIRE_MUSIC | MUS_LAKE); assert(mixer_music_track() == MUS_LAKE);
        mixer_render(out, SFX_RATE);
        double sum = 0; for (int i = SFX_RATE; i < 2 * SFX_RATE; i++) sum += (double)out[i] * out[i];
        assert(sqrt(sum / SFX_RATE) > 800);
        mixer_event(WIRE_MUSIC | MUS_FIGHT); assert(mixer_music_track() == MUS_FIGHT);
        for (int s = 0; s < 30; s++) mixer_render(out, SFX_RATE);                /* the 25 s fight loop wraps */
        sum = 0; for (int i = 0; i < 2 * SFX_RATE; i++) sum += (double)out[i] * out[i];
        assert(sqrt(sum / SFX_RATE / 2) > 800);
        mixer_event(WIRE_MUSIC | MUS_NONE); assert(mixer_music_track() == MUS_NONE);
        mixer_render(out, SFX_RATE);
        for (int i = 0; i < 2 * 1000; i++) assert(out[2 * SFX_RATE - 2000 + i] == 0);   /* faded right out */
        /* Mono Audio and Swap L/R on a stereo source: here the mono effect stays the same both sides */
        mixer_settings(0.5f, 1, 1); mixer_event(SFX_PLOP); mixer_render(out, 2000);
        for (int i = 0; i < 2000; i++) assert(out[2 * i] == out[2 * i + 1]);
        mixer_settings(1.0f, 0, 0);
    }
    /* visual effects: follow the sound events whatever the Sound setting, never touch the game's dice, die away */
    {
        struct fish f; fish_init(&f, 44);
        f.sound_mode = SOUND_OFF; f.state = ST_WAIT; f.bob_x = 230; f.bob_y = 214;
        unsigned rng = f.rng;
        int live = 0;
        fish_sfx(&f, SFX_BITE);
        for (int i = 0; i < MAX_PARTS; i++) live += f.fx.p[i].life > 0;
        assert(live >= 10 && f.sfx_n == 0 && f.rng == rng && f.fx.jiggle_t > 0);
        for (int id = 1; id < SFX_COUNT; id++) fish_sfx(&f, id);   /* everything at once: the pool just recycles */
        assert(f.rng == rng && f.fx.shake_t > 0 && f.fx.flash_t > 0 && f.fx.legend_t > 0);
        for (int st = ST_TITLE; st <= ST_EXIT; st++) {               /* every screen draws with effects running */
            f.state = st == ST_EXIT ? ST_AIM : st;
            if (f.state == ST_PAUSE) f.back_state = ST_AIM;
            if (f.state == ST_CAUGHT || f.state == ST_LANDING) { f.catch_species = 3; f.land_x = 200; f.land_y = 220; }
            if (f.state == ST_FIGHT) { f.hooked = 0; f.sh[0].mode = SH_HOOKED; f.sh[0].species = 3; }
            render(&f);
            for (int i = 0; i < WIDTH * HEIGHT; i += 97) assert(frame[i] >> 24 == 0xff);
            fish_fx_tick(&f);
        }
        f.state = ST_AIM;
        int bumped = 0;
        for (int t = 0; t < 200; t++) { fish_fx_tick(&f); bumped |= f.fx.coin_bump_t > 0; }
        assert(bumped);                                              /* coins reached the counter */
        live = 0;
        for (int i = 0; i < MAX_PARTS; i++) live += f.fx.p[i].life > 0;
        assert(!live && !f.fx.shake_t && !f.fx.flash_t && !f.fx.legend_t);
        /* a shaken frame differs from a still one; the same game otherwise */
        static u32 still[WIDTH * HEIGHT];
        render(&f); memcpy(still, frame, sizeof still);
        fish_sfx(&f, SFX_SNAP); for (int i = 0; i < MAX_PARTS; i++) f.fx.p[i].life = 0; f.fx.snap_t = 0;
        f.fx.shake_t = 5; render(&f);
        assert(memcmp(still, frame, sizeof still));
        /* fishing with effects plays the same as before: the same seed lands the same fish */
        struct fish a, b; fish_init(&a, 77); fish_init(&b, 77);
        a.state = b.state = ST_AIM;
        for (int t = 0; t < 3000; t++) {
            fish_tick(&a); fish_tick(&b);
            if (t % 50 == 0) memset(&b.fx, 0, sizeof b.fx);           /* b's effects keep being wiped */
            if (a.state == ST_AIM && t % 90 == 0) { fish_input(&a, "k d 218"); fish_input(&b, "k d 218"); }
            if (a.state == ST_BITE) { fish_input(&a, "k d 218"); fish_input(&b, "k d 218"); }
            if (a.state == ST_FIGHT) { fish_input(&a, "w -10"); fish_input(&b, "w -10"); }
            if (a.state == ST_CAUGHT || a.state == ST_ESCAPED) { fish_input(&a, "k d 218"); fish_input(&b, "k d 218"); }
            assert(a.state == b.state && a.rng == b.rng);
        }
    }
    /* trash: costs coins (never below 0), not in the Fishpedia, no challenges, more common than rare fish */
    {
        int trash = -1;
        for (int i = 0; i < species_count; i++) if (species_table[i].trash && species_table[i].value >= 30) { trash = i; break; }
        assert(trash >= 0);
        struct fish f; fish_init(&f, 91);
        f.scene = species_table[trash].habitat; f.state = ST_FIGHT; f.hooked = 0;
        f.sh[0].mode = SH_HOOKED; f.sh[0].species = trash; f.coins = 1000;
        int found = fish_species_found(&f), total = f.total;
        f.progress = 999; fish_tick(&f);                         /* landed */
        assert(f.state == ST_LANDING && f.catch_coins < 0 && f.coins == 1000u - (unsigned)-f.catch_coins);
        assert(!f.catch_new && fish_species_found(&f) == found && (int)f.total == total && f.rec[trash].count == 1);
        for (int i = 0; i < LAND_TICKS + 5 && f.state != ST_CAUGHT; i++) fish_tick(&f);
        assert(f.state == ST_CAUGHT);
        { int hit = 0; f.sound_mode = SOUND_TAKE; f.sfx_n = 0; f.state = ST_LANDING; f.state_t = LAND_TICKS - 1; fish_tick(&f);
          for (int i = 0; i < f.sfx_n; i++) hit |= f.sfx_q[i] == SFX_TRASH;
          assert(hit && f.fx.coin_bump_t > 0); }
        render(&f);
        /* broke: the fee takes what there is */
        f.state = ST_FIGHT; f.hooked = 0; f.sh[0].mode = SH_HOOKED; f.coins = 3; f.progress = 999; fish_tick(&f);
        assert(f.coins == 0 && f.catch_coins == -3);
        /* no reeling challenges with trash */
        f.state = ST_BITE; f.hooked = 0; f.sh[0].mode = SH_NIBBLE; f.sh[0].species = trash;
        fish_input(&f, "k d 218");
        if (f.state == ST_FIGHT) assert(f.next_qte > 100000);
        /* spawns, everywhere and with the luckiest gear: more trash than rare fish */
        for (int sc = 0; sc < SCENE_COUNT; sc++) for (int lucky = 0; lucky < 2; lucky++) {
            struct fish s; fish_init(&s, 300 + sc);
            s.scene = sc; s.state = ST_AIM; s.spawn_t = 99999;
            if (lucky) { s.gear[GEAR_BOBBER] = 4; s.lure_eq = LURE_GOLDEN + 1; s.lures[LURE_GOLDEN] = 99; s.ball_on = 3; s.ball_left = 999999; }
            int junk = 0, rare = 0;
            for (int n = 0; n < 4000; n++) {
                for (int i = 0; i < MAX_SHADOWS; i++) s.sh[i].mode = SH_EMPTY;
                s.spawn_t = 0; fish_tick(&s);
                for (int i = 0; i < MAX_SHADOWS; i++) if (s.sh[i].mode != SH_EMPTY) {
                    const struct species_info *sp = &species_table[s.sh[i].species];
                    junk += sp->trash; rare += !sp->trash && !sp->legendary && sp->rarity >= 3;
                }
                s.state = ST_AIM;
            }
            if (junk <= rare) fprintf(stderr, "scene %d lucky %d: trash %d, rare %d\n", sc, lucky, junk, rare);
            assert(junk > rare && rare > 0);
        }
    }
    /* which track plays where */
    {
        struct fish f; fish_init(&f, 21);
        assert(fish_music(&f) == MUS_TITLE);
        f.state = ST_AIM; f.scene = SCENE_LAKE; assert(fish_music(&f) == MUS_LAKE);
        f.scene = SCENE_SWAMP; assert(fish_music(&f) == MUS_SWAMP);
        f.scene = SCENE_SEA; f.state = ST_WAIT; assert(fish_music(&f) == MUS_SEA);
        fish_set_day(&f, 20434, 23 * 3600); assert(fish_music(&f) == MUS_NIGHT);
        fish_set_day(&f, 20434, 12 * 3600); assert(fish_music(&f) == MUS_SEA);
        f.state = ST_FIGHT; f.hooked = 0; f.sh[0].mode = SH_HOOKED; f.sh[0].species = 0; assert(fish_music(&f) == MUS_FIGHT);
        for (int i = 0; i < species_count; i++) if (species_table[i].legendary) { f.sh[0].species = i; break; }
        assert(fish_music(&f) == MUS_LEGEND);
        f.back_state = ST_FIGHT; f.state = ST_PAUSE; assert(fish_music(&f) == MUS_LEGEND);    /* paused: same track */
        f.state = ST_SHOP; assert(fish_music(&f) == MUS_SHOP);
        f.state = ST_DEX; assert(fish_music(&f) == MUS_DEX);
        f.state = ST_TRAVEL; assert(fish_music(&f) == MUS_MAP);
        f.state = ST_OPTIONS; f.opt_back = ST_TITLE; assert(fish_music(&f) == MUS_TITLE);
    }
    /* the game makes the new sounds where they belong */
    {
        struct fish f; fish_init(&f, 33);
        f.sound_mode = SOUND_MUSIC; f.state = ST_AIM; f.aim_step = 0; f.sfx_n = 0;
        for (int i = 0; i < MAX_SHADOWS; i++) f.sh[i].mode = SH_EMPTY;
        raw_aim = 1;
        fish_input(&f, "w -60");
        int has = 0; for (int i = 0; i < f.sfx_n; i++) has |= f.sfx_q[i] == SFX_AIM_TICK;
        assert(has);
        f.sfx_n = 0; fish_input(&f, "k d 218"); assert(f.sfx_n == 1 && f.sfx_q[0] == SFX_AIM_SET);
        f.sfx_n = 0; fish_input(&f, "k u 170"); assert(f.sfx_n == 1 && f.sfx_q[0] == SFX_AIM_UNDO);
        fish_input(&f, "k d 218"); f.sfx_n = 0; fish_input(&f, "k d 218");
        assert(f.state == ST_CAST && f.sfx_q[0] == SFX_CAST);
        raw_aim = 0;
        ticks(&f, 20); assert(f.state == ST_WAIT);
        f.sfx_n = 0; fish_input(&f, "w 200");                                     /* line out: deeper */
        has = 0; for (int i = 0; i < f.sfx_n; i++) has |= f.sfx_q[i] == SFX_LINE_OUT;
        assert(has);
        f.sfx_n = 0; fish_input(&f, "w -200");
        has = 0; for (int i = 0; i < f.sfx_n; i++) has |= f.sfx_q[i] == SFX_LINE_IN;
        assert(has);
        ticks(&f, 50); f.sfx_n = 0; fish_input(&f, "w 4000"); fish_input(&f, "w 4000");   /* past the weight's reach */
        has = 0; for (int i = 0; i < f.sfx_n; i++) has |= f.sfx_q[i] == SFX_DEPTH_BLOCK;
        assert(has);
        f.sfx_n = 0; f.hooked = -1; fish_input(&f, "k d 218"); assert(f.sfx_q[0] == SFX_REEL_IN && f.state == ST_AIM);
        f.sfx_n = 0; fish_input(&f, "k u 170"); assert(f.state == ST_PAUSE && f.sfx_q[0] == SFX_PAUSE);
        f.sfx_n = 0; fish_input(&f, "k u 170"); assert(f.state == ST_AIM && f.sfx_q[0] == SFX_RESUME);
        f.coins = 0; fish_open_shop(&f); f.shop_sel = 0; f.sfx_n = 0;
        fish_input(&f, "k d 218"); assert(f.shop_msg == 2 && f.sfx_q[0] == SFX_NO_COINS && f.sfx_n == 1);
        f.coins = 100000; f.sfx_n = 0; fish_input(&f, "k d 218"); assert(f.shop_msg == 1 && f.sfx_q[0] == SFX_UPGRADE);
        f.shop_sel = SHOP_LURE0; f.sfx_n = 0; fish_input(&f, "k d 218"); assert(f.sfx_q[0] == SFX_COIN);
        fish_input(&f, "k u 170");
        f.state = ST_TRAVEL; f.travel_back = ST_PAUSE; f.travel_sel = SCENE_SWAMP; f.sfx_n = 0;
        for (int i = 0; i < MAX_SPECIES; i++) f.rec[i].count = 0;
        fish_input(&f, "k d 218"); assert(f.sfx_q[0] == SFX_LOCKED && f.state == ST_TRAVEL);
        f.travel_sel = SCENE_LAKE; f.sfx_n = 0; fish_input(&f, "k d 218"); assert(f.sfx_q[0] == SFX_TRAVEL && f.state == ST_AIM);
        f.state = ST_OPTIONS; f.opt_back = ST_PAUSE; f.opt_sel = OPT_HINTS; f.sfx_n = 0;
        fish_input(&f, "k d 218"); assert(f.sfx_q[0] == SFX_TOGGLE && f.sfx_n == 1);
    }

    /* time of day and seasons */
    {
        struct fish f; fish_init(&f, 11);
        assert(fish_period(&f) < 0 && fish_season(&f) < 0);
        for (int i = 0; i < species_count; i++) assert(fish_active(&f, i));     /* no clock: all about */
        int jan = (int)clock_days_from_civil(2026, 1, 15), jul = (int)clock_days_from_civil(2026, 7, 15);
        static const int hr[] = { 4, 5, 7, 8, 16, 17, 19, 20, 23 }, pe[] = { PERIOD_NIGHT, PERIOD_DAWN, PERIOD_DAWN, PERIOD_DAY, PERIOD_DAY, PERIOD_DUSK, PERIOD_DUSK, PERIOD_NIGHT, PERIOD_NIGHT };
        for (int k = 0; k < 9; k++) { fish_set_day(&f, jan, hr[k] * 3600 + 59 * 60); assert(fish_period(&f) == pe[k]); }
        assert(fish_season(&f) == SEASON_WINTER);
        f.southern = 1; assert(fish_season(&f) == SEASON_SUMMER); f.southern = 0;
        fish_set_day(&f, jul, 12 * 3600); assert(fish_season(&f) == SEASON_SUMMER);
        assert(clock_southern(25) && clock_southern(42) && clock_southern(10) && !clock_southern(4) && !clock_southern(22) && !clock_southern(99));
        /* catfish (6) feeds at dusk and night; bluegill (0) any time */
        fish_set_day(&f, jan, 12 * 3600); assert(!fish_active(&f, 6) && fish_active(&f, 0));
        fish_set_day(&f, jan, 22 * 3600); assert(fish_active(&f, 6));
        /* every location keeps common fish at every hour of every season, and only those about spawn */
        for (int sc = 0; sc < SCENE_COUNT; sc++) for (int m = 1; m <= 12; m += 3) for (int h = 2; h < 24; h += 6) {
            fish_set_day(&f, (int)clock_days_from_civil(2026, m, 10), h * 3600);
            int commons = 0;
            for (int i = 0; i < species_count; i++)
                commons += species_table[i].rarity == 1 && species_table[i].weight && (species_table[i].habitat_mask >> sc & 1) && fish_active(&f, i);
            assert(commons >= 5);
        }
        fish_set_day(&f, jan, 13 * 3600);
        f.scene = SCENE_RIVER; f.state = ST_AIM;
        for (int i = 0; i < MAX_SHADOWS; i++) f.sh[i].mode = SH_EMPTY;
        fish_input(&f, "k d 218");
        for (int t = 0; t < 30 * 60 * 20; t++) {
            fish_tick(&f);
            for (int i = 0; i < MAX_SHADOWS; i++)
                if (f.sh[i].mode != SH_EMPTY && !species_table[f.sh[i].species].legendary) assert(fish_active(&f, f.sh[i].species));
            if (f.state != ST_WAIT) { f.state = ST_AIM; fish_input(&f, "k d 218"); }
        }
        /* daily challenges ask only for fish about all day, in season */
        for (int d = 0; d < 400; d++) {
            struct fish h; fish_init(&h, 5); for (int i = 0; i < 30; i++) h.rec[i].count = 1;
            fish_set_day(&h, jan + d, 3600);
            for (int k = 0; k < DAILY_COUNT; k++) if (h.daily[k].kind == DAY_SPECIES) {
                int si = h.daily[k].param;
                assert(species_table[si].times == 15 && fish_in_season(&h, si));
            }
        }
    }

    /* Fishpedia completion rewards */
    {
        struct fish f; fish_init(&f, 21);
        fish_dex_check(&f); assert(!f.dex_claimed && f.dex_pending == 0);
        unsigned coins = f.coins;
        for (int i = 0; i < 25; i++) f.rec[i].count = 1;
        fish_dex_check(&f);
        assert(f.dex_claimed == 1u << 5 && f.coins == coins + 500);       /* 25 species */
        fish_dex_check(&f); assert(f.coins == coins + 500);                 /* paid once */
        /* the lake page: every lake fish but the mythics and Nessy */
        for (int i = 0; i < species_count; i++)
            if (species_table[i].habitat == HABITAT_LAKE && !species_table[i].legendary && !species_table[i].trash && species_table[i].weight) f.rec[i].count = 1;
        int lures = f.lures[LURE_GOLDEN];
        fish_dex_check(&f);
        assert(f.dex_claimed & 1u && f.lures[LURE_GOLDEN] == lures + 1);
        int have, need; fish_dex_progress(&f, 0, &have, &need); assert(have == need && need == 15);
        fish_dex_progress(&f, DEX_REWARDS - 1, &have, &need); assert(need == fish_dex_total() && have < need);
        /* banners one at a time, held while paused */
        f.state = ST_AIM; f.toast = -1;
        fish_tick(&f); assert(f.dex_toast >= 0 && f.dex_toast_t > 0);
        int first = f.dex_toast;
        for (int i = 0; i < DEX_TOAST_TICKS; i++) fish_tick(&f);
        fish_tick(&f); assert(f.dex_toast >= 0 && f.dex_toast != first);
        /* everything: the last prize, and nothing left to pay */
        for (int i = 0; i < species_count; i++) f.rec[i].count = 1;
        fish_dex_check(&f); assert(f.dex_claimed == (1u << DEX_REWARDS) - 1);
        /* a fresh catch pays at once */
        struct fish h; fish_init(&h, 4);
        for (int i = 0; i < 24; i++) h.rec[i + 30].count = 1;
        h.state = ST_AIM; fish_input(&h, "k d 218");
        unsigned before = h.dex_claimed;
        for (int t = 0; t < 30 * 60 * 30 && h.dex_claimed == before; t++) {
            fish_tick(&h);
            if (h.state == ST_BITE) fish_input(&h, "k d 218");
            if (h.state == ST_FIGHT) { if (h.fish_pos > h.bar_pos + 60) fish_input(&h, "w -20"); if (h.qte) fish_input(&h, "k d 218"); }
            if (h.state == ST_CAUGHT || h.state == ST_ESCAPED) fish_input(&h, "k d 218");
            if (h.state == ST_AIM) fish_input(&h, "k d 218");
        }
        assert(h.dex_claimed & 1u << 5);
        /* Centre opens the rewards list in the Fishpedia; Return closes it first */
        h.state = ST_AIM; h.aim_step = 0; fish_input(&h, "k u 170");
        h.pause_sel = PAUSE_DEX; fish_input(&h, "k d 218"); assert(h.state == ST_DEX && !h.dex_view);
        fish_input(&h, "k d 218"); assert(h.dex_view);
        fish_input(&h, "w -68"); assert(h.dex_rsel == 2);
        fish_input(&h, "k u 170"); assert(h.state == ST_DEX && !h.dex_view);
        fish_input(&h, "k u 170"); assert(h.state != ST_DEX);
        /* reset takes the rewards back */
        h.state = ST_OPTIONS; h.opt_sel = OPT_RESET; fish_input(&h, "k d 218"); fish_input(&h, "k d 218");
        assert(!h.dex_claimed && !h.dex_pending);
    }

    /* every pixel leaves opaque: the Q2's display reads alpha 0 as black */
    {
        static u32 frame[WIDTH * HEIGHT];
        struct fish f; fish_init(&f, 2);
        int states[] = { ST_TITLE, ST_AIM, ST_DEX, ST_SHOP, ST_OPTIONS };
        for (int k = 0; k < 5; k++) {
            f.state = states[k];
            for (int i = 0; i < WIDTH * HEIGHT; i++) frame[i] = 0;
            fish_render(&f, frame, HEIGHT);
            for (int i = 0; i < WIDTH * HEIGHT; i++) assert(frame[i] >> 24 == 0xff);
        }
    }

    /* depth, weights, hooks and bait */
    {
        struct fish f; fish_init(&f, 31);
        f.state = ST_AIM; f.scene = SCENE_LAKE;
        /* the starter split shot reaches 2 m: a third of the lake, the whole pond */
        assert(fish_depth_reach(&f) == 333);
        f.scene = SCENE_POND; assert(fish_depth_reach(&f) == 1000);
        f.scene = SCENE_SEA; assert(fish_depth_reach(&f) < 100);
        f.gear[GEAR_WEIGHT] = 4; assert(fish_depth_reach(&f) == 1000);
        f.gear[GEAR_WEIGHT] = 0; f.scene = SCENE_LAKE;
        /* a rod carries only so heavy a weight */
        f.coins = 100000;
        assert(fish_buy(&f, GEAR_WEIGHT) == 1 && f.gear[GEAR_WEIGHT] == 1);   /* egg sinker on bamboo */
        assert(fish_buy(&f, GEAR_WEIGHT) == 7 && f.gear[GEAR_WEIGHT] == 1);   /* bank sinker: rod too light */
        assert(fish_buy(&f, GEAR_ROD) == 1 && fish_buy(&f, GEAR_WEIGHT) == 1 && f.gear[GEAR_WEIGHT] == 2);
        assert(fish_depth_reach(&f) == 1000);                                  /* 6 m: the whole lake */
        /* bands: shallow fish don't bite deep */
        int lo, hi; fish_depth_band(DEPTH_DEEP, &lo, &hi); assert(lo > 500 && hi == 1000);
        for (int i = 0; i < species_count; i++) {
            if (species_table[i].depth == DEPTH_SHALLOW) assert(fish_depth_ok(i, 100) && !fish_depth_ok(i, 900));
            if (species_table[i].depth == DEPTH_DEEP) assert(!fish_depth_ok(i, 100) && fish_depth_ok(i, 900));
            if (species_table[i].rarity == 5) assert(species_table[i].depth == DEPTH_ANY && fish_size_class(i) == SIZE_GIANT && species_table[i].legendary);
        }
        /* the wheel sets the depth while the line is out: anticlockwise lets line out */
        f.gear[GEAR_WEIGHT] = 0;
        fish_input(&f, "k d 218"); ticks(&f, 16); assert(f.state == ST_WAIT && f.hook_depth < f.depth_set + 1);
        int d0 = f.depth_set;
        fish_input(&f, "w 60"); assert(f.depth_set > d0);
        fish_input(&f, "w 2000"); assert(f.depth_set == fish_depth_reach(&f) && f.depth_block_t > 0);   /* the weight's limit */
        ticks(&f, 60); assert(f.hook_depth == f.depth_set);                    /* it sinks there */
        fish_input(&f, "w -2000"); assert(f.depth_set == 0);
        ticks(&f, 30); assert(f.hook_depth == 0);
        render(&f);
        /* every cast uses one bait */
        struct fish b; fish_init(&b, 32); b.state = ST_AIM;
        b.lure_eq = 1; int worms = b.lures[0];
        fish_input(&b, "k d 218"); assert(b.lures[0] == worms - 1 && b.bite_lure == 1);
        fish_input(&b, "k d 218"); ticks(&b, 30); fish_input(&b, "k d 218");   /* reel in empty */
        if (b.state == ST_WAIT) fish_input(&b, "k d 218");
        /* a strike spends a hook; a fish too big bends it */
        struct fish h; fish_init(&h, 33); h.state = ST_AIM;
        assert(h.hook_eq == 1 && h.hooks[1] == 10);
        fish_input(&h, "k d 218"); ticks(&h, 16);
        int n = 0; while (h.state == ST_WAIT && n++ < 3000) fish_tick(&h);
        assert(h.state == ST_BITE);
        int big = fish_size_class(h.sh[h.hooked].species) > SIZE_MEDIUM;
        fish_input(&h, "k d 218");
        assert(h.hooks[1] == 9);
        assert(big ? h.state == ST_ESCAPED && h.escape == ESC_BENT : h.state == ST_FIGHT);
        /* the bent pin is free and endless, small fish only */
        assert(hook_table[HOOK_PIN].price == 0 && hook_table[HOOK_PIN].max == SIZE_LIGHT);
        h.hooks[1] = 1; h.hook_eq = 1; h.state = ST_BITE; h.hooked = 0; h.sh[0].mode = SH_NIBBLE; h.sh[0].species = 0;   /* bluegill */
        fish_input(&h, "k d 218"); assert(h.hooks[1] == 0 && h.hook_eq == HOOK_PIN && h.hook_ran_out);
        /* hooks come in packs from the shop; the tackle box puts one on */
        h.coins = 5000; h.state = ST_AIM;
        assert(fish_shop_activate(&h, SHOP_HOOK0 + 3) == 1 && h.hooks[HOOK_TREBLE] == hook_table[HOOK_TREBLE].pack);
        h.state = ST_PAUSE; h.back_state = ST_AIM; h.pause_sel = PAUSE_BOX; fish_input(&h, "k d 218"); assert(h.state == ST_BOX);
        h.box_sel = BOX_HOOK0 + HOOK_TREBLE; fish_input(&h, "k d 218"); assert(h.hook_eq == HOOK_TREBLE);
        h.box_sel = BOX_HOOK0 + 3; fish_input(&h, "k d 218"); assert(h.box_msg == 3 && h.hook_eq == HOOK_TREBLE);   /* none owned */
        render(&h);
        /* the treble sometimes lands a second fish */
        int doubles = 0;
        for (int k = 0; k < 60; k++) {
            struct fish t; fish_init(&t, 100 + k); t.state = ST_AIM; t.hooks[HOOK_TREBLE] = 3; t.hook_eq = HOOK_TREBLE;
            fish_input(&t, "k d 218"); ticks(&t, 16);
            int m = 0; while (t.state == ST_WAIT && m++ < 3000) fish_tick(&t);
            if (t.state != ST_BITE || fish_size_class(t.sh[t.hooked].species) > SIZE_HEAVY) continue;
            fish_input(&t, "k d 218"); if (t.state != ST_FIGHT) continue;
            t.progress = 999; ticks(&t, 3);
            if (t.state == ST_LANDING && t.bonus_species >= 0) { doubles++; assert(t.total == 2 && t.rec[t.bonus_species].count); }
        }
        assert(doubles > 5);
    }

    /* the Magical Carp roams: with the luckiest gear it turns up in every location */
    for (int sc = 0; sc < SCENE_COUNT; sc++) {
        struct fish f; fish_init(&f, 500 + sc);
        f.scene = sc; f.state = ST_AIM; f.lure_eq = LURE_GOLDEN + 1; f.lures[LURE_GOLDEN] = 99; f.ball_on = 3; f.ball_left = 999999;
        int seen = 0;
        for (int n = 0; n < 200000 && !seen; n++) {
            fish_tick(&f);
            for (int i = 0; i < MAX_SHADOWS; i++) seen |= f.sh[i].mode != SH_EMPTY && f.sh[i].species == 55;
            if (f.state != ST_AIM) f.state = ST_AIM;
        }
        assert(seen);
    }

    puts("Q2 Fishing gameplay and renderer tests passed");
    return 0;
}
