/* Q2 Fishing game rules: menus, casting, fish shadows, bites and the
 * wheel-driven catch meter.  Pure logic, no platform calls, so it builds
 * and runs in the host tests. */
#include "fish.h"

#define PI 3.14159265f

static int clampi(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }
static float clampf(float n, float lo, float hi) { return n < lo ? lo : n > hi ? hi : n; }
static float absf(float n) { return n < 0 ? -n : n; }
static unsigned rnd(struct fish *g) { unsigned x = g->rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return g->rng = x; }
static int range(struct fish *g, int lo, int hi) { return lo + (int)(rnd(g) % (unsigned)(hi - lo + 1)); }
static float dist2(float ax, float ay, float bx, float by) { return (ax - bx) * (ax - bx) + (ay - by) * (ay - by); }

/* sin on [0,pi] (Bhaskara I), enough for arcs and wobble */
static float sin_0pi(float x) { return 16 * x * (PI - x) / (5 * PI * PI - 4 * x * (PI - x)); }
static float fsin(float x) {
    while (x < 0) x += 2 * PI;
    while (x >= 2 * PI) x -= 2 * PI;
    return x < PI ? sin_0pi(x) : -sin_0pi(x - PI);
}

static const int wheel_pct[3] = { 65, 100, 150 };

const char *const gear_line_names[GEAR_LINES] = { "ROD", "REEL", "HOOK", "BOBBER" };
const struct gear_tier gear_table[GEAR_LINES][GEAR_TIERS] = {
    { { "BAMBOO ROD",     "BIGGER CATCH BAR",       0, 300, 0, 0xc89a50 },
      { "FIBERGLASS ROD", "BIGGER CATCH BAR",     120, 340, 0, 0x4a9ad8 },
      { "GRAPHITE ROD",   "BIGGER CATCH BAR",     450, 385, 0, 0x3c3c4c },
      { "CARBON ROD",     "BIGGER CATCH BAR",    1400, 430, 0, 0xd8402a },
      { "LEGEND ROD",     "BIGGER CATCH BAR",    4000, 480, 0, 0xffc83a } },
    { { "OLD REEL",       "FASTER REELING",         0,   4, 0, 0x9aa4ae },
      { "SPIN REEL",      "FASTER REELING",       90,   5, 0, 0x4a9ad8 },
      { "BAITCASTER",     "FASTER REELING",      350,   6, 0, 0x3c3c4c },
      { "PRO REEL",       "FASTER REELING",     1100,   7, 0, 0xd8402a },
      { "GOLDEN REEL",    "FASTER REELING",     3200,   8, 0, 0xffc83a } },
    { { "RUSTY HOOK",     "MORE TIME TO STRIKE",    0,   0, 0, 0x9a6a4a },
      { "STEEL HOOK",     "MORE TIME TO STRIKE",  70,   4, 0, 0xc8d0d8 },
      { "BARBED HOOK",    "+ FISH SLIP OFF LESS", 280,   7, 1, 0x8a9aa8 },
      { "CIRCLE HOOK",    "+ FISH SLIP OFF LESS", 900,  10, 2, 0xd8402a },
      { "DIAMOND HOOK",   "+ FISH SLIP OFF LESS",2600,  14, 3, 0x9ae8ff } },
    { { "CORK BOBBER",    "ATTRACTS FISH",          0,  80, 0, 0xc89a64 },
      { "RED BOBBER",     "ATTRACTS FISH",        60,  95, 10, 0xe2463a },
      { "GLOW BOBBER",    "+ MORE RARE FISH",    240, 110, 30, 0x6af06a },
      { "FEATHER BOBBER", "+ MORE RARE FISH",    800, 125, 60, 0xa86ae8 },
      { "GOLDEN BOBBER",  "+ MORE RARE FISH",   2400, 145, 100, 0xffc83a } },
};
static const struct gear_tier *gear(const struct fish *g, int line) {
    int t = g->gear[line] < GEAR_TIERS ? g->gear[line] : GEAR_TIERS - 1;
    return &gear_table[line][t];
}

int fish_buy(struct fish *g, int line) {
    if (line < 0 || line >= GEAR_LINES) return 0;
    if (g->gear[line] + 1 >= GEAR_TIERS) return 3;
    unsigned price = gear_table[line][g->gear[line] + 1].price;
    if (g->coins < price) return 2;
    g->coins -= price;
    g->gear[line]++;
    g->dirty = 1;
    return 1;
}

