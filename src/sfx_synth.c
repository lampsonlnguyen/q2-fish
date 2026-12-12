/* Chiptune-style sound effects, synthesised at start-up instead of shipped as
 * samples: oscillators, a noise source, a one-pole filter and envelopes.
 * No libc and no libm, so the same code runs in the sound worker, the host
 * preview tool and the tests. */
#include "sfx.h"

#define PI 3.14159265f
enum { SINE, SQUARE, TRI, SAW };

static float wrap(float x) { while (x >= 1) x -= 1; while (x < 0) x += 1; return x; }
static float fsin(float ph) {   /* ph in turns */
    float x = wrap(ph) * 2 * PI - PI;            /* -pi..pi */
    float y = 1.27323954f * x - 0.405284735f * x * (x < 0 ? -x : x);
    return -(0.225f * (y * (y < 0 ? -y : y) - y) + y);
}
static float osc(int wave, float ph) {
    ph = wrap(ph);
    switch (wave) {
    case SQUARE: return ph < 0.5f ? 0.6f : -0.6f;
    case TRI: return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
    case SAW: return (2 * ph - 1) * 0.7f;
    default: return fsin(ph);
    }
}
static unsigned seed = 22222;
static float noise(void) { seed = seed * 1664525u + 1013904223u; return (float)(int)(seed >> 9 & 0xffff) / 32768.0f - 1; }

typedef struct { float *buf; int n, max; } track;

