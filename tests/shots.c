/* Render representative screens to PPM for docs/screenshots. */
#include "fish.h"
#include <stdio.h>
#include <string.h>

/* Shots cast with one Centre press: while aiming the distance it also confirms
 * the spot (two-step aiming). */
static void input(struct fish *g, const char *msg) {
    if (g->state == ST_AIM && g->aim_step == 0 && !strcmp(msg, "k d 218")) fish_input(g, msg);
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
static u32 fb[WIDTH * HEIGHT];
static const char *dir;
static void shot(const struct fish *g0, const char *name) {
    struct fish tmp = *g0;                       /* effects show only where a shot is about them (fx-*, catch cards) */
    if (strncmp(name, "fx-", 3) && tmp.state != ST_CAUGHT) memset(&tmp.fx, 0, sizeof tmp.fx);
    const struct fish *g = &tmp;
    fish_render(g, fb, HEIGHT);
    char path[256]; snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; y++) for (int x = 0; x < WIDTH; x++) {
        u32 c = fb[x * HEIGHT + HEIGHT - 1 - y];
        unsigned char px[3] = { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}
static void ticks(struct fish *g, int n) { while (n-- > 0) fish_tick(g); }
static void reel(struct fish *g) {
    while (g->state == ST_FIGHT) { if (!play_qte(g) && (g->fish_pos > g->bar_pos + 100 || g->bar_vel < -12)) fish_input(g, "w -14"); fish_tick(g); }
}
static void pause_to(struct fish *g, int item) {
    while (g->state != ST_PAUSE && g->state != ST_AIM) fish_input(g, "k u 170");   /* out of any menu */
    if (g->state == ST_AIM) fish_input(g, "k u 170");
    fish_input(g, "w 1020");
    for (int i = 0; i < item; i++) fish_input(g, "w -34");
    fish_input(g, "k d 218");
}
static void bite(struct fish *g) {
    fish_input(g, "k d 218"); ticks(g, 16);
    while (g->state == ST_WAIT) fish_tick(g);
}
int main(int argc, char **argv) {
    dir = argc > 1 ? argv[1] : ".";
    struct fish g;
    render_init();
    fish_init(&g, 7);
    ticks(&g, 10); shot(&g, "01-title");
    fish_input(&g, "w -40"); shot(&g, "01b-title-options");
    fish_input(&g, "w 40");
    fish_input(&g, "k d 218"); shot(&g, "02-travel");
    fish_input(&g, "k d 218"); g.aim_dist = 380; g.aim_side = 560; ticks(&g, 40); shot(&g, "03-aim");
    g.aim_step = 1; g.aim_dist = 720; ticks(&g, 6); shot(&g, "03b-aim-side");
    g.aim_step = 0; g.aim_dist = 380;
    fish_input(&g, "k d 218"); ticks(&g, 16);
    while (g.state == ST_WAIT && !(g.hooked >= 0 && g.sh[g.hooked].mode == SH_NIBBLE)) fish_tick(&g);
    ticks(&g, 3); shot(&g, "04-nibble");
    while (g.state == ST_WAIT) fish_tick(&g);
    ticks(&g, 2); shot(&g, "05-bite");
    {   /* the depth gauge: a deep fish out of the split shot's reach */
        struct fish d = g;
        d.state = ST_WAIT; d.hooked = -1; d.wait_t = 50;
        for (int i = 0; i < MAX_SHADOWS; i++) if (d.sh[i].mode != SH_EMPTY) { d.sh[i].mode = SH_WANDER; d.sh[i].alpha = 255; d.sh[i].depth = 120 + i * 170; }
        d.depth_set = d.hook_depth = fish_depth_reach(&d); d.depth_block_t = 30;
        shot(&d, "05b-depth");
    }
    fish_input(&g, "k d 218");
    for (int i = 0; i < 50 && !g.qte; i++) { if (g.fish_pos > g.bar_pos + 100) fish_input(&g, "w -14"); fish_tick(&g); }
    shot(&g, "06-reel");
    /* one frame of each quick-time event */
    { struct fish q = g; static const char *names[QTE_KINDS] = { "", "06a-jump", "06b-run", "06c-sprint", "06d-tug" };
      for (int k = 1; k < QTE_KINDS; k++) {
          q = g; q.qte = k; q.qte_t = 0; q.qte_val = 0;
          q.qte_len = k == QTE_JUMP ? 30 : 60; q.qte_need = k == QTE_RUN ? 1000 : k == QTE_SPRINT ? 300 : 8;
          int t = k == QTE_JUMP ? 17 : 24;
          for (int i = 0; i < t; i++) { q.qte_t++; q.frame++; if (k == QTE_RUN) q.qte_val += 22; if (k == QTE_SPRINT) q.qte_val += 7; if (k == QTE_MASH && i % 5 == 0) q.qte_val++; }
          shot(&q, names[k]);
      }
      q = g; q.qte = 0; q.qte_flash = 28; q.qte_result = QTE_PERFECT; shot(&q, "06e-perfect"); }
    reel(&g);
    if (g.state == ST_LANDING) { ticks(&g, 9); shot(&g, "07-pullup"); ticks(&g, 20); shot(&g, "08-reveal"); ticks(&g, LAND_TICKS); }
    if (g.state == ST_CAUGHT) { ticks(&g, 24); shot(&g, "09-caught"); }
    /* a well-stocked save for the menus */
    for (int i = 0; i < species_count; i++) if (i % 3 != 2 && species_table[i].rarity < 5) { g.rec[i].count = 1 + i % 4; g.rec[i].best_mm = species_table[i].max_mm * 8 / 10; }
    g.coins = 520; g.gear[GEAR_ROD] = 1; g.gear[GEAR_BOBBER] = 2; g.rod_dur = 31;
    g.lures[0] = 12; g.lures[3] = 3; g.lures[5] = 1; g.balls[0] = 2; g.lure_eq = 4;
    fish_input(&g, "k d 218"); fish_input(&g, "k u 170"); ticks(&g, 2); shot(&g, "10-pause");
    fish_input(&g, "k u 170");
    pause_to(&g, PAUSE_DEX); fish_input(&g, "w -500"); shot(&g, "11-fishpedia");
    g.dex_sel = 2; shot(&g, "12-fishpedia-unknown");
    pause_to(&g, PAUSE_SHOP); fish_input(&g, "w -34"); shot(&g, "13-shop");
    g.shop_sel = GEAR_WEIGHT; shot(&g, "13a-shop-weight");
    g.shop_sel = SHOP_HOOK0 + 1; shot(&g, "13d-shop-hooks");
    g.shop_sel = SHOP_LURE0 + 2; shot(&g, "13b-shop-lures");
    g.shop_sel = SHOP_BALL0 + 1; shot(&g, "13c-shop-balls");
    pause_to(&g, PAUSE_BOX); g.box_sel = BOX_HOOK0 + 1; shot(&g, "19a-tackle-box-hooks");
    g.box_sel = BOX_LURE0 + 3; shot(&g, "19-tackle-box");
    g.box_sel = BOX_BALL0; fish_input(&g, "k d 218"); g.box_msg_t = 99; shot(&g, "19b-tackle-box-ball");
    while (g.state != ST_AIM) fish_input(&g, "k u 170");
    ticks(&g, 300); shot(&g, "20-bait-ball");
    pause_to(&g, PAUSE_TRAVEL); fish_input(&g, "w -34"); shot(&g, "14-travel-unlocked");
    fish_input(&g, "k d 218"); ticks(&g, 120); shot(&g, "15-river");
    pause_to(&g, PAUSE_TRAVEL); fish_input(&g, "w -34"); fish_input(&g, "k d 218");
    /* make sure a fin is on screen at the sea */
    for (int n = 0; n < 400; n++) { int fin = 0; for (int i = 0; i < MAX_SHADOWS; i++) fin |= g.sh[i].mode == SH_WANDER && g.sh[i].size == SHADOW_FIN && g.sh[i].alpha > 200; if (fin) break; ticks(&g, 1); if (n % 60 == 59) { g.spawn_t = 0; g.sh[n / 60 % MAX_SHADOWS].mode = SH_EMPTY; } }
    { int f = -1; for (int i = 0; i < MAX_SHADOWS; i++) if (g.sh[i].size == SHADOW_FIN && g.sh[i].mode == SH_WANDER) f = i;
      if (f < 0) { g.sh[0].size = SHADOW_FIN; g.sh[0].mode = SH_WANDER; g.sh[0].alpha = 255; } }  /* show a fin */
    shot(&g, "16-sea");
    g.lure_eq = 0;
    bite(&g); fish_input(&g, "k d 218"); reel(&g);
    if (g.state == ST_LANDING) { ticks(&g, LAND_TICKS); }
    if (g.state == ST_CAUGHT) { ticks(&g, 24); shot(&g, "17-sea-caught"); }
    fish_input(&g, "k d 218");
    /* the Kraken surfaces: the bay's legendary, a massive glinting shadow */
    { int moby = -1; for (int i = 0; i < species_count; i++) if (species_table[i].legendary && species_table[i].rarity == 5 && species_table[i].habitat == HABITAT_SEA) moby = i;
      for (int i = 0; i < MAX_SHADOWS; i++) if (g.sh[i].mode != SH_EMPTY) g.sh[i].mode = SH_EMPTY;
      g.sh[0] = (struct shadow){ SH_WANDER, moby, SHADOW_MASSIVE, 9999, 255, 99999, 230, 205, 230, 205, 0.2f, -1, 300 };
      g.sh[1] = (struct shadow){ SH_WANDER, 0, SHADOW_SMALL, 9999, 255, 99999, 170, 250, 170, 250, 0.2f, 1, 100 };
      g.spawn_t = 99999; g.frame = 90 * 3 + 12; shot(&g, "21-mythic-shadow");
      /* and the card for landing it */
      g.state = ST_CAUGHT; g.state_t = 30; g.catch_species = moby; g.catch_mm = 11800; g.catch_new = 1; g.catch_coins = 12000; g.rod_broke = 1;
      shot(&g, "22-mythic-caught"); g.rod_broke = 0;
      /* and the roaming Magical Carp, here in the pond */
      g.catch_species = 55; g.catch_mm = 610; g.catch_coins = 5000; shot(&g, "22b-legendary-carp");
      /* and trash, which costs */
      for (int i = 0; i < species_count; i++) if (!strcmp(species_table[i].id, "TRASHTIRE")) g.catch_species = i;
      g.catch_new = 0; g.catch_mm = 640; g.catch_coins = -62; g.bonus_species = -1; g.rod_broke = 0; shot(&g, "22c-trash");
      g.state = ST_AIM; }
    pause_to(&g, PAUSE_OPTIONS); shot(&g, "18-options");
    /* daily challenges: one done, one under way */
    fish_set_day(&g, 20434, 13 * 3600 + 28 * 60);
    g.daily[0] = (struct daily){ DAY_CATCH_AT, REWARD_COINS, 0, 1, SCENE_RIVER, 4, 4, 180 };
    g.daily[1] = (struct daily){ DAY_ON_LURE, REWARD_LURE, 3, 0, 3, 3, 1, 3 };
    g.daily[2] = (struct daily){ DAY_PERFECT, REWARD_BALL, 1, 0, 0, 3, 2, 1 };
    g.daily_bonus_done = 0;
    pause_to(&g, PAUSE_DAILY); shot(&g, "23-daily");
    while (g.state != ST_AIM) fish_input(&g, "k u 170");
    g.toast = 0; g.toast_t = DAILY_TOAST_TICKS - 20; shot(&g, "24-daily-done");
    pause_to(&g, PAUSE_RESUME); fish_input(&g, "k u 170"); g.toast = -1; g.toast_t = 0; shot(&g, "25-pause-daily");
    /* time of day: the same lake at dawn, midday, dusk and night (a winter day) */
    { static const int hour[4] = { 6, 12, 18, 22 };
      static const char *const nm[4] = { "26-dawn", "27-day", "28-dusk", "29-night" };
      struct fish q = g;
      for (int i = 0; i < MAX_SHADOWS; i++) q.sh[i].mode = SH_EMPTY;
      q.spawn_t = 99999; q.hints = 0; q.state = ST_AIM;
      for (int k = 0; k < 4; k++) { fish_set_day(&q, 20434, hour[k] * 3600 + 15 * 60); shot(&q, nm[k]); }
      q.rec[6].count = 3; q.rec[6].best_mm = 640; q.dex_sel = 0;
      fish_set_day(&q, 20434, 22 * 3600);
      pause_to(&q, PAUSE_DEX);
      for (int i = 0; i < species_count; i++) if (fish_dex_order(i) == 6) q.dex_sel = i;
      shot(&q, "30-fishpedia-when");
      /* Fishpedia rewards: the list, then a banner over the lake */
      fish_dex_check(&q); q.dex_pending = 0; q.dex_toast = -1; q.dex_toast_t = 0;
      fish_input(&q, "k d 218"); q.dex_rsel = 3; shot(&q, "31-fishpedia-rewards");
      q.state = ST_AIM; q.dex_view = 0; fish_set_day(&q, 20434, 12 * 3600);
      q.dex_toast = 0; q.dex_toast_t = DEX_TOAST_TICKS - 20; shot(&q, "32-fishpedia-reward-banner"); }
    /* one frame per rod for docs/rods.png */
    fish_init(&g, 3);
    fish_input(&g, "k d 218"); fish_input(&g, "k d 218");
    for (int i = 0; i < MAX_SHADOWS; i++) g.sh[i].mode = SH_EMPTY;
    g.spawn_t = 99999; g.hints = 0;
    for (int t = 0; t < GEAR_TIERS; t++) {
        char name[16]; snprintf(name, sizeof name, "rod-%d", t);
        g.gear[GEAR_ROD] = (unsigned char)t; shot(&g, name);
    }
    /* one frame per reel for docs/reels.png (each on the rod of the same tier) */
    for (int t = 0; t < GEAR_TIERS; t++) {
        char name[16]; snprintf(name, sizeof name, "reel-%d", t);
        g.gear[GEAR_ROD] = g.gear[GEAR_REEL] = (unsigned char)t; g.reel_angle = 150; shot(&g, name);
    }
    g.gear[GEAR_REEL] = 0;
    /* effects, for docs/effects.png: a still from each */
    {
        struct fish base = g, q;
        base.gear[GEAR_ROD] = 2; base.state = ST_WAIT; base.bob_x = 230; base.bob_y = 214;
        base.hook_depth = base.depth_set = 200; base.hooked = -1; base.wait_t = 0;
        memset(&base.fx.p, 0, sizeof base.fx.p);
#define FX(setup, ev, n, name) do { q = base; setup; fish_sfx(&q, ev); for (int i_ = 0; i_ < (n); i_++) { q.frame++; fish_fx_tick(&q); } shot(&q, name); } while (0)
        FX((void)0, SFX_BITE, 5, "fx-01-bite-splash");
        FX(q.depth_set = 900, SFX_NONE, 40, "fx-02-hook-sinking");
        FX((q.state = ST_ESCAPED, q.state_t = 4, q.escape = ESC_SNAP), SFX_SNAP, 5, "fx-03-line-snap");
        FX((q.state = ST_ESCAPED, q.state_t = 4, q.escape = ESC_BENT), SFX_BENT, 4, "fx-04-hook-bent");
        FX((q.state = ST_ESCAPED, q.state_t = 4, q.escape = ESC_LOST, q.rod_broke = 1, q.rod_dur = 0), SFX_ROD_BROKE, 7, "fx-05-rod-broke");
        FX((q.state = ST_AIM, q.aim_step = 0), SFX_LEGEND_NEAR, 45, "fx-06-legendary-near");
        FX((q.state = ST_CAUGHT, q.state_t = 30, q.catch_species = 6, q.catch_mm = 420, q.catch_new = 1, q.catch_coins = 240), SFX_NEW, 22, "fx-07-new-species");
        { int leg = 0; for (int i = 0; i < species_count; i++) if (species_table[i].legendary && species_table[i].rarity == 5) { leg = i; break; }
          FX((q.state = ST_CAUGHT, q.state_t = 30, q.catch_species = leg, q.catch_mm = 1000, q.catch_new = 1, q.catch_coins = 6000), SFX_MYTHIC, 9, "fx-08-legendary-catch"); }
        FX((q.state = ST_CAUGHT, q.state_t = 30, q.catch_species = 6, q.catch_mm = 420, q.catch_coins = 120), SFX_CATCH, 16, "fx-09-coins");
        FX((q.state = ST_SHOP, q.shop_sel = GEAR_HOOK, q.coins = 9000, fish_render(&q, fb, HEIGHT)), SFX_UPGRADE, 6, "fx-10-shop-upgrade");
        FX((q.state = ST_SHOP, q.shop_sel = SHOP_LURE0 + 4, q.coins = 3, fish_render(&q, fb, HEIGHT)), SFX_NO_COINS, 3, "fx-11-shop-cant-afford");
        FX((q.state = ST_TRAVEL, q.travel_sel = SCENE_SWAMP, q.travel_msg_t = 0), SFX_LOCKED, 3, "fx-12-locked");
    }
    return 0;
}