void fish_aim_point(int aim, float *x, float *y) {
    float t = aim / 1000.0f;
    *x = 150 + t * 150;
    *y = 258 - 76 * sin_0pi(PI * (0.08f + 0.84f * t));
}

int fish_meter_y(int units) {
    int top = METER_Y + 8, bottom = METER_Y + METER_H - 8;
    return bottom - units * (bottom - top) / 1000;
}

int fish_species_found(const struct fish *g) {
    int n = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) n += g->rec[i].count > 0;
    return n;
}

int fish_habitat_found(const struct fish *g, int habitat, int *total) {
    int n = 0, t = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++)
        if (species_table[i].habitat == habitat) { t++; n += g->rec[i].count > 0; }
    if (total) *total = t;
    return n;
}

static const int scene_needs[SCENE_COUNT] = { 0, 6, 15 };
int fish_scene_needs(int scene) { return scene >= 0 && scene < SCENE_COUNT ? scene_needs[scene] : 999; }
int fish_scene_unlocked(const struct fish *g, int scene) { return fish_species_found(g) >= fish_scene_needs(scene); }

/* Fishpedia lists fish by location, then in table order. */
int fish_dex_order(int i) {
    int k = 0;
    for (int h = 0; h < HABITAT_COUNT; h++)
        for (int s = 0; s < species_count && s < MAX_SPECIES; s++)
            if (species_table[s].habitat == h && k++ == i) return s;
    return 0;
}

float fish_shadow_half(int size) {
    static const float half[9] = { 6, 4, 5.5f, 7.5f, 9.5f, 12, 15, 15, 15 };
    return half[size >= 0 && size <= 8 ? size : 0];
}

static void ripple(struct fish *g, float x, float y, int big) {
    int oldest = 0;
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (g->rip[i].age == 0) { oldest = i; break; }
        if (g->rip[i].age > g->rip[oldest].age) oldest = i;
    }
    g->rip[oldest] = (struct ripple){ x, y, 1, big };
}

static int pick_species(struct fish *g, float y) {
    int total = 0, w[MAX_SPECIES];
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) {
        const struct species_info *s = &species_table[i];
        w[i] = s->habitat == g->scene ? s->weight : 0;
        if (s->rarity >= 3 && y < 205) w[i] *= 2;          /* rarer fish out deep */
        if (s->rarity >= 2) w[i] += w[i] * gear(g, GEAR_BOBBER)->bonus / 100;
        if (s->rarity == 1 && y > 240) w[i] += w[i] / 2;   /* small fry near shore */
        total += w[i];
    }
    int r = (int)(rnd(g) % (unsigned)(total ? total : 1));
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) { if (r < w[i]) return i; r -= w[i]; }
    return 0;
}

static void new_wander_target(struct fish *g, struct shadow *s) {
    s->tx = (float)range(g, WATER_X0 + 6, WATER_X1 - 6);
    s->ty = (float)range(g, WATER_Y0 + 4, WATER_Y1 - 4);
    s->timer = range(g, 60, 200);
}

static void spawn_shadow(struct fish *g, struct shadow *s) {
    *s = (struct shadow){0};
    s->mode = SH_WANDER;
    s->x = (float)range(g, WATER_X0 + 10, WATER_X1 - 10);
    s->y = (float)range(g, WATER_Y0 + 6, WATER_Y1 - 6);
    s->species = pick_species(g, s->y);
    s->size = species_table[s->species].shadow;
    s->speed = 0.25f + (float)range(g, 0, 20) / 100.0f;
    s->facing = rnd(g) & 1 ? 1 : -1;
    s->alpha = 0;
    new_wander_target(g, s);
}

static void spawn_all(struct fish *g) {
    for (int i = 0; i < MAX_SHADOWS; i++) g->sh[i].mode = SH_EMPTY;
    for (int i = 0; i < 3; i++) { spawn_shadow(g, &g->sh[i]); g->sh[i].alpha = 255; }
    g->spawn_t = 90;
}

void fish_init(struct fish *g, unsigned seed) {
    *g = (struct fish){0};
    g->rng = seed ? seed : 1;
    g->state = ST_TITLE;
    g->wheel_speed = 1;
    g->hints = 1;
    g->aim = 500;
    g->hooked = -1;
    g->bar_size = 300;
    fish_aim_point(g->aim, &g->bob_x, &g->bob_y);
    spawn_all(g);
}

static void set_state(struct fish *g, int st) { g->state = st; g->state_t = 0; g->menu_acc = 0; }

