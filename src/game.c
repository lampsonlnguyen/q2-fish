/* Q2 Fishing game rules: menus, casting, fish shadows, bites and the
 * wheel-driven catch meter.  Pure logic, no platform calls, so it builds
 * and runs in the host tests. */
#include "fish.h"
#include "clock.h"

#define PI 3.14159265f

int fish_sfx_jingle(int id) { return sfx_is_jingle(id); }

int fish_sound_next(int mode) {
    switch (mode) {
    case SOUND_JINGLES: return SOUND_MUSIC;
    case SOUND_MUSIC: return SOUND_TAKE;
    case SOUND_TAKE: return SOUND_OFF;
    default: return SOUND_JINGLES;
    }
}

static int music_for(const struct fish *g, int st) {
    switch (st) {
    case ST_TITLE: return MUS_TITLE;
    case ST_OPTIONS: return g->opt_back == ST_TITLE ? MUS_TITLE : music_for(g, g->back_state);
    case ST_TRAVEL: return MUS_MAP;
    case ST_SHOP: return MUS_SHOP;
    case ST_DEX: return MUS_DEX;
    case ST_PAUSE: case ST_BOX: case ST_DAILY:
        return g->back_state == ST_PAUSE ? MUS_NONE : music_for(g, g->back_state);
    case ST_FIGHT:
        return g->hooked >= 0 && species_table[g->sh[g->hooked].species].legendary ? MUS_LEGEND : MUS_FIGHT;
    case ST_EXIT: return MUS_NONE;
    default:
        if (fish_period(g) == PERIOD_NIGHT) return MUS_NIGHT;
        return g->scene >= 0 && g->scene < 5 ? MUS_LAKE + g->scene : MUS_LAKE;
    }
}

int fish_music(const struct fish *g) { return music_for(g, g->state); }

void fish_sfx(struct fish *g, int id) {
    fish_fx(g, id);
    if (g->sound_mode == SOUND_JINGLES && !fish_sfx_jingle(id)) return;
    if (g->sound_mode == SOUND_OFF || id <= SFX_NONE || id >= SFX_COUNT || g->sfx_n >= (int)sizeof g->sfx_q) return;
    g->sfx_q[g->sfx_n++] = (unsigned char)id;
}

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

const char *const gear_line_names[GEAR_LINES] = { "ROD", "REEL", "LINE", "BOBBER", "WEIGHT" };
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
    { { "OLD MONO LINE",  "FEEL BITES SOONER",      0,   0, 0, 0xc8c0a0 },
      { "MONO LINE",      "FEEL BITES SOONER",     70,   4, 0, 0x9ad0e8 },
      { "BRAIDED LINE",   "+ FISH SLIP OFF LESS", 280,   7, 1, 0x6ab04a },
      { "FLUORO LINE",    "+ FISH SLIP OFF LESS", 900,  10, 2, 0xe8e8f0 },
      { "KEVLAR LINE",    "+ FISH SLIP OFF LESS",2600,  14, 3, 0xffc83a } },
    { { "CORK BOBBER",    "ATTRACTS FISH",          0,  80, 0, 0xc89a64 },
      { "RED BOBBER",     "ATTRACTS FISH",        60,  95, 10, 0xe2463a },
      { "GLOW BOBBER",    "+ MORE RARE FISH",    240, 110, 30, 0x6af06a },
      { "FEATHER BOBBER", "+ MORE RARE FISH",    800, 125, 60, 0xa86ae8 },
      { "GOLDEN BOBBER",  "+ MORE RARE FISH",   2400, 145, 100, 0xffc83a } },
    { { "SPLIT SHOT",     "SINKS THE HOOK",         0,  20, 0, 0x8a8e94 },
      { "EGG SINKER",     "SINKS THE HOOK DEEPER", 100,  30, 0, 0x9aa0a8 },
      { "BANK SINKER",    "SINKS THE HOOK DEEPER", 450,  60, 0, 0x6e747c },
      { "PYRAMID SINKER", "SINKS THE HOOK DEEPER",1600, 150, 0, 0x4a5058 },
      { "DEEP-SEA LEAD",  "SINKS THE HOOK DEEPER",5200, 300, 0, 0x2e3238 } },
};
/* name, effect, price per pack, pack size, smallest .. biggest fish class, double catch */
const struct hook_info hook_table[HOOK_KINDS] = {
    { "BENT PIN",      "FREE - SMALL FISH ONLY",           0,  0, SIZE_LIGHT,  SIZE_LIGHT,  0, 0xa8aeb4 },
    { "SMALL HOOKS",   "SMALL AND MEDIUM FISH",           30, 10, SIZE_LIGHT,  SIZE_MEDIUM, 0, 0xc8d0d8 },
    { "LARGE HOOKS",   "MEDIUM AND BIG FISH",             90, 10, SIZE_MEDIUM, SIZE_HEAVY,  0, 0x8a9aa8 },
    { "BIG-GAME HOOKS","BIG FISH, GIANTS, LEGENDARIES",   300,  5, SIZE_HEAVY,  SIZE_GIANT,  0, 0xd8402a },
    { "TREBLE HOOKS",  "RARE: MAY LAND TWO FISH AT ONCE", 900,  3, SIZE_LIGHT,  SIZE_HEAVY,  1, 0xffc83a },
};

/* light: tiny/small shadows; medium: medium and eels; heavy: large, fins;
 * giant: huge and massive, and every mythic */
int fish_size_class(int species) {
    const struct species_info *sp = &species_table[species];
    if (sp->rarity == 5) return SIZE_GIANT;            /* the 5-star legendaries */
    switch (sp->shadow) {
    case SHADOW_TINY: case SHADOW_SMALL: return SIZE_LIGHT;
    case SHADOW_MEDIUM: case SHADOW_NARROW: return SIZE_MEDIUM;
    case SHADOW_LARGE: case SHADOW_XLARGE: case SHADOW_FIN: return SIZE_HEAVY;
    default: return SIZE_GIANT;
    }
}

/* the heaviest weight each rod can cast: bamboo bends under an egg sinker */
const unsigned char rod_max_weight[GEAR_TIERS] = { 1, 2, 3, 4, 4 };
/* pond, swamp and river are shallow; the bay drops to 30 m */
const unsigned char scene_depth_m[SCENE_COUNT] = { 6, 4, 30, 2, 3 };

int fish_weight_ok(const struct fish *g, int tier) {
    int r = g->gear[GEAR_ROD] < GEAR_TIERS ? g->gear[GEAR_ROD] : 0;
    return tier <= rod_max_weight[r];
}

/* how deep the hook can go here: the weight's reach over the water's depth */
int fish_depth_reach(const struct fish *g) {
    int w = g->gear[GEAR_WEIGHT] < GEAR_TIERS ? g->gear[GEAR_WEIGHT] : 0;
    int dm = gear_table[GEAR_WEIGHT][w].stat;          /* decimetres */
    int reach = dm * 100 / scene_depth_m[g->scene < SCENE_COUNT ? g->scene : 0];
    return reach > 1000 ? 1000 : reach;
}

void fish_depth_band(int zone, int *lo, int *hi) {
    static const short band[4][2] = { { 0, 380 }, { 300, 720 }, { 620, 1000 }, { 0, 1000 } };
    *lo = band[zone & 3][0]; *hi = band[zone & 3][1];
}

