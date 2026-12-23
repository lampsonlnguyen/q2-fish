/* Fishpedia completion rewards: a prize for every location's page filled in
 * and for every 25 species found, ending with the whole Fishpedia. They are
 * paid once, as soon as they are earned (a save from before this feature gets
 * what it already earned at the next check), with a banner each. */
#include "fish.h"

/* A location's page counts its own fish (the Fishpedia's grouping) without
 * the legendaries and Nessy, which only come as special spawns; the whole
 * Fishpedia (the last prize) counts every entry. */
const struct dex_reward dex_rewards[DEX_REWARDS] = {
    { "SUNSET LAKE PAGE",    DEXR_PAGE,  HABITAT_LAKE,  1500,  1, 0 },
    { "LILY POND PAGE",      DEXR_PAGE,  HABITAT_POND,  2000,  0, 1 },
    { "PINE RIVER PAGE",     DEXR_PAGE,  HABITAT_RIVER, 3000,  1, 1 },
    { "CYPRESS SWAMP PAGE",  DEXR_PAGE,  HABITAT_SWAMP, 4000,  2, 1 },
    { "CORAL BAY PAGE",      DEXR_PAGE,  HABITAT_SEA,   6000,  2, 2 },
    { "25 SPECIES",          DEXR_COUNT, 25,             500,  0, 0 },
    { "50 SPECIES",          DEXR_COUNT, 50,            1500,  0, 1 },
    { "75 SPECIES",          DEXR_COUNT, 75,            3000,  1, 1 },
    { "100 SPECIES",         DEXR_COUNT, 100,           6000,  2, 1 },
    { "125 SPECIES",         DEXR_COUNT, 125,          10000,  3, 2 },
    { "150 SPECIES",         DEXR_COUNT, 150,          20000,  3, 3 },
    { "COMPLETE FISHPEDIA",  DEXR_ALL,   0,            50000,  5, 5 },
};

static int page_fish(int i, int habitat) {
    const struct species_info *sp = &species_table[i];
    return sp->habitat == habitat && !sp->legendary && sp->weight > 0;
}

/* how far along: *have of *need */
void fish_dex_progress(const struct fish *g, int k, int *have, int *need) {
    const struct dex_reward *r = &dex_rewards[k];
    int n = species_count < MAX_SPECIES ? species_count : MAX_SPECIES, h = 0, t = 0;
    for (int i = 0; i < n; i++) {
        int counts = species_table[i].trash ? 0 : r->kind == DEXR_PAGE ? page_fish(i, r->param) : 1;
        t += counts;
        h += counts && g->rec[i].count > 0;
    }
    if (r->kind == DEXR_COUNT) t = r->param;
    *have = h < t ? h : t;
    *need = t;
}

static void add(unsigned char *slot, int n) { int v = *slot + n; *slot = (unsigned char)(v > ITEM_MAX ? ITEM_MAX : v); }

/* pay anything earned and not yet paid; banners queue behind each other */
void fish_dex_check(struct fish *g) {
    for (int k = 0; k < DEX_REWARDS; k++) {
        if (g->dex_claimed >> k & 1) continue;
        int have, need;
        fish_dex_progress(g, k, &have, &need);
        if (have < need) continue;
        const struct dex_reward *r = &dex_rewards[k];
        g->dex_claimed |= (unsigned short)(1u << k);
        g->coins = g->coins > 9999999u - r->coins ? 9999999u : g->coins + r->coins;
        add(&g->lures[LURE_GOLDEN], r->golden_lures);
        add(&g->balls[BALL_GOLDEN], r->golden_balls);
        g->dex_pending |= (unsigned short)(1u << k);
        g->dirty = 1;
    }
}

/* one banner at a time, from the tick */
void fish_dex_tick(struct fish *g) {
    if (g->dex_toast_t > 0) { if (g->state != ST_PAUSE && --g->dex_toast_t == 0) g->dex_toast = -1; return; }
    if (!g->dex_pending || g->state == ST_PAUSE || (g->toast >= 0 && g->toast_t > 0)) return;
    for (int k = 0; k < DEX_REWARDS; k++) if (g->dex_pending >> k & 1) {
        g->dex_pending &= (unsigned short)~(1u << k);
        g->dex_toast = k; g->dex_toast_t = DEX_TOAST_TICKS;
        fish_sfx(g, k == DEX_REWARDS - 1 ? SFX_MYTHIC : SFX_REWARD);
        return;
    }
}

/* "+1500 COINS, +1 GOLDEN LURE" */
void fish_dex_reward_text(int k, char *out) {
    const struct dex_reward *r = &dex_rewards[k];
    char *o = out;
    unsigned v = r->coins; char t[12]; int i = 0;
    *o++ = '+'; do t[i++] = (char)('0' + v % 10); while (v /= 10); while (i) *o++ = t[--i];
    const char *s = " COINS"; while (*s) *o++ = *s++;
    if (r->golden_lures) { s = ", +"; while (*s) *o++ = *s++; *o++ = (char)('0' + r->golden_lures); s = r->golden_lures > 1 ? " GOLDEN LURES" : " GOLDEN LURE"; while (*s) *o++ = *s++; }
    if (r->golden_balls) { s = ", +"; while (*s) *o++ = *s++; *o++ = (char)('0' + r->golden_balls); s = r->golden_balls > 1 ? " GOLDEN BALLS" : " GOLDEN BALL"; while (*s) *o++ = *s++; }
    *o = 0;
}