static void flee(struct fish *g, int i) {
    if (i < 0) return;
    struct shadow *s = &g->sh[i];
    if (s->mode == SH_EMPTY) return;
    s->mode = SH_FLEE;
    float dx = s->x - g->bob_x, dy = s->y - g->bob_y;
    float d = absf(dx) + absf(dy) + 0.01f;
    s->tx = s->x + dx / d * 120; s->ty = s->y + dy / d * 60;
    s->speed = 2.6f;
    s->facing = dx < 0 ? -1 : 1;
}

static void escape(struct fish *g, int why) {
    flee(g, g->hooked);
    g->hooked = -1;
    g->escape = why;
    g->dip = 0;
    if (g->spawn_t < 40) g->spawn_t = 40;
    set_state(g, ST_ESCAPED);
}

static void to_aim(struct fish *g) {
    if (g->hooked >= 0 && g->sh[g->hooked].mode != SH_EMPTY) g->sh[g->hooked].mode = SH_WANDER;
    g->hooked = -1;
    g->dip = 0;
    set_state(g, ST_AIM);
}

static void cast(struct fish *g) {
    fish_aim_point(g->aim, &g->cast_x, &g->cast_y);
    set_state(g, ST_CAST);
}

static void land(struct fish *g) {
    g->bob_x = g->cast_x; g->bob_y = g->cast_y;
    ripple(g, g->bob_x, g->bob_y, 1);
    for (int i = 0; i < MAX_SHADOWS; i++)   /* plopping right on a fish spooks it */
        if (g->sh[i].mode == SH_WANDER && dist2(g->sh[i].x, g->sh[i].y, g->bob_x, g->bob_y) < 14 * 14) flee(g, i);
    g->hooked = -1;
    g->wait_t = 0;
    set_state(g, ST_WAIT);
}

static void approach(struct fish *g, int i) {
    struct shadow *s = &g->sh[i];
    const struct species_info *sp = &species_table[s->species];
    g->hooked = i;
    s->mode = SH_APPROACH;
    s->facing = g->bob_x < s->x ? -1 : 1;
    float half = fish_shadow_half(s->size);  /* mouth meets the bobber */
    s->tx = g->bob_x - s->facing * half;
    s->ty = g->bob_y + 2;
    s->speed = 0.35f + sp->rarity * 0.05f;
    g->nibbles = range(g, 0, 1 + sp->rarity / 2);
    g->next_nibble = range(g, 20, 40);
}

static void start_fight(struct fish *g) {
    const struct species_info *sp = &species_table[g->sh[g->hooked].species];
    g->sh[g->hooked].mode = SH_HOOKED;
    g->hook_x = g->sh[g->hooked].x; g->hook_y = g->sh[g->hooked].y;
    g->bar_size = gear(g, GEAR_ROD)->stat;
    g->bar_pos = 0; g->bar_vel = 0;
    g->fish_pos = 180; g->fish_vel = 0;
    g->fish_target = (float)range(g, 150, 600);
    g->progress = 300;
    g->grace = 30;
    g->qte = QTE_NONE; g->qte_flash = 0; g->qte_result = 0;
    g->next_qte = range(g, 45, 70) + (sp->difficulty < 15 ? 45 : 0);
    g->dip = 0;
    ripple(g, g->bob_x, g->bob_y, 1);
    set_state(g, ST_FIGHT);
}

static void land_catch(struct fish *g) {
    int si = g->sh[g->hooked].species;
    const struct species_info *sp = &species_table[si];
    int r = range(g, 0, 1000);
    int t = r * r / 1000;                       /* most fish are on the small side */
    if (range(g, 0, 99) < 6) t = range(g, 800, 1000); /* the odd trophy */
    g->catch_species = si;
    g->catch_mm = sp->min_mm + (sp->max_mm - sp->min_mm) * t / 1000;
    struct record *rec = &g->rec[si];
    g->catch_new = rec->count == 0;
    g->catch_record = !g->catch_new && g->catch_mm > rec->best_mm;
    if (rec->count < 65535) rec->count++;
    if (g->catch_mm > rec->best_mm) rec->best_mm = (unsigned short)g->catch_mm;
    /* value scales with size: smallest 0.6x, biggest 1.5x; first catch pays double */
    g->catch_coins = sp->value * (600 + 900 * t / 1000) / 1000;
    if (g->catch_coins < 1) g->catch_coins = 1;
    if (g->catch_new) g->catch_coins += sp->value;
    g->coins = g->coins > 9999999u - (unsigned)g->catch_coins ? 9999999u : g->coins + (unsigned)g->catch_coins;
    if (g->total < 9999999u) g->total++;
    g->dirty = 1;
    g->sh[g->hooked].mode = SH_EMPTY;
    g->hooked = -1;
    if (g->spawn_t < 50) g->spawn_t = 50;
    ripple(g, g->bob_x, g->bob_y, 1);
    g->land_x = g->bob_x; g->land_y = g->bob_y;
    set_state(g, ST_LANDING);   /* reveal the fish before the card */
}

