#pragma once
#include "assets.h"
#include "sfx.h"
struct fish;

enum { WIDTH = 375, HEIGHT = 320, TICK_HZ = 30, MAX_SPECIES = 256, MAX_SHADOWS = 6, MAX_RIPPLES = 10 };
enum { KEY_CENTRE = 218, KEY_RETURN = 170 };

/* Water area that fish shadows swim in and the bobber can land in. */
enum { WATER_X0 = 136, WATER_X1 = 312, WATER_Y0 = 172, WATER_Y1 = 270 };
/* Rod geometry (screen px). */
enum { ROD_BASE_X = -6, ROD_BASE_Y = 330, ROD_TIP_X = 118, ROD_TIP_Y = 92 };
/* Catch meter (screen px). */
enum { METER_X = 324, METER_Y = 34, METER_H = 228 };
/* Tackle shop rows (screen px), shared by renderer and touch. */
enum { SHOP_TOP = 56, SHOP_ROW = 40, SHOP_VISIBLE = 5 };
/* Pull-up reveal: the fish leaps from the water to here, then the card shows. */
enum { LAND_X = 188, LAND_Y = 112, LAND_FLY = 20, LAND_TICKS = 40 };

enum state {
    ST_TITLE, ST_OPTIONS, ST_AIM, ST_CAST, ST_WAIT, ST_BITE, ST_FIGHT,
    ST_LANDING, ST_CAUGHT, ST_ESCAPED, ST_PAUSE, ST_SHOP, ST_TRAVEL, ST_DEX, ST_BOX, ST_DAILY, ST_EXIT
};
/* Quick-time events during the fight. */
enum qte { QTE_NONE, QTE_JUMP, QTE_RUN, QTE_SPRINT, QTE_MASH, QTE_KINDS };
enum { QTE_OK = 1, QTE_FAIL, QTE_PERFECT };
/* JUMP: press Centre while the shrinking ring (1000 -> 0) is inside this window. */
enum { JUMP_LO = 220, JUMP_HI = 380, JUMP_PERFECT_LO = 265, JUMP_PERFECT_HI = 335 };
/* Baits a fish bites on (bits of species_info.bait); see data/species.py. */
enum bait { BAIT_PLAIN, BAIT_WORM, BAIT_DOUGH, BAIT_SHRIMP, BAIT_SPINNER, BAIT_JIG, BAIT_BIGGAME, BAIT_KINDS };
/* One-time-use items. A lure is used up when a fish bites; a bait ball when thrown. */
enum { LURE_KINDS = 7, LURE_GOLDEN = 6, BALL_KINDS = 3, BALL_GOLDEN = 2, ITEM_MAX = 99 };
/* Fishpedia completion rewards (dexreward.c) */
enum { DEX_REWARDS = 12, DEX_TOAST_TICKS = 130, DEX_VISIBLE = 6 };
enum { DEXR_PAGE, DEXR_COUNT, DEXR_ALL };
struct dex_reward { const char *name; unsigned char kind, param; unsigned coins; unsigned char golden_lures, golden_balls; };
extern const struct dex_reward dex_rewards[DEX_REWARDS];
struct lure_info {
    const char *name, *effect;
    unsigned price;
    int bait;        /* enum bait it stands for; -1 for the Golden Lure (every fish) */
    int rare;        /* % boost to rare-fish odds */
    int mythic;      /* multiplier on mythic spawns */
    u32 color;
};
struct ball_info { const char *name, *effect; unsigned price; int rare, mythic, seconds; u32 color; };
extern const struct lure_info lure_table[LURE_KINDS];
extern const struct ball_info ball_table[BALL_KINDS];
/* Rods wear out: fights per rod tier, and what a repair costs. */
extern const int rod_durability[5], rod_repair[5];
enum { BROKEN_BAR = 240 };
/* Shop rows: gear, repair, lures, balls, back. Tackle box rows: no lure, lures, balls, back. */
/* Hooks are used up too: each strike takes one (the bent pin is free and
 * endless). Each fits a range of fish sizes (fish_size_class). */
enum { HOOK_KINDS = 5, HOOK_PIN = 0, HOOK_TREBLE = 4 };
struct hook_info { const char *name, *effect; unsigned price; unsigned char pack, min, max, multi; u32 color; };
extern const struct hook_info hook_table[HOOK_KINDS];
enum { SIZE_LIGHT, SIZE_MEDIUM, SIZE_HEAVY, SIZE_GIANT };
int fish_size_class(int species);