int fish_depth_ok(int species, int depth) {
    int lo, hi;
    fish_depth_band(species_table[species].depth, &lo, &hi);
    return depth >= lo && depth <= hi;
}
static const struct gear_tier *gear(const struct fish *g, int line) {
    int t = g->gear[line] < GEAR_TIERS ? g->gear[line] : GEAR_TIERS - 1;
    return &gear_table[line][t];
}

int fish_buy(struct fish *g, int line) {
    if (line < 0 || line >= GEAR_LINES) return 0;
    if (g->gear[line] + 1 >= GEAR_TIERS) return 3;
    if (line == GEAR_WEIGHT && !fish_weight_ok(g, g->gear[line] + 1)) return 7;   /* needs a stronger rod */
    unsigned price = gear_table[line][g->gear[line] + 1].price;
    if (g->coins < price) return 2;
    g->coins -= price;
    g->gear[line]++;
    if (line == GEAR_ROD) g->rod_dur = fish_rod_max(g);   /* a brand-new rod */
    g->dirty = 1;
    return 1;
}

static int buy_item(struct fish *g, unsigned char *count, unsigned price) {
    if (*count >= ITEM_MAX) return 6;
    if (g->coins < price) return 2;
    g->coins -= price; (*count)++; g->dirty = 1;
    return 1;
}

int fish_shop_activate(struct fish *g, int row) {
    if (row < GEAR_LINES) return fish_buy(g, row);
    if (row == SHOP_REPAIR) {
        int k = g->gear[GEAR_ROD] < 5 ? g->gear[GEAR_ROD] : 0;
        if (g->rod_dur >= fish_rod_max(g)) return 5;
        if (g->coins < (unsigned)rod_repair[k]) return 2;
        g->coins -= (unsigned)rod_repair[k]; g->rod_dur = fish_rod_max(g); g->dirty = 1;
        return 4;
    }
    if (row >= SHOP_HOOK0 && row < SHOP_LURE0) {        /* a pack of hooks */
        int k = row - SHOP_HOOK0 + 1;
        if (g->hooks[k] + hook_table[k].pack > ITEM_MAX) return 6;
        if (g->coins < hook_table[k].price) return 2;
        g->coins -= hook_table[k].price; g->hooks[k] = (unsigned char)(g->hooks[k] + hook_table[k].pack); g->dirty = 1;
        return 1;
    }
    if (row >= SHOP_LURE0 && row < SHOP_LURE0 + LURE_KINDS) return buy_item(g, &g->lures[row - SHOP_LURE0], lure_table[row - SHOP_LURE0].price);
    if (row >= SHOP_BALL0 && row < SHOP_BALL0 + BALL_KINDS) return buy_item(g, &g->balls[row - SHOP_BALL0], ball_table[row - SHOP_BALL0].price);
    return 0;
}

const struct lure_info lure_table[LURE_KINDS] = {
    { "WORM",          "SMALL LAKE + RIVER FISH",   4, BAIT_WORM,     0,  1, 0xe88aa0 },
    { "DOUGH BALL",    "CARP, CATFISH, GOLDFISH",   6, BAIT_DOUGH,    0,  1, 0xe8d8a8 },
    { "SHRIMP",        "SMALL SEA FISH",           10, BAIT_SHRIMP,  10,  1, 0xf08a6a },
    { "SPINNER",       "BASS, TROUT, PIKE...",     25, BAIT_SPINNER, 25,  1, 0xc8d0d8 },
    { "SQUID JIG",     "SEA PREDATORS",            40, BAIT_JIG,     30,  1, 0xf0f0e8 },
    { "BIG GAME PLUG", "TUNA, MARLIN, SHARKS",    120, BAIT_BIGGAME, 40,  2, 0x3a7ae8 },
    { "GOLDEN LURE",   "EVERY FISH, RARE ONES++", 300, -1,          150,  3, 0xffc83a },
};
const struct ball_info ball_table[BALL_KINDS] = {
    { "BREAD BALL",  "MORE FISH, FASTER BITES",  15,   0, 1, 90, 0xe8d0a0 },
    { "CHUM BALL",   "+ MORE RARE FISH",         40,  50, 1, 90, 0xc86a5a },
    { "GOLDEN BALL", "+ RARE AND LEGENDARY FISH",  250, 150, 3, 90, 0xffc83a },
};
const int rod_durability[5] = { 25, 50, 90, 140, 250 };
const int rod_repair[5] = { 5, 40, 120, 350, 900 };

int fish_rod_max(const struct fish *g) { return rod_durability[g->gear[GEAR_ROD] < 5 ? g->gear[GEAR_ROD] : 0]; }

/* the bait that counts: what is in the water while the line is out (the cast
 * used it up), else what is equipped */
static int lure_on(const struct fish *g) {
    return g->state >= ST_CAST && g->state <= ST_LANDING ? g->bite_lure : g->lure_eq;
}

int fish_accepts(const struct fish *g, int species) {
    const struct species_info *sp = &species_table[species];
    if (sp->trash) return 1;                   /* trash snags on anything */
    int lure = lure_on(g);
    if (lure == LURE_GOLDEN + 1) return 1;
    int bait = lure ? lure_table[lure - 1].bait : BAIT_PLAIN;
    return (sp->bait >> bait) & 1;
}

static int rare_boost(const struct fish *g) {
    int b = gear(g, GEAR_BOBBER)->bonus;
    if (lure_on(g)) b += lure_table[lure_on(g) - 1].rare;
    if (g->ball_on) b += ball_table[g->ball_on - 1].rare;
    return b;
}

static int mythic_mul(const struct fish *g) {
    int m = 1;
    if (lure_on(g)) m *= lure_table[lure_on(g) - 1].mythic;
    if (g->ball_on) m *= ball_table[g->ball_on - 1].mythic;
    return m;
}

/* Aiming is two turns of the wheel over the whole water: first how far out
 * (near shore at the bottom, far at the top), Centre, then left/right,
 * Centre casts. The water is the same box the shadows swim in. */
void fish_aim_point(const struct fish *g, float *x, float *y) {
    *x = WATER_X0 + 8 + (WATER_X1 - WATER_X0 - 16) * g->aim_side / 1000.0f;
    *y = WATER_Y1 - 6 - (WATER_Y1 - WATER_Y0 - 12) * g->aim_dist / 1000.0f;
}

/* The cursor rests a moment on a fish: near a wandering shadow the wheel moves
 * it at a third of the speed, so it is easy to stop right on one. */
static int aim_near_shadow(const struct fish *g) {
    float ax, ay;
    fish_aim_point(g, &ax, &ay);
    int best = -1; float bd = 0;
    for (int i = 0; i < MAX_SHADOWS; i++) {
        const struct shadow *s = &g->sh[i];
        if (s->mode != SH_WANDER) continue;
        float dx = s->x - ax, dy = s->y - ay;
        float d = g->aim_step == 0 ? dy * dy * 4 + dx * dx * 0.05f : dx * dx + dy * dy * 0.6f;
        if (d < 14 * 14 && (best < 0 || d < bd)) { best = i; bd = d; }
    }
    return best;
}

int fish_meter_y(int units) {
    int top = METER_Y + 8, bottom = METER_Y + METER_H - 8;
    return bottom - units * (bottom - top) / 1000;
}