static void update_shadows(struct fish *g) {
    int alive = 0;
    for (int i = 0; i < MAX_SHADOWS; i++) {
        struct shadow *s = &g->sh[i];
        if (s->mode == SH_EMPTY) continue;
        alive++;
        if (s->mode != SH_FLEE && s->alpha < 255) s->alpha = clampi(s->alpha + 8, 0, 255);
        if (s->mode == SH_HOOKED) continue;
        float dx = s->tx - s->x, dy = s->ty - s->y;
        float d = absf(dx) + absf(dy);
        if (s->mode == SH_NIBBLE) {
            s->x = s->tx + fsin(g->frame * 0.5f) * 0.6f;
            continue;
        }
        if (d > 0.5f) {
            float step = s->speed / d;
            if (step > 1) step = 1;
            s->x += dx * step; s->y += dy * step;
            if (absf(dx) > 1.5f) s->facing = dx < 0 ? -1 : 1;
        }
        if (s->mode == SH_WANDER) {
            if (d < 2 || --s->timer <= 0) new_wander_target(g, s);
        } else if (s->mode == SH_APPROACH) {
            if (d < 1.2f) { s->mode = SH_NIBBLE; s->x = s->tx; s->y = s->ty; }
        } else if (s->mode == SH_FLEE) {
            s->alpha -= 14;
            if (s->alpha <= 0 || d < 2) { s->mode = SH_EMPTY; s->alpha = 0; alive--; }
        }
    }
    if (alive < 3 && --g->spawn_t <= 0) {
        for (int i = 0; i < MAX_SHADOWS; i++)
            if (g->sh[i].mode == SH_EMPTY) { spawn_shadow(g, &g->sh[i]); break; }
        g->spawn_t = range(g, 70, 160);
    }
}

static void update_wait(struct fish *g) {
    g->wait_t++;
    if (g->hooked < 0) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < MAX_SHADOWS; i++) {
            struct shadow *s = &g->sh[i];
            if (s->mode != SH_WANDER || s->alpha < 200) continue;
            float d = dist2(s->x, s->y, g->bob_x, g->bob_y);
            if (d < bd) { bd = d; best = i; }
            int r = gear(g, GEAR_BOBBER)->stat;
            if (d < (float)(r * r) && g->wait_t > 12 && range(g, 0, 99) < 4 + g->gear[GEAR_BOBBER]) { approach(g, i); return; }
        }
        if (g->wait_t > 150 && best >= 0) approach(g, best);
        else if (g->wait_t > 150 && best < 0) g->spawn_t = 0;
        return;
    }
    struct shadow *s = &g->sh[g->hooked];
    if (s->mode != SH_NIBBLE) return;
    if (--g->next_nibble > 0) return;
    const struct species_info *sp = &species_table[s->species];
    if (g->nibbles > 0) {
        g->nibbles--;
        g->dip = 6;
        ripple(g, g->bob_x, g->bob_y, 0);
        g->next_nibble = range(g, 24, 54);
    } else {
        g->dip = 999;
        ripple(g, g->bob_x, g->bob_y, 1);
        g->bite_window = 26 - sp->difficulty / 9 + gear(g, GEAR_HOOK)->stat;
        set_state(g, ST_BITE);
    }
}

/* ---- quick-time events ----
 * Every few seconds the fish does something and the catch meter pauses:
 *   JUMP   it leaps: press Centre as the ring meets the target
 *   RUN    it takes line: stop reeling (or turn back) or the line tension snaps it
 *   SPRINT it tires: spin clockwise fast to fill the bar in time
 *   MASH   tug-of-war: press Centre again and again
 * Winning moves the catch gauge on; failing sets it back. */
