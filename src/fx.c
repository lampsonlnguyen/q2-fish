/* Visual effects: particles (splashes, bubbles, confetti, stars, sparks,
 * splinters, coins), screen shake, flashes and small UI nudges. They follow
 * the sound events (fish_sfx calls fish_fx), so every sound has its picture,
 * and they show whatever the Sound setting is. They have their own random
 * numbers, so they never change the game. Drawn by render.c. */
#include "fish.h"

int fish_ui_anchor_x = WIDTH / 2, fish_ui_anchor_y = HEIGHT / 2;   /* the selected row, set by render.c */

static unsigned frnd(struct fx *f) {
    unsigned x = f->seed ? f->seed : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return f->seed = x;
}
static float frf(struct fx *f, float lo, float hi) { return lo + (hi - lo) * (float)(frnd(f) % 10000) / 10000.0f; }

static float fx_cos(float a) {   /* small and good enough: a in radians, any range */
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    float a2 = a * a;
    return 1 - a2 / 2 + a2 * a2 / 24 - a2 * a2 * a2 / 720;
}
static float fx_sin(float a) { return fx_cos(a - 1.5707963f); }

static struct particle *add(struct fx *f, int kind, float x, float y, float vx, float vy, int life, unsigned col) {
    int slot = -1, oldest = 0;
    for (int i = 0; i < MAX_PARTS; i++) {
        if (!f->p[i].life) { slot = i; break; }
        if (f->p[i].age > f->p[oldest].age) oldest = i;
    }
    if (slot < 0) slot = oldest;
    struct particle *p = &f->p[slot];
    *p = (struct particle){ x, y, vx, vy, (short)life, 0, (unsigned char)kind, 1, col };
    return p;
}

static void burst(struct fx *f, int kind, float x, float y, int n, float speed, float up, int life, unsigned col) {
    for (int i = 0; i < n; i++) {
        float a = frf(f, 0, 6.2831853f), s = frf(f, speed * 0.4f, speed);
        add(f, kind, x, y, fx_cos(a) * s, fx_sin(a) * s - up, life + (int)frf(f, -life / 4.0f, life / 4.0f), col);
    }
}

static void splash(struct fx *f, float x, float y, int n, float power) {
    for (int i = 0; i < n; i++) {   /* droplets thrown up and out of the water */
        float a = frf(f, 3.14159265f * 1.12f, 3.14159265f * 1.88f), s = frf(f, power * 0.5f, power);
        struct particle *p = add(f, PART_DROP, x + frf(f, -6, 6), y, fx_cos(a) * s * 0.9f, fx_sin(a) * s, 30, 0xf0faff);
        p->size = (unsigned char)(frnd(f) % 3 ? 2 : 1);
    }
}

static void bubbles(struct fx *f, float x, float y, int n) {
    for (int i = 0; i < n; i++)
        add(f, PART_BUBBLE, x + frf(f, -5, 5), y + frf(f, 0, 6), 0, -frf(f, 0.25f, 0.6f), (int)frf(f, 24, 44), 0xd8f4ff);
}

static void confetti(struct fx *f, int n) {
    static const unsigned cols[] = { 0xff5a5a, 0xffd23f, 0x5ad86a, 0x4ab0ff, 0xd070ff, 0xff9a3a, 0xffffff };
    for (int i = 0; i < n; i++) {
        int fresh = i < n / 2;                         /* half bursts out at once, half rains in from the top */
        struct particle *p = add(f, PART_CONFETTI, frf(f, 30, WIDTH - 30), fresh ? frf(f, 20, 160) : frf(f, -60, 0),
                                 frf(f, -1.5f, 1.5f), fresh ? frf(f, -2.5f, 0.5f) : frf(f, 0.6f, 2.2f), (int)frf(f, 80, 120), cols[frnd(f) % 7]);
        p->size = (unsigned char)(4 + frnd(f) % 3);
    }
}

static void coins(struct fx *f, float x, float y, int n, int home) {
    for (int i = 0; i < n; i++) {
        struct particle *p = add(f, PART_COIN, x + frf(f, -10, 10), y + frf(f, -6, 6), frf(f, -2.5f, 2.5f), frf(f, -4.5f, -2),
                                 home ? 90 : 26, 0xffd23f);
        p->size = (unsigned char)home;
    }
}

static void shake(struct fx *f, int amp, int t) {
    if (amp >= f->shake_amp || f->shake_t <= 0) f->shake_amp = amp;
    if (t > f->shake_t) f->shake_t = t;
}

