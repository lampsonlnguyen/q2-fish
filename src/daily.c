/* Daily challenges. Each local day (from the Q2's clock and time zone, see
 * clock.c) gets three challenges, picked from a seed made of the day number so
 * they don't change if the game restarts. Only unlocked locations are used.
 * A finished challenge pays at once: coins, lures, bait balls or a rod
 * repair. Finishing all three pays a bonus. */
#include "fish.h"

static unsigned next(unsigned *s) { unsigned x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x ? x : 1; }
static int pick(unsigned *s, int lo, int hi) { return lo + (int)(next(s) % (unsigned)(hi - lo + 1)); }
static void cat(char *d, const char *s) { while (*d) d++; while ((*d++ = *s++)) ; }
static void num(char *d, unsigned n) { char t[12]; int i = 0; do t[i++] = (char)('0' + n % 10); while (n /= 10); while (*d) d++; while (i) *d++ = t[--i]; *d = 0; }

static const char *const scene_name[SCENE_COUNT] = { "SUNSET LAKE", "PINE RIVER", "CORAL BAY", "LILY POND", "CYPRESS SWAMP" };
static const char *const shadow_name[10] = { "", "TINY", "SMALL", "MEDIUM", "LARGE", "VERY LARGE", "HUGE", "NARROW", "FIN", "MASSIVE" };

/* catchable today at any hour in an unlocked location, so a challenge never
 * waits on the night or the season */
static int lives_in_open(const struct fish *g, const struct species_info *sp) {
    if (sp->times != (1u << PERIODS) - 1 || !fish_in_season(g, (int)(sp - species_table))) return 0;
    for (int s = 0; s < SCENE_COUNT; s++)
        if (((sp->habitat_mask >> s) & 1) && fish_scene_unlocked(g, s)) return 1;
    return 0;
}

static int open_scenes(const struct fish *g, int *list) {
    int n = 0;
    for (int s = 0; s < SCENE_COUNT; s++) if (fish_scene_unlocked(g, s)) list[n++] = s;
    return n;
}

/* a lure that works on something you can reach */
static int useful_lure(const struct fish *g, unsigned *seed) {
    int ok[LURE_KINDS], n = 0;
    for (int k = 0; k < LURE_GOLDEN; k++) {
        int b = lure_table[k].bait, any = 0;
        for (int i = 0; i < species_count && !any; i++)
            any = species_table[i].rarity <= 2 && !species_table[i].trash && species_table[i].weight && ((species_table[i].bait >> b) & 1) && lives_in_open(g, &species_table[i]);
        if (any) ok[n++] = k;
    }
    return n ? ok[pick(seed, 0, n - 1)] : 0;
}