static void start_qte(struct fish *g, const struct species_info *sp) {
    static const int weight[5][QTE_KINDS] = {
        /* none jump run sprint mash */
        { 0, 15, 15, 40, 30 },   /* smooth  */
        { 0, 25, 25, 25, 25 },   /* mixed   */
        { 0, 40, 20, 25, 15 },   /* dart    */
        { 0, 10, 45, 20, 25 },   /* sinker  */
        { 0, 45, 10, 25, 20 },   /* floater */
    };
    const int *w = weight[sp->behavior < 5 ? sp->behavior : 1];
    int r = range(g, 0, 99), k = QTE_JUMP;
    while (k < QTE_KINDS - 1 && r >= w[k]) { r -= w[k]; k++; }
    if (k == g->qte_last && range(g, 0, 1)) k = k % (QTE_KINDS - 1) + 1;   /* mix it up */
    int d = sp->difficulty;
    g->qte = k; g->qte_t = 0; g->qte_val = 0;
    switch (k) {
    case QTE_JUMP: g->qte_len = 34 - d / 7; g->qte_need = 0; break;
    case QTE_RUN: g->qte_len = 45 + d / 4; g->qte_val = 250; g->qte_need = 1000; break;
    case QTE_SPRINT: g->qte_len = 66; g->qte_need = 230 + d * 5 / 2; break;
    default: g->qte_len = 60; g->qte_need = 6 + d / 14; break;
    }
}

static void finish_qte(struct fish *g, int result, int d) {
    static const int bonus[QTE_KINDS] = { 0, 130, 90, 150, 120 };
    static const int penalty[QTE_KINDS] = { 0, 220, 280, 200, 220 };
    int k = g->qte;
    if (result == QTE_FAIL && k == QTE_RUN && d >= 60) {   /* big fish: the line snaps */
        g->qte = QTE_NONE;
        escape(g, ESC_SNAP);
        return;
    }
    if (result == QTE_FAIL) g->progress -= penalty[k] + d;
    else g->progress += bonus[k] + (result == QTE_PERFECT ? 70 : 0);
    if (result == QTE_FAIL) ripple(g, g->bob_x, g->bob_y, 1);
    g->qte_last = k;
    g->qte = QTE_NONE;
    g->qte_result = result;
    g->qte_flash = 30;
    g->grace = 12;
    g->next_qte = range(g, 70, 120) - d / 2 + (d < 15 ? 45 : 0);
    if (g->next_qte < 45) g->next_qte = 45;
}

static void update_qte(struct fish *g, int d) {
    g->qte_t++;
    int cw = g->wheel_tick;
    switch (g->qte) {
    case QTE_JUMP:
        if (g->qte_t > g->qte_len) finish_qte(g, QTE_FAIL, d);
        break;
    case QTE_RUN:
        g->qte_val += 3 + (cw > 0 ? cw * 6 : cw * 4);
        if (g->qte_val < 0) g->qte_val = 0;
        if (g->qte_val >= g->qte_need) finish_qte(g, QTE_FAIL, d);
        else if (g->qte_t >= g->qte_len) finish_qte(g, QTE_OK, d);
        break;
    case QTE_SPRINT:
        if (cw > 0) g->qte_val += cw;
        if (g->qte_val >= g->qte_need) finish_qte(g, g->qte_t < g->qte_len * 2 / 3 ? QTE_PERFECT : QTE_OK, d);
        else if (g->qte_t >= g->qte_len) finish_qte(g, QTE_FAIL, d);
        break;
    case QTE_MASH:
        if (g->qte_val >= g->qte_need) finish_qte(g, QTE_OK, d);
        else if (g->qte_t >= g->qte_len) finish_qte(g, QTE_FAIL, d);
        break;
    default: break;
    }
}

int fish_jump_ring(const struct fish *g) {
    if (g->qte != QTE_JUMP || g->qte_len <= 0) return 0;
    int r = 1000 - g->qte_t * 1000 / g->qte_len;
    return r < 0 ? 0 : r;
}

static void fight_press(struct fish *g) {
    if (g->qte == QTE_JUMP) {
        const struct species_info *sp = &species_table[g->sh[g->hooked].species];
        int r = fish_jump_ring(g);
        int res = r >= JUMP_PERFECT_LO && r <= JUMP_PERFECT_HI ? QTE_PERFECT : r >= JUMP_LO && r <= JUMP_HI ? QTE_OK : QTE_FAIL;
        finish_qte(g, res, sp->difficulty);
    } else if (g->qte == QTE_MASH) g->qte_val++;
}