void fish_migrate_legacy_tuna(struct fish *g) {
    /* Stable catalogue slots: Tuna #44, retired Yellowfin #118 (now Nessy). */
    struct record *tuna = &g->rec[44], *old = &g->rec[118];
    unsigned count = (unsigned)tuna->count + old->count;
    tuna->count = (unsigned short)(count > 65535u ? 65535u : count);
    if (old->count && old->best_mm > tuna->best_mm) tuna->best_mm = old->best_mm;
    *old = (struct record){0, 0};
}

int fish_species_found(const struct fish *g) {   /* Fishpedia entries caught (trash doesn't count) */
    int n = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) n += !species_table[i].trash && g->rec[i].count > 0;
    return n;
}

int fish_dex_total(void) {
    int n = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) n += !species_table[i].trash;
    return n;
}

int fish_habitat_found(const struct fish *g, int habitat, int *total) {
    int n = 0, t = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++)
        if (!species_table[i].trash && (species_table[i].habitat_mask & (1u << habitat))) { t++; n += g->rec[i].count > 0; }
    if (total) *total = t;
    return n;
}

static const int scene_needs[SCENE_COUNT] = { 0, 6, 15, 0, 25 };
int fish_scene_needs(int scene) { return scene >= 0 && scene < SCENE_COUNT ? scene_needs[scene] : 999; }
int fish_scene_unlocked(const struct fish *g, int scene) { return fish_species_found(g) >= fish_scene_needs(scene); }

/* Fishpedia lists fish by location, then in table order. */
int fish_dex_order(int i) {
    int k = 0;
    for (int h = 0; h < HABITAT_COUNT; h++)
        for (int s = 0; s < species_count && s < MAX_SPECIES; s++)
            if (species_table[s].habitat == h && !species_table[s].trash && k++ == i) return s;
    return 0;
}

float fish_shadow_half(int size) {
    static const float half[10] = { 6, 4, 5.5f, 7.5f, 9.5f, 12, 15, 15, 15, 30 };
    return half[size >= 0 && size <= 9 ? size : 0];
}

static void ripple(struct fish *g, float x, float y, int big) {
    int oldest = 0;
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (g->rip[i].age == 0) { oldest = i; break; }
        if (g->rip[i].age > g->rip[oldest].age) oldest = i;
    }
    g->rip[oldest] = (struct ripple){ x, y, 1, big };
}

int fish_period(const struct fish *g) {
    if (g->day_sec < 0) return -1;
    int h = g->day_sec / 3600;
    return h >= 5 && h < 8 ? PERIOD_DAWN : h >= 8 && h < 17 ? PERIOD_DAY : h >= 17 && h < 20 ? PERIOD_DUSK : PERIOD_NIGHT;
}
int fish_season(const struct fish *g) {
    if (g->today < 0) return -1;
    int y, m, d;
    clock_civil_from_days(g->today, &y, &m, &d);
    int s = m >= 3 && m <= 5 ? SEASON_SPRING : m >= 6 && m <= 8 ? SEASON_SUMMER : m >= 9 && m <= 11 ? SEASON_AUTUMN : SEASON_WINTER;
    return g->southern ? (s + 2) % SEASONS : s;
}
int fish_in_season(const struct fish *g, int i) {
    int s = fish_season(g);
    return s < 0 || (species_table[i].seasons >> s & 1);
}
int fish_active(const struct fish *g, int i) {
    int p = fish_period(g);
    return fish_in_season(g, i) && (p < 0 || (species_table[i].times >> p & 1));
}

/* Fish that won't take the equipped lure still swim by (fewer of them) but
 * never bite. Better lures and bait balls tilt the odds toward rare fish. */
static int pick_species_at(struct fish *g, float y, int must_accept, int depth);
static int pick_species(struct fish *g, float y, int must_accept) { return pick_species_at(g, y, must_accept, -1); }
/* depth >= 0: only fish that swim at that depth (one swimming in to the hook) */
static int pick_species_at(struct fish *g, float y, int must_accept, int depth) {
    int total = 0, w[MAX_SPECIES], boost = rare_boost(g), rare = 0, junk = 0;
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) {
        const struct species_info *s = &species_table[i];
        w[i] = (s->habitat_mask & (1u << g->scene)) && fish_active(g, i) && (depth < 0 || fish_depth_ok(i, depth)) ? s->weight * 4 : 0;
        if (depth >= 0 && (fish_size_class(i) < hook_table[g->hook_eq].min || fish_size_class(i) > hook_table[g->hook_eq].max)) w[i] = 0;
        if (s->rarity >= 3 && y < 205) w[i] *= 2;          /* rarer fish out deep */
        if (s->rarity >= 2) w[i] += w[i] * boost / 100;
        if (s->rarity == 1 && y > 240) w[i] += w[i] / 2;   /* small fry near shore */
        if (!fish_accepts(g, i)) w[i] = must_accept ? 0 : w[i] / 4;
        if (s->trash) junk += w[i]; else if (s->rarity >= 3) rare += w[i];
        total += w[i];
    }
    /* Trash always turns up more often than rare fish: its share is set from
     * the rare fish's (after every boost), at least 1/16 of the rest. */
    if (junk) {
        int fish = total - junk, want = rare * 5 / 4 > fish / 16 ? rare * 5 / 4 : fish / 16;
        total = fish;
        for (int i = 0; i < species_count && i < MAX_SPECIES; i++)
            if (species_table[i].trash && w[i]) { w[i] = w[i] * want / junk + 1; total += w[i]; }
    }
    if (!total) return depth >= 0 ? pick_species_at(g, y, must_accept, -1) : must_accept ? pick_species(g, y, 0) : 0;
    int r = (int)(rnd(g) % (unsigned)total);
    for (int i = 0; i < species_count && i < MAX_SPECIES; i++) { if (r < w[i]) return i; r -= w[i]; }
    return 0;
}

/* Once in a while a legendary shows up instead: this location's 5-star one,
 * or (more often, anywhere) the roaming Magical Carp. */
static int pick_mythic(struct fish *g) {
    for (int i = 0; i < MAX_SHADOWS; i++)
        if (g->sh[i].mode != SH_EMPTY && species_table[g->sh[i].species].legendary) return -1;   /* one at a time */
    if (range(g, 0, 999) < 4 * mythic_mul(g)) {
        for (int i = 0; i < species_count; i++)
            if (species_table[i].legendary && species_table[i].rarity == 4 && fish_active(g, i)) return i;
    }
    if (range(g, 0, 999) >= 4 * mythic_mul(g)) return -1;
    int n = 0, pick[8];
    for (int i = 0; i < species_count && i < MAX_SPECIES && n < 8; i++)
        if (species_table[i].legendary && species_table[i].rarity == 5 && (species_table[i].habitat_mask & (1u << g->scene))) pick[n++] = i;
    return n ? pick[range(g, 0, n - 1)] : -1;
}

/* Nessy is Legendary, but uses a separate ultra-rare encounter roll.
 * Never enters the ordinary weighted pool (catalogue weight = 0).
 * Same boosts as mythics, but 40 times lower base roll than Ghost Koi. */
static int pick_nessy(struct fish *g, int must_accept) {
    enum { NESSY = 118 }; /* stable Fishpedia/save index */
    if (g->scene != SCENE_LAKE) return -1;
    if (must_accept && !fish_accepts(g, NESSY)) return -1;
    if (!fish_active(g, NESSY)) return -1;
    for (int i = 0; i < MAX_SHADOWS; i++)
        if (g->sh[i].mode != SH_EMPTY && g->sh[i].species == NESSY) return -1;
    return range(g, 0, 9999) < mythic_mul(g) ? NESSY : -1;
}