static void add(track *t, int at, float v) {
    if (at >= 0 && at < t->max) { t->buf[at] += v; if (at + 1 > t->n) t->n = at + 1; }
}
/* attack/decay envelope over len samples */
static float env(int i, int len, float attack) {
    float t = (float)i / len, a = attack > 0 ? attack : 0.001f;
    if (t < a) return t / a;
    float k = 1 - (t - a) / (1 - a);
    return k * k;
}
/* a note: wave at freq Hz (sliding to freq2), starting at `start` seconds */
static void tone(track *t, int wave, float start, float dur, float freq, float freq2, float amp, float attack) {
    int s0 = (int)(start * SFX_RATE), len = (int)(dur * SFX_RATE);
    float ph = 0;
    for (int i = 0; i < len; i++) {
        float k = (float)i / len, f = freq + (freq2 - freq) * k;
        ph += f / SFX_RATE;
        add(t, s0 + i, osc(wave, ph) * amp * env(i, len, attack));
    }
}
/* filtered noise, cutoff (0..1 per-sample coefficient) sliding c1 -> c2 */
static void hiss(track *t, float start, float dur, float c1, float c2, float amp, float attack) {
    int s0 = (int)(start * SFX_RATE), len = (int)(dur * SFX_RATE);
    float lp = 0;
    for (int i = 0; i < len; i++) {
        float k = (float)i / len, c = c1 + (c2 - c1) * k;
        lp += (noise() - lp) * c;
        add(t, s0 + i, lp * amp * env(i, len, attack));
    }
}
/* a tiny ratchet click */
static void click(track *t, float start, float amp) {
    tone(t, SQUARE, start, 0.012f, 2600, 1500, amp, 0.05f);
    hiss(t, start, 0.008f, 0.9f, 0.5f, amp * 0.8f, 0.01f);
}
static float midi(int n) {   /* note number -> Hz, no powf */
    static const float semi[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f,
                                    1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
    float f = 8.175799f;   /* C-1 */
    while (n >= 12) { f *= 2; n -= 12; }
    return f * semi[n < 0 ? 0 : n];
}
static void notes(track *t, int wave, float start, float step, float dur, const int *seq, int n, float amp) {
    for (int i = 0; i < n; i++) if (seq[i]) tone(t, wave, start + i * step, dur, midi(seq[i]), midi(seq[i]), amp, 0.02f);
}

int sfx_render(int id, short *out, int max) {
    static float work[SFX_RATE * 2];
    if (max > SFX_RATE * 2) max = SFX_RATE * 2;
    for (int i = 0; i < max; i++) work[i] = 0;
    track t = { work, 0, max };
    seed = 22222u + (unsigned)id * 977u;
    switch (id) {
    case SFX_CAST:
        hiss(&t, 0, 0.34f, 0.05f, 0.45f, 0.9f, 0.5f);
        for (int i = 0; i < 9; i++) click(&t, 0.05f + i * 0.028f, 0.35f - i * 0.025f);
        break;
    case SFX_PLOP:
        tone(&t, SINE, 0, 0.14f, 700, 140, 0.9f, 0.02f);
        hiss(&t, 0.01f, 0.12f, 0.3f, 0.08f, 0.35f, 0.05f);
        break;
    case SFX_NIBBLE:
        tone(&t, SINE, 0, 0.035f, 950, 800, 0.5f, 0.05f);
        tone(&t, SINE, 0.06f, 0.035f, 950, 800, 0.35f, 0.05f);
        break;
    case SFX_BITE:
        tone(&t, SINE, 0, 0.22f, 140, 55, 1.0f, 0.02f);
        hiss(&t, 0, 0.42f, 0.5f, 0.05f, 0.9f, 0.04f);
        tone(&t, SQUARE, 0.02f, 0.08f, 1320, 1320, 0.25f, 0.05f);
        break;
    case SFX_STRIKE:
        tone(&t, SAW, 0, 0.13f, 260, 1300, 0.6f, 0.1f);
        hiss(&t, 0, 0.1f, 0.6f, 0.9f, 0.25f, 0.1f);
        break;
    case SFX_REEL:
        click(&t, 0, 0.5f);
        break;
    case SFX_QTE:
        tone(&t, SQUARE, 0, 0.07f, 880, 880, 0.45f, 0.05f);
        tone(&t, SQUARE, 0.08f, 0.1f, 1320, 1320, 0.45f, 0.05f);
        break;
    case SFX_PERFECT: { static const int s[] = { 84, 88, 91, 96 }; notes(&t, TRI, 0, 0.05f, 0.12f, s, 4, 0.7f);
        tone(&t, SINE, 0.2f, 0.25f, midi(103), midi(103), 0.25f, 0.02f); break; }
    case SFX_GOOD: { static const int s[] = { 79, 84 }; notes(&t, TRI, 0, 0.06f, 0.12f, s, 2, 0.7f); break; }
    case SFX_MISS:
        tone(&t, SQUARE, 0, 0.26f, 300, 140, 0.5f, 0.02f);
        break;
    case SFX_SNAP:
        hiss(&t, 0, 0.03f, 0.95f, 0.9f, 1.0f, 0.01f);
        tone(&t, TRI, 0.01f, 0.45f, 330, 180, 0.6f, 0.01f);
        break;
    case SFX_SPLASH:
        hiss(&t, 0, 0.3f, 0.45f, 0.06f, 0.85f, 0.06f);
        tone(&t, SINE, 0, 0.1f, 220, 90, 0.4f, 0.03f);
        break;
    case SFX_CATCH: { static const int s[] = { 72, 76, 79, 84 }; notes(&t, SQUARE, 0, 0.08f, 0.1f, s, 4, 0.75f);
        tone(&t, TRI, 0.32f, 0.4f, midi(84), midi(84), 0.45f, 0.02f); tone(&t, TRI, 0.32f, 0.4f, midi(76), midi(76), 0.25f, 0.02f); break; }
    case SFX_NEW: { static const int s[] = { 72, 76, 79, 84, 79, 84, 88 }; notes(&t, SQUARE, 0, 0.075f, 0.09f, s, 7, 0.75f);
        tone(&t, TRI, 0.53f, 0.55f, midi(91), midi(91), 0.4f, 0.02f); tone(&t, TRI, 0.53f, 0.55f, midi(84), midi(84), 0.28f, 0.02f);
        tone(&t, SINE, 0.6f, 0.4f, midi(100), midi(100), 0.15f, 0.1f); break; }
    case SFX_MYTHIC: {
        static const int a[] = { 60, 64, 67, 72, 76, 79 }, b[] = { 84, 0, 84, 88, 91 };
        notes(&t, SQUARE, 0, 0.09f, 0.12f, a, 6, 0.7f);
        notes(&t, SQUARE, 0.58f, 0.11f, 0.13f, b, 5, 0.75f);
        for (int i = 0; i < 3; i++) tone(&t, TRI, 1.15f, 0.7f, midi(i == 0 ? 72 : i == 1 ? 76 : 79), midi(i == 0 ? 72 : i == 1 ? 76 : 79), 0.22f, 0.05f);
        tone(&t, SINE, 1.15f, 0.7f, midi(96), midi(96), 0.18f, 0.2f);
        break;
    }
    case SFX_ESCAPE: { static const int s[] = { 76, 72, 69 }; notes(&t, TRI, 0, 0.13f, 0.16f, s, 3, 0.6f);
        hiss(&t, 0, 0.2f, 0.3f, 0.05f, 0.35f, 0.05f); break; }
    case SFX_COIN:
        tone(&t, SQUARE, 0, 0.07f, midi(83), midi(83), 0.4f, 0.02f);
        tone(&t, SQUARE, 0.07f, 0.3f, midi(88), midi(88), 0.4f, 0.02f);
        break;
    case SFX_MOVE: tone(&t, SQUARE, 0, 0.018f, 1200, 1200, 0.25f, 0.05f); break;
    case SFX_SELECT: tone(&t, SQUARE, 0, 0.03f, 900, 900, 0.3f, 0.05f); tone(&t, SQUARE, 0.035f, 0.05f, 1350, 1350, 0.3f, 0.05f); break;
    case SFX_BACK: tone(&t, SQUARE, 0, 0.03f, 1100, 1100, 0.28f, 0.05f); tone(&t, SQUARE, 0.035f, 0.05f, 740, 740, 0.28f, 0.05f); break;
    case SFX_DAILY: { static const int s[] = { 88, 91, 96, 100 }; notes(&t, TRI, 0, 0.045f, 0.1f, s, 4, 0.55f);
        tone(&t, SQUARE, 0.22f, 0.07f, midi(83), midi(83), 0.35f, 0.02f); tone(&t, SQUARE, 0.29f, 0.3f, midi(88), midi(88), 0.35f, 0.02f); break; }
    default: return 0;
    }
    /* normalise to a common loudness and soft-clip */
    float peak = 0.0001f;
    for (int i = 0; i < t.n; i++) { float a = t.buf[i] < 0 ? -t.buf[i] : t.buf[i]; if (a > peak) peak = a; }
    float gain = 0.55f / peak;
    if (id == SFX_MOVE || id == SFX_REEL) gain *= 0.6f;   /* frequent ones sit back */
    for (int i = 0; i < t.n; i++) {
        float v = t.buf[i] * gain;
        v = v > 1 ? 1 : v < -1 ? -1 : v;
        out[i] = (short)(v * 32000);
    }
    return t.n;
}