static void update_fight(struct fish *g) {
    struct shadow *s = &g->sh[g->hooked];
    const struct species_info *sp = &species_table[s->species];
    float d = sp->difficulty;
    if (g->qte_flash > 0) g->qte_flash--;
    if (g->qte) { update_qte(g, (int)d); goto water; }
    if (--g->next_qte <= 0 && g->progress < 880 && g->grace <= 0) { start_qte(g, sp); goto water; }
    /* player: reel clockwise to lift the catch bar, gravity pulls it down */
    float thrust = g->wheel_tick * 0.55f * wheel_pct[g->wheel_speed] / 100.0f;
    thrust = clampf(thrust, -6, 7);
    g->bar_vel += thrust - 1.76f;
    g->bar_vel = clampf(g->bar_vel, -34, 34);
    g->bar_pos += g->bar_vel;
    if (g->bar_pos < 0) { g->bar_pos = 0; g->bar_vel = g->bar_vel < -4 ? -g->bar_vel * 0.4f : 0; }
    if (g->bar_pos > 1000 - g->bar_size) { g->bar_pos = (float)(1000 - g->bar_size); if (g->bar_vel > 0) g->bar_vel = 0; }
    /* fish */
    int change = 2 + (int)d / 25;
    float k = 0.0015f + d * 0.00005f;
    switch (sp->behavior) {
    case BEHAVE_SMOOTH: change = 1 + (int)d / 40; k *= 0.7f; break;
    case BEHAVE_DART: change = 4 + (int)d / 15; k *= 1.6f; break;
    default: break;
    }
    if (range(g, 0, 199) < change) {
        int r = range(g, 0, 1000);
        float t = (float)r;
        if (sp->behavior == BEHAVE_SINKER) t = (float)(r * r / 1000) * 0.8f;
        else if (sp->behavior == BEHAVE_FLOATER) t = 1000 - (float)(r * r / 1000) * 0.8f;
        else if (sp->behavior == BEHAVE_DART && absf(t - g->fish_pos) < 300) t = g->fish_pos < 500 ? g->fish_pos + 350 : g->fish_pos - 350;
        g->fish_target = clampf(t, 20, 980);
    }
    g->fish_vel = g->fish_vel * 0.8f + (g->fish_target - g->fish_pos) * k;
    g->fish_vel += (float)range(g, -(int)d / 20, (int)d / 20) * 0.3f;
    g->fish_pos = clampf(g->fish_pos + g->fish_vel, 0, 1000);
    g->in_bar = g->fish_pos >= g->bar_pos - 10 && g->fish_pos <= g->bar_pos + g->bar_size + 10;
    if (g->in_bar) g->progress += gear(g, GEAR_REEL)->stat;
    else if (g->grace <= 0) g->progress -= 4 + (int)d / 25 - gear(g, GEAR_HOOK)->bonus;
    if (g->grace > 0) g->grace--;
water:;
    /* the fish thrashes on the water and is dragged toward the dock */
    float p = clampi(g->progress, 0, 1000) / 1000.0f;
    float px = g->hook_x + (148 - g->hook_x) * p * 0.85f;
    float py = g->hook_y + (262 - g->hook_y) * p * 0.85f;
    s->x = px + (g->fish_pos - 500) * 0.05f + fsin(g->frame * 0.7f) * 2;
    s->y = py + fsin(g->frame * 0.43f) * 1.5f;
    s->facing = g->fish_vel > 0.5f ? 1 : g->fish_vel < -0.5f ? -1 : s->facing;
    g->bob_x = s->x; g->bob_y = s->y;
    if (g->frame % 7 == 0) ripple(g, s->x, s->y, g->in_bar ? 0 : 1);
    if (g->progress >= 1000) land_catch(g);
    else if (g->progress <= 0) escape(g, ESC_LOST);
}

void fish_tick(struct fish *g) {
    g->frame++;
    int playing = g->state >= ST_AIM && g->state <= ST_ESCAPED;
    if (playing) g->state_t++;
    else if (g->state == ST_TITLE) g->state_t++;
    if (playing) {
        for (int i = 0; i < MAX_RIPPLES; i++)
            if (g->rip[i].age && ++g->rip[i].age > (g->rip[i].big ? 40 : 26)) g->rip[i].age = 0;
        update_shadows(g);
        if (g->dip > 0 && g->dip < 999) g->dip--;
    }
    switch (g->state) {
    case ST_CAST:
        if (g->state_t >= 16) land(g);
        break;
    case ST_WAIT: update_wait(g); break;
    case ST_BITE:
        if (g->state_t > g->bite_window) escape(g, ESC_SLOW);
        break;
    case ST_FIGHT: update_fight(g); break;
    case ST_LANDING:
        if (g->state_t == 6 || g->state_t == 12) ripple(g, g->land_x + (g->state_t == 6 ? -6 : 7), g->land_y, 0);
        if (g->state_t >= LAND_TICKS) set_state(g, ST_CAUGHT);
        break;
    case ST_ESCAPED:
        if (g->state_t > 100) to_aim(g);
        break;
    default: break;
    }
    if (g->state == ST_SHOP) g->shop_msg_t++;
    if (g->state == ST_TRAVEL) g->travel_msg_t++;
    g->wheel_tick = 0;
}