static void new_wander_target(struct fish *g, struct shadow *s) {
    s->tx = (float)range(g, WATER_X0 + 6, WATER_X1 - 6);
    s->ty = (float)range(g, WATER_Y0 + 4, WATER_Y1 - 4);
    s->timer = range(g, 60, 200);
}

/* a shadow's depth: somewhere in its species' band */
static int shadow_depth(struct fish *g, int species, int near) {
    int lo, hi;
    fish_depth_band(species_table[species].depth, &lo, &hi);
    if (near >= lo && near <= hi) return clampi(near + range(g, -60, 60), lo, hi);
    return range(g, lo + (hi - lo) / 6, hi - (hi - lo) / 6);
}

static void spawn_shadow_at(struct fish *g, struct shadow *s, int must_accept, int depth);
static void spawn_shadow_ex(struct fish *g, struct shadow *s, int must_accept) { spawn_shadow_at(g, s, must_accept, -1); }
static void spawn_shadow_at(struct fish *g, struct shadow *s, int must_accept, int depth) {
    *s = (struct shadow){0};
    s->mode = SH_WANDER;
    s->x = (float)range(g, WATER_X0 + 10, WATER_X1 - 10);
    s->y = (float)range(g, WATER_Y0 + 6, WATER_Y1 - 6);
    int m = pick_mythic(g);
    if (m < 0) m = pick_nessy(g, must_accept);
    s->species = m >= 0 ? m : pick_species_at(g, s->y, must_accept, depth);
    s->size = species_table[s->species].shadow;
    s->depth = shadow_depth(g, s->species, depth);
    s->speed = 0.25f + (float)range(g, 0, 20) / 100.0f;
    s->facing = rnd(g) & 1 ? 1 : -1;
    s->alpha = 0;
    s->life = range(g, 900, 2100);          /* 30-70 s, then it swims off */
    new_wander_target(g, s);
}
static void spawn_shadow(struct fish *g, struct shadow *s) { spawn_shadow_ex(g, s, 0); }

static void spawn_all(struct fish *g) {
    for (int i = 0; i < MAX_SHADOWS; i++) g->sh[i].mode = SH_EMPTY;
    for (int i = 0; i < 3; i++) { spawn_shadow(g, &g->sh[i]); g->sh[i].alpha = 255; }
    g->spawn_t = 90;
}

