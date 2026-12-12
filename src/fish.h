#pragma once
#include "assets.h"

enum { WIDTH = 375, HEIGHT = 320, TICK_HZ = 30, MAX_SPECIES = 64, MAX_SHADOWS = 4, MAX_RIPPLES = 10 };
enum { KEY_CENTRE = 218, KEY_RETURN = 170 };

/* Water area that fish shadows swim in and the bobber can land in. */
enum { WATER_X0 = 136, WATER_X1 = 312, WATER_Y0 = 172, WATER_Y1 = 270 };
/* Rod geometry (screen px). */
enum { ROD_BASE_X = -6, ROD_BASE_Y = 330, ROD_TIP_X = 118, ROD_TIP_Y = 92 };
/* Catch meter (screen px). */
enum { METER_X = 324, METER_Y = 34, METER_H = 228 };
/* Tackle shop rows (screen px), shared by renderer and touch. */
enum { SHOP_TOP = 58, SHOP_ROW = 48 };
/* Pull-up reveal: the fish leaps from the water to here, then the card shows. */
enum { LAND_X = 188, LAND_Y = 112, LAND_FLY = 20, LAND_TICKS = 40 };

enum state {
    ST_TITLE, ST_OPTIONS, ST_AIM, ST_CAST, ST_WAIT, ST_BITE, ST_FIGHT,
    ST_LANDING, ST_CAUGHT, ST_ESCAPED, ST_PAUSE, ST_SHOP, ST_TRAVEL, ST_DEX, ST_EXIT
};
/* Quick-time events during the fight. */
enum qte { QTE_NONE, QTE_JUMP, QTE_RUN, QTE_SPRINT, QTE_MASH, QTE_KINDS };
enum { QTE_OK = 1, QTE_FAIL, QTE_PERFECT };
/* JUMP: press Centre while the shrinking ring (1000 -> 0) is inside this window. */
enum { JUMP_LO = 220, JUMP_HI = 380, JUMP_PERFECT_LO = 265, JUMP_PERFECT_HI = 335 };
enum escape_reason { ESC_NONE, ESC_EARLY, ESC_SLOW, ESC_LOST, ESC_RECALL, ESC_SNAP };
/* Shadow classes, as in Animal Crossing. */
enum { SHADOW_TINY = 1, SHADOW_SMALL, SHADOW_MEDIUM, SHADOW_LARGE, SHADOW_XLARGE, SHADOW_HUGE, SHADOW_NARROW, SHADOW_FIN };
enum { PAUSE_RESUME, PAUSE_DEX, PAUSE_SHOP, PAUSE_TRAVEL, PAUSE_OPTIONS, PAUSE_TITLE, PAUSE_ITEMS };
enum shadow_mode { SH_EMPTY, SH_WANDER, SH_APPROACH, SH_NIBBLE, SH_HOOKED, SH_FLEE };

struct shadow {
    int mode, species, size, timer, alpha;
    float x, y, tx, ty, speed;
    int facing; /* -1 left, +1 right */
};

struct ripple { float x, y; int age, big; };

struct record { unsigned short count, best_mm; };

/* Tackle shop: four gear lines, five tiers each (tier 0 is the starter kit). */
enum { GEAR_ROD, GEAR_REEL, GEAR_HOOK, GEAR_BOBBER, GEAR_LINES, GEAR_TIERS = 5 };
struct gear_tier {
    const char *name, *effect;
    unsigned price;
    int stat;   /* rod: bar size; reel: progress per tick; hook: extra bite ticks;
                   bobber: notice radius px */
    int bonus;  /* hook: slower progress loss; bobber: rare-fish boost in % */
    u32 color;
};
extern const struct gear_tier gear_table[GEAR_LINES][GEAR_TIERS];
extern const char *const gear_line_names[GEAR_LINES];

struct fish {
    int state, back_state, opt_back;
    unsigned rng, frame;
    /* menus */
    int title_sel, opt_sel, pause_sel, reset_armed, menu_acc;
    int shop_sel, shop_back, shop_msg, shop_msg_t; /* msg: 1 bought, 2 too poor, 3 maxed */
    int scene;             /* current location = habitat */
    int travel_sel, travel_back, travel_msg_t;
    int dex_sel, dex_back;
    /* settings */
    int wheel_speed; /* 0 slow, 1 normal, 2 fast */
    int hints;
    /* aim + cast */
    int aim;               /* 0..1000 along the casting arc */
    int state_t;           /* ticks in current state */
    float bob_x, bob_y, cast_x, cast_y;
    int dip;               /* bobber dip animation ticks */
    int wait_t, nibbles, next_nibble, bite_window;
    struct shadow sh[MAX_SHADOWS];
    int hooked;            /* shadow index or -1 */
    int spawn_t;
    struct ripple rip[MAX_RIPPLES];
    /* fight (meter units 0..1000, 0 is the bottom) */
    float fish_pos, fish_vel, fish_target;
    float bar_pos, bar_vel;
    int bar_size;
    int progress;          /* 0..1000 */
    int in_bar, grace;
    int wheel_tick;        /* clockwise wheel units received this tick */
    int qte, qte_t, qte_len, qte_val, qte_need, next_qte;
    int qte_result, qte_flash, qte_last;   /* last finished event, for its banner */
    int reel_angle;        /* 0..1023, spins with the wheel */
    float hook_x, hook_y;  /* where the fish was hooked */
    float land_x, land_y;  /* where it left the water */
    /* result */
    int catch_species, catch_mm, catch_new, catch_record, catch_coins, escape;
    /* progress */
    unsigned coins, total;
    unsigned char gear[GEAR_LINES];
    struct record rec[MAX_SPECIES];
    int dirty, save_failed;
};

void fish_init(struct fish *, unsigned seed);
void fish_tick(struct fish *);
void fish_input(struct fish *, const char *msg);
void fish_press(struct fish *);
void fish_back(struct fish *);
void fish_wheel(struct fish *, int clockwise_units);
int fish_species_found(const struct fish *);
int fish_buy(struct fish *, int line);   /* 1 bought, 2 too poor, 3 maxed */
void fish_open_shop(struct fish *);
int fish_scene_needs(int scene);              /* species needed to unlock */
int fish_scene_unlocked(const struct fish *, int scene);
int fish_habitat_found(const struct fish *, int habitat, int *total);
int fish_dex_order(int i);                    /* Fishpedia position -> species */
float fish_shadow_half(int size);
int fish_jump_ring(const struct fish *);        /* JUMP ring, 1000 -> 0 */             /* shadow half-length in px */
void fish_aim_point(int aim, float *x, float *y);
int fish_meter_y(int units);

void render_init(void);
void fish_render(const struct fish *, u32 *fb, unsigned stride);