void fish_open_shop(struct fish *g) {
    if (g->state == ST_SHOP) return;
    g->shop_back = g->state == ST_PAUSE ? g->back_state : g->state;
    g->shop_sel = 0; g->shop_msg = 0; g->shop_msg_t = 0;
    g->state = ST_SHOP; g->menu_acc = 0;
}

static void open_travel(struct fish *g, int back) {
    g->travel_back = back;
    g->travel_sel = g->scene;
    g->travel_msg_t = 99;
    g->state = ST_TRAVEL; g->menu_acc = 0;
}

static void travel_to(struct fish *g, int scene) {
    if (!fish_scene_unlocked(g, scene)) { g->travel_msg_t = 0; return; }
    if (scene != g->scene) { g->scene = scene; g->dirty = 1; }
    g->hooked = -1;
    for (int i = 0; i < MAX_RIPPLES; i++) g->rip[i].age = 0;
    spawn_all(g);
    to_aim(g);
}

static void open_dex(struct fish *g, int back) {
    g->dex_back = back;
    g->state = ST_DEX; g->menu_acc = 0;
}

static void options_activate(struct fish *g) {
    switch (g->opt_sel) {
    case 0: g->wheel_speed = (g->wheel_speed + 1) % 3; g->dirty = 1; break;
    case 1: g->hints = !g->hints; g->dirty = 1; break;
    case 2:
        if (!g->reset_armed) { g->reset_armed = 1; break; }
        for (int i = 0; i < MAX_SPECIES; i++) g->rec[i] = (struct record){0, 0};
        for (int i = 0; i < GEAR_LINES; i++) g->gear[i] = 0;
        g->coins = 0; g->total = 0; g->scene = 0; g->reset_armed = 0; g->dirty = 1;
        break;
    default: set_state(g, g->opt_back); break;
    }
}

void fish_press(struct fish *g) {
    switch (g->state) {
    case ST_TITLE:
        if (g->title_sel == 0) open_travel(g, ST_TITLE);
        else { g->opt_back = ST_TITLE; g->opt_sel = 0; g->reset_armed = 0; set_state(g, ST_OPTIONS); }
        break;
    case ST_OPTIONS: options_activate(g); break;
    case ST_AIM: cast(g); break;
    case ST_WAIT:
        if (g->hooked >= 0) escape(g, ESC_EARLY);   /* yanked during a nibble */
        else to_aim(g);                            /* nothing biting: reel back in */
        break;
    case ST_BITE: start_fight(g); break;
    case ST_FIGHT: fight_press(g); break;
    case ST_LANDING:
        if (g->state_t > LAND_FLY) set_state(g, ST_CAUGHT);   /* skip the hold, not the leap */
        break;
    case ST_CAUGHT:
        if (g->state_t > 12) to_aim(g);
        break;
    case ST_ESCAPED:
        if (g->state_t > 8) to_aim(g);
        break;
    case ST_SHOP:
        if (g->shop_sel >= GEAR_LINES) { fish_back(g); break; }
        g->shop_msg = fish_buy(g, g->shop_sel);
        g->shop_msg_t = 0;
        break;
    case ST_PAUSE:
        switch (g->pause_sel) {
        case PAUSE_RESUME: g->state = g->back_state; break;
        case PAUSE_DEX: open_dex(g, ST_PAUSE); break;
        case PAUSE_SHOP: fish_open_shop(g); break;
        case PAUSE_TRAVEL: open_travel(g, ST_PAUSE); break;
        case PAUSE_OPTIONS: g->opt_back = ST_PAUSE; g->opt_sel = 0; g->reset_armed = 0; set_state(g, ST_OPTIONS); break;
        default: g->hooked = -1; spawn_all(g); g->title_sel = 0; set_state(g, ST_TITLE); break;
        }
        break;
    case ST_TRAVEL: travel_to(g, g->travel_sel); break;
    case ST_DEX: g->state = g->dex_back; g->menu_acc = 0; break;
    default: break;
    }
}