void fish_init(struct fish *g, unsigned seed) {
    *g = (struct fish){0};
    g->rng = seed ? seed : 1;
    g->fx.seed = (seed ? seed : 1) * 2654435761u;
    g->state = ST_TITLE;
    g->wheel_speed = 1;
    g->hints = 1;
    g->aim_dist = 450; g->aim_side = 500; g->aim_snap = -1;
    g->depth_set = 250;
    g->hooked = -1;
    g->daily_day = -1; g->day_sec = -1; g->toast = -1; g->today = -1; g->dex_toast = -1;
    g->bar_size = 300;
    g->rod_dur = rod_durability[0];
    g->lures[0] = 5;   /* a starter tin of worms */
    g->hooks[1] = 10;  /* and a pack of small hooks */
    g->hook_eq = 1; g->bonus_species = -1;
    fish_aim_point(g, &g->bob_x, &g->bob_y);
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

/* Every fight wears the rod: big fish and failed runs more, a snapped line most. */
static void wear_rod(struct fish *g, int snapped) {
    if (g->rod_dur <= 0 || g->hooked < 0) return;
    int d = species_table[g->sh[g->hooked].species].difficulty;
    int wear = 1 + (d >= 60) + (d >= 90) + g->fight_runs_failed + (snapped ? 3 : 0);
    g->rod_dur -= wear;
    if (g->rod_dur <= 0) { g->rod_dur = 0; g->rod_broke = 1; }
    g->dirty = 1;
}

static void escape(struct fish *g, int why) {
    if (g->state == ST_FIGHT) wear_rod(g, why == ESC_SNAP);
    flee(g, g->hooked);
    g->hooked = -1;
    g->escape = why;
    g->dip = 0;
    if (g->spawn_t < 40) g->spawn_t = 40;
    fish_sfx(g, why == ESC_SNAP ? SFX_SNAP : why == ESC_EARLY ? SFX_EARLY : why == ESC_SLOW ? SFX_SLOW
                : why == ESC_BENT ? SFX_BENT : SFX_ESCAPE);
    if (g->rod_broke) fish_sfx(g, SFX_ROD_BROKE);
    if (why == ESC_BENT && g->hook_ran_out) fish_sfx(g, SFX_RAN_OUT);
    set_state(g, ST_ESCAPED);
}

static void to_aim(struct fish *g) {
    g->rod_broke = 0; g->lure_ran_out = 0; g->hook_ran_out = 0; g->bonus_species = -1;
    if (g->hooked >= 0 && g->sh[g->hooked].mode != SH_EMPTY) g->sh[g->hooked].mode = SH_WANDER;
    g->hooked = -1;
    g->dip = 0;
    g->aim_step = 0;            /* the last spot is kept: Centre twice casts there again */
    set_state(g, ST_AIM);
}

static void cast(struct fish *g) {
    fish_aim_point(g, &g->cast_x, &g->cast_y);
    g->bite_lure = g->lure_eq;                  /* the bait goes in the water: used up on this cast */
    if (g->lure_eq) {
        int k = g->lure_eq - 1;
        if (g->lures[k]) g->lures[k]--;
        if (!g->lures[k]) { g->lure_eq = 0; g->lure_ran_out = 1; }
        g->dirty = 1;
    }
    fish_sfx(g, SFX_CAST);
    if (g->lure_ran_out) fish_sfx(g, SFX_RAN_OUT);
    set_state(g, ST_CAST);
}

static void land(struct fish *g) {
    g->bob_x = g->cast_x; g->bob_y = g->cast_y;
    g->hook_depth = 0;                                          /* sinks to depth_set */
    g->depth_set = clampi(g->depth_set, 0, fish_depth_reach(g));
    ripple(g, g->bob_x, g->bob_y, 1);
    fish_sfx(g, SFX_PLOP);
    for (int i = 0; i < MAX_SHADOWS; i++)   /* plopping right on a fish spooks it */
        if (g->sh[i].mode == SH_WANDER && dist2(g->sh[i].x, g->sh[i].y, g->bob_x, g->bob_y) < 14 * 14) { flee(g, i); fish_sfx(g, SFX_FLEE); }
    g->sink_moved = 0;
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
    int hk = g->hook_eq, too_big = fish_size_class(g->sh[g->hooked].species) > hook_table[hk].max;
    if (hk != HOOK_PIN) {                       /* the hook is spent on this fish */
        if (g->hooks[hk]) g->hooks[hk]--;
        if (!g->hooks[hk]) { g->hook_eq = HOOK_PIN; g->hook_ran_out = 1; }
        g->dirty = 1;
    }
    g->fight_hook = hk;
    if (too_big) { escape(g, ESC_BENT); return; }   /* it straightens the hook */
    g->sh[g->hooked].mode = SH_HOOKED;
    g->hook_x = g->sh[g->hooked].x; g->hook_y = g->sh[g->hooked].y;
    g->bar_size = g->rod_dur > 0 ? gear(g, GEAR_ROD)->stat : BROKEN_BAR;
    g->fight_runs_failed = 0;
    g->slack_t = 0;
    g->rod_broke = 0;
    g->bar_pos = 0; g->bar_vel = 0;
    g->fish_pos = 180; g->fish_vel = 0;
    g->fish_target = (float)range(g, 150, 600);
    g->progress = 300;
    g->grace = 30;
    g->qte = QTE_NONE; g->qte_flash = 0; g->qte_result = 0;
    g->next_qte = range(g, 45, 70) + (sp->difficulty < 15 ? 45 : 0);
    if (sp->trash) g->next_qte = 1000000;      /* trash just drags: no challenges */
    g->dip = 0;
    ripple(g, g->bob_x, g->bob_y, 1);
    fish_sfx(g, SFX_STRIKE);
    if (g->hook_ran_out) fish_sfx(g, SFX_RAN_OUT);
    g->reel_click = 0;
    set_state(g, ST_FIGHT);
}

static int scenes_open(const struct fish *g) {
    int n = 0;
    for (int i = 0; i < SCENE_COUNT; i++) n += fish_scene_unlocked(g, i);
    return n;
}

static int unlock_due;

static void land_catch(struct fish *g) {
    int open_before = scenes_open(g);
    wear_rod(g, 0);
    int si = g->sh[g->hooked].species;
    const struct species_info *sp = &species_table[si];
    int r = range(g, 0, 1000);
    int t = r * r / 1000;                       /* most fish are on the small side */
    if (range(g, 0, 99) < 6) t = range(g, 800, 1000); /* the odd trophy */
    g->catch_species = si;
    g->catch_mm = sp->min_mm + (sp->max_mm - sp->min_mm) * t / 1000;
    struct record *rec = &g->rec[si];
    if (sp->trash) {                            /* trash: pay to get rid of it (never below 0 coins) */
        int fee = sp->value * (800 + 400 * t / 1000) / 1000;
        if (fee < 1) fee = 1;
        if ((unsigned)fee > g->coins) fee = (int)g->coins;
        g->coins -= (unsigned)fee;
        g->catch_coins = -fee;
        g->catch_new = g->catch_record = 0;
        g->bonus_species = -1;
        if (rec->count < 65535) rec->count++;
        g->dirty = 1;
        g->sh[g->hooked].mode = SH_EMPTY;
        g->hooked = -1;
        if (g->spawn_t < 50) g->spawn_t = 50;
        ripple(g, g->bob_x, g->bob_y, 1);
        g->land_x = g->bob_x; g->land_y = g->bob_y;
        unlock_due = 0;
        fish_sfx(g, SFX_SPLASH);
        set_state(g, ST_LANDING);
        return;
    }
    g->catch_new = rec->count == 0;
    g->catch_record = !g->catch_new && g->catch_mm > rec->best_mm;
    if (rec->count < 65535) rec->count++;
    if (g->catch_mm > rec->best_mm) rec->best_mm = (unsigned short)g->catch_mm;
    /* value scales with size: smallest 0.6x, biggest 1.5x; first catch pays double */
    g->catch_coins = sp->value * (600 + 900 * t / 1000) / 1000;
    if (g->catch_coins < 1) g->catch_coins = 1;
    if (g->catch_new) g->catch_coins += sp->value;
    g->coins = g->coins > 9999999u - (unsigned)g->catch_coins ? 9999999u : g->coins + (unsigned)g->catch_coins;
    fish_daily_catch(g, si, g->catch_mm, g->catch_coins);
    g->bonus_species = -1;
    if (hook_table[g->fight_hook].multi && range(g, 0, 99) < 40) {   /* a second fish on the treble */
        int b = pick_species_at(g, g->bob_y, 0, g->hook_depth);
        if (fish_size_class(b) <= SIZE_HEAVY && !species_table[b].legendary && !species_table[b].trash) {
            const struct species_info *bs = &species_table[b];
            int bmm = bs->min_mm + (bs->max_mm - bs->min_mm) / 3, bc = bs->value + (g->rec[b].count ? 0 : bs->value);
            if (g->rec[b].count < 65535) g->rec[b].count++;
            if (bmm > g->rec[b].best_mm) g->rec[b].best_mm = (unsigned short)bmm;
            g->coins = g->coins > 9999999u - (unsigned)bc ? 9999999u : g->coins + (unsigned)bc;
            if (g->total < 9999999u) g->total++;
            fish_daily_catch(g, b, bmm, bc);
            g->bonus_species = b;
            fish_dex_check(g);
        }
    }
    if (g->catch_new) fish_dex_check(g);
    if (g->total < 9999999u) g->total++;
    g->dirty = 1;
    g->sh[g->hooked].mode = SH_EMPTY;
    g->hooked = -1;
    if (g->spawn_t < 50) g->spawn_t = 50;
    ripple(g, g->bob_x, g->bob_y, 1);
    g->land_x = g->bob_x; g->land_y = g->bob_y;
    unlock_due = scenes_open(g) > open_before;
    fish_sfx(g, SFX_SPLASH);
    set_state(g, ST_LANDING);   /* reveal the fish before the card */
}

static void catch_card(struct fish *g) {
    fish_sfx(g, species_table[g->catch_species].trash ? SFX_TRASH : species_table[g->catch_species].legendary ? SFX_MYTHIC : g->catch_new ? SFX_NEW
                : g->catch_record ? SFX_RECORD : SFX_CATCH);
    if (g->bonus_species >= 0) fish_sfx(g, SFX_TREBLE);
    if (unlock_due) { fish_sfx(g, SFX_UNLOCK); unlock_due = 0; }
    if (g->rod_broke) fish_sfx(g, SFX_ROD_BROKE);
    set_state(g, ST_CAUGHT);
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
            if (--s->life <= 0 && (int)(s - g->sh) != g->hooked) {   /* bored: drifts away */
                s->mode = SH_FLEE; s->speed = 0.6f;
                s->tx = s->x + s->facing * 80; s->ty = s->y;
            }
        } else if (s->mode == SH_APPROACH) {
            if (d < 1.2f) { s->mode = SH_NIBBLE; s->x = s->tx; s->y = s->ty; }
        } else if (s->mode == SH_FLEE) {
            s->alpha -= 14;
            if (s->alpha <= 0 || d < 2) { s->mode = SH_EMPTY; s->alpha = 0; alive--; }
        }
    }
    int want = g->ball_on ? 5 : 3;
    if (alive < want && --g->spawn_t <= 0) {
        for (int i = 0; i < MAX_SHADOWS; i++)
            if (g->sh[i].mode == SH_EMPTY) {
                spawn_shadow(g, &g->sh[i]);
                if (g->sh[i].mode != SH_EMPTY)
                    fish_sfx(g, species_table[g->sh[i].species].legendary ? SFX_LEGEND_NEAR : SFX_SHADOW);
                break;
            }
        g->spawn_t = g->ball_on ? range(g, 25, 60) : range(g, 70, 160);
    }
}

/* The hook sinks to the set depth (a heavier weight sinks faster) and comes
 * up as fast as the reel turns. */
static void update_hook(struct fish *g) {
    if (g->depth_block_t > 0) g->depth_block_t--;
    int d = g->depth_set - g->hook_depth;
    int down = 6 + 3 * g->gear[GEAR_WEIGHT], up = 30;
    int step = d > 0 ? (d < down ? d : down) : (d > -up ? d : -up);
    g->hook_depth += step;
    g->sink_moved += step > 0 ? step : -step;
    if (step && g->hook_depth == g->depth_set && g->sink_moved >= 80) { fish_sfx(g, SFX_SINK_STOP); g->sink_moved = 0; }
}