static void make(struct fish *g, struct daily *c, int kind, unsigned *seed) {
    int scenes[SCENE_COUNT], ns = open_scenes(g, scenes);
    *c = (struct daily){0};
    c->kind = (unsigned char)kind;
    int hard = 1;   /* 1 easy .. 3 hard, scales the reward */
    switch (kind) {
    case DAY_CATCH_AT: c->param = (unsigned short)scenes[pick(seed, 0, ns - 1)]; c->need = (unsigned short)pick(seed, 3, 6); hard = c->need > 4 ? 2 : 1; break;
    case DAY_SPECIES: {
        int cand[MAX_SPECIES], n = 0;
        for (int i = 0; i < species_count && i < MAX_SPECIES; i++)
            if (species_table[i].rarity <= 2 && !species_table[i].trash && species_table[i].weight && lives_in_open(g, &species_table[i])) cand[n++] = i;
        c->param = (unsigned short)(n ? cand[pick(seed, 0, n - 1)] : 0);
        c->need = species_table[c->param].rarity == 1 ? (unsigned short)pick(seed, 1, 2) : 1;
        hard = species_table[c->param].rarity + (c->need > 1);
        break;
    }
    case DAY_DIFFERENT: c->need = (unsigned short)pick(seed, 3, 5); hard = c->need - 2; break;
    case DAY_SHADOW: {
        int seen[10] = {0}, cand[10], n = 0;
        for (int i = 0; i < species_count; i++) {
            const struct species_info *sp = &species_table[i];
            if (sp->rarity <= 2 && !sp->trash && sp->weight && sp->shadow <= 8 && lives_in_open(g, sp) && !seen[sp->shadow]++) cand[n++] = sp->shadow;
        }
        c->param = (unsigned short)(n ? cand[pick(seed, 0, n - 1)] : SHADOW_SMALL);
        c->need = 1; hard = c->param >= SHADOW_LARGE ? 2 : 1;
        break;
    }
    case DAY_LONG: {
        int best = 0;   /* the biggest common catch around, so it is reachable */
        for (int i = 0; i < species_count; i++)
            if (species_table[i].rarity <= 2 && !species_table[i].trash && species_table[i].weight && lives_in_open(g, &species_table[i]) && species_table[i].max_mm > best) best = species_table[i].max_mm;
        int cm = best * pick(seed, 45, 70) / 1000;
        cm = cm < 10 ? 10 : cm - cm % 5;
        c->param = (unsigned short)cm; c->need = 1; hard = 2;
        break;
    }
    case DAY_PERFECT: c->need = (unsigned short)pick(seed, 2, 4); hard = c->need - 1; break;
    case DAY_COINS: c->need = (unsigned short)(pick(seed, 3, 8) * 50); hard = c->need >= 250 ? 2 : 1; break;
    case DAY_RARE: c->need = (unsigned short)pick(seed, 1, 3); hard = c->need + 1 > 3 ? 3 : c->need + 1; break;
    default: c->param = (unsigned short)useful_lure(g, seed); c->need = (unsigned short)pick(seed, 2, 3); hard = 2; break;
    }
    /* reward: coins about half the time, otherwise gear you'd otherwise buy */
    int r = pick(seed, 0, 99);
    int rodk = g->gear[GEAR_ROD] < GEAR_TIERS ? g->gear[GEAR_ROD] : 0;
    if (r < 50) { c->reward = REWARD_COINS; c->reward_qty = (unsigned short)(60 * hard + pick(seed, 0, 4) * 20); }
    else if (r < 78) {
        c->reward = REWARD_LURE;
        if (pick(seed, 0, 99) < 8 + hard * 4) { c->reward_item = LURE_GOLDEN; c->reward_qty = 1; }
        else { c->reward_item = (unsigned char)useful_lure(g, seed); c->reward_qty = (unsigned short)(lure_table[c->reward_item].price <= 10 ? 4 + hard * 2 : 1 + hard); }
    } else if (r < 92 || rodk == 0) {
        c->reward = REWARD_BALL;
        c->reward_item = (unsigned char)(pick(seed, 0, 99) < 6 * hard ? 2 : hard >= 2 ? 1 : 0);
        c->reward_qty = (unsigned short)(c->reward_item == 2 ? 1 : pick(seed, 1, 2));
    } else { c->reward = REWARD_REPAIR; c->reward_qty = 1; }
}

int fish_daily_bonus_kind(int day) { return ((day % 3) + 3) % 3; }

void fish_set_day(struct fish *g, int day, int sec) {
    g->day_sec = sec;
    g->today = day;
    if (day == g->daily_day) return;
    if (g->daily_day >= 0) fish_sfx(g, SFX_DAILY_NEW);   /* midnight came while fishing */
    unsigned seed = (unsigned)day * 2654435761u ^ 0x5eed1e55u;
    for (int i = 0; i < 4; i++) next(&seed);
    /* three different kinds; the species one comes up most often */
    static const int weight[DAY_KINDS] = { 0, 14, 18, 12, 10, 8, 10, 10, 10, 8 };
    int used[DAY_KINDS] = {0};
    for (int k = 0; k < DAILY_COUNT; k++) {
        int total = 0;
        for (int t = 1; t < DAY_KINDS; t++) total += used[t] ? 0 : weight[t];
        int r = pick(&seed, 0, total - 1), t = 1;
        for (; t < DAY_KINDS; t++) { if (used[t]) continue; if (r < weight[t]) break; r -= weight[t]; }
        used[t] = 1;
        make(g, &g->daily[k], t, &seed);
    }
    g->daily_day = day;
    g->daily_bonus_done = 0;
    for (int i = 0; i < MAX_SPECIES / 32; i++) g->caught_today[i] = 0;
    g->dirty = 1;
}

static void add_coins(struct fish *g, unsigned n) { g->coins = g->coins > 9999999u - n ? 9999999u : g->coins + n; }
static void add_item(unsigned char *slot, int n) { int v = *slot + n; *slot = (unsigned char)(v > ITEM_MAX ? ITEM_MAX : v); }

static void grant(struct fish *g, const struct daily *c) {
    switch (c->reward) {
    case REWARD_COINS: add_coins(g, c->reward_qty); break;
    case REWARD_LURE: add_item(&g->lures[c->reward_item], c->reward_qty); break;
    case REWARD_BALL: add_item(&g->balls[c->reward_item], c->reward_qty); break;
    default:
        if (g->rod_dur < fish_rod_max(g)) g->rod_dur = fish_rod_max(g);
        else add_coins(g, 100);   /* nothing to fix: coins instead */
        break;
    }
}