void fish_back(struct fish *g) {
    switch (g->state) {
    case ST_TITLE: g->state = ST_EXIT; break;
    case ST_OPTIONS: set_state(g, g->opt_back); break;
    case ST_PAUSE: g->state = g->back_state; break;
    case ST_SHOP: g->state = g->shop_back; g->menu_acc = 0; break;
    case ST_TRAVEL: if (g->travel_back == ST_TITLE) set_state(g, ST_TITLE); else { g->state = ST_PAUSE; g->menu_acc = 0; } break;
    case ST_DEX: g->state = g->dex_back; g->menu_acc = 0; break;
    case ST_EXIT: break;
    default:
        g->back_state = g->state;
        g->pause_sel = 0;
        g->state = ST_PAUSE;
        g->menu_acc = 0;
        break;
    }
}

static int menu_step(struct fish *g, int units) {
    g->menu_acc += units;
    int steps = 0;
    while (g->menu_acc >= 34) { g->menu_acc -= 34; steps++; }
    while (g->menu_acc <= -34) { g->menu_acc += 34; steps--; }
    return steps;
}

void fish_wheel(struct fish *g, int cw) {
    int steps;
    switch (g->state) {
    case ST_TITLE:
        if ((steps = menu_step(g, cw))) g->title_sel = clampi(g->title_sel + steps, 0, 1);
        break;
    case ST_OPTIONS:
        if ((steps = menu_step(g, cw))) { g->opt_sel = clampi(g->opt_sel + steps, 0, 3); g->reset_armed = 0; }
        break;
    case ST_PAUSE:
        if ((steps = menu_step(g, cw))) g->pause_sel = clampi(g->pause_sel + steps, 0, PAUSE_ITEMS - 1);
        break;
    case ST_TRAVEL:
        if ((steps = menu_step(g, cw))) { g->travel_sel = clampi(g->travel_sel + steps, 0, SCENE_COUNT - 1); g->travel_msg_t = 99; }
        break;
    case ST_DEX: {
        int n = species_count < MAX_SPECIES ? species_count : MAX_SPECIES;
        g->menu_acc += cw;
        while (g->menu_acc >= 20) { g->menu_acc -= 20; if (g->dex_sel < n - 1) g->dex_sel++; }
        while (g->menu_acc <= -20) { g->menu_acc += 20; if (g->dex_sel > 0) g->dex_sel--; }
        break;
    }
    case ST_SHOP:
        if ((steps = menu_step(g, cw))) { g->shop_sel = clampi(g->shop_sel + steps, 0, GEAR_LINES); g->shop_msg = 0; }
        break;
    case ST_AIM:
        g->aim = clampi(g->aim + cw * 3 * wheel_pct[g->wheel_speed] / 100, 0, 1000);
        break;
    case ST_FIGHT:
        g->wheel_tick += cw;
        g->reel_angle = (g->reel_angle + cw * 4) & 1023;
        break;
    default:
        if (g->state >= ST_CAST && g->state <= ST_ESCAPED) g->reel_angle = (g->reel_angle + cw * 4) & 1023;
        break;
    }
}

static int parse_int(const char **s, int *out) {
    const char *p = *s;
    while (*p == ' ') p++;
    int sign = 1, n = 0, digits = 0;
    if (*p == '-') { sign = -1; p++; }
    else if (*p == '+') p++;
    while (*p >= '0' && *p <= '9') { if (n > 99999) return 0; n = n * 10 + (*p++ - '0'); digits++; }
    if (!digits) return 0;
    *out = n * sign; *s = p;
    return 1;
}

void fish_input(struct fish *g, const char *s) {
    if (!s[0] || s[1] != ' ') return;
    const char *p = s + 2;
    int a;
    if (s[0] == 'w') {
        if (parse_int(&p, &a) && a >= -4000 && a <= 4000) fish_wheel(g, -a); /* + is anticlockwise */
        return;
    }
    /* Only the clickwheel, Centre and Return drive the game. Touch is ignored, and
     * Play/Pause and the side buttons never reach us: without audio= in q2app the
     * firmware keeps them for the music player. */
    if (s[0] != 'k') return;
    char kind = s[2];
    if ((kind != 'd' && kind != 'u') || s[3] != ' ') return;
    p = s + 4;
    if (!parse_int(&p, &a)) return;
    if (a == KEY_CENTRE && kind == 'd') fish_press(g);
    else if (a == KEY_RETURN && kind == 'u') fish_back(g);
}