static void update_wait(struct fish *g) {
    g->wait_t++;
    update_hook(g);
    if (g->hooked >= 0 && g->sh[g->hooked].mode != SH_HOOKED && !fish_depth_ok(g->sh[g->hooked].species, g->hook_depth)) {
        g->sh[g->hooked].mode = SH_WANDER;      /* the bait went past it: it swims off */
        new_wander_target(g, &g->sh[g->hooked]);
        g->hooked = -1; g->dip = 0; g->wait_t = 0;
        return;
    }
    if (g->hooked < 0) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < MAX_SHADOWS; i++) {
            struct shadow *s = &g->sh[i];
            if (s->mode != SH_WANDER || s->alpha < 200 || !fish_accepts(g, s->species) || !fish_depth_ok(s->species, g->hook_depth)) continue;
            if (fish_size_class(s->species) < hook_table[g->hook_eq].min) continue;   /* too small for this hook */
            float d = dist2(s->x, s->y, g->bob_x, g->bob_y);
            if (d < bd) { bd = d; best = i; }
            int r = gear(g, GEAR_BOBBER)->stat;
            if (d < (float)(r * r) && g->wait_t > 12 && range(g, 0, 99) < 4 + g->gear[GEAR_BOBBER] + (g->ball_on ? 4 : 0)) { approach(g, i); return; }
        }
        if (g->wait_t > 150 && best >= 0) approach(g, best);
        else if (g->wait_t > 150 && (g->wait_t % 60) == 0) {   /* nobody here wants this bait: one that does swims in */
            int slot = -1;
            for (int i = 0; i < MAX_SHADOWS; i++) if (g->sh[i].mode == SH_EMPTY) { slot = i; break; }
            if (slot < 0) for (int i = 0; i < MAX_SHADOWS; i++) if (g->sh[i].mode == SH_WANDER) { slot = i; break; }
            if (slot >= 0) spawn_shadow_at(g, &g->sh[slot], 1, g->hook_depth);
        }
        return;
    }
    struct shadow *s = &g->sh[g->hooked];
    if (s->mode != SH_NIBBLE) return;
    if (--g->next_nibble > 0) return;
    const struct species_info *sp = &species_table[s->species];
    if (g->nibbles > 0) {
        g->nibbles--;
        g->dip = 6;
        fish_sfx(g, SFX_NIBBLE);
        ripple(g, g->bob_x, g->bob_y, 0);
        g->next_nibble = range(g, 24, 54);
    } else {
        g->dip = 999;
        fish_sfx(g, SFX_BITE);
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
    fish_sfx(g, k == QTE_JUMP ? SFX_QTE_JUMP : k == QTE_RUN ? SFX_QTE_RUN : k == QTE_SPRINT ? SFX_QTE_SPRINT : SFX_QTE_MASH);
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
    if (result == QTE_FAIL && k == QTE_RUN) g->fight_runs_failed++;
    if (result == QTE_FAIL && k == QTE_RUN && d >= 60) {   /* big fish: the line snaps */
        g->qte = QTE_NONE;
        escape(g, ESC_SNAP);
        return;
    }
    if (result == QTE_FAIL) g->progress -= penalty[k] + d;
    else g->progress += bonus[k] + (result == QTE_PERFECT ? 70 : 0);
    if (result == QTE_PERFECT) fish_daily_perfect(g);
    if (result == QTE_FAIL) ripple(g, g->bob_x, g->bob_y, 1);
    g->qte_last = k;
    g->qte = QTE_NONE;
    g->qte_result = result;
    fish_sfx(g, result == QTE_PERFECT ? SFX_PERFECT : result == QTE_OK ? SFX_GOOD : SFX_MISS);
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
        if (g->qte_val > g->qte_need * 6 / 10 && g->frame % 10 == 0) fish_sfx(g, SFX_TENSION);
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
    } else if (g->qte == QTE_MASH) { g->qte_val++; fish_sfx(g, SFX_MASH_HIT); }
}

static void update_fight(struct fish *g) {
    struct shadow *s = &g->sh[g->hooked];
    const struct species_info *sp = &species_table[s->species];
    float d = sp->difficulty;
    if (g->qte_flash > 0) g->qte_flash--;
    if (g->qte) { update_qte(g, (int)d); if (g->state != ST_FIGHT) return; goto water; }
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
    /* slack line: stop reeling for a while and the fish bolts upward */
    g->slack_t = g->wheel_tick ? 0 : g->slack_t + 1;
    if (g->slack_t > 75) { g->slack_t = 0; g->fish_target = (float)range(g, 650, 950); g->fish_vel += 6; fish_sfx(g, SFX_SLACK); }
    else if (range(g, 0, 199) < change) {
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
    else if (g->grace <= 0) {
        g->progress -= 4 + (int)d / 25 - gear(g, GEAR_HOOK)->bonus;
        if (g->frame % 24 == 0) fish_sfx(g, SFX_TENSION);
    }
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
    fish_fx_tick(g);
    int playing = g->state >= ST_AIM && g->state <= ST_ESCAPED;
    if (playing) g->state_t++;
    else if (g->state == ST_TITLE) g->state_t++;
    if (playing && g->ball_on && --g->ball_left <= 0) { g->ball_on = 0; g->ball_left = 0; fish_sfx(g, SFX_BALL_END); }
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
        if (g->state_t == 3) fish_sfx(g, SFX_LEAP);
        if (g->state_t == 6 || g->state_t == 12) ripple(g, g->land_x + (g->state_t == 6 ? -6 : 7), g->land_y, 0);
        if (g->state_t >= LAND_TICKS) catch_card(g);
        break;
    case ST_ESCAPED:
        if (g->state_t > 100) to_aim(g);
        break;
    default: break;
    }
    if (g->state == ST_SHOP) g->shop_msg_t++;
    if (g->state == ST_TRAVEL) g->travel_msg_t++;
    if (g->state == ST_BOX) g->box_msg_t++;
    if (g->music_toast_t > 0) g->music_toast_t--;
    fish_dex_tick(g);
    if (g->toast_t > 0 && g->state != ST_PAUSE && --g->toast_t == 0) g->toast = -1;
    g->wheel_tick = 0;
}

void fish_open_shop(struct fish *g) {
    if (g->state == ST_SHOP) return;
    g->shop_back = g->state == ST_PAUSE ? g->back_state : g->state;
    g->shop_sel = 0; g->shop_msg = 0; g->shop_msg_t = 0;
    g->state = ST_SHOP; g->menu_acc = 0;
}

static void open_box(struct fish *g) {
    g->box_back = g->back_state;
    g->box_sel = BOX_HOOK0 + g->hook_eq;
    g->box_msg = 0; g->box_msg_t = 99;
    g->state = ST_BOX; g->menu_acc = 0;
}