static void flash(struct fx *f, unsigned col, int t) { f->flash_col = col; f->flash_t = t; }

void fish_fx(struct fish *g, int id) {
    struct fx *f = &g->fx;
    float bx = g->bob_x, by = g->bob_y;
    float cx = WIDTH / 2.0f, cy = 150;               /* the catch card */
    float ax = (float)fish_ui_anchor_x, ay = (float)fish_ui_anchor_y;
    switch (id) {
    case SFX_PLOP: splash(f, bx, by, 8, 2.6f); break;
    case SFX_NIBBLE: splash(f, bx, by, 3, 1.4f); f->jiggle_t = 6; break;
    case SFX_BITE: splash(f, bx, by, 18, 3.8f); f->jiggle_t = 12; break;
    case SFX_STRIKE: splash(f, bx, by, 12, 3.6f); shake(f, 3, 8); break;
    case SFX_SPLASH: splash(f, g->land_x, g->land_y, 26, 5.0f); break;
    case SFX_QTE_JUMP: splash(f, bx, by, 16, 4.2f); break;
    case SFX_FLEE: case SFX_REEL_IN: splash(f, bx, by, 5, 2.0f); break;
    case SFX_ESCAPE: case SFX_SLACK: splash(f, bx, by, 8, 2.8f); break;
    case SFX_MASH_HIT: splash(f, bx, by, 3, 2.0f); shake(f, 1, 3); break;
    case SFX_TENSION: shake(f, 1, 3); break;
    case SFX_MISS: shake(f, 2, 6); break;
    case SFX_SNAP:
        shake(f, 5, 12); f->snap_t = 24;
        burst(f, PART_SPARK, ROD_TIP_X, ROD_TIP_Y, 8, 3.0f, 0.5f, 12, 0xffffff);
        break;
    case SFX_ROD_BROKE:
        shake(f, 6, 14);
        burst(f, PART_SPLINTER, (ROD_TIP_X + ROD_BASE_X) / 2 + 8, (ROD_TIP_Y + ROD_BASE_Y) / 2, 16, 4.0f, 3.0f, 32, 0xc88a44);
        break;
    case SFX_BENT: f->bent_t = 30; shake(f, 2, 6); burst(f, PART_SPARK, bx, by - 4, 6, 2.5f, 1, 12, 0xfff0a0); break;
    case SFX_PERFECT: burst(f, PART_STAR, 165, 88, 16, 4.0f, 0, 26, 0xffe070); flash(f, 0xffffff, 5); break;
    case SFX_GOOD: burst(f, PART_SPARK, 165, 88, 8, 3.0f, 0, 14, 0xb8ffa0); break;
    case SFX_CATCH: coins(f, cx, cy, 6, 1); break;
    case SFX_NEW: confetti(f, 70); coins(f, cx, cy, 8, 1); break;
    case SFX_RECORD: confetti(f, 60); coins(f, cx, cy, 8, 1); burst(f, PART_STAR, cx, cy - 40, 10, 3.5f, 0, 24, 0xffe070); break;
    case SFX_MYTHIC:
        shake(f, 4, 18); flash(f, 0xffe9a0, 20);
        burst(f, PART_STAR, cx, cy - 20, 40, 6.0f, 0, 40, 0xffd23f);
        confetti(f, 70); coins(f, cx, cy, 12, 1);
        break;
    case SFX_TREBLE: burst(f, PART_STAR, cx, cy, 14, 4.0f, 0, 28, 0xbfe8ff); coins(f, cx, cy, 4, 1); break;
    case SFX_UNLOCK: case SFX_REWARD: confetti(f, 70); burst(f, PART_STAR, cx, 60, 12, 4.0f, 0, 30, 0xffe070); break;
    case SFX_DAILY: confetti(f, 45); break;
    case SFX_DAILY_NEW: burst(f, PART_STAR, cx, 40, 10, 3.0f, 0, 30, 0xffe9a8); break;
    case SFX_LEAP: burst(f, PART_SPARK, g->land_x, g->land_y - 10, 8, 2.5f, 2, 14, 0xffffff); break;
    case SFX_LEGEND_NEAR: f->legend_t = 100; break;
    case SFX_TRASH:                                  /* coins drop out of the counter; a grey puff at the card */
        coins(f, 34, 14, 5, 0); f->coin_bump_t = 6; shake(f, 2, 6);
        burst(f, PART_SPARK, cx, cy, 10, 2.5f, 0.5f, 16, 0x9aa4ae);
        break;
    case SFX_AIM_LOCK:
        if (g->aim_snap >= 0 && g->aim_snap < MAX_SHADOWS)
            burst(f, PART_SPARK, g->sh[g->aim_snap].x, g->sh[g->aim_snap].y, 6, 2.5f, 0.5f, 12, 0xffe070);
        break;
    case SFX_SINK_STOP: bubbles(f, bx, by + 2, 4); break;
    case SFX_DEPTH_BLOCK: f->jiggle_t = 14; break;
    case SFX_BALL_THROW: splash(f, bx, by, 8, 2.4f); bubbles(f, bx, by + 2, 6); break;
    case SFX_BALL_END: bubbles(f, bx, by + 2, 4); break;
    case SFX_COIN: coins(f, ax, ay, 5, 0); f->bounce_t = 6; break;
    case SFX_UPGRADE: coins(f, ax, ay, 6, 0); burst(f, PART_STAR, ax - 260, ay + 8, 12, 3.5f, 0, 24, 0xffe070); f->bounce_t = 6; break;
    case SFX_REPAIR: burst(f, PART_SPARK, ax - 260, ay + 8, 12, 3.0f, 1, 16, 0xffb050); f->bounce_t = 6; break;
    case SFX_EQUIP: burst(f, PART_SPARK, ax - 260, ay + 8, 6, 2.0f, 0, 12, 0xffffff); f->bounce_t = 6; break;
    case SFX_MOVE: case SFX_SELECT: case SFX_TOGGLE: f->bounce_t = 6; break;
    case SFX_NO_COINS: case SFX_ERROR: f->deny_t = 18; break;
    case SFX_LOCKED: f->lock_t = 18; break;
    case SFX_RESET: flash(f, 0xffffff, 12); break;
    case SFX_START: burst(f, PART_STAR, cx, 200, 10, 3.5f, 0, 24, 0xffe070); break;
    default: break;
    }
}

