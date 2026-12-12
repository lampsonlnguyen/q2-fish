#pragma once
/* Sound effects, shared by the game (which queues them) and the sound worker
 * (which synthesises and plays them). One byte per effect on the wire. */
enum sfx {
    SFX_NONE,
    SFX_CAST,      /* rod whoosh and reel ratchet */
    SFX_PLOP,      /* bobber or bait ball lands */
    SFX_NIBBLE,    /* bobber twitches */
    SFX_BITE,      /* the real bite: bobber pulled under */
    SFX_STRIKE,    /* hook set */
    SFX_REEL,      /* one ratchet click while reeling */
    SFX_QTE,       /* a reeling challenge starts */
    SFX_PERFECT,
    SFX_GOOD,
    SFX_MISS,
    SFX_SNAP,      /* the line breaks */
    SFX_SPLASH,    /* fish jumps or leaves the water */
    SFX_CATCH,
    SFX_NEW,       /* first catch of a species */
    SFX_MYTHIC,
    SFX_ESCAPE,
    SFX_COIN,      /* bought something */
    SFX_MOVE,      /* menu cursor */
    SFX_SELECT,
    SFX_BACK,
    SFX_DAILY,     /* daily challenge done */
    SFX_COUNT
};
enum { SFX_RATE = 44100 };

/* Render one effect, mono 16-bit at SFX_RATE, into out (at most max frames).
 * Returns the frame count. Pure arithmetic: no libc, no libm. */
int sfx_render(int id, short *out, int max);