static void box_activate(struct fish *g) {
    int r = g->box_sel;
    g->box_msg_t = 0;
    if (r >= BOX_BACK) { g->state = ST_PAUSE; g->menu_acc = 0; return; }
    if (r < BOX_NONE) {                         /* a hook */
        if (r != HOOK_PIN && !g->hooks[r]) { g->box_msg = 3; fish_sfx(g, SFX_ERROR); return; }
        if (g->box_back == ST_FIGHT || g->box_back == ST_BITE || g->box_back == ST_LANDING || g->box_back == ST_WAIT || g->box_back == ST_CAST) { g->box_msg = 5; fish_sfx(g, SFX_ERROR); return; }
        g->hook_eq = r; g->box_msg = 1; g->dirty = 1; fish_sfx(g, SFX_EQUIP); return;
    }
    if (r == BOX_NONE) { g->lure_eq = 0; g->box_msg = 1; g->dirty = 1; fish_sfx(g, SFX_EQUIP); return; }
    if (r < BOX_BALL0) {
        int k = r - BOX_LURE0;
        if (!g->lures[k]) { g->box_msg = 3; fish_sfx(g, SFX_ERROR); return; }
        g->lure_eq = k + 1; g->box_msg = 1; g->dirty = 1; fish_sfx(g, SFX_EQUIP);
        return;
    }
    int k = r - BOX_BALL0;
    if (!g->balls[k]) { g->box_msg = 3; fish_sfx(g, SFX_ERROR); return; }
    if (g->box_back == ST_FIGHT || g->box_back == ST_BITE || g->box_back == ST_LANDING) { g->box_msg = 4; fish_sfx(g, SFX_ERROR); return; }
    g->balls[k]--;
    fish_sfx(g, SFX_BALL_THROW);
    g->ball_on = k + 1;
    g->ball_left = ball_table[k].seconds * TICK_HZ;
    g->spawn_t = 0;
    g->box_msg = 2; g->dirty = 1;
}

static void open_travel(struct fish *g, int back) {
    g->travel_back = back;
    g->travel_sel = g->scene;
    g->travel_msg_t = 99;
    g->state = ST_TRAVEL; g->menu_acc = 0;
}

static void travel_to(struct fish *g, int scene) {
    if (!fish_scene_unlocked(g, scene)) { g->travel_msg_t = 0; fish_sfx(g, SFX_LOCKED); return; }
    fish_sfx(g, SFX_TRAVEL);
    if (scene != g->scene) { g->scene = scene; g->dirty = 1; }
    g->hooked = -1;
    for (int i = 0; i < MAX_RIPPLES; i++) g->rip[i].age = 0;
    spawn_all(g);
    to_aim(g);
}

static void open_dex(struct fish *g, int back) {
    g->dex_back = back; g->dex_view = 0;
    g->state = ST_DEX; g->menu_acc = 0;
}

static void options_activate(struct fish *g) {
    switch (g->opt_sel) {
    case OPT_WHEEL: g->wheel_speed = (g->wheel_speed + 1) % 3; g->dirty = 1; fish_sfx(g, SFX_TOGGLE); break;
    case OPT_SOUND: g->sound_mode = fish_sound_next(g->sound_mode); g->dirty = 1; fish_sfx(g, SFX_TOGGLE); break;
    case OPT_HINTS: g->hints = !g->hints; g->dirty = 1; fish_sfx(g, SFX_TOGGLE); break;
    case OPT_RESET:
        if (!g->reset_armed) { g->reset_armed = 1; fish_sfx(g, SFX_RESET_ARM); break; }
        fish_sfx(g, SFX_RESET);
        for (int i = 0; i < MAX_SPECIES; i++) g->rec[i] = (struct record){0, 0};
        for (int i = 0; i < GEAR_LINES; i++) g->gear[i] = 0;
        g->daily_day = -1;   /* fresh challenges at the next clock read */
        for (int i = 0; i < LURE_KINDS; i++) g->lures[i] = 0;
        for (int i = 0; i < BALL_KINDS; i++) g->balls[i] = 0;
        g->lures[0] = 5; g->lure_eq = 0; g->ball_on = 0; g->ball_left = 0;
        for (int i = 0; i < HOOK_KINDS; i++) g->hooks[i] = 0;
        g->hooks[1] = 10; g->hook_eq = 1;
        g->rod_dur = rod_durability[0];
        g->coins = 0; g->total = 0; g->scene = 0; g->reset_armed = 0; g->dirty = 1;
        g->dex_claimed = g->dex_pending = 0; g->dex_toast = -1; g->dex_toast_t = 0;
        break;
    default: set_state(g, g->opt_back); break;
    }
}

static int in_menu(int st) {
    return st == ST_TITLE || st == ST_OPTIONS || st == ST_PAUSE || st == ST_SHOP || st == ST_TRAVEL
        || st == ST_DEX || st == ST_BOX || st == ST_DAILY;
}

/* the cursor of the screen in front, for the menu tick */
static int cursor(const struct fish *g) {
    switch (g->state) {
    case ST_TITLE: return g->title_sel;
    case ST_OPTIONS: return g->opt_sel;
    case ST_PAUSE: return g->pause_sel;
    case ST_SHOP: return g->shop_sel;
    case ST_TRAVEL: return g->travel_sel;
    case ST_DEX: return g->dex_view ? 1000 + g->dex_rsel : g->dex_sel;
    case ST_BOX: return g->box_sel;
    default: return -1;
    }
}

static void press(struct fish *g);
void fish_press(struct fish *g) {
    int st = g->state, n = g->sfx_n;
    press(g);
    /* menus click on select unless the action made its own sound */
    if (in_menu(st) && g->sfx_n == n && !(st == ST_SHOP && g->shop_sel < SHOP_BACK)) fish_sfx(g, SFX_SELECT);
}

static void press(struct fish *g) {
    switch (g->state) {
    case ST_TITLE:
        if (g->title_sel == 0) { open_travel(g, ST_TITLE); fish_sfx(g, SFX_START); }
        else { g->opt_back = ST_TITLE; g->opt_sel = 0; g->reset_armed = 0; set_state(g, ST_OPTIONS); }
        break;
    case ST_OPTIONS: options_activate(g); break;
    case ST_AIM:
        if (g->aim_step == 0) {
            g->aim_step = 1; g->aim_snap = aim_near_shadow(g);
            fish_sfx(g, g->aim_snap >= 0 ? SFX_AIM_LOCK : SFX_AIM_SET);
        }
        else cast(g);
        break;
    case ST_WAIT:
        if (g->hooked >= 0) escape(g, ESC_EARLY);   /* yanked during a nibble */
        else { fish_sfx(g, SFX_REEL_IN); to_aim(g); }   /* nothing biting: reel back in */
        break;
    case ST_BITE: start_fight(g); break;
    case ST_FIGHT: fight_press(g); break;
    case ST_LANDING:
        if (g->state_t > LAND_FLY) catch_card(g);   /* skip the hold, not the leap */
        break;
    case ST_CAUGHT:
        if (g->state_t > 12) to_aim(g);
        break;
    case ST_ESCAPED:
        if (g->state_t > 8) to_aim(g);
        break;
    case ST_SHOP:
        if (g->shop_sel >= SHOP_BACK) { fish_back(g); break; }
        g->shop_msg = fish_shop_activate(g, g->shop_sel);
        fish_sfx(g, g->shop_msg == 1 ? (g->shop_sel < GEAR_LINES ? SFX_UPGRADE : SFX_COIN) : g->shop_msg == 4 ? SFX_REPAIR
                    : g->shop_msg == 2 ? SFX_NO_COINS : SFX_ERROR);
        g->shop_msg_t = 0;
        break;
    case ST_PAUSE:
        switch (g->pause_sel) {
        case PAUSE_RESUME: g->state = g->back_state; fish_sfx(g, SFX_RESUME); break;
        case PAUSE_DAILY: g->state = ST_DAILY; g->menu_acc = 0; break;
        case PAUSE_BOX: open_box(g); break;
        case PAUSE_DEX: open_dex(g, ST_PAUSE); break;
        case PAUSE_SHOP: fish_open_shop(g); break;
        case PAUSE_TRAVEL: open_travel(g, ST_PAUSE); break;
        case PAUSE_OPTIONS: g->opt_back = ST_PAUSE; g->opt_sel = 0; g->reset_armed = 0; set_state(g, ST_OPTIONS); break;
        default: g->hooked = -1; spawn_all(g); g->title_sel = 0; set_state(g, ST_TITLE); break;
        }
        break;
    case ST_TRAVEL: travel_to(g, g->travel_sel); break;
    case ST_BOX: box_activate(g); break;
    case ST_DAILY: g->state = ST_PAUSE; g->menu_acc = 0; break;
    case ST_DEX: g->dex_view = !g->dex_view; g->menu_acc = 0; fish_sfx(g, SFX_PAGE); break;   /* Centre: rewards list and back */
    default: break;
    }
}