enum { SHOP_REPAIR = 5, SHOP_HOOK0 = 6, SHOP_LURE0 = SHOP_HOOK0 + HOOK_KINDS - 1, SHOP_BALL0 = SHOP_LURE0 + LURE_KINDS, SHOP_BACK = SHOP_BALL0 + BALL_KINDS, SHOP_ROWS };
enum { BOX_HOOK0 = 0, BOX_NONE = HOOK_KINDS, BOX_LURE0 = BOX_NONE + 1, BOX_BALL0 = BOX_LURE0 + LURE_KINDS, BOX_BACK = BOX_BALL0 + BALL_KINDS, BOX_ROWS };
enum escape_reason { ESC_NONE, ESC_EARLY, ESC_SLOW, ESC_LOST, ESC_RECALL, ESC_SNAP, ESC_BENT };
/* Shadow classes, as in Animal Crossing. */
enum { SHADOW_TINY = 1, SHADOW_SMALL, SHADOW_MEDIUM, SHADOW_LARGE, SHADOW_XLARGE, SHADOW_HUGE, SHADOW_NARROW, SHADOW_FIN, SHADOW_MASSIVE };
enum { PAUSE_RESUME, PAUSE_DAILY, PAUSE_BOX, PAUSE_DEX, PAUSE_SHOP, PAUSE_TRAVEL, PAUSE_OPTIONS, PAUSE_TITLE, PAUSE_ITEMS };
enum shadow_mode { SH_EMPTY, SH_WANDER, SH_APPROACH, SH_NIBBLE, SH_HOOKED, SH_FLEE };

struct shadow {
    int mode, species, size, timer, alpha, life;
    float x, y, tx, ty, speed;
    int facing; /* -1 left, +1 right */
    int depth;  /* 0 surface .. 1000 bottom; deeper shadows show fainter */
};

struct ripple { float x, y; int age, big; };

/* visual effects (fx.c): particles, shake, flashes, UI nudges */
enum { MAX_PARTS = 160 };
enum part_kind { PART_DROP, PART_BUBBLE, PART_CONFETTI, PART_STAR, PART_SPARK, PART_SPLINTER, PART_COIN };
struct particle { float x, y, vx, vy; short life, age; unsigned char kind, size; unsigned col; };
struct fx {
    struct particle p[MAX_PARTS];
    unsigned seed, flash_col;
    int shake_t, shake_amp, flash_t;
    int legend_t, bent_t, snap_t, jiggle_t, bounce_t, deny_t, lock_t, coin_bump_t, bubble_acc;
};

/* Options > Sound. JINGLES: the music keeps the sound and its buttons; for a
 * big moment (a catch, a new entry, a legendary, a reward) the game takes the
 * sound, plays the jingle and gives it straight back, so the music pauses
 * for a few seconds (as QUIIZ does for its cues). GAME MUSIC: the game keeps
 * the sound and plays its own soundtrack and every effect; the player's music
 * pauses. EFFECTS: every effect, no soundtrack. OFF. Q2 Pod has no way yet to
 * mix a game's sound over the music. (The values are the save's order.) */
enum sound_mode { SOUND_JINGLES, SOUND_TAKE, SOUND_OFF, SOUND_MUSIC, SOUND_MODES };
int fish_sound_next(int mode);    /* Options order: JINGLES, GAME MUSIC, EFFECTS, OFF */
int fish_music(const struct fish *);
void fish_fx(struct fish *, int sfx);       /* the picture for a sound event (fx.c) */
void fish_fx_tick(struct fish *);
extern int fish_ui_anchor_x, fish_ui_anchor_y;   /* the selected menu row's price, for coin pops */   /* the soundtrack for what is on screen (enum music) */
enum audio_status { AUDIO_MUSIC, AUDIO_ASKING, AUDIO_EFFECTS, AUDIO_JINGLE, AUDIO_OLD_FIRMWARE, AUDIO_FAILED };
int fish_sfx_jingle(int id);   /* worth pausing the music for */
enum { KEY_PLAY = 171, KEY_PREV = 222, KEY_NEXT = 223 };
enum { OPT_WHEEL, OPT_SOUND, OPT_HINTS, OPT_RESET, OPT_BACK, OPT_ROWS };