static void complete(struct fish *g, int k) {
    struct daily *c = &g->daily[k];
    c->done = 1;
    c->have = c->need;
    grant(g, c);
    g->toast = k; g->toast_t = DAILY_TOAST_TICKS;
    fish_sfx(g, SFX_DAILY);
    int all = 1;
    for (int i = 0; i < DAILY_COUNT; i++) all &= g->daily[i].done;
    if (all && !g->daily_bonus_done) {
        g->daily_bonus_done = 1;
        switch (fish_daily_bonus_kind(g->daily_day)) {
        case 0: add_item(&g->lures[LURE_GOLDEN], 1); break;
        case 1: add_item(&g->balls[2], 1); break;
        default: add_coins(g, 500); break;
        }
        g->toast = 3;   /* the bonus banner follows the challenge's */
    }
    g->dirty = 1;
}

static void bump(struct fish *g, int k, int by) {
    struct daily *c = &g->daily[k];
    if (c->done || !c->kind) return;
    int v = c->have + by;
    c->have = (unsigned short)(v > c->need ? c->need : v);
    if (c->have >= c->need) complete(g, k);
    else g->dirty = 1;
}

void fish_daily_catch(struct fish *g, int si, int mm, int coins) {
    if (g->daily_day < 0 || species_table[si].trash) return;   /* trash never counts */
    const struct species_info *sp = &species_table[si];
    int fresh = !((g->caught_today[si / 32] >> (si % 32)) & 1);
    g->caught_today[si / 32] |= 1u << (si % 32);
    for (int k = 0; k < DAILY_COUNT; k++) {
        const struct daily *c = &g->daily[k];
        switch (c->kind) {
        case DAY_CATCH_AT: if (g->scene == c->param) bump(g, k, 1); break;
        case DAY_SPECIES: if (si == c->param) bump(g, k, 1); break;
        case DAY_DIFFERENT: if (fresh) bump(g, k, 1); break;
        case DAY_SHADOW: if (sp->shadow == c->param) bump(g, k, 1); break;
        case DAY_LONG: if (mm >= c->param * 10) bump(g, k, 1); break;
        case DAY_COINS: bump(g, k, coins); break;
        case DAY_RARE: if (sp->rarity >= 2) bump(g, k, 1); break;
        case DAY_ON_LURE: if (g->bite_lure == c->param + 1) bump(g, k, 1); break;
        default: break;
        }
    }
}

void fish_daily_perfect(struct fish *g) {
    if (g->daily_day < 0) return;
    for (int k = 0; k < DAILY_COUNT; k++) if (g->daily[k].kind == DAY_PERFECT) bump(g, k, 1);
}

void fish_daily_text(const struct daily *c, char *o) {
    o[0] = 0;
    switch (c->kind) {
    case DAY_CATCH_AT: cat(o, "CATCH "); num(o, c->need); cat(o, " FISH AT "); cat(o, scene_name[c->param < SCENE_COUNT ? c->param : 0]); break;
    case DAY_SPECIES:
        cat(o, "CATCH ");
        if (c->need > 1) { num(o, c->need); cat(o, " "); } else cat(o, "A ");
        cat(o, species_table[c->param].name);
        break;
    case DAY_DIFFERENT: cat(o, "CATCH "); num(o, c->need); cat(o, " DIFFERENT KINDS OF FISH"); break;
    case DAY_SHADOW: cat(o, "CATCH A FISH WITH A "); cat(o, shadow_name[c->param < 10 ? c->param : 0]); cat(o, " SHADOW"); break;
    case DAY_LONG: cat(o, "LAND A FISH OVER "); num(o, c->param); cat(o, " CM"); break;
    case DAY_PERFECT: cat(o, "GET "); num(o, c->need); cat(o, " PERFECTS WHILE REELING"); break;
    case DAY_COINS: cat(o, "EARN "); num(o, c->need); cat(o, " COINS FROM CATCHES"); break;
    case DAY_RARE: cat(o, "CATCH "); if (c->need > 1) num(o, c->need); else cat(o, "AN"); cat(o, " UNCOMMON OR RARER FISH"); break;
    case DAY_ON_LURE: cat(o, "CATCH "); num(o, c->need); cat(o, " FISH ON A "); cat(o, lure_table[c->param < LURE_KINDS ? c->param : 0].name); break;
    default: break;
    }
}

void fish_daily_reward_text(const struct daily *c, char *o) {
    o[0] = 0;
    switch (c->reward) {
    case REWARD_COINS: cat(o, "+"); num(o, c->reward_qty); cat(o, " COINS"); break;
    case REWARD_LURE: cat(o, "+"); num(o, c->reward_qty); cat(o, " "); cat(o, lure_table[c->reward_item].name); break;
    case REWARD_BALL: cat(o, "+"); num(o, c->reward_qty); cat(o, " "); cat(o, ball_table[c->reward_item].name); break;
    default: cat(o, "FREE ROD REPAIR"); break;
    }
}