static void back(struct fish *g);
void fish_back(struct fish *g) {
    int st = g->state, n = g->sfx_n;
    back(g);
    if (g->state == ST_EXIT || g->sfx_n > n) return;
    fish_sfx(g, st == ST_PAUSE && g->state != ST_PAUSE && !in_menu(g->state) ? SFX_RESUME
                : !in_menu(st) && g->state == ST_PAUSE ? SFX_PAUSE : in_menu(st) ? SFX_BACK : SFX_SELECT);
}

static void back(struct fish *g) {
    switch (g->state) {
    case ST_TITLE: g->state = ST_EXIT; break;
    case ST_OPTIONS: set_state(g, g->opt_back); break;
    case ST_PAUSE: g->state = g->back_state; break;
    case ST_SHOP: g->state = g->shop_back; g->menu_acc = 0; break;
    case ST_TRAVEL: if (g->travel_back == ST_TITLE) set_state(g, ST_TITLE); else { g->state = ST_PAUSE; g->menu_acc = 0; } break;
    case ST_DEX: if (g->dex_view) g->dex_view = 0; else g->state = g->dex_back; g->menu_acc = 0; break;
    case ST_BOX: g->state = ST_PAUSE; g->menu_acc = 0; break;
    case ST_DAILY: g->state = ST_PAUSE; g->menu_acc = 0; break;
    case ST_EXIT: break;
    case ST_AIM:
        if (g->aim_step) { g->aim_step = 0; fish_sfx(g, SFX_AIM_UNDO); break; }   /* Return: back to the distance */
        /* fall through */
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

static void wheel(struct fish *g, int cw);
void fish_wheel(struct fish *g, int cw) {
    int before = cursor(g), st = g->state;
    wheel(g, cw);
    if (g->state == st && before >= 0 && cursor(g) != before) fish_sfx(g, SFX_MOVE);
}

static void wheel(struct fish *g, int cw) {
    int steps;
    switch (g->state) {
    case ST_TITLE:
        if ((steps = menu_step(g, cw))) g->title_sel = clampi(g->title_sel + steps, 0, 1);
        break;
    case ST_OPTIONS:
        if ((steps = menu_step(g, cw))) { g->opt_sel = clampi(g->opt_sel + steps, 0, OPT_ROWS - 1); g->reset_armed = 0; }
        break;
    case ST_PAUSE:
        if ((steps = menu_step(g, cw))) g->pause_sel = clampi(g->pause_sel + steps, 0, PAUSE_ITEMS - 1);
        break;
    case ST_BOX:
        if ((steps = menu_step(g, cw))) { g->box_sel = clampi(g->box_sel + steps, 0, BOX_BACK); g->box_msg = 0; }
        break;
    case ST_TRAVEL:
        if ((steps = menu_step(g, cw))) { g->travel_sel = clampi(g->travel_sel + steps, 0, SCENE_COUNT - 1); g->travel_msg_t = 99; }
        break;
    case ST_DEX: {
        if (g->dex_view) {
            if ((steps = menu_step(g, cw))) g->dex_rsel = clampi(g->dex_rsel + steps, 0, DEX_REWARDS - 1);
            break;
        }
        int n = fish_dex_total();
        g->menu_acc += cw;
        while (g->menu_acc >= 20) { g->menu_acc -= 20; if (g->dex_sel < n - 1) g->dex_sel++; }
        while (g->menu_acc <= -20) { g->menu_acc += 20; if (g->dex_sel > 0) g->dex_sel--; }
        break;
    }
    case ST_SHOP:
        if ((steps = menu_step(g, cw))) { g->shop_sel = clampi(g->shop_sel + steps, 0, SHOP_BACK); g->shop_msg = 0; }
        break;
    case ST_AIM: {
        int step = cw * 3 * wheel_pct[g->wheel_speed] / 100;
        if (aim_near_shadow(g) >= 0) step = step / 3 ? step / 3 : (cw > 0) - (cw < 0);
        int was = g->aim_step == 0 ? g->aim_dist : g->aim_side, snap = g->aim_snap;
        if (g->aim_step == 0) g->aim_dist = clampi(g->aim_dist + step, 0, 1000);
        else g->aim_side = clampi(g->aim_side + step, 0, 1000);
        int now = g->aim_step == 0 ? g->aim_dist : g->aim_side;
        g->aim_snap = aim_near_shadow(g);
        if (g->aim_snap >= 0 && g->aim_snap != snap) fish_sfx(g, SFX_AIM_LOCK);
        else if (now != was && (g->tick_acc += now > was ? now - was : was - now) >= 40) { g->tick_acc = 0; fish_sfx(g, SFX_AIM_TICK); }
        break;
    }
    case ST_WAIT:
    case ST_BITE: {    /* clockwise reels the hook up, anticlockwise lets line out */
        int want = g->depth_set - cw * 2 * wheel_pct[g->wheel_speed] / 100, reach = fish_depth_reach(g), was = g->depth_set;
        if (want > reach) {
            want = reach;
            if (cw < 0) { if (g->depth_block_t <= 0) fish_sfx(g, SFX_DEPTH_BLOCK); g->depth_block_t = 45; }
        }
        g->depth_set = clampi(want, 0, 1000);
        if (g->depth_set != was && (g->tick_acc += g->depth_set > was ? g->depth_set - was : was - g->depth_set) >= 30) {
            g->tick_acc = 0;
            fish_sfx(g, g->depth_set > was ? SFX_LINE_OUT : SFX_LINE_IN);
        }
        break;
    }
    case ST_FIGHT:
        g->wheel_tick += cw;
        g->reel_angle = (g->reel_angle + cw * 4) & 1023;
        g->reel_click += cw > 0 ? cw : -cw;
        if (g->reel_click >= 28) { g->reel_click %= 28; fish_sfx(g, SFX_REEL); }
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
    else if (a == KEY_PLAY && kind == 'u' && (g->sound_mode == SOUND_TAKE || g->sound_mode == SOUND_MUSIC)) {   /* reaches us only while we have the sound */
        g->sound_mode = SOUND_JINGLES; g->dirty = 1;                    /* music back; jingles still play */
        g->music_toast_t = 90;                                /* music back; effects return from Options */
    }
}