/* Daily challenges: three a day from the local date (see daily.c). */
enum { DAILY_COUNT = 3, DAILY_TOAST_TICKS = 110 };
enum daily_kind { DAY_NONE, DAY_CATCH_AT, DAY_SPECIES, DAY_DIFFERENT, DAY_SHADOW, DAY_LONG, DAY_PERFECT,
                  DAY_COINS, DAY_RARE, DAY_ON_LURE, DAY_KINDS };
enum reward_kind { REWARD_COINS, REWARD_LURE, REWARD_BALL, REWARD_REPAIR };
struct daily {
    unsigned char kind, reward, reward_item, done;
    unsigned short param, need, have, reward_qty;
};

struct record { unsigned short count, best_mm; };

/* Tackle shop: five gear lines, five tiers each (tier 0 is the starter kit).
 * WEIGHT (sinker) decides how deep the hook can go, and each rod can carry
 * only so heavy a weight (rod_max_weight). */
enum { GEAR_ROD, GEAR_REEL, GEAR_HOOK, GEAR_BOBBER, GEAR_WEIGHT, GEAR_LINES, GEAR_TIERS = 5 };
extern const unsigned char rod_max_weight[GEAR_TIERS];
extern const unsigned char scene_depth_m[];   /* each location's deepest water, metres */
struct gear_tier {
    const char *name, *effect;
    unsigned price;
    int stat;   /* rod: bar size; reel: progress per tick; hook: extra bite ticks;
                   bobber: notice radius px; weight: reach in decimetres */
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
    int shop_sel, shop_back, shop_msg, shop_msg_t; /* msg: 1 bought, 2 too poor, 3 maxed, 4 repaired, 5 not needed, 6 bag full */
    int box_sel, box_back, box_msg, box_msg_t;    /* msg: 1 equipped, 2 thrown, 3 none left, 4 not while fishing */
    int scene;             /* current location = habitat */
    int travel_sel, travel_back, travel_msg_t;
    int dex_sel, dex_back;
    int dex_view, dex_rsel;            /* 1: the rewards list over the Fishpedia */
    unsigned short dex_claimed;        /* rewards paid (saved) */
    unsigned short dex_pending;        /* paid, banner not shown yet */
    int dex_toast, dex_toast_t;
    /* settings */
    int wheel_speed; /* 0 slow, 1 normal, 2 fast */
    int hints;
    /* aim + cast */
    int aim_dist, aim_side;  /* 0..1000: how far out (near shore..far), left..right */
    int aim_step;            /* 0: setting the distance, 1: sliding left/right */
    int aim_snap;            /* shadow the cursor is resting on, -1 none */
    int hook_depth, depth_set;  /* 0 surface .. 1000 bottom: where the hook is, where it is going */
    int depth_block_t;          /* "heavier weight needed" note */
    int state_t;           /* ticks in current state */
    float bob_x, bob_y, cast_x, cast_y;
    int dip;               /* bobber dip animation ticks */
    int wait_t, nibbles, next_nibble, bite_window;
    struct shadow sh[MAX_SHADOWS];
    int hooked;            /* shadow index or -1 */
    int spawn_t;
    struct ripple rip[MAX_RIPPLES];
    struct fx fx;
    /* fight (meter units 0..1000, 0 is the bottom) */
    float fish_pos, fish_vel, fish_target;
    float bar_pos, bar_vel;
    int bar_size;
    int progress;          /* 0..1000 */
    int in_bar, grace;
    int wheel_tick;        /* clockwise wheel units received this tick */
    int qte, qte_t, qte_len, qte_val, qte_need, next_qte;
    int slack_t;           /* ticks without reeling: slack line lets the fish run */
    int qte_result, qte_flash, qte_last;   /* last finished event, for its banner */
    int reel_angle;        /* 0..1023, spins with the wheel */
    float hook_x, hook_y;  /* where the fish was hooked */
    float land_x, land_y;  /* where it left the water */
    /* result */
    int catch_species, catch_mm, catch_new, catch_record, catch_coins, escape;
    /* progress */
    unsigned coins, total;
    unsigned char gear[GEAR_LINES];
    unsigned char hooks[HOOK_KINDS];   /* owned; [HOOK_PIN] unused (endless) */
    int hook_eq;                       /* enum hook kind on the line */
    int hook_ran_out;                  /* last one used: back to the pin */
    int bonus_species;                 /* treble hook's second fish, -1 none */
    int fight_hook;                    /* hook the fish took */
    int rod_dur;                       /* fights left; 0 = broken */
    unsigned char lures[LURE_KINDS], balls[BALL_KINDS];
    int lure_eq;                       /* 0 none, else lure index + 1 */
    int ball_on, ball_left;            /* active bait ball (index + 1) and ticks left */
    int fight_runs_failed, rod_broke, lure_ran_out;
    struct record rec[MAX_SPECIES];
    /* daily challenges */
    int daily_day;                     /* local day they were made for; -1 none yet */
    int day_sec;                       /* seconds since local midnight, -1 unknown */
    int today;                         /* local day (days since 1970), -1 unknown */
    int southern;                      /* time zone south of the equator: seasons flip */
    struct daily daily[DAILY_COUNT];
    int daily_bonus_done, daily_back, bite_lure;
    u32 caught_today[MAX_SPECIES / 32];
    int toast, toast_t;                /* finished challenge (0-2, 3 = bonus) to announce */
    /* sound: effects queued for the platform, which sends them to the worker */
    int sound_mode;                    /* enum sound_mode */
    int audio_status;                  /* set by the platform: enum audio_status */
    unsigned char sfx_q[32];
    int sfx_n, reel_click, music_toast_t;
    int tick_acc;                      /* wheel units toward the next aim or line tick */
    int sink_moved;                    /* how far the hook has moved since it last settled */
    int dirty, save_failed;
};

