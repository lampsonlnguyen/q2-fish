#pragma once
/* Sound, shared by the game (which queues it) and the sound worker (which
 * plays it). Every effect and every music track is a WAV file on the card,
 * in .fish/sound/sfx/NAME.wav and .fish/sound/music/NAME.wav (the names
 * below), so any of them can be swapped for another WAV of the same name:
 * 8, 16, 24 or 32-bit PCM or 32-bit float, mono or stereo, any sample rate.
 * tools/sound.py makes the ones in the repo (`make sounds`).
 *
 * On the wire, one byte each: 1..127 plays an effect, 0x80 | track switches
 * the music (0x80 alone stops it). */
#define SFX_LIST(X) \
    X(CAST, "cast")                 /* rod whoosh as the line flies */ \
    X(PLOP, "plop")                 /* the bobber lands */ \
    X(NIBBLE, "nibble")             /* the bobber twitches */ \
    X(BITE, "bite")                 /* the real bite: bobber pulled under */ \
    X(STRIKE, "strike")             /* hook set, the fight starts */ \
    X(REEL, "reel")                 /* one ratchet click while reeling in a fight */ \
    X(PERFECT, "perfect") \
    X(GOOD, "good") \
    X(MISS, "miss") \
    X(SNAP, "line-snap")            /* the line breaks */ \
    X(SPLASH, "splash")             /* the fish comes out of the water */ \
    X(CATCH, "catch")               /* catch jingle */ \
    X(NEW, "new-species")           /* first catch of a species */ \
    X(MYTHIC, "legendary-catch")    /* a legendary landed */ \
    X(ESCAPE, "escape")             /* it got away */ \
    X(COIN, "buy")                  /* bought an item */ \
    X(MOVE, "menu-move") \
    X(SELECT, "menu-select") \
    X(BACK, "menu-back") \
    X(DAILY, "daily-done")          /* a daily challenge done */ \
    X(AIM_TICK, "aim-tick")         /* turning the wheel while aiming */ \
    X(AIM_SET, "aim-set")           /* distance set, now left/right */ \
    X(AIM_LOCK, "aim-lock")         /* the aim snaps onto a shadow */ \
    X(AIM_UNDO, "aim-undo")         /* Return: back to the distance */ \
    X(LINE_OUT, "line-out")         /* letting line out: the hook goes deeper */ \
    X(LINE_IN, "line-in")           /* reeling line in: the hook comes up */ \
    X(DEPTH_BLOCK, "depth-block")   /* too deep for this weight */ \
    X(SINK_STOP, "hook-settle")     /* the hook reaches its depth */ \
    X(REEL_IN, "reel-in")           /* nothing biting: reel back in */ \
    X(EARLY, "too-early")           /* struck during a nibble */ \
    X(SLOW, "too-slow")             /* missed the bite */ \
    X(BENT, "hook-bent")            /* the fish straightened the hook */ \
    X(ROD_BROKE, "rod-broke")       /* the rod's worn out */ \
    X(QTE_JUMP, "fish-jump")        /* challenge: it leaps */ \
    X(QTE_RUN, "fish-run")          /* challenge: it takes line, the drag screams */ \
    X(QTE_SPRINT, "reel-now")       /* challenge: reel as fast as you can */ \
    X(QTE_MASH, "tug-of-war")       /* challenge: press again and again */ \
    X(MASH_HIT, "tug")              /* one press in the tug-of-war */ \
    X(TENSION, "line-strain")       /* the fish is off the catch bar */ \
    X(SLACK, "slack-bolt")          /* slack line: the fish bolts */ \
    X(LEAP, "fish-leap")            /* the catch flies out of the water */ \
    X(RECORD, "new-record")         /* bigger than your best */ \
    X(TREBLE, "treble-bonus")       /* a second fish on the treble hook */ \
    X(RAN_OUT, "ran-out")           /* out of that bait or those hooks */ \
    X(NO_COINS, "cant-afford")      /* shop: not enough coins */ \
    X(ERROR, "error")               /* can't do that (full, maxed, in use) */ \
    X(REPAIR, "repair")             /* rod repaired */ \
    X(UPGRADE, "upgrade")           /* new gear tier */ \
    X(EQUIP, "equip")               /* tackle box: hook or lure on */ \
    X(BALL_THROW, "bait-ball")      /* a bait ball thrown in */ \
    X(BALL_END, "bait-ball-end")    /* it has worn off */ \
    X(TRAVEL, "travel")             /* arriving at a location */ \
    X(LOCKED, "locked")             /* a location still locked */ \
    X(PAUSE, "pause") \
    X(RESUME, "resume") \
    X(PAGE, "page-turn")            /* Fishpedia pages and views */ \
    X(REWARD, "reward")             /* a Fishpedia reward paid */ \
    X(TOGGLE, "option-toggle")      /* an option changed */ \
    X(RESET_ARM, "reset-warning")   /* reset asks to be sure */ \
    X(RESET, "reset")               /* progress erased */ \
    X(START, "start")               /* title: off to fish */ \
    X(LEGEND_NEAR, "legendary-near") /* a legendary shadow shows up */ \
    X(SHADOW, "shadow-appears")     /* a new shadow in the water */ \
    X(FLEE, "fish-spooked")         /* a fish darts away */ \
    X(UNLOCK, "location-unlocked")  /* enough species for a new place */ \
    X(DAILY_NEW, "new-day")         /* a new day's challenges */ \
    X(TRASH, "trash")               /* reeled in trash: it costs you */

enum sfx {
    SFX_NONE,
#define SFX_ENUM(id, file) SFX_##id,
    SFX_LIST(SFX_ENUM)
#undef SFX_ENUM
    SFX_COUNT
};

/* Music: one loop per place and moment (fish_music picks). */
#define MUSIC_LIST(X) \
    X(TITLE, "title") \
    X(LAKE, "sunset-lake") \
    X(RIVER, "pine-river") \
    X(SEA, "coral-bay") \
    X(POND, "lily-pond") \
    X(SWAMP, "cypress-swamp") \
    X(NIGHT, "night") \
    X(FIGHT, "fight") \
    X(LEGEND, "legendary-fight") \
    X(SHOP, "tackle-shop") \
    X(DEX, "fishpedia") \
    X(MAP, "travel-map")

enum music {
    MUS_NONE,
#define MUS_ENUM(id, file) MUS_##id,
    MUSIC_LIST(MUS_ENUM)
#undef MUS_ENUM
    MUS_COUNT
};

enum { SFX_RATE = 44100, WIRE_MUSIC = 0x80 };

/* Jingles: worth pausing the player's music for (JINGLES mode); the worker
 * plays them one after another and lowers the soundtrack under them. */
static inline int sfx_is_jingle(int id) {
    return id == SFX_CATCH || id == SFX_NEW || id == SFX_MYTHIC || id == SFX_DAILY || id == SFX_RECORD
        || id == SFX_REWARD || id == SFX_UNLOCK || id == SFX_TREBLE || id == SFX_LEGEND_NEAR;
}

extern const char *const sfx_files[SFX_COUNT];
extern const char *const music_files[MUS_COUNT];