void fish_fx_tick(struct fish *g) {
    struct fx *f = &g->fx;
    if (f->shake_t > 0) f->shake_t--;
    if (f->flash_t > 0) f->flash_t--;
    int *timers[] = { &f->legend_t, &f->bent_t, &f->snap_t, &f->jiggle_t, &f->bounce_t, &f->deny_t, &f->lock_t, &f->coin_bump_t };
    for (unsigned i = 0; i < sizeof timers / sizeof *timers; i++) if (*timers[i] > 0) (*timers[i])--;
    /* the hook trails bubbles while it sinks or rises */
    if ((g->state == ST_WAIT || g->state == ST_BITE) && g->hook_depth != g->depth_set && ++f->bubble_acc >= 5) {
        f->bubble_acc = 0;
        bubbles(f, g->bob_x, g->bob_y + 3, 1);
    }
    for (int i = 0; i < MAX_PARTS; i++) {
        struct particle *p = &f->p[i];
        if (!p->life) continue;
        if (++p->age >= p->life) { p->life = 0; continue; }
        switch (p->kind) {
        case PART_DROP: p->vy += 0.32f; break;
        case PART_BUBBLE: p->x += fx_sin(p->age * 0.4f + i) * 0.3f; break;
        case PART_CONFETTI: p->vy += 0.03f; p->vx *= 0.99f; p->x += fx_sin(p->age * 0.2f + i) * 0.5f; if (p->vy > 1.8f) p->vy = 1.8f; break;
        case PART_STAR: p->vx *= 0.9f; p->vy *= 0.9f; break;
        case PART_SPARK: p->vx *= 0.86f; p->vy = p->vy * 0.86f + 0.12f; break;
        case PART_SPLINTER: p->vy += 0.35f; p->vx *= 0.98f; break;
        case PART_COIN:
            if (p->size && p->age > 10) {   /* flies into the coin counter */
                float tx = 30 - p->x, ty = 11 - p->y;
                p->vx = (p->vx + tx * 0.05f) * 0.82f;
                p->vy = (p->vy + ty * 0.05f) * 0.82f;
                if (tx * tx + ty * ty < 36) { p->life = 0; f->coin_bump_t = 6; continue; }
            } else p->vy += 0.3f;
            break;
        default: break;
        }
        p->x += p->vx;
        p->y += p->vy;
        if (p->y > HEIGHT + 10 || p->x < -20 || p->x > WIDTH + 20) p->life = 0;
    }
}