void fish_init(struct fish *, unsigned seed);
void fish_tick(struct fish *);
void fish_input(struct fish *, const char *msg);
void fish_press(struct fish *);
void fish_back(struct fish *);
void fish_wheel(struct fish *, int clockwise_units);
int fish_species_found(const struct fish *);   /* Fishpedia entries caught */
int fish_dex_total(void);                     /* Fishpedia entries (every species but trash) */
/* v5/v6 migration: combine retired Yellowfin Tuna into the existing Tuna. */
void fish_migrate_legacy_tuna(struct fish *);
int fish_buy(struct fish *, int line);   /* 1 bought, 2 too poor, 3 maxed */
int fish_shop_activate(struct fish *, int row);
int fish_accepts(const struct fish *, int species);   /* bites on the equipped lure? */
/* Time of day and season from the Q2's clock; -1 when the clock is unknown
 * (then every fish is about). */
enum period { PERIOD_DAWN, PERIOD_DAY, PERIOD_DUSK, PERIOD_NIGHT, PERIODS };
enum season { SEASON_SPRING, SEASON_SUMMER, SEASON_AUTUMN, SEASON_WINTER, SEASONS };
int fish_period(const struct fish *);
int fish_season(const struct fish *);
int fish_active(const struct fish *, int species);    /* about now (time and season)? */
int fish_in_season(const struct fish *, int species); /* about at some hour today? */
int fish_rod_max(const struct fish *);
void fish_open_shop(struct fish *);
int fish_scene_needs(int scene);              /* species needed to unlock */
int fish_scene_unlocked(const struct fish *, int scene);
int fish_habitat_found(const struct fish *, int habitat, int *total);
void fish_dex_progress(const struct fish *, int reward, int *have, int *need);
void fish_dex_check(struct fish *);   /* pay rewards earned */
void fish_dex_tick(struct fish *);
void fish_dex_reward_text(int reward, char *out);
int fish_dex_order(int i);                    /* Fishpedia position -> species */
float fish_shadow_half(int size);
int fish_jump_ring(const struct fish *);        /* JUMP ring, 1000 -> 0 */             /* shadow half-length in px */
void fish_aim_point(const struct fish *, float *x, float *y);   /* where a cast lands */
int fish_depth_reach(const struct fish *);                      /* deepest the hook goes here, 0..1000 */
int fish_depth_ok(int species, int depth);                     /* swims at that depth? */
void fish_depth_band(int zone, int *lo, int *hi);
int fish_weight_ok(const struct fish *, int tier);             /* can the rod carry it? */
int fish_meter_y(int units);

/* daily.c */
void fish_sfx(struct fish *, int id);   /* queue a sound effect */
void fish_set_day(struct fish *, int day, int sec_of_day);
void fish_daily_catch(struct fish *, int species, int mm, int coins);
void fish_daily_perfect(struct fish *);
int fish_daily_bonus_kind(int day);   /* 0 golden lure, 1 golden ball, 2 coins */
void fish_daily_text(const struct daily *, char *out);
void fish_daily_reward_text(const struct daily *, char *out);

void render_init(void);
void fish_render(const struct fish *, u32 *fb, unsigned stride);
