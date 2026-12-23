/* Q2 Fishing renderer.  Draws into a rotated 32-bit framebuffer:
 * logical (x,y) lives at fb[x*stride + HEIGHT-1-y]. */
#include "fish.h"
#include "version.h"

#define PI 3.14159265f

static u32 title_fb[WIDTH * HEIGHT];
static int modern_title;
static u32 scene_fb[SCENE_COUNT][WIDTH * HEIGHT];
enum { THUMB_W = 108, THUMB_H = 92 };
static u32 thumbs[SCENE_COUNT][THUMB_W * THUMB_H];   /* row-major */
static const char *const scene_names[SCENE_COUNT] = { "SUNSET LAKE", "PINE RIVER", "CORAL BAY", "LILY POND", "CYPRESS SWAMP" };

typedef struct { u32 *p; unsigned stride; } canvas;

static int clampi(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }
static int absi(int n) { return n < 0 ? -n : n; }
static float sin_0pi(float x) { return 16 * x * (PI - x) / (5 * PI * PI - 4 * x * (PI - x)); }
static float fsin(float x) {
    while (x < 0) x += 2 * PI;
    while (x >= 2 * PI) x -= 2 * PI;
    return x < PI ? sin_0pi(x) : -sin_0pi(x - PI);
}
static float fcos(float x) { return fsin(x + PI / 2); }
static float fsqrt(float x) {   /* no libm on the Q2 build */
    if (x <= 0) return 0;
    union { float f; unsigned u; } v = { x };
    v.u = 0x1fbd1df5u + (v.u >> 1);
    float r = v.f;
    r = 0.5f * (r + x / r); r = 0.5f * (r + x / r); r = 0.5f * (r + x / r);
    return r;
}
static int iround(float f) { return f < 0 ? (int)(f - 0.5f) : (int)(f + 0.5f); }

static void decode(const struct image_asset *a, u32 *out) {
    unsigned i = 0, pos = 0, total = (unsigned)a->w * a->h;
    while (i + 1 < a->rle_len && pos < total) {
        unsigned n = a->rle[i], c = a->pal[a->rle[i + 1]] & 0xffffff;
        i += 2;
        while (n-- && pos < total) {
            unsigned x = pos % WIDTH, y = pos / WIDTH;
            out[x * HEIGHT + (HEIGHT - 1 - y)] = c;
            pos++;
        }
    }
}

void render_init(void) {
    decode(&title_image, title_fb);
    modern_title = title_menu_art;
    for (int i = 0; i < SCENE_COUNT; i++) {
        decode(scene_images[i], scene_fb[i]);
        for (int y = 0; y < THUMB_H; y++) for (int x = 0; x < THUMB_W; x++) {
            int sx = x * WIDTH / THUMB_W, sy = y * HEIGHT / THUMB_H;
            thumbs[i][y * THUMB_W + x] = scene_fb[i][sx * HEIGHT + (HEIGHT - 1 - sy)];
        }
    }
}

/* Time of day: the location's painting graded for dawn, dusk or night, made
 * once per location and period (a 375x320 pass) and reused every frame. */
static u32 lit_fb[WIDTH * HEIGHT];
static int lit_key = -1;
static int clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static u32 grade(u32 c, int p) {
    int r = (int)(c >> 16 & 255), gg = (int)(c >> 8 & 255), b = (int)(c & 255);
    int lum = (r * 77 + gg * 150 + b * 29) >> 8;
    switch (p) {
    case PERIOD_NIGHT:   /* moonlight: dark, blue, a little desaturated */
        r = r * 22 / 100 + lum * 8 / 100 + 4;
        gg = gg * 26 / 100 + lum * 12 / 100 + 8;
        b = b * 36 / 100 + lum * 26 / 100 + 26;
        break;
    case PERIOD_DUSK:    /* low warm sun, cooler shadows */
        r = r * 90 / 100 + 34;
        gg = gg * 66 / 100 + 8;
        b = b * 58 / 100 + (255 - lum) * 12 / 100;
        break;
    case PERIOD_DAWN:    /* pale, pink and hazy */
        r = r * 84 / 100 + 44;
        gg = gg * 74 / 100 + 22;
        b = b * 78 / 100 + 34;
        break;
    }
    return (u32)clamp8(r) << 16 | (u32)clamp8(gg) << 8 | (u32)clamp8(b);
}
static const u32 *scene_lit(const struct fish *g) {
    int p = fish_period(g);
    if (p < 0 || p == PERIOD_DAY) return scene_fb[g->scene];
    int key = g->scene * PERIODS + p;
    if (key != lit_key) {
        const u32 *src = scene_fb[g->scene];
        for (int i = 0; i < WIDTH * HEIGHT; i++) lit_fb[i] = grade(src[i], p);
        if (p == PERIOD_NIGHT) {   /* stars where the sky is open */
            unsigned seed = 0x51a7u + (unsigned)g->scene * 977u;
            for (int k = 0; k < 90; k++) {
                seed = seed * 1103515245u + 12345u; int x = (int)(seed >> 16) % WIDTH;
                seed = seed * 1103515245u + 12345u; int y = (int)(seed >> 16) % 120;
                u32 o = src[x * HEIGHT + (HEIGHT - 1 - y)];
                int r = (int)(o >> 16 & 255), gg = (int)(o >> 8 & 255), b = (int)(o & 255);
                if (b < r || b < gg - 10 || r + gg + b < 240) continue;   /* only on clear sky */
                lit_fb[x * HEIGHT + (HEIGHT - 1 - y)] = (k & 3) ? 0xc8d4ff : 0xffffff;
            }
        }
        lit_key = key;
    }
    return lit_fb;
}

static void blit(canvas c, const u32 *src) {
    for (int x = 0; x < WIDTH; x++) {
        u32 *d = c.p + (unsigned)x * c.stride;
        const u32 *s = src + x * HEIGHT;
        for (int y = 0; y < HEIGHT; y++) d[y] = s[y];
    }
}

static inline void put(canvas c, int x, int y, u32 col) {
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT) c.p[(unsigned)x * c.stride + (HEIGHT - 1 - y)] = col;
}
static inline u32 mixc(u32 a, u32 b, int t) { /* t 0..256 */
    u32 rb = ((a & 0xff00ff) * (256 - t) + (b & 0xff00ff) * t) >> 8 & 0xff00ff;
    u32 g = ((a & 0x00ff00) * (256 - t) + (b & 0x00ff00) * t) >> 8 & 0x00ff00;
    return rb | g;
}
static inline void blend(canvas c, int x, int y, u32 col, int t) {
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT) {
        u32 *p = c.p + (unsigned)x * c.stride + (HEIGHT - 1 - y);
        *p = mixc(*p, col, t);
    }
}
static void rect(canvas c, int x, int y, int w, int h, u32 col) {
    int x2 = clampi(x + w, 0, WIDTH), y2 = clampi(y + h, 0, HEIGHT);
    x = clampi(x, 0, WIDTH); y = clampi(y, 0, HEIGHT);
    for (int i = x; i < x2; i++) {
        u32 *p = c.p + (unsigned)i * c.stride + (HEIGHT - y2);
        for (int j = y; j < y2; j++) *p++ = col;
    }
}
static void rect_blend(canvas c, int x, int y, int w, int h, u32 col, int t) {
    for (int i = x; i < x + w; i++) for (int j = y; j < y + h; j++) blend(c, i, j, col, t);
}
static void dim(canvas c, int t) {
    for (int x = 0; x < WIDTH; x++) {
        u32 *p = c.p + (unsigned)x * c.stride;
        for (int y = 0; y < HEIGHT; y++) p[y] = mixc(p[y], 0x0a1830, t);
    }
}
static void ellipse(canvas c, float cx, float cy, float rx, float ry, u32 col, int t) {
    if (rx <= 0 || ry <= 0) return;
    for (int y = (int)(cy - ry) - 1; y <= (int)(cy + ry) + 1; y++)
        for (int x = (int)(cx - rx) - 1; x <= (int)(cx + rx) + 1; x++) {
            float u = (x + 0.5f - cx) / rx, v = (y + 0.5f - cy) / ry;
            if (u * u + v * v <= 1) { if (t >= 256) put(c, x, y, col); else blend(c, x, y, col, t); }
        }
}
static void ring(canvas c, float cx, float cy, float rx, float ry, u32 col, int t) {
    if (rx < 1 || ry < 1) return;
    for (int y = (int)(cy - ry) - 1; y <= (int)(cy + ry) + 1; y++)
        for (int x = (int)(cx - rx) - 1; x <= (int)(cx + rx) + 1; x++) {
            float u = (x + 0.5f - cx) / rx, v = (y + 0.5f - cy) / ry, d = u * u + v * v;
            float edge = 1.0f / (rx < ry ? rx : ry);
            if (d <= 1 + edge && d >= 1 - 2.2f * edge) blend(c, x, y, col, t);
        }
}
static void line(canvas c, int x, int y, int x2, int y2, u32 col, int t) {
    int dx = absi(x2 - x), dy = -absi(y2 - y), sx = x < x2 ? 1 : -1, sy = y < y2 ? 1 : -1, e = dx + dy;
    for (;;) {
        if (t >= 256) put(c, x, y, col); else blend(c, x, y, col, t);
        if (x == x2 && y == y2) break;
        int d = 2 * e;
        if (d >= dy) { e += dy; x += sx; }
        if (d <= dx) { e += dx; y += sy; }
    }
}
static void thick(canvas c, float x, float y, float x2, float y2, float r, u32 col) {
    float dx = x2 - x, dy = y2 - y;
    int n = (int)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy)) + 1;
    for (int i = 0; i <= n; i++) {
        float t = (float)i / n;
        ellipse(c, x + dx * t, y + dy * t, r, r, col, 256);
    }
}
static void panel(canvas c, int x, int y, int w, int h, u32 fill, u32 border) {
    rect(c, x + 2, y, w - 4, h, border);
    rect(c, x, y + 2, w, h - 4, border);
    rect(c, x + 1, y + 1, w - 2, h - 2, border);
    rect(c, x + 3, y + 2, w - 6, h - 4, fill);
    rect(c, x + 2, y + 3, w - 4, h - 6, fill);
}
static void panel_blend(canvas c, int x, int y, int w, int h, u32 fill, int t, u32 border) {
    rect_blend(c, x + 1, y + 1, w - 2, h - 2, fill, t);
    rect(c, x + 2, y, w - 4, 2, border); rect(c, x + 2, y + h - 2, w - 4, 2, border);
    rect(c, x, y + 2, 2, h - 4, border); rect(c, x + w - 2, y + 2, 2, h - 4, border);
}

/* ---- 5x7 pixel font ---- */
static const unsigned char glyphs[36][7] = {
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static const struct { char ch; unsigned char rows[7]; } punct[] = {
    {'!', {4,4,4,4,4,0,4}}, {'?', {14,17,1,2,4,0,4}}, {'.', {0,0,0,0,0,12,12}}, {',', {0,0,0,0,12,4,8}},
    {':', {0,12,12,0,12,12,0}}, {'\'', {4,4,8,0,0,0,0}}, {'-', {0,0,0,31,0,0,0}}, {'+', {0,4,4,31,4,4,0}},
    {'/', {1,1,2,4,8,16,16}}, {'%', {25,26,2,4,11,19,0}}, {'(', {2,4,8,8,8,4,2}}, {')', {8,4,2,2,2,4,8}},
    {'<', {2,4,8,16,8,4,2}}, {'>', {8,4,2,1,2,4,8}}, {'*', {4,21,14,31,14,21,4}}, {'#', {10,31,10,10,31,10,0}},
    {'^', {4,14,31,4,4,4,4}}, {'v', {4,4,4,4,31,14,4}}, {'~', {0,0,8,21,2,0,0}},
};
static const unsigned char *glyph(char ch) {
    if (ch >= 'a' && ch <= 'z' && ch != 'v') ch = (char)(ch - 32);
    if (ch >= '0' && ch <= '9') return glyphs[ch - '0'];
    if (ch >= 'A' && ch <= 'Z') return glyphs[ch - 'A' + 10];
    for (unsigned i = 0; i < sizeof punct / sizeof punct[0]; i++) if (punct[i].ch == ch) return punct[i].rows;
    return 0;
}
static int text_w(const char *s, int scale) { int n = 0; while (s[n]) n++; return n ? n * 6 * scale - scale : 0; }
static void text_raw(canvas c, int x, int y, const char *s, int scale, u32 col) {
    for (; *s; s++, x += 6 * scale) {
        const unsigned char *g = glyph(*s);
        if (!g) continue;
        for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
            if (g[j] & (16 >> i)) rect(c, x + i * scale, y + j * scale, scale, scale, col);
    }
}
static void text(canvas c, int x, int y, const char *s, int scale, u32 col) {
    static const int off[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
    const u32 dark = 0x14202c;
    text_raw(c, x + 1, y + scale + 1, s, scale, dark); /* drop shadow */
    for (int k = 0; k < 8; k++) text_raw(c, x + off[k][0], y + off[k][1], s, scale, dark);
    text_raw(c, x, y, s, scale, col);
}
static void text_c(canvas c, int cx, int y, const char *s, int scale, u32 col) { text(c, cx - text_w(s, scale) / 2, y, s, scale, col); }
static int fmt_u(char *out, unsigned n) {
    char t[12]; int i = 0, k = 0;
    do { t[i++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (i) out[k++] = t[--i];
    out[k] = 0;
    return k;
}
static void cat(char *dst, const char *src) { while (*dst) dst++; while ((*dst++ = *src++)) ; }

/* ---- sprites ---- */
/* Draw a sprite centred on (cx,cy), as large as fits in maxw x maxh: integer
 * upscale when it fits, nearest-neighbour downscale when it is too big.
 * A non-zero `solid` draws a silhouette in that colour. */
static void sprite_fit(canvas c, const struct sprite_asset *s, int cx, int cy, int maxw, int maxh, int maxscale, int flip, u32 solid) {
    int sc = maxscale;
    while (sc > 1 && (s->w * sc > maxw || s->h * sc > maxh)) sc--;   /* chunky pixels: the biggest whole scale that fits */
    if (s->w * sc <= maxw && s->h * sc <= maxh) {
        int x0 = cx - s->w * sc / 2, y0 = cy - s->h * sc / 2;
        for (int j = 0; j < s->h; j++) for (int i = 0; i < s->w; i++) {
            unsigned char k = s->px[j * s->w + i];
            if (!k) continue;
            int xi = flip ? s->w - 1 - i : i;
            rect(c, x0 + xi * sc, y0 + j * sc, sc, sc, solid ? solid : s->pal[k] & 0xffffff);
        }
        return;
    }
    /* smaller than 1:1: each screen pixel averages the sprite pixels it covers */
    int num = maxw * 256 / s->w, n2 = maxh * 256 / s->h;   /* 8.8 scale < 1 */
    if (n2 < num) num = n2;
    int w = s->w * num / 256, h = s->h * num / 256;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int sx0 = x * 256 / num, sx1 = (x + 1) * 256 / num, sy0 = y * 256 / num, sy1 = (y + 1) * 256 / num;
        if (sx1 <= sx0) sx1 = sx0 + 1;
        if (sy1 <= sy0) sy1 = sy0 + 1;
        if (sx1 > s->w) sx1 = s->w;
        if (sy1 > s->h) sy1 = s->h;
        unsigned r = 0, gg = 0, b = 0, n = 0, all = 0;
        for (int j = sy0; j < sy1; j++) for (int i = sx0; i < sx1; i++) {
            all++;
            unsigned char k = s->px[j * s->w + (flip ? s->w - 1 - i : i)];
            if (!k) continue;
            u32 col = s->pal[k];
            r += col >> 16 & 255; gg += col >> 8 & 255; b += col & 255; n++;
        }
        if (n * 2 < all || !n) continue;
        put(c, cx - w / 2 + x, cy - h / 2 + y, solid ? solid : (r / n) << 16 | (gg / n) << 8 | (b / n));
    }
}
static int sprite_fit_w(const struct sprite_asset *s, int maxw, int maxh, int maxscale) {
    int sc = maxscale;
    while (sc > 1 && (s->w * sc > maxw || s->h * sc > maxh)) sc--;
    if (s->w * sc <= maxw && s->h * sc <= maxh) return s->w * sc;
    int num = maxw * 256 / s->w, n2 = maxh * 256 / s->h;
    return s->w * (n2 < num ? n2 : num) / 256;
}

static void coin(canvas c, int x, int y) {
    ellipse(c, x + 3.5f, y + 3.5f, 4, 4, 0x8a5a10, 256);
    ellipse(c, x + 3.5f, y + 3.5f, 3, 3, 0xffcc3a, 256);
    rect(c, x + 3, y + 2, 1, 4, 0xfff1a0);
}

/* small generic fish icon used on the meter (faces left) */
static const unsigned short fish_icon[8] = { 0x0000, 0x01e1, 0x07f3, 0x1ffe, 0x3ffe, 0x0ff3, 0x03e1, 0x0000 };
static void icon_fish(canvas c, int x, int y, u32 body, u32 edge) {
    for (int j = 0; j < 8; j++) for (int i = 0; i < 16; i++) {
        if (!(fish_icon[j] & (1 << i))) continue;
        int edgey = !(j > 0 && (fish_icon[j - 1] & (1 << i))) || !(j < 7 && (fish_icon[j + 1] & (1 << i)));
        put(c, x + 15 - i, y + j, edgey ? edge : body);
    }
    put(c, x + 3, y + 3, 0x101820);
}

/* ---- scene pieces ---- */
static void draw_shadow(canvas c, const struct shadow *s, int frame) {
    if (s->mode == SH_EMPTY || s->alpha <= 0) return;
    int a = s->alpha * 150 / 256 * (1000 - s->depth * 11 / 20) / 1000;   /* deeper: fainter */
    float half = fish_shadow_half(s->size);
    float rx = half, ry = s->size == SHADOW_NARROW ? 1.6f : 1.2f + half * 0.32f;
    float wob = fsin(frame * 0.35f + s->x * 0.1f) * 1.2f;
    u32 col = 0x0b2f4d;
    if (s->size == SHADOW_NARROW) {      /* eel: a long wavy line */
        for (int i = -(int)rx; i <= (int)rx; i++) {
            float y = s->y + fsin(frame * 0.3f + i * 0.35f) * 1.5f;
            ellipse(c, s->x + i, y, 1.4f, 1.6f, col, a);
        }
        return;
    }
    ellipse(c, s->x, s->y, rx, ry, col, a);
    float tx = s->x - s->facing * (rx + 1);
    int tail = 2 + (int)(half * 0.5f);
    for (int i = 0; i < tail; i++) {
        float h = 0.6f + i * (ry / tail) * 1.1f;
        line(c, iround(tx - s->facing * i), iround(s->y - h + wob * i * 0.2f), iround(tx - s->facing * i), iround(s->y + h + wob * i * 0.2f), col, a);
    }
    if (species_table[s->species].legendary && s->mode != SH_FLEE) {   /* legendary: golden glints */
        for (int k = 0; k < 6; k++) {
            int ph = (frame + k * 7) % 42;
            if (ph > 10) continue;
            float gx = s->x + fsin(k * 2.1f + frame * 0.02f) * rx, gy = s->y + fsin(k * 1.3f) * ry - 2;
            int len = ph < 5 ? ph : 10 - ph;
            line(c, iround(gx) - len, iround(gy), iround(gx) + len, iround(gy), 0xfff0a0, 230);
            line(c, iround(gx), iround(gy) - len, iround(gx), iround(gy) + len, 0xfff0a0, 230);
        }
        if (s->size == SHADOW_MASSIVE && species_table[s->species].shadow == SHADOW_MASSIVE && (frame / 90) % 3 == 0) {   /* a spout */
            int t = frame % 90;
            for (int k = 0; k < 10; k++) {
                float sx = s->x + s->facing * rx * 0.6f + (k - 5) * 0.8f;
                float sy = s->y - 4 - t * 0.9f + (k % 3) * 2 + (k - 5) * (k - 5) * 0.12f * (t / 20.0f);
                if (t < 40) ellipse(c, sx, sy, 1.3f, 1.3f, 0xffffff, 220 - t * 5);
            }
        }
    }
    if (s->size == SHADOW_FIN && s->mode != SH_FLEE) {   /* the fin cuts the surface */
        int fx = iround(s->x + s->facing * 2), fy = iround(s->y - 2);
        int fa = s->alpha * 230 / 256;
        for (int j = 0; j < 14; j++)
            for (int i = 0; i <= (14 - j) * 3 / 4; i++)
                blend(c, fx - s->facing * (i + j / 3), fy - j, i == 0 ? 0x8a9aa8 : 0x4a5a68, fa);
        for (int k = 0; k < 14; k++) blend(c, fx + s->facing * (k - 4), fy + 1 + (k > 9), 0xffffff, fa * 2 / 3);
    }
}

static void chum_cloud(canvas c, const struct fish *g) {
    if (!g->ball_on) return;
    u32 col = ball_table[g->ball_on - 1].color;
    int fade = g->ball_left < 90 ? g->ball_left : 90;
    for (int k = 0; k < 28; k++) {
        float a = k * 2.399f + g->frame * 0.004f * (k % 3 + 1);
        float r = 6 + (k * 37 % 40);
        float x = 222 + fcos(a) * r * 1.6f, y = 218 + fsin(a) * r * 0.55f;
        ellipse(c, x, y, 2.5f, 1.2f, col, fade * (k % 2 ? 80 : 50) / 90);
    }
}

static void draw_ripples(canvas c, const struct fish *g) {
    for (int i = 0; i < MAX_RIPPLES; i++) {
        const struct ripple *r = &g->rip[i];
        if (!r->age) continue;
        int life = r->big ? 40 : 26;
        float k = (float)r->age / life;
        float rad = (r->big ? 4 : 2) + k * (r->big ? 20 : 11);
        int t = (int)(200 * (1 - k));
        ring(c, r->x, r->y + 1, rad, rad * 0.38f, 0xe8f8ff, t);
        if (r->big && r->age > 8) ring(c, r->x, r->y + 1, rad * 0.55f, rad * 0.2f, 0xe8f8ff, t / 2);
    }
}

static void draw_bobber(canvas c, float x, float y, int dip, int frame, u32 top) {
    int bx = iround(x), by = iround(y);
    if (dip >= 999) { /* pulled under: just a swirl */
        ellipse(c, bx, by + 1, 5, 2, 0x0b3f63, 160);
        return;
    }
    by += (frame / 6) % 2 + (dip > 0 ? 3 : 0);
    /* reflection */
    rect_blend(c, bx - 2, by + 4, 5, 3, 0xd84a3a, 70);
    ellipse(c, bx + 0.5f, by + 0.5f, 4.5f, 4.5f, 0x2a1418, 256);
    ellipse(c, bx + 0.5f, by + 0.5f, 3.5f, 3.5f, 0xf2f2ee, 256);
    for (int j = -4; j <= 0; j++) for (int i = -4; i <= 4; i++)
        if ((i + 0.5f) * (i + 0.5f) + (j + 0.5f) * (j + 0.5f) <= 12.5f) put(c, bx + i, by + j, j == -4 || i == -4 || i == 4 ? 0x2a1418 : top);
    put(c, bx - 1, by - 2, 0xffb0a0);
    rect(c, bx, by - 7, 1, 3, 0x2a1418);
    /* waterline: hide the bottom quarter */
    rect_blend(c, bx - 4, by + 2, 9, 3, 0x2f8fc8, 150);
}

static void rod_tip(const struct fish *g, float *tx, float *ty) {
    float bend = 0;
    if (g->state == ST_FIGHT) bend = g->qte == QTE_RUN ? 24 + (g->frame % 4) : g->qte == QTE_MASH ? 14 + (g->frame % 6) : g->in_bar ? 10 : 16;
    else if (g->state == ST_BITE) bend = 8;
    else if (g->state == ST_LANDING) bend = g->state_t < LAND_FLY ? 12 - g->state_t / 2 : 3;
    float sway = g->state == ST_FIGHT ? fsin(g->frame * 0.9f) * 2 : 0;
    if (g->state == ST_CAST) {
        float t = g->state_t / 16.0f;
        float back = t < 0.3f ? t / 0.3f : 1 - (t - 0.3f) / 0.7f;
        *tx = ROD_TIP_X - 50 * back; *ty = ROD_TIP_Y - 10 * back;
        return;
    }
    *tx = ROD_TIP_X + bend * 0.9f + sway;
    *ty = ROD_TIP_Y + bend * 2.2f + sway;
}

/* ---- rods: one look per material ----
 * The blank is swept along its curve: every sample is coloured from its
 * position across the blank (s: -1 lit upper edge .. +1 shadow edge) and along
 * it, so each material gets its own signature: bamboo cane with nodes and silk
 * wraps, translucent amber fibreglass, matte graphite with gold trim, woven
 * carbon fibre, and the Legend's polished blue with gold. */
enum { ROD_BAMBOO, ROD_GLASS, ROD_GRAPHITE, ROD_CARBON, ROD_LEGEND };
static const struct { float r0, r1; u32 wrap, wrap_hi, guide, seat; int eva; } rod_styles[GEAR_TIERS] = {
    { 5.0f, 1.3f, 0xb03424, 0xd8604a, 0xb8b4a8, 0x7a4a24, 0 },
    { 5.6f, 1.8f, 0xeeeee6, 0xffffff, 0xb8bcc0, 0xc0c8d0, 0 },
    { 3.9f, 0.9f, 0x16181c, 0x3a3e44, 0xd8e0e8, 0x1e2024, 0 },
    { 4.4f, 1.0f, 0xcc2a2a, 0xff8070, 0xd8e0e8, 0x1a1c20, 1 },
    { 4.6f, 1.0f, 0xe8b830, 0xfff0a0, 0xf0c848, 0xe0b030, 0 },
};
static const float rod_guides[4] = { 0.5f, 0.67f, 0.81f, 0.92f };

/* colour of one blank sample; returns 0 to keep the background (never used) */
static u32 rod_material(int kind, float s, float along, float r, float unit, int frame, int *alpha) {
    *alpha = 256;
    switch (kind) {
    case ROD_BAMBOO: {
        float m = along / unit;
        m -= (int)(m / 30) * 30;
        if (m < 1.4f) return 0x6a4018;                       /* node */
        if (m < 2.4f) return 0xf6e0a8;                       /* raised lip after it */
        u32 col = s < -0.45f ? 0xf2d494 : s < 0.35f ? 0xd9a95a : 0xa8752e;
        if (((int)(along * 0.7f / unit + (s + 1) * 5)) % 9 == 0) col = mixc(col, 0x8a5a20, 80);  /* fibres */
        return col;
    }
    case ROD_GLASS:
        if (s < -0.75f || s > 0.72f) return 0xb06a18;           /* rim */
        if (s > -0.32f && s < 0.02f) return 0xfff2c0;           /* light through the glass */
        *alpha = 196;
        return s < 0 ? 0xf0b444 : 0xd88a24;
    case ROD_GRAPHITE:                                          /* matte: no gloss */
        return s < -0.5f ? 0x5c626a : s < 0.5f ? 0x3a3e44 : 0x24272c;
    case ROD_CARBON: {
        int cu = (int)(along / (2.0f * unit)), cv = (int)((s + 1) * r / 1.3f);
        u32 col = (cu + cv) & 1 ? 0x4c5058 : 0x1c1e22;
        if (((int)(along / unit) + cv) % 2 == 0 && (cu + cv) & 1) col = 0x5c606a;   /* twill sheen */
        if (s > -0.62f && s < -0.36f) col = mixc(col, 0xffffff, 80);                /* clear coat */
        if (s > 0.75f) col = mixc(col, 0x000000, 90);
        return col;
    }
    default: {
        u32 col = s < -0.6f ? 0xa8ccff : s < -0.3f ? 0x4a7ae8 : s < 0.2f ? 0x1a3a9a : s < 0.55f ? 0x0e2260 : 0x3a5ab8;
        float glint = along - (float)((frame * 3) % 400) / unit * unit;
        if (glint > 0 && glint < 3 * unit && s < 0.3f) col = mixc(col, 0xffffff, 170);
        return col;
    }
    }
}

/* Sweep a rod blank along a quadratic curve. unit scales the patterns (1 in game). */
static void rod_sweep(canvas c, int kind, float bx, float by, float mx, float my, float tx, float ty,
                      float r0, float r1, float unit, int frame, int guides) {
    float len = 0, px = bx, py = by;
    for (int i = 1; i <= 16; i++) {
        float t = i / 16.0f, u = 1 - t;
        float x = u * u * bx + 2 * u * t * mx + t * t * tx, y = u * u * by + 2 * u * t * my + t * t * ty;
        len += fsqrt((x - px) * (x - px) + (y - py) * (y - py)); px = x; py = y;
    }
    int steps = (int)(len * 2) + 2;
    /* outline pass */
    px = bx; py = by;
    for (int i = 1; i <= 24; i++) {
        float t = i / 24.0f, u = 1 - t;
        float x = u * u * bx + 2 * u * t * mx + t * t * tx, y = u * u * by + 2 * u * t * my + t * t * ty;
        thick(c, px, py, x, y, r0 + (r1 - r0) * t + 1, 0x14100c);
        px = x; py = y;
    }
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / steps, u = 1 - t;
        float x = u * u * bx + 2 * u * t * mx + t * t * tx, y = u * u * by + 2 * u * t * my + t * t * ty;
        float dx = 2 * u * (mx - bx) + 2 * t * (tx - mx), dy = 2 * u * (my - by) + 2 * t * (ty - my);
        float dl = fsqrt(dx * dx + dy * dy) + 1e-6f;
        float nx = -dy / dl, ny = dx / dl;               /* points down-right: the shadow side */
        float r = r0 + (r1 - r0) * t, along = t * len;
        int wrap = 0;
        if (guides) for (int k = 0; k < 4; k++) { float d = along - rod_guides[k] * len; if (d > -2.2f && d < 2.2f) wrap = 1 + (d > -1.2f && d < 1.2f); }
        if (kind == ROD_BAMBOO && t > 0.06f) { float m = along / unit; m -= (int)(m / 30) * 30; if (m < 1.4f) r += 0.6f; }
        for (float d = -r; d <= r; d += 0.5f) {
            float sv = d / r;
            int alpha;
            u32 col = rod_material(kind, sv, along, r, unit, frame, &alpha);
            if (wrap) {
                alpha = 256;
                col = sv < -0.3f ? rod_styles[kind].wrap_hi : rod_styles[kind].wrap;
                if (kind == ROD_GRAPHITE && wrap == 1) col = 0xd8b040;       /* gold trim */
                if (kind == ROD_LEGEND && wrap == 1) col = 0x6a4a10;
            }
            int qx = iround(x + nx * d), qy = iround(y + ny * d);
            if (alpha >= 256) put(c, qx, qy, col); else blend(c, qx, qy, col, alpha);
        }
    }
    if (!guides) return;
    for (int k = 0; k < 4; k++) {   /* guides hang under the blank */
        float t = rod_guides[k], u = 1 - t;
        float x = u * u * bx + 2 * u * t * mx + t * t * tx, y = u * u * by + 2 * u * t * my + t * t * ty;
        float dx = 2 * u * (mx - bx) + 2 * t * (tx - mx), dy = 2 * u * (my - by) + 2 * t * (ty - my);
        float dl = fsqrt(dx * dx + dy * dy) + 1e-6f, nx = -dy / dl, ny = dx / dl;
        float r = r0 + (r1 - r0) * t, gs = 3.2f - k * 0.5f;
        float gx = x + nx * (r + gs + 1), gy = y + ny * (r + gs + 1);
        u32 gc = rod_styles[kind].guide;
        line(c, iround(x + nx * r), iround(y + ny * r), iround(gx), iround(gy), kind == ROD_GRAPHITE || kind == ROD_CARBON ? 0x16181c : gc, 256);
        if (kind == ROD_BAMBOO) ring(c, gx, gy, gs * 0.7f, gs * 0.7f, gc, 256);   /* wire snake guide */
        else { ring(c, gx, gy, gs, gs, 0x16181c, 256); ring(c, gx, gy, gs - 0.8f, gs - 0.8f, gc, 256); }
    }
    /* tip-top */
    ellipse(c, tx, ty, 1.8f, 1.8f, rod_styles[kind].guide, 256);
    if (kind == ROD_LEGEND) {
        int p = frame % 24;
        ellipse(c, tx, ty, 3 + p / 8.0f, 3 + p / 8.0f, 0xfff0a0, 120 - p * 4);
        if (p < 12) { line(c, iround(tx) - 4, iround(ty), iround(tx) + 4, iround(ty), 0xffffff, 200); line(c, iround(tx), iround(ty) - 4, iround(tx), iround(ty) + 4, 0xffffff, 200); }
    }
}

static void rod_grip(canvas c, int kind, float x0, float y0, float x1, float y1, float r) {
    if (rod_styles[kind].eva) {          /* carbon: black foam split grip */
        for (int seg = 0; seg < 2; seg++) {
            float a = seg ? 0.0f : 0.58f, b = seg ? 0.42f : 1.0f;
            float ax = x0 + (x1 - x0) * a, ay = y0 + (y1 - y0) * a, bxx = x0 + (x1 - x0) * b, byy = y0 + (y1 - y0) * b;
            thick(c, ax, ay, bxx, byy, r + 1, 0x0a0a0c);
            thick(c, ax, ay, bxx, byy, r, 0x232428);
            line(c, iround(ax) - 1, iround(ay) - 2, iround(bxx) - 1, iround(byy) - 2, 0x45474e, 256);
        }
        return;
    }
    thick(c, x0, y0, x1, y1, r + 1, 0x2a1810);
    thick(c, x0, y0, x1, y1, r, 0xc89a64);
    for (int k = 0; k < 5; k++) {        /* cork rings and pits */
        float t = (k + 0.5f) / 5;
        float x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
        line(c, iround(x) - 3, iround(y) - 1, iround(x) + 3, iround(y) + 2, 0x9a6c3a, 256);
        put(c, iround(x) + 1, iround(y) - 3, 0x8a5a2a);
    }
    line(c, iround(x0) - 2, iround(y0) - 3, iround(x1) - 2, iround(y1) - 3, 0xe8c08a, 256);
    if (kind == ROD_LEGEND) { thick(c, x1 - 1, y1 + 2, x1 + 1, y1 - 2, r + 0.5f, 0x6a4a10); thick(c, x1 - 1, y1 + 2, x1 + 1, y1 - 2, r - 0.5f, 0xf0c848); }
}


/* ---- reels: each tier its own kind, drawn along the rod ----
 * (ux, uy) is the rod's direction towards the tip; +v is the side below the
 * rod. A spinning reel hangs below it; a baitcaster and the big-game reel sit
 * on top. `a` turns the handle (and the old reel's drum) with the wheel. */
static void fill_rot(canvas c, float cx, float cy, float ux, float uy, float hu, float hv, int round, u32 col) {
    float px = -uy, py = ux, ext = (hu > hv ? hu : hv) + 1;
    for (int y = (int)(cy - ext); y <= (int)(cy + ext) + 1; y++)
        for (int x = (int)(cx - ext); x <= (int)(cx + ext) + 1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float lu = (dx * ux + dy * uy) / hu, lv = (dx * px + dy * py) / hv;
            if (round ? lu * lu + lv * lv <= 1 : (lu <= 1 && lu >= -1 && lv <= 1 && lv >= -1)) put(c, x, y, col);
        }
}

static void draw_reel(canvas c, int kind, float x0, float y0, float ux, float uy, float s, float a, u32 col) {
    const float px = -uy, py = ux;
#define RX(u, v) (x0 + ((u) * ux + (v) * px) * s)
#define RY(u, v) (y0 + ((u) * uy + (v) * py) * s)
    const u32 ink = 0x101418, steel = 0xb8c0c8, steel_d = 0x6a7480;
    u32 lite = mixc(col, 0xffffff, 110), dark = mixc(col, 0x000000, 110);
    float ca = fcos(a), sa = fsin(a);
    if (kind == 0) {                                   /* OLD REEL: a vintage round reel, the drum turns */
        thick(c, RX(-6, 0), RY(-6, 0), RX(6, 0), RY(6, 0), 1.6f * s, ink);
        thick(c, RX(-5, 0), RY(-5, 0), RX(5, 0), RY(5, 0), 0.8f * s, steel);
        thick(c, RX(0, 1), RY(0, 1), RX(0, 6), RY(0, 6), 1.6f * s, ink);
        thick(c, RX(0, 1), RY(0, 1), RX(0, 6), RY(0, 6), 0.8f * s, steel_d);
        float cx = RX(0, 16), cy = RY(0, 16), r = 11 * s;
        ellipse(c, cx, cy, r + 1.4f, r + 1.4f, ink, 256);
        ellipse(c, cx, cy, r, r, 0xd8c8a0, 256);          /* the line on the drum's rim */
        ellipse(c, cx, cy, r - 1.6f * s, r - 1.6f * s, col, 256);
        ellipse(c, cx - 1.5f * s, cy - 1.5f * s, r - 4 * s, r - 4 * s, lite, 256);
        ring(c, cx, cy, r - 4.5f * s, r - 4.5f * s, dark, 256);
        for (int k = 0; k < 3; k++) {                   /* holes in the drum */
            float aa = a + k * 2.094f;
            ellipse(c, cx + fcos(aa) * 6 * s, cy + fsin(aa) * 6 * s, 1.8f * s, 1.8f * s, 0x2a3038, 256);
        }
        ellipse(c, cx, cy, 2.6f * s, 2.6f * s, 0x6a4a10, 256);
        ellipse(c, cx, cy, 1.8f * s, 1.8f * s, 0xe0b848, 256);
        float kx = cx + ca * 8.5f * s, ky = cy + sa * 8.5f * s;   /* the wooden knob on the drum */
        ellipse(c, kx, ky, 3.2f * s, 3.2f * s, 0x2a1810, 256);
        ellipse(c, kx, ky, 2.4f * s, 2.4f * s, 0x9a5a2a, 256);
        put(c, iround(kx - s), iround(ky - s), 0xd89a5a);
        return;
    }
    if (kind == 2 || kind == 4) {                      /* on top of the rod */
        int big = kind == 4;
        float h = big ? 13.5f : 9.0f, cx = RX(0, -h), cy = RY(0, -h);
        thick(c, RX(-8, -1), RY(-8, -1), RX(8, -1), RY(8, -1), 1.8f * s, ink);   /* the seat clamp */
        thick(c, RX(-7, -1), RY(-7, -1), RX(7, -1), RY(7, -1), 1.0f * s, big ? 0xe0b040 : steel_d);
        if (big) {                                     /* GOLDEN: a big-game reel with a lever drag */
            for (int k = -1; k <= 1; k += 2) { thick(c, RX(5 * k, -1), RY(5 * k, -1), RX(5 * k, -5), RY(5 * k, -5), 1.6f * s, ink); }
            float r = 12.5f * s;
            ellipse(c, cx, cy, r + 1.4f, r + 1.4f, ink, 256);
            ellipse(c, cx, cy, r, r, dark, 256);
            ellipse(c, cx, cy, r - 1.8f * s, r - 1.8f * s, col, 256);
            ellipse(c, cx - 2 * s, cy - 2 * s, r - 6 * s, r - 6 * s, mixc(col, 0xffffff, 150), 256);
            ring(c, cx, cy, r - 4 * s, r - 4 * s, dark, 200);
            for (int k = 0; k < 3; k++) {                /* frame posts */
                float aa = 0.6f + k * 2.094f;
                ellipse(c, cx + fcos(aa) * (r - 1.2f), cy + fsin(aa) * (r - 1.2f), 1.5f * s, 1.5f * s, ink, 256);
            }
            float lx = cx + (-ux * 0.3f - px * 0.95f) * 10 * s, ly = cy + (-uy * 0.3f - py * 0.95f) * 10 * s;
            thick(c, cx, cy, lx, ly, 1.8f * s, ink);       /* the drag lever */
            thick(c, cx, cy, lx, ly, 1.0f * s, steel);
            ellipse(c, lx, ly, 2.6f * s, 2.6f * s, ink, 256);
            ellipse(c, lx, ly, 1.8f * s, 1.8f * s, 0xd83a2a, 256);
            float hx = cx + ca * 13 * s, hy = cy + sa * 13 * s;
            thick(c, cx, cy, hx, hy, 2.0f * s, ink);
            thick(c, cx, cy, hx, hy, 1.1f * s, col);
            ellipse(c, cx, cy, 3 * s, 3 * s, ink, 256);
            ellipse(c, cx, cy, 2 * s, 2 * s, 0xfff0a0, 256);
            ellipse(c, hx, hy, 4.2f * s, 4.2f * s, ink, 256);
            ellipse(c, hx, hy, 3.2f * s, 3.2f * s, 0x2a2a30, 256);
            ellipse(c, hx - s, hy - s, 1.4f * s, 1.4f * s, col, 256);
            return;
        }
        /* BAITCASTER: low profile, round side plate, star drag, two paddles */
        fill_rot(c, cx, cy, ux, uy, 12.5f * s, 7.5f * s, 1, ink);
        fill_rot(c, cx, cy, ux, uy, 11.2f * s, 6.3f * s, 1, col);
        fill_rot(c, RX(1, -h - 2.5f), RY(1, -h - 2.5f), ux, uy, 7.5f * s, 2.2f * s, 1, lite);   /* light on its back */
        thick(c, RX(9, -h - 3), RY(9, -h - 3), RX(12.5f, -h - 1), RY(12.5f, -h - 1), 1.4f * s, steel);   /* level wind */
        float pcx = RX(-3, -h), pcy = RY(-3, -h);
        ellipse(c, pcx, pcy, 6.6f * s, 6.6f * s, ink, 256);
        ellipse(c, pcx, pcy, 5.6f * s, 5.6f * s, 0x5a5e68, 256);
        for (int k = 0; k < 5; k++) {                  /* star drag */
            float aa = k * 1.2566f - a * 0.25f;
            thick(c, pcx, pcy, pcx + fcos(aa) * 3.4f * s, pcy + fsin(aa) * 3.4f * s, 0.9f * s, steel);
        }
        for (int k = -1; k <= 1; k += 2) {             /* the double paddle handle */
            float hx = pcx + ca * 9 * s * k, hy = pcy + sa * 9 * s * k;
            thick(c, pcx, pcy, hx, hy, 1.6f * s, ink);
            thick(c, pcx, pcy, hx, hy, 0.8f * s, steel);
            ellipse(c, hx, hy, 3.2f * s, 3.2f * s, ink, 256);
            ellipse(c, hx, hy, 2.3f * s, 2.3f * s, 0x8a9098, 256);
            put(c, iround(hx - s * 0.7f), iround(hy - s * 0.7f), 0xe0e6ec);
        }
        ellipse(c, pcx, pcy, 1.6f * s, 1.6f * s, 0xe0e6ec, 256);
        return;
    }
    /* SPIN REEL / PRO REEL: a spinning reel hanging below */
    int pro = kind == 3;
    thick(c, RX(-6, 0), RY(-6, 0), RX(6, 0), RY(6, 0), 1.6f * s, ink);            /* foot */
    thick(c, RX(-5, 0), RY(-5, 0), RX(5, 0), RY(5, 0), 0.8f * s, steel_d);
    thick(c, RX(0, 1), RY(0, 1), RX(-1, 11), RY(-1, 11), 2.0f * s, ink);          /* stem */
    thick(c, RX(0, 1), RY(0, 1), RX(-1, 11), RY(-1, 11), 1.1f * s, pro ? dark : steel_d);
    float sx = RX(9, 17), sy = RY(9, 17);                                         /* the spool, line wound on */
    fill_rot(c, sx, sy, ux, uy, 5.6f * s, 7.2f * s, 0, ink);
    fill_rot(c, sx, sy, ux, uy, 4.6f * s, 6.2f * s, 0, 0xe8ecf0);
    for (int k = 0; k < 4; k++) {
        float u = 6 + k * 2.2f;
        line(c, iround(RX(u, 11.5f)), iround(RY(u, 11.5f)), iround(RX(u + 0.8f, 22.5f)), iround(RY(u + 0.8f, 22.5f)), 0xa8b4c0, 256);
    }
    fill_rot(c, RX(14.6f, 17), RY(14.6f, 17), ux, uy, 1.3f * s, 7.8f * s, 0, pro ? 0xe0b848 : steel);   /* spool lip */
    if (pro) for (int k = 0; k < 3; k++) ellipse(c, RX(14.6f, 13 + k * 4), RY(14.6f, 13 + k * 4), 0.9f * s, 0.9f * s, 0x4a3a10, 256);
    float bx_ = RX(-2, 17), by_ = RY(-2, 17);                                     /* the body */
    fill_rot(c, bx_, by_, ux, uy, 8.4f * s, 8.0f * s, 1, ink);
    fill_rot(c, bx_, by_, ux, uy, 7.2f * s, 6.8f * s, 1, col);
    fill_rot(c, RX(-3.5f, 13.5f), RY(-3.5f, 13.5f), ux, uy, 3.6f * s, 2.4f * s, 1, lite);
    if (pro) ring(c, bx_, by_, 5 * s, 5 * s, 0xe0b848, 230);
    float pxv = 0, pyv = 0;                                                       /* the bail: a wire arc round the spool */
    for (int k = 0; k <= 10; k++) {
        float t = k / 10.0f, u = 15.5f + 4.5f * sin_0pi(PI * t), v = 9 + 16 * t;
        float xx = RX(u, v), yy = RY(u, v);
        if (k) line(c, iround(pxv), iround(pyv), iround(xx), iround(yy), steel, 256);
        pxv = xx; pyv = yy;
    }
    ellipse(c, RX(15.5f, 9), RY(15.5f, 9), 1.6f * s, 1.6f * s, steel_d, 256);
    float hx = bx_ + ca * 11 * s, hy = by_ + sa * 11 * s;                         /* the crank */
    thick(c, bx_, by_, hx, hy, 1.9f * s, ink);
    thick(c, bx_, by_, hx, hy, 1.0f * s, pro ? 0x3a3e46 : steel);
    ellipse(c, bx_, by_, 2.6f * s, 2.6f * s, ink, 256);
    ellipse(c, bx_, by_, 1.8f * s, 1.8f * s, pro ? 0xe0b848 : steel, 256);
    fill_rot(c, hx, hy, ca, sa, 2.4f * s, 3.6f * s, 1, ink);                       /* a T knob across the arm */
    fill_rot(c, hx, hy, ca, sa, 1.6f * s, 2.8f * s, 1, pro ? 0x2a2a30 : 0xe8e0c8);
    if (pro) put(c, iround(hx), iround(hy), 0xd83a2a);
#undef RX
#undef RY
}

static void draw_rod(canvas c, const struct fish *g, float tx, float ty) {
    const float bx = ROD_BASE_X, by = ROD_BASE_Y;
    int kind = g->gear[GEAR_ROD] < GEAR_TIERS ? g->gear[GEAR_ROD] : 0;
    u32 reelc = gear_table[GEAR_REEL][g->gear[GEAR_REEL]].color;
    float mx = (bx + tx) / 2 - (ty - by) * 0.06f, my = (by + ty) / 2 + (tx - bx) * 0.03f;
    rod_sweep(c, kind, bx, by, mx, my, tx, ty, rod_styles[kind].r0, rod_styles[kind].r1, 1, g->frame, 1);
    rod_grip(c, kind, bx + 8, by - 14, bx + 22, by - 40, 3.8f);
    if (g->rod_dur <= 0) {   /* broken: taped up */
        for (int k = 0; k < 2; k++) {
            float t = 0.55f + k * 0.06f, u = 1 - t;
            float x = u * u * bx + 2 * u * t * mx + t * t * tx, y = u * u * by + 2 * u * t * my + t * t * ty;
            ellipse(c, x, y, 3.6f, 3.6f, 0x14100c, 256);
            ellipse(c, x, y, 2.8f, 2.8f, k ? 0xc8c8c0 : 0xe8e8e0, 256);
        }
    }
    /* the reel seat and reel: a spinning reel hangs below the grip; a reel that
     * sits on top (baitcaster, big-game) goes further up the rod, clear of the
     * screen's edge and its rounded corner */
    int rk = g->gear[GEAR_REEL] < GEAR_TIERS ? g->gear[GEAR_REEL] : 0, on_top = rk == 2 || rk == 4;
    float gx = 14, gy = -26, sx = bx + 27, sy = by - 49.5f;
    if (on_top) {                                      /* a point on the rod's curve, and its direction there */
        const float t = 0.25f, u = 1 - t;
        sx = u * u * bx + 2 * u * t * mx + t * t * tx; sy = u * u * by + 2 * u * t * my + t * t * ty;
        gx = 2 * u * (mx - bx) + 2 * t * (tx - mx); gy = 2 * u * (my - by) + 2 * t * (ty - my);
    }
    float gl = fsqrt(gx * gx + gy * gy), ux = gx / gl, uy = gy / gl;
    thick(c, sx - 5.5f * ux, sy - 5.5f * uy, sx + 5.5f * ux, sy + 5.5f * uy, 4.4f, 0x14100c);
    thick(c, sx - 5.5f * ux, sy - 5.5f * uy, sx + 5.5f * ux, sy + 5.5f * uy, 3.4f, rod_styles[kind].seat);
    line(c, iround(sx - 7 * ux + 2), iround(sy - 7 * uy + 1), iround(sx - 7 * ux - 2), iround(sy - 7 * uy - 2),
         kind == ROD_BAMBOO ? 0xc8c8c0 : kind == ROD_LEGEND ? 0xfff0a0 : 0x9aa0a8, 256);
    draw_reel(c, rk, sx, sy, ux, uy, 1.15f, g->reel_angle * (2 * PI / 1024), reelc);
}

static void draw_line(canvas c, float tx, float ty, float x, float y, int taut) {
    float mx = (tx + x) / 2, my = (ty + y) / 2 + (taut ? 2 : 22);
    float px = tx, py = ty;
    for (int i = 1; i <= 20; i++) {
        float t = i / 20.0f, u = 1 - t;
        float qx = u * u * tx + 2 * u * t * mx + t * t * x, qy = u * u * ty + 2 * u * t * my + t * t * y;
        line(c, iround(px), iround(py), iround(qx), iround(qy), 0xf4f8ff, 190);
        px = qx; py = qy;
    }
}

static void sparkles(canvas c, int frame, int scene) {
    static const int sun_x[SCENE_COUNT] = { 205, 196, 300, 216, 240 };
    int cx = sun_x[scene];
    unsigned s = 0x9e3779b9u;
    for (int i = 0; i < 26; i++) {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        int y = 160 + (int)(s % 90);
        int half = 10 + (y - 160) * 26 / 90;
        int x = cx - half + (int)((s >> 8) % (unsigned)(2 * half));
        int ph = (frame + (int)(s >> 20)) % 40;
        if (ph < 6) rect(c, x, y, 3 + ph % 3, 1, 0xfffbe0);
    }
}

static void draw_meter(canvas c, const struct fish *g) {
    int x = METER_X, y = METER_Y, h = METER_H;
    panel(c, x, y, 44, h, 0x2a1a10, 0x140c08);
    rect(c, x + 3, y + 3, 38, h - 6, 0xb07a40);
    rect(c, x + 4, y + 4, 36, h - 8, 0x8a5a2e);
    /* track */
    int tx = x + 7, top = y + 7, bottom = y + h - 7;
    rect(c, tx - 1, top - 1, 20, bottom - top + 2, 0x1a1008);
    for (int yy = top; yy < bottom; yy++) {
        int t = (yy - top) * 256 / (bottom - top);
        rect(c, tx, yy, 18, 1, mixc(0x58b8e8, 0x15507e, t));
    }
    /* catch bar */
    int b0 = fish_meter_y((int)g->bar_pos), b1 = fish_meter_y((int)g->bar_pos + g->bar_size);
    u32 bar = g->in_bar ? 0x7ee06a : 0x56b84a;
    rect_blend(c, tx, b1, 18, b0 - b1, bar, 200);
    rect(c, tx, b1, 18, 2, 0xc8ffb0);
    rect(c, tx, b0 - 2, 18, 2, 0x2f7a2a);
    /* fish */
    int fy = fish_meter_y((int)g->fish_pos) - 4;
    int shake = g->in_bar ? 0 : (g->frame % 2 ? 1 : -1);
    icon_fish(c, tx + 1 + shake, fy, g->in_bar ? 0xffd04a : 0xa8c8e0, 0x1c2a3a);
    /* progress */
    int px = x + 30;
    rect(c, px - 1, top - 1, 9, bottom - top + 2, 0x1a1008);
    rect(c, px, top, 7, bottom - top, 0x3a2414);
    int ph = (bottom - top) * clampi(g->progress, 0, 1000) / 1000;
    u32 pc = g->progress > 700 ? 0x6ad65a : g->progress > 350 ? 0xf0c840 : 0xe8583a;
    rect(c, px, bottom - ph, 7, ph, pc);
    rect(c, px, bottom - ph, 2, ph, mixc(pc, 0xffffff, 90));
}

static void dur_bar(canvas c, int x, int y, int w, int h, int cur, int max);
/* The Q2's glass has very rounded corners: anything within about 30 px of a
 * corner is hidden. Text and controls along the top and bottom edges keep
 * at least SAFE_X from the sides. */
enum { SAFE_X = 26 };

static void hud(canvas c, const struct fish *g) {
    char buf[32], n[12];
    rect_blend(c, 0, 0, WIDTH, 22, 0x0a1a2c, 170);
    rect_blend(c, 0, 22, WIDTH, 1, 0x000000, 90);
    /* the screen's corners are rounded: the bar keeps to x SAFE_X..WIDTH-SAFE_X */
    coin(c, SAFE_X, 7);
    if (g->fx.coin_bump_t > 0) ring(c, SAFE_X + 4, 11, 5 + (6 - g->fx.coin_bump_t), 5 + (6 - g->fx.coin_bump_t), 0xfff0a0, g->fx.coin_bump_t * 40);
    fmt_u(buf, g->coins); text(c, SAFE_X + 12, 7, buf, 1, g->fx.coin_bump_t > 0 ? 0xffffff : 0xffd86a);
    icon_fish(c, 84, 7, 0x9ad0f0, 0x183048);
    buf[0] = 0; fmt_u(n, (unsigned)fish_species_found(g)); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)fish_dex_total()); cat(buf, n);
    text(c, 104, 7, buf, 1, 0xd8f0ff);
    /* equipped lure */
    int lx = 152;
    if (g->lure_eq) {
        int k = g->lure_eq - 1;
        ellipse(c, lx + 4, 10.5f, 4, 4, 0x0a1424, 256); ellipse(c, lx + 4, 10.5f, 3, 3, lure_table[k].color, 256);
        buf[0] = 0; cat(buf, lure_table[k].name); cat(buf, " X"); fmt_u(n, g->lures[k]); cat(buf, n);
        text(c, lx + 12, 7, buf, 1, 0xffe9a8);
    } else text(c, lx, 7, "NO LURE", 1, 0x7fa0b8);
    /* bait ball timer */
    if (g->ball_on) {
        int sec = g->ball_left / TICK_HZ;
        ellipse(c, 270, 10.5f, 4, 4, 0x0a1424, 256); ellipse(c, 270, 10.5f, 3, 3, ball_table[g->ball_on - 1].color, 256);
        buf[0] = 0; fmt_u(n, (unsigned)sec); cat(buf, n); cat(buf, "S");
        text(c, 278, 7, buf, 1, 0xb8ffa0);
    }
    /* rod condition */
    if (g->rod_dur > 0) dur_bar(c, WIDTH - SAFE_X - 44, 9, 44, 5, g->rod_dur, fish_rod_max(g));
    else if ((g->frame / 10) % 2) text(c, WIDTH - SAFE_X - text_w("ROD BROKEN", 1), 7, "ROD BROKEN", 1, 0xff6050);
    if (g->save_failed) text(c, SAFE_X, 28, "SAVE ERROR", 1, 0xffa080);
    else {   /* the hook on the line */
        int hk = g->hook_eq;
        buf[0] = 0; cat(buf, hook_table[hk].name);
        if (hk != HOOK_PIN) { cat(buf, " X"); fmt_u(n, g->hooks[hk]); cat(buf, n); }
        int w = text_w(buf, 1);
        rect_blend(c, SAFE_X - 4, 25, w + 18, 13, 0x0a1a2c, 140);
        thick(c, SAFE_X + 3, 27, SAFE_X + 3, 33, 0.8f, hook_table[hk].color);
        ring(c, SAFE_X + 1.5f, 33, 1.6f, 1.6f, hook_table[hk].color, 256);
        text(c, SAFE_X + 9, 28, buf, 1, hk == HOOK_PIN ? 0xffa080 : 0xd8f0ff);
    }
    /* time of day and season, under the bar on the right */
    int p = fish_period(g), se = fish_season(g);
    int banner = (g->dex_toast >= 0 && g->dex_toast_t > 0) || (g->toast >= 0 && g->toast_t > 0) || g->music_toast_t > 0;
    if (p >= 0 && !banner) {
        static const char *const tn[PERIODS] = { "DAWN", "DAY", "DUSK", "NIGHT" };
        static const char *const sn[SEASONS] = { "SPRING", "SUMMER", "AUTUMN", "WINTER" };
        buf[0] = 0; cat(buf, tn[p]);
        if (se >= 0) { cat(buf, " - "); cat(buf, sn[se]); }
        int w = text_w(buf, 1), x = WIDTH - 14 - w;
        rect_blend(c, x - 18, 25, w + 24, 13, 0x0a1a2c, 140);
        if (p == PERIOD_NIGHT) { ellipse(c, x - 9, 31.5f, 4, 4, 0xe8ecff, 256); ellipse(c, x - 7, 30.5f, 3.4f, 3.4f, 0x16243a, 256); }
        else ellipse(c, x - 9, 31.5f, 4, 4, p == PERIOD_DAY ? 0xffe070 : 0xffa060, 256);
        text(c, x, 28, buf, 1, 0xd8f0ff);
    }
}

static void hint(canvas c, const char *s, int scale, u32 col, int y) {
    int w = text_w(s, scale) + 20;
    int x = (WIDTH - w) / 2;
    panel_blend(c, x, y, w, 7 * scale + 12, 0x0a1a2c, 190, 0x0a1220);
    text_c(c, WIDTH / 2, y + 6, s, scale, col);
}

static float fatan2(float y, float x) {
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    if (ax < 1e-6f && ay < 1e-6f) return 0;
    float a = (ax > ay ? ay / ax : ax / ay), s2 = a * a;
    float r = ((-0.0464964749f * s2 + 0.15931422f) * s2 - 0.327622764f) * s2 * a + a;
    if (ay > ax) r = 1.57079637f - r;
    if (x < 0) r = PI - r;
    return y < 0 ? -r : r;
}
static void sunburst(canvas c, int cx, int cy, int r, int frame, u32 col, int t) {
    float spin = frame * 0.02f;
    for (int y = cy - r; y <= cy + r; y++) for (int x = cx - r; x <= cx + r; x++) {
        int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
        if (d2 > r * r) continue;
        float a = fatan2((float)dy, (float)dx) + spin + PI * 4;
        int wedge = (int)(a * 12 / (2 * PI)) & 1;
        if (wedge) blend(c, x, y, col, d2 > (r - 6) * (r - 6) ? t / 2 : t);
    }
}

static void stars(canvas c, int cx, int y, int n) {
    for (int i = 0; i < n; i++) {
        int x = cx - n * 8 + i * 16 + 1;
        text_raw(c, x + 1, y + 2, "*", 2, 0x0a1424);
        text_raw(c, x, y, "*", 2, 0xffd040);
    }
}

static void fmt_size(char *out, int mm) {
    char t[12];
    if (mm >= 10000) {   /* whale-sized: metres */
        fmt_u(t, (unsigned)(mm / 1000)); out[0] = 0; cat(out, t); cat(out, ".");
        fmt_u(t, (unsigned)(mm % 1000 / 100)); cat(out, t); cat(out, " M");
        return;
    }
    fmt_u(t, (unsigned)(mm / 10)); out[0] = 0; cat(out, t); cat(out, ".");
    fmt_u(t, (unsigned)(mm % 10)); cat(out, t); cat(out, " CM");
}

/* Under the result: broken rod, lure used up. */
static void catch_notes(canvas c, const struct fish *g, int y) {
    char buf[48];
    const char *line1 = 0;
    if (g->state == ST_CAUGHT && g->bonus_species >= 0) {   /* the treble's second fish */
        buf[0] = 0; cat(buf, "TREBLE HOOK: +1 "); cat(buf, species_table[g->bonus_species].name);
        int w = text_w(buf, 1) + 16;
        panel(c, (WIDTH - w) / 2, y, w, 18, 0x1f4a2a, 0x8ae070);
        text_c(c, WIDTH / 2, y + 5, buf, 1, 0xffffff);
        y += 21;
    }
    if (g->rod_broke) line1 = "YOUR ROD BROKE! REPAIR IT IN THE SHOP";
    else if (g->lure_ran_out) line1 = "THAT WAS YOUR LAST LURE OF THAT KIND";
    else if (g->hook_ran_out) line1 = "OUT OF HOOKS - BACK TO THE BENT PIN";
    if (!line1) return;
    buf[0] = 0; cat(buf, line1);
    int w = text_w(buf, 1) + 16;
    panel(c, (WIDTH - w) / 2, y, w, 18, 0x5a1a14, 0xff8060);
    text_c(c, WIDTH / 2, y + 5, buf, 1, 0xffffff);
}

/* Depth gauge, beside the water while the line is out: the hook, how far the
 * weight can take it, and a fish-finder blip for each fish and its depth. */
static void depth_gauge(canvas c, const struct fish *g) {
    char buf[24], n[12];
    const int x = 340, y0 = 92, h = 150, w = 12;
    int reach = fish_depth_reach(g), dm = scene_depth_m[g->scene];
    panel_blend(c, x - 10, y0 - 22, w + 18, h + 42, 0x000000, 110, 0x0a1424);
    text_c(c, x + w / 2 - 1, y0 - 16, "DEPTH", 1, 0xa8c8e0);
    for (int j = 0; j < h; j++) {
        u32 col = mixc(0x5ab0e0, 0x0a2440, j * 256 / h);
        rect(c, x, y0 + j, w, 1, col);
    }
    int ry = y0 + reach * h / 1000;
    for (int j = ry; j < y0 + h; j++)          /* out of the weight's reach */
        for (int i = 0; i < w; i++) if (((i + j) & 3) == 0) put(c, x + i, j, 0x5a2a2a); else blend(c, x + i, j, 0x000000, 140);
    if (reach < 1000) rect(c, x - 2, ry, w + 4, 1, 0xff8060);
    for (int i = 0; i < MAX_SHADOWS; i++) {    /* fish finder */
        const struct shadow *sh = &g->sh[i];
        if (sh->mode == SH_EMPTY || sh->mode == SH_FLEE || sh->alpha < 120) continue;
        int yy = y0 + sh->depth * h / 1000;
        rect(c, x + 3, yy, 6, 2, i == g->hooked ? 0xffe070 : 0xe8f4ff);
    }
    int hy = y0 + g->hook_depth * h / 1000, sy = y0 + g->depth_set * h / 1000;
    if (sy != hy) line(c, x - 6, sy, x - 3, sy, 0xffe070, 160);
    for (int i = 0; i < 4; i++) line(c, x - 7 + i, hy - 3 + i, x - 7 + i, hy + 3 - i, 0xffe070, 256);   /* hook marker */
    rect(c, x, hy, w, 1, 0xffe070);
    int cm = g->hook_depth * dm / 100;             /* decimetres */
    buf[0] = 0; fmt_u(n, (unsigned)(cm / 10)); cat(buf, n); cat(buf, "."); fmt_u(n, (unsigned)(cm % 10)); cat(buf, n); cat(buf, "M");
    text_c(c, x + w / 2 - 1, y0 + h + 6, buf, 1, 0xffe070);
    if (g->depth_block_t > 0) {
        const char *m = "NEED A HEAVIER WEIGHT";
        int tw = text_w(m, 1) + 10;
        panel(c, x - 14 - tw, ry - 8, tw, 16, 0x5a1a14, 0xff8060);
        text(c, x - 9 - tw, ry - 4, m, 1, 0xffffff);
    }
}

static void catch_card(canvas c, const struct fish *g) {
    const struct species_info *sp = &species_table[g->catch_species];
    const struct sprite_asset *s = sp->sprite;
    int pop = g->state_t < 8 ? g->state_t : 8;
    int x = 46, y = 40 + (8 - pop) * 3, w = 283, h = 226;
    dim(c, 90);
    panel(c, x, y, w, h, 0x1f4468, 0x0a1424);
    rect(c, x + 4, y + 4, w - 8, 22, 0xf2a83a);
    rect(c, x + 4, y + 24, w - 8, 2, 0xc8782a);
    int cy = y + 86;
    if (sp->trash) {                            /* trash: grey and glum, no rays */
        rect(c, x + 4, y + 4, w - 8, 22, 0x6a7078);
        rect(c, x + 4, y + 24, w - 8, 2, 0x4a5058);
        text_c(c, WIDTH / 2, y + 9, "TRASH! YOU REELED IN", 1, 0xffffff);
        ellipse(c, WIDTH / 2, cy, 44, 40, 0x3a4a58, 160);
    } else {
        if (sp->legendary) {
            rect(c, x + 4, y + 4, w - 8, 22, (g->frame / 6) % 2 ? 0xa86ae8 : 0x8a4ad8);
            text_c(c, WIDTH / 2, y + 9, "LEGENDARY CATCH!", 1, 0xffffff);
        } else text_c(c, WIDTH / 2, y + 9, "YOU CAUGHT A", 1, 0xffffff);
        sunburst(c, WIDTH / 2, cy, 54, g->frame, 0xffd77a, 120);
        ellipse(c, WIDTH / 2, cy, 42, 42, 0xffe6a8, 110);
    }
    int bob = iround(fsin(g->frame * 0.15f) * 2);
    sprite_fit(c, s, WIDTH / 2, cy + bob, 170, 76, 4, 0, 0);
    text_c(c, WIDTH / 2, y + 144, sp->name, 2, sp->trash ? 0xc8d0d8 : 0xffe070);
    char buf[24];
    fmt_size(buf, g->catch_mm);
    text_c(c, WIDTH / 2, y + 166, buf, 1, 0xffffff);
    if (sp->trash) text_c(c, WIDTH / 2, y + 178, "IT COSTS YOU TO GET RID OF IT", 1, 0xff9a80);
    else stars(c, WIDTH / 2, y + 178, sp->rarity);
    text_c(c, WIDTH / 2, y + 198, sp->quip, 1, 0xbfe8ff);
    char cn[20] = "+";
    if (g->catch_coins < 0) { cn[0] = '-'; fmt_u(buf, (unsigned)-g->catch_coins); } else fmt_u(buf, (unsigned)g->catch_coins);
    cat(cn, buf);
    coin(c, x + w - 18 - text_w(cn, 1) - 12, y + h - 18);
    text(c, x + w - 16 - text_w(cn, 1), y + h - 18, cn, 1, g->catch_coins < 0 ? 0xff6a5a : 0xffd86a);
    if (g->catch_new && (g->frame / 8) % 4 != 0) {
        panel(c, x + 10, y + 32, 44, 18, 0xe8403a, 0x5a1010);
        text(c, x + 17, y + 37, "NEW!", 1, 0xffffff);
    } else if (g->catch_record) {
        panel(c, x + 10, y + 32, 70, 18, 0x3a8ae8, 0x0a2a5a);
        text(c, x + 16, y + 37, "RECORD!", 1, 0xffffff);
    }
    if (g->state_t > 20 && (g->frame / 12) % 2) text(c, x + 12, y + h - 18, "CENTRE >", 1, 0xa8c8e0);
    catch_notes(c, g, y + h + 4);
}


/* 28x28 gear icons */
static void gear_icon(canvas c, int ln, int tier, int x, int y) {
    u32 col = gear_table[ln][tier].color, dark = 0x14202c;
    switch (ln) {
    case GEAR_ROD:
        rod_sweep(c, tier, x + 4, y + 26, x + 14, y + 14, x + 26, y + 2, rod_styles[tier].r0 * 0.3f, rod_styles[tier].r1 * 0.5f, 0.33f, 0, 0);
        rod_grip(c, tier, x + 3, y + 27, x + 7, y + 21, 1.4f);
        (void)col;
        break;
    case GEAR_REEL: {    /* the same reel as on the rod, on a stub of rod */
        int top = tier == 2 || tier == 4;
        float ry_ = top ? y + 24.0f : y + 5.0f, s = tier == 4 ? 0.62f : top ? 0.75f : 0.72f;
        thick(c, x + 1, ry_, x + 27, ry_, 1.3f, dark);
        thick(c, x + 1, ry_, x + 27, ry_, 0.6f, 0x9a8a6a);
        draw_reel(c, tier, x + (top ? 14.0f : 11.0f), ry_, 1, 0, s, 0.9f, col);
        break;
    }
    case GEAR_HOOK:      /* the LINE line: a spool */
        rect(c, x + 5, y + 5, 18, 3, dark); rect(c, x + 5, y + 20, 18, 3, dark);
        rect(c, x + 8, y + 8, 12, 12, dark);
        for (int k = 0; k < 6; k++) rect(c, x + 9, y + 9 + k * 2, 10, 1, col);
        rect(c, x + 6, y + 6, 16, 1, 0x8a9098); rect(c, x + 6, y + 21, 16, 1, 0x8a9098);
        line(c, x + 19, y + 12, x + 26, y + 26, col, 256);
        break;
    case GEAR_WEIGHT: {  /* a sinker: rounder and darker as it gets heavier */
        float r = 5 + tier * 1.4f;
        line(c, x + 14, y + 1, x + 14, y + 26 - (int)(r * 2), 0xd8d8d0, 256);
        ellipse(c, x + 14, y + 25 - r, r + 1, r + 1.4f, dark, 256);
        ellipse(c, x + 14, y + 25 - r, r, r + 0.4f, col, 256);
        ellipse(c, x + 12, y + 23 - r * 1.3f, r * 0.35f, r * 0.35f, mixc(col, 0xffffff, 120), 256);
        ellipse(c, x + 14, y + 25 - r * 2.1f, 1.6f, 1.6f, 0xb8a060, 256);
        break;
    }
    case 99:
        thick(c, x + 16, y + 3, x + 16, y + 17, 1.9f, dark);
        thick(c, x + 16, y + 3, x + 16, y + 17, 1.0f, col);
        for (int k = 0; k <= 12; k++) {
            float a = PI * k / 12;
            float hx = x + 11 + fcos(a) * 5, hy = y + 17 + fsin(a) * 6;
            ellipse(c, hx, hy, 2, 2, dark, 256);
        }
        for (int k = 0; k <= 12; k++) {
            float a = PI * k / 12;
            ellipse(c, x + 11 + fcos(a) * 5, y + 17 + fsin(a) * 6, 1, 1, col, 256);
        }
        thick(c, x + 6, y + 17, x + 8, y + 12, 1.0f, col);
        ellipse(c, x + 16, y + 3, 2.5f, 2.5f, dark, 256);
        if (tier >= 2) { line(c, x + 6, y + 13, x + 9, y + 15, dark, 256); }
        break;
    default:
        rect(c, x + 13, y + 1, 2, 6, dark);
        ellipse(c, x + 14, y + 16, 10, 10, dark, 256);
        ellipse(c, x + 14, y + 16, 8.5f, 8.5f, 0xf2f2ee, 256);
        for (int j = -9; j <= 0; j++) for (int i = -9; i <= 9; i++)
            if ((i + 0.5f) * (i + 0.5f) + (j + 0.5f) * (j + 0.5f) <= 72) put(c, x + 14 + i, y + 16 + j, col);
        rect(c, x + 5, y + 16, 19, 1, dark);
        put(c, x + 10, y + 11, 0xffffff); put(c, x + 11, y + 10, 0xffffff);
        if (tier == 3) { line(c, x + 14, y + 6, x + 20, y + 0, 0xe8d8ff, 256); line(c, x + 15, y + 6, x + 22, y + 2, 0xa86ae8, 256); }
        break;
    }
}

/* 28x28 hook icons, one per hook kind */
static void hook_icon(canvas c, int k, int x, int y) {
    u32 col = hook_table[k].color, dark = 0x14202c;
    float sc = k == 1 ? 0.8f : k == 3 ? 1.2f : 1.0f;
    int n = k == HOOK_TREBLE ? 3 : 1;
    for (int h = 0; h < n; h++) {
        float ox = x + 14 + (n > 1 ? (h - 1) * 6 : 0), top = y + 3;
        thick(c, ox, top, ox, top + 15 * sc, 1.9f, dark);
        thick(c, ox, top, ox, top + 15 * sc, 1.0f, col);
        if (k == HOOK_PIN) { thick(c, ox, top + 15, ox - 5, top + 20, 1.0f, col); continue; }
        for (int i = 0; i <= 12; i++) {
            float a = PI * i / 12;
            ellipse(c, ox - 5 * sc + fcos(a) * 5 * sc, top + 15 * sc + fsin(a) * 6 * sc, 1.6f, 1.6f, dark, 256);
        }
        for (int i = 0; i <= 12; i++) {
            float a = PI * i / 12;
            ellipse(c, ox - 5 * sc + fcos(a) * 5 * sc, top + 15 * sc + fsin(a) * 6 * sc, 0.9f, 0.9f, col, 256);
        }
        thick(c, ox - 10 * sc, top + 15 * sc, ox - 8 * sc, top + 10 * sc, 1.0f, col);
    }
    ellipse(c, x + 14, y + 3, 2.2f, 2.2f, dark, 256);
}

static void pips(canvas c, int x, int y, int level) {
    for (int i = 0; i < GEAR_TIERS; i++) {
        rect(c, x + i * 9, y, 7, 7, 0x0a1424);
        rect(c, x + i * 9 + 1, y + 1, 5, 5, i <= level ? 0xffc83a : 0x2a4058);
    }
}

/* 28x28 icons for lures (kind 0) and bait balls (kind 1) */
static void item_icon(canvas c, int kind, int idx, int x, int y) {
    const u32 dark = 0x14202c;
    if (kind == 1) {
        u32 col = ball_table[idx].color;
        ellipse(c, x + 14, y + 15, 10, 10, dark, 256);
        ellipse(c, x + 14, y + 15, 8.6f, 8.6f, col, 256);
        ellipse(c, x + 11, y + 12, 3, 3, mixc(col, 0xffffff, 120), 256);
        for (int k = 0; k < 6; k++) put(c, x + 9 + (k * 7) % 11, y + 14 + (k * 5) % 7, mixc(col, dark, 90));
        if (idx == 2) { line(c, x + 22, y + 2, x + 22, y + 8, 0xffffff, 256); line(c, x + 19, y + 5, x + 25, y + 5, 0xffffff, 256); }
        return;
    }
    u32 col = lure_table[idx].color;
    switch (idx) {
    case 0:   /* worm */
        for (int i = 0; i < 18; i++) ellipse(c, x + 5 + i, y + 14 + fsin(i * 0.6f) * 5, 2.6f, 2.6f, dark, 256);
        for (int i = 0; i < 18; i++) ellipse(c, x + 5 + i, y + 14 + fsin(i * 0.6f) * 5, 1.7f, 1.7f, i % 5 == 2 ? 0xc85a78 : col, 256);
        break;
    case 1:   /* dough ball on a hook */
        ellipse(c, x + 14, y + 16, 8, 8, dark, 256); ellipse(c, x + 14, y + 16, 6.8f, 6.8f, col, 256);
        ellipse(c, x + 12, y + 14, 2.5f, 2.5f, 0xfff4dc, 256);
        line(c, x + 14, y + 2, x + 14, y + 9, 0xb8c0c8, 256);
        break;
    case 2:   /* shrimp */
        for (int i = 0; i < 9; i++) {
            float a = PI * 0.2f + i * 0.36f;
            ellipse(c, x + 14 + fcos(a) * 8, y + 14 + fsin(a) * 8, 3.4f - i * 0.2f, 3.4f - i * 0.2f, dark, 256);
            ellipse(c, x + 14 + fcos(a) * 8, y + 14 + fsin(a) * 8, 2.5f - i * 0.2f, 2.5f - i * 0.2f, i % 2 ? col : 0xffb090, 256);
        }
        line(c, x + 20, y + 8, x + 26, y + 2, col, 256); line(c, x + 20, y + 8, x + 27, y + 6, col, 256);
        put(c, x + 19, y + 9, dark);
        break;
    case 3:   /* spinner: blade, bead, body */
        ellipse(c, x + 10, y + 11, 7, 4.5f, dark, 256); ellipse(c, x + 10, y + 11, 6, 3.5f, col, 256);
        ellipse(c, x + 8, y + 10, 2.5f, 1.5f, 0xffffff, 256);
        line(c, x + 14, y + 12, x + 25, y + 20, dark, 256);
        ellipse(c, x + 18, y + 15, 2.2f, 2.2f, 0xe03a3a, 256);
        ellipse(c, x + 22, y + 18, 2.8f, 2, 0xd8b040, 256);
        line(c, x + 25, y + 20, x + 25, y + 26, 0xb8c0c8, 256);
        break;
    case 4:   /* squid jig */
        ellipse(c, x + 10, y + 14, 8, 5, dark, 256); ellipse(c, x + 10, y + 14, 7, 4, col, 256);
        ellipse(c, x + 6, y + 13, 1.2f, 1.2f, dark, 256);
        for (int k = 0; k < 4; k++) line(c, x + 17, y + 11 + k * 2, x + 26, y + 9 + k * 3, k % 2 ? 0xf0a0c0 : col, 256);
        break;
    case 5:   /* big game plug */
        ellipse(c, x + 15, y + 14, 12, 5.5f, dark, 256);
        ellipse(c, x + 15, y + 14, 11, 4.5f, col, 256);
        ellipse(c, x + 15, y + 16, 9, 2.2f, 0xf0d040, 256);
        ellipse(c, x + 7, y + 12, 1.8f, 1.8f, 0xffffff, 256); put(c, x + 7, y + 12, dark);
        line(c, x + 3, y + 16, x + 1, y + 20, 0xb8c0c8, 256);
        break;
    default:  /* golden spoon */
        ellipse(c, x + 14, y + 14, 9, 6, dark, 256); ellipse(c, x + 14, y + 14, 8, 5, col, 256);
        ellipse(c, x + 11, y + 12, 3, 2, 0xfff4c0, 256);
        line(c, x + 22, y + 14, x + 26, y + 20, 0xb8c0c8, 256);
        line(c, x + 4, y + 3, x + 4, y + 9, 0xffffff, 256); line(c, x + 1, y + 6, x + 7, y + 6, 0xffffff, 256);
        break;
    }
}

static void dur_bar(canvas c, int x, int y, int w, int h, int cur, int max) {
    rect(c, x - 1, y - 1, w + 2, h + 2, 0x050a10);
    rect(c, x, y, w, h, 0x2a1a14);
    int f = max > 0 ? w * cur / max : 0;
    u32 col = cur * 4 <= max ? 0xe8583a : cur * 2 <= max ? 0xf0c840 : 0x6ad65a;
    rect(c, x, y, f, h, col);
}

static int scroll_top(int sel, int rows, int visible) {
    int top = sel - visible / 2;
    if (top > rows - visible) top = rows - visible;
    return top < 0 ? 0 : top;
}

static void price_tag(canvas c, int right, int y, unsigned price, int afford) {
    char buf[12];
    fmt_u(buf, price);
    int w = text_w(buf, 2);
    coin(c, right - w - 12, y + 4);
    text(c, right - w + 2, y, buf, 2, afford ? 0xffd86a : 0xe87060);
}

static int sel_nudge(const struct fish *g) {   /* the selected row: a little hop on a move, a shake on a "no" */
    if (g->fx.deny_t > 0) return (g->fx.deny_t % 4 < 2 ? 3 : -3) * (g->fx.deny_t > 6 ? 1 : 0);
    return g->fx.bounce_t > 0 ? g->fx.bounce_t / 2 : 0;
}

/* move a drawn region sideways (the selected row's hop or shake) */
static void nudge_region(canvas c, int x0, int y0, int w, int h, int dx) {
    if (!dx) return;
    x0 = clampi(x0, 0, WIDTH); w = clampi(w, 0, WIDTH - x0);
    y0 = clampi(y0, 0, HEIGHT); h = clampi(h, 0, HEIGHT - y0);
    for (int k = 0; k < w; k++) {                    /* read each column before it is overwritten */
        int x = dx > 0 ? x0 + w - 1 - k : x0 + k, sx = clampi(x - dx, x0, x0 + w - 1);
        u32 *d = c.p + (unsigned)x * c.stride, *src = c.p + (unsigned)sx * c.stride;
        for (int y = y0; y < y0 + h; y++) d[HEIGHT - 1 - y] = src[HEIGHT - 1 - y];
    }
}

static void row_fx(canvas c, const struct fish *g, int x, int y, int w, int h) {
    if (g->fx.deny_t > 0) rect_blend(c, x, y, w, h, 0xff3020, g->fx.deny_t * 5);
    nudge_region(c, x, y, w, h, sel_nudge(g));
}

static void row_box(canvas c, int y, int sel) {
    if (sel) panel(c, 22, y, 331, SHOP_ROW - 3, 0x2f6a94, 0xe8f4ff);
    else panel_blend(c, 22, y, 331, SHOP_ROW - 3, 0x000000, 70, 0x0a1424);
    rect(c, 27, y + 4, 30, 30, 0x0f2438);
}

static void shop_screen(canvas c, const struct fish *g) {
    char buf[96], n[12];
    blit(c, scene_lit(g));
    dim(c, 150);
    panel(c, 14, 8, 347, 304, 0x183a5a, 0x0a1424);
    rect(c, 18, 12, 339, 38, 0x8a5a2e);
    rect(c, 18, 48, 339, 2, 0x5a3a1e);
    for (int x = 18; x < 357; x += 24) rect(c, x, 12, 1, 36, 0x7a4e26);
    text(c, 30, 20, "TACKLE SHOP", 2, 0xffe070);
    fmt_u(buf, g->coins);
    int cw = text_w(buf, 2);
    coin(c, 340 - cw - 14, 24);
    text(c, 344 - cw, 20, buf, 2, 0xffd86a);
    int top = scroll_top(g->shop_sel, SHOP_ROWS, SHOP_VISIBLE);
    int rodk = g->gear[GEAR_ROD] < GEAR_TIERS ? g->gear[GEAR_ROD] : 0;
    for (int v = 0; v < SHOP_VISIBLE; v++) {
        int i = top + v, ry = SHOP_TOP + v * SHOP_ROW, sel = g->shop_sel == i;
        if (i >= SHOP_ROWS) break;
        if (i == SHOP_BACK) {
            if (sel) panel(c, 130, ry + 6, 115, 28, 0x2f6a94, 0xe8f4ff);
            text_c(c, WIDTH / 2, ry + 13, "BACK", 2, 0xffffff);
            continue;
        }
        row_box(c, ry, sel);
        if (i < GEAR_LINES) {
            int lvl = g->gear[i], maxed = lvl + 1 >= GEAR_TIERS;
            const struct gear_tier *cur = &gear_table[i][lvl], *next = maxed ? cur : &gear_table[i][lvl + 1];
            gear_icon(c, i, lvl, 28, ry + 5);
            text(c, 64, ry + 5, gear_line_names[i], 1, 0xa8c8e0);
            pips(c, 64 + text_w(gear_line_names[i], 1) + 8, ry + 5, lvl);
            text(c, 64, ry + 16, cur->name, 1, 0xffffff);
            buf[0] = 0; cat(buf, "NEXT: "); cat(buf, maxed ? "FULLY UPGRADED" : next->name);
            text(c, 64, ry + 27, buf, 1, sel ? 0xbfe8ff : 0x7fa0b8);
            if (maxed) text(c, 340 - text_w("MAX", 2), ry + 12, "MAX", 2, 0x8ae070);
            else if (i == GEAR_WEIGHT && !fish_weight_ok(g, lvl + 1)) text(c, 340 - text_w("ROD TOO LIGHT", 1), ry + 14, "ROD TOO LIGHT", 1, 0xffa080);
            else price_tag(c, 342, ry + 12, next->price, g->coins >= next->price);
        } else if (i == SHOP_REPAIR) {
            gear_icon(c, GEAR_ROD, rodk, 28, ry + 5);
            text(c, 64, ry + 5, "REPAIR ROD", 1, 0xa8c8e0);
            int max = fish_rod_max(g);
            dur_bar(c, 64, ry + 17, 120, 6, g->rod_dur, max);
            buf[0] = 0; fmt_u(n, (unsigned)g->rod_dur); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)max); cat(buf, n); cat(buf, " FIGHTS LEFT");
            text(c, 64, ry + 27, g->rod_dur ? buf : "BROKEN!", 1, g->rod_dur ? (sel ? 0xbfe8ff : 0x7fa0b8) : 0xff8060);
            if (g->rod_dur >= max) text(c, 340 - text_w("OK", 2), ry + 12, "OK", 2, 0x8ae070);
            else price_tag(c, 342, ry + 12, (unsigned)rod_repair[rodk], g->coins >= (unsigned)rod_repair[rodk]);
        } else if (i < SHOP_LURE0) {
            int k = i - SHOP_HOOK0 + 1;
            hook_icon(c, k, 28, ry + 5);
            text(c, 64, ry + 5, "HOOKS", 1, 0xa8c8e0);
            buf[0] = 0; cat(buf, "OWNED "); fmt_u(n, g->hooks[k]); cat(buf, n);
            text(c, 64 + text_w("HOOKS", 1) + 10, ry + 5, buf, 1, 0xffe9a8);
            buf[0] = 0; cat(buf, hook_table[k].name); cat(buf, " X"); fmt_u(n, hook_table[k].pack); cat(buf, n);
            text(c, 64, ry + 16, buf, 1, 0xffffff);
            text(c, 64, ry + 27, hook_table[k].effect, 1, sel ? 0xbfe8ff : 0x7fa0b8);
            price_tag(c, 342, ry + 12, hook_table[k].price, g->coins >= hook_table[k].price);
        } else {
            int ball = i >= SHOP_BALL0, k = ball ? i - SHOP_BALL0 : i - SHOP_LURE0;
            item_icon(c, ball, k, 28, ry + 5);
            text(c, 64, ry + 5, ball ? "BAIT BALL" : "LURE", 1, 0xa8c8e0);
            buf[0] = 0; cat(buf, "OWNED "); fmt_u(n, ball ? g->balls[k] : g->lures[k]); cat(buf, n);
            text(c, 64 + text_w(ball ? "BAIT BALL" : "LURE", 1) + 10, ry + 5, buf, 1, 0xffe9a8);
            text(c, 64, ry + 16, ball ? ball_table[k].name : lure_table[k].name, 1, 0xffffff);
            text(c, 64, ry + 27, ball ? ball_table[k].effect : lure_table[k].effect, 1, sel ? 0xbfe8ff : 0x7fa0b8);
            unsigned price = ball ? ball_table[k].price : lure_table[k].price;
            price_tag(c, 342, ry + 12, price, g->coins >= price);
        }
    }
    /* scroll marks */
    {
        int sv = g->shop_sel - top, ry = SHOP_TOP + sv * SHOP_ROW;
        if (sv >= 0 && sv < SHOP_VISIBLE) { fish_ui_anchor_x = 330; fish_ui_anchor_y = ry + 18; row_fx(c, g, 20, ry - 1, 336, SHOP_ROW); }
    }
    if (top > 0) text_raw(c, WIDTH / 2 - 2, SHOP_TOP - 6, "^", 1, 0xffe070);
    if (top + SHOP_VISIBLE < SHOP_ROWS) text_raw(c, WIDTH / 2 - 2, SHOP_TOP + SHOP_VISIBLE * SHOP_ROW - 2, "v", 1, 0xffe070);
    /* what the selected row does */
    int fy = SHOP_TOP + SHOP_VISIBLE * SHOP_ROW + 10;
    const char *ft2 = 0;
    buf[0] = 0;
    if (g->shop_sel < GEAR_LINES) {
        int i = g->shop_sel, lvl = g->gear[i];
        if (lvl + 1 >= GEAR_TIERS) { cat(buf, gear_line_names[i]); cat(buf, " IS FULLY UPGRADED"); }
        else {
            const struct gear_tier *a2 = &gear_table[i][lvl], *b2 = &gear_table[i][lvl + 1];
            static const char *what[GEAR_LINES] = { "CATCH BAR ", "REEL SPEED ", "STRIKE TIME +", "LURE RANGE ", "REACHES " };
            cat(buf, what[i]);
            if (i == GEAR_HOOK) { fmt_u(n, (unsigned)(b2->stat * 1000 / TICK_HZ / 10)); cat(buf, n); cat(buf, "0 MS"); }
            else if (i == GEAR_WEIGHT) {   /* metres of line it pulls down */
                fmt_u(n, (unsigned)(b2->stat / 10)); cat(buf, n); if (b2->stat % 10) { cat(buf, "."); fmt_u(n, (unsigned)(b2->stat % 10)); cat(buf, n); } cat(buf, " M DEEP");
            } else { fmt_u(n, (unsigned)a2->stat); cat(buf, n); cat(buf, " > "); fmt_u(n, (unsigned)b2->stat); cat(buf, n); }
            if (b2->bonus > a2->bonus) cat(buf, i == GEAR_HOOK ? ", GRIPS BETTER" : ", RARER FISH");
        }
        if (i == GEAR_ROD && lvl + 1 < GEAR_TIERS) { ft2 = buf + 40; buf[40] = 0; cat(buf + 40, "LASTS "); fmt_u(n, (unsigned)rod_durability[lvl + 1]); cat(buf + 40, n); cat(buf + 40, " FIGHTS");
            static const char *const wt[GEAR_TIERS] = { "", "EGG SINKER", "BANK SINKER", "PYRAMID SINKER", "DEEP-SEA LEAD" };
            cat(buf + 40, ", CARRIES A "); cat(buf + 40, wt[rod_max_weight[lvl + 1]]); }
        if (i == GEAR_WEIGHT) ft2 = lvl + 1 < GEAR_TIERS && !fish_weight_ok(g, lvl + 1) ? "YOUR ROD CAN'T CAST IT - UPGRADE THE ROD" : "LAKE 6 M, RIVER 4 M, POND 2 M, SWAMP 3 M, BAY 30 M";
    } else if (g->shop_sel == SHOP_REPAIR) cat(buf, "RODS WEAR OUT. BROKEN RODS FISH LIKE A STICK");
    else if (g->shop_sel < SHOP_LURE0) { cat(buf, "ONE HOOK PER STRIKE. A FISH TOO BIG BENDS IT"); ft2 = "PICK THE HOOK IN THE TACKLE BOX (PAUSE MENU)"; }
    else if (g->shop_sel < SHOP_BALL0) { cat(buf, "ONE USE: EVERY CAST USES ONE"); ft2 = "EQUIP IN THE TACKLE BOX (PAUSE MENU)"; }
    else if (g->shop_sel < SHOP_BACK) { cat(buf, "ONE USE: THROW IT, LASTS 90 SECONDS"); ft2 = "THROW IT FROM THE TACKLE BOX (PAUSE MENU)"; }
    if (buf[0]) text_c(c, WIDTH / 2, fy, buf, 1, 0xffe9a8);
    if (ft2) text_c(c, WIDTH / 2, fy + 12, ft2, 1, 0xa8c8e0);
    if (g->shop_msg && g->shop_msg_t < 50) {
        int m = g->shop_msg;
        const char *msg = m == 1 ? (g->shop_sel < GEAR_LINES ? "UPGRADED!" : "BOUGHT!") : m == 2 ? "NOT ENOUGH COINS" : m == 3 ? "ALREADY MAXED"
                        : m == 4 ? "REPAIRED!" : m == 5 ? "ROD IS IN GOOD SHAPE" : m == 7 ? "NEEDS A STRONGER ROD" : "BAG IS FULL";
        u32 col = m == 1 || m == 4 ? 0x8ae070 : m == 2 ? 0xffa080 : 0xffe070;
        int my = 150 - (g->shop_msg_t < 6 ? 6 - g->shop_msg_t : 0);
        int w = text_w(msg, 2) + 20;
        panel(c, (WIDTH - w) / 2 - 2, my - 2, w + 4, 34, col, col);
        panel(c, (WIDTH - w) / 2, my, w, 30, 0x0a1a2c, 0x0a1a2c);
        text_c(c, WIDTH / 2, my + 8, msg, 2, col);
    }
}

static void box_screen(canvas c, const struct fish *g) {
    char buf[48], n[12];
    blit(c, scene_lit(g));
    dim(c, 150);
    panel(c, 14, 8, 347, 304, 0x183a5a, 0x0a1424);
    rect(c, 18, 12, 339, 38, 0x2f5a3a);
    rect(c, 18, 48, 339, 2, 0x1a3a22);
    text(c, 30, 20, "TACKLE BOX", 2, 0xffe070);
    /* rod condition in the header */
    int rodk = g->gear[GEAR_ROD] < GEAR_TIERS ? g->gear[GEAR_ROD] : 0, max = fish_rod_max(g);
    text(c, 214, 16, gear_table[GEAR_ROD][rodk].name, 1, 0xffffff);
    dur_bar(c, 214, 28, 100, 6, g->rod_dur, max);
    buf[0] = 0; if (g->rod_dur) { fmt_u(n, (unsigned)g->rod_dur); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)max); cat(buf, n); } else cat(buf, "BROKEN");
    text(c, 320, 28, buf, 1, g->rod_dur ? 0xd8f0ff : 0xff8060);
    int top = scroll_top(g->box_sel, BOX_ROWS, SHOP_VISIBLE);
    for (int v = 0; v < SHOP_VISIBLE; v++) {
        int i = top + v, ry = SHOP_TOP + v * SHOP_ROW, sel = g->box_sel == i;
        if (i >= BOX_ROWS) break;
        if (i == BOX_BACK) {
            if (sel) panel(c, 130, ry + 6, 115, 28, 0x2f6a94, 0xe8f4ff);
            text_c(c, WIDTH / 2, ry + 13, "BACK", 2, 0xffffff);
            continue;
        }
        row_box(c, ry, sel);
        if (i < BOX_NONE) {        /* hooks */
            int have = i == HOOK_PIN ? 1 : g->hooks[i];
            hook_icon(c, i, 28, ry + 5);
            if (!have) rect_blend(c, 27, ry + 4, 30, 30, 0x0a1424, 150);
            text(c, 64, ry + 5, "HOOK", 1, 0xa8c8e0);
            text(c, 64, ry + 16, hook_table[i].name, 1, have ? 0xffffff : 0x7f8a98);
            text(c, 64, ry + 27, hook_table[i].effect, 1, sel ? 0xbfe8ff : 0x7fa0b8);
            if (i != HOOK_PIN) { buf[0] = 0; cat(buf, "X"); fmt_u(n, g->hooks[i]); cat(buf, n); }
            else { buf[0] = 0; cat(buf, "FREE"); }
            text(c, 342 - text_w(buf, 2), ry + 6, buf, 2, have ? 0xffd86a : 0x7f8a98);
            if (g->hook_eq == i) text(c, 342 - text_w("ON THE LINE", 1), ry + 26, "ON THE LINE", 1, 0x8ae070);
            continue;
        }
        if (i == BOX_NONE) {
            line(c, 36, ry + 8, 36, ry + 26, 0xb8c0c8, 256);
            ring(c, 40, ry + 26, 4, 4, 0xb8c0c8, 256);
            text(c, 64, ry + 5, "NO LURE", 1, 0xa8c8e0);
            text(c, 64, ry + 16, "BARE HOOK", 1, 0xffffff);
            text(c, 64, ry + 27, "ONLY COMMON FISH BITE", 1, sel ? 0xbfe8ff : 0x7fa0b8);
            if (!g->lure_eq) text(c, 342 - text_w("ON", 2), ry + 12, "ON", 2, 0x8ae070);
            continue;
        }
        int ball = i >= BOX_BALL0, k = ball ? i - BOX_BALL0 : i - BOX_LURE0;
        int have = ball ? g->balls[k] : g->lures[k];
        item_icon(c, ball, k, 28, ry + 5);
        if (!have) rect_blend(c, 27, ry + 4, 30, 30, 0x0a1424, 150);
        text(c, 64, ry + 5, ball ? "BAIT BALL" : "LURE", 1, 0xa8c8e0);
        text(c, 64, ry + 16, ball ? ball_table[k].name : lure_table[k].name, 1, have ? 0xffffff : 0x7f8a98);
        text(c, 64, ry + 27, ball ? ball_table[k].effect : lure_table[k].effect, 1, sel ? 0xbfe8ff : 0x7fa0b8);
        buf[0] = 0; cat(buf, "X"); fmt_u(n, (unsigned)have); cat(buf, n);
        text(c, 342 - text_w(buf, 2), ry + 6, buf, 2, have ? 0xffd86a : 0x7f8a98);
        if (!ball && g->lure_eq == k + 1) text(c, 342 - text_w("EQUIPPED", 1), ry + 26, "EQUIPPED", 1, 0x8ae070);
        if (ball && g->ball_on == k + 1) {
            int sec = g->ball_left / TICK_HZ;
            buf[0] = 0; cat(buf, "ACTIVE "); fmt_u(n, (unsigned)(sec / 60)); cat(buf, n); cat(buf, ":"); fmt_u(n, (unsigned)(sec % 60)); if (sec % 60 < 10) cat(buf, "0"); cat(buf, n);
            text(c, 342 - text_w(buf, 1), ry + 26, buf, 1, 0x8ae070);
        }
    }
    {
        int sv = g->box_sel - top, ry = SHOP_TOP + sv * SHOP_ROW;
        if (sv >= 0 && sv < SHOP_VISIBLE) { fish_ui_anchor_x = 330; fish_ui_anchor_y = ry + 18; row_fx(c, g, 20, ry - 1, 336, SHOP_ROW); }
    }
    if (top > 0) text_raw(c, WIDTH / 2 - 2, SHOP_TOP - 6, "^", 1, 0xffe070);
    if (top + SHOP_VISIBLE < BOX_ROWS) text_raw(c, WIDTH / 2 - 2, SHOP_TOP + SHOP_VISIBLE * SHOP_ROW - 2, "v", 1, 0xffe070);
    int fy = SHOP_TOP + SHOP_VISIBLE * SHOP_ROW + 10;
    const char *tip = g->box_sel < BOX_NONE ? "CENTRE: PUT IT ON. ONE HOOK PER STRIKE"
                    : g->box_sel == BOX_NONE ? "CENTRE: FISH WITHOUT A LURE"
                    : g->box_sel < BOX_BALL0 ? "CENTRE: EQUIP. EVERY CAST USES ONE"
                    : g->box_sel < BOX_BACK ? "CENTRE: THROW IT IN. LASTS 90 SECONDS" : "BUY MORE IN THE TACKLE SHOP";
    text_c(c, WIDTH / 2, fy, tip, 1, 0xffe9a8);
    text_c(c, WIDTH / 2, fy + 12, g->box_sel < BOX_NONE ? "BIG SHADOWS NEED BIG HOOKS, SMALL ONES SMALL" : "LURES WORK ONLY ON SOME FISH - SEE FISHPEDIA", 1, 0xa8c8e0);
    if (g->box_msg && g->box_msg_t < 45) {
        static const char *msgs[6] = { "", "EQUIPPED!", "SPLASH! FISH INCOMING", "NONE LEFT - BUY MORE", "NOT DURING A FIGHT", "REEL IN FIRST" };
        u32 col = g->box_msg <= 2 ? 0x8ae070 : 0xffa080;
        const char *msg = msgs[g->box_msg < 6 ? g->box_msg : 0];
        int w = text_w(msg, 2) + 20, my = 150;
        panel(c, (WIDTH - w) / 2 - 2, my - 2, w + 4, 34, col, col);
        panel(c, (WIDTH - w) / 2, my, w, 30, 0x0a1a2c, 0x0a1a2c);
        text_c(c, WIDTH / 2, my + 8, msg, 2, col);
    }
}


/* Fish pulled out of the water: leaps on an arc to LAND_X/LAND_Y, wiggling,
 * then hangs on the line with a glow until the catch card takes over. */
static void landing(canvas c, const struct fish *g, float tx, float ty) {
    const struct sprite_asset *s = species_table[g->catch_species].sprite;
    int t = g->state_t;
    float k = t < LAND_FLY ? (float)t / LAND_FLY : 1;
    float e = 1 - (1 - k) * (1 - k);                 /* ease out */
    float x = g->land_x + (LAND_X - g->land_x) * e;
    float y = g->land_y + (LAND_Y - g->land_y) * e - sin_0pi(PI * k) * 34;
    if (t >= LAND_FLY) y += fsin((t - LAND_FLY) * 0.35f) * 2;
    int w = sprite_fit_w(s, 150, 80, 3), h = s->h * w / s->w;
    int flip = t < LAND_FLY ? (t / 3) % 2 : 0;      /* thrashing on the way up */
    if (t >= LAND_FLY) {
        int glow = (t - LAND_FLY) * 14; if (glow > 160) glow = 160;
        sunburst(c, iround(x), iround(y), 46 + (t - LAND_FLY), g->frame, 0xffe9a0, glow);
        ellipse(c, x, y, w * 0.55f, h * 0.9f, 0xfff4c8, glow / 2);
    }
    /* line to the mouth (sprites face left; flipped, the mouth is on the right) */
    float mx = flip ? x + w / 2.0f - 2 : x - w / 2.0f + 2;
    draw_line(c, tx, ty, mx, y, 1);
    sprite_fit(c, s, iround(x), iround(y), 150, 80, 3, flip, 0);
    /* drips and spray */
    for (int i = 0; i < 6; i++) {
        float age = (float)((t + i * 5) % 18);
        float dx = x + (float)((i * 37) % (w > 8 ? w : 8)) - w / 2.0f;
        float dy = y + h / 2.0f + age * age * 0.12f;
        if (t < LAND_TICKS - 4 && dy < g->land_y + 4) ellipse(c, dx, dy, 1.2f, 1.6f, 0xe8f8ff, 220);
    }
    if (t < 8) for (int i = 0; i < 8; i++) {
        float a = PI * (0.1f + 0.8f * i / 7.0f);
        float r = 4 + t * 2.2f;
        ellipse(c, g->land_x + fcos(a) * r * 1.4f, g->land_y - fsin(a) * r + t * 0.6f, 1.5f, 1.5f, 0xffffff, 230 - t * 25);
    }
}

/* Start is intentionally larger than Options. The supplied menu artwork has
 * Start selected; recolour its gold accents and outline Options on selection. */
static void title_screen(canvas c, const struct fish *g) {
    blit(c, title_fb);
    if (modern_title) {
        if (g->title_sel == 0) return;
        for (int x = 105; x < 270; x++) for (int y = 207; y < 249; y++) {
            u32 *p = c.p + (unsigned)x * c.stride + HEIGHT - 1 - y;
            u32 v = *p;
            unsigned r = (v >> 16) & 255, gr = (v >> 8) & 255, b = v & 255;
            if (r > 110 && r > b + 35 && gr > b + 12)
                *p = mixc(v, 0x7295b9, 210);
        }
        /* Options button on the approved 375x320 artwork. */
        const int xx[8] = {142,233,241,241,233,142,134,134};
        const int yy[8] = {251,251,259,269,277,277,269,259};
        for (int k = 0; k < 8; k++) {
            int j = (k + 1) % 8;
            line(c, xx[k], yy[k], xx[j], yy[j], 0xffdc68, 256);
            line(c, xx[k], yy[k] + 1, xx[j], yy[j] + 1, 0xffdc68, 256);
        }
        return;
    }
    /* Existing legacy artwork has fixed lettering at the bottom. Replace that
     * region with a functional two-button menu until the new art is installed. */
    rect(c, 0, 248, WIDTH, 72, 0x102c4d);
    panel(c, 101, 252, 173, 32, g->title_sel == 0 ? 0x285b92 : 0x183a5a,
          g->title_sel == 0 ? 0xffd060 : 0x7795b6);
    text_c(c, WIDTH / 2, 260, "START", 3, 0xfff4cf);
    panel(c, 125, 290, 125, 24, g->title_sel == 1 ? 0x285b92 : 0x183a5a,
          g->title_sel == 1 ? 0xffd060 : 0x7795b6);
    text_c(c, WIDTH / 2, 296, "OPTIONS", 2, 0xffffff);
}

static void options_screen(canvas c, const struct fish *g) {
    if (g->opt_back == ST_TITLE) blit(c, title_fb); else blit(c, scene_lit(g));
    dim(c, 150);
    panel(c, 34, 42, 307, 262, 0x183a5a, 0x0a1424);
    text_c(c, WIDTH / 2, 56, "OPTIONS", 2, 0xffe070);
    static const char *speed[3] = { "SLOW", "NORMAL", "FAST" };
    const char *labels[OPT_ROWS] = { "WHEEL SPEED", "SOUND", "HINTS", g->reset_armed ? "PRESS AGAIN TO ERASE" : "RESET PROGRESS", "BACK" };
    for (int i = 0; i < OPT_ROWS; i++) {
        int ry = 80 + i * 38;
        if (i == g->opt_sel) {
            panel(c, 46, ry, 283, 34, g->reset_armed && i == OPT_RESET ? 0xb83a30 : 0x3a8ab8, 0xe8f4ff);
        } else panel_blend(c, 46, ry, 283, 34, 0x000000, 70, 0x0a1424);
        text(c, 60, ry + 10, labels[i], 2, 0xffffff);
        const char *v = 0;
        if (i == OPT_WHEEL) v = speed[g->wheel_speed];
        static const char *mode[SOUND_MODES] = { "JINGLES", "ALL EFFECTS", "OFF", "GAME MUSIC" };
        if (i == OPT_SOUND) v = mode[g->sound_mode];
        if (i == OPT_HINTS) v = g->hints ? "ON" : "OFF";
        if (v) text(c, 316 - text_w(v, 2), ry + 10, v, 2, 0xffe070);
    }
    row_fx(c, g, 44, 80 + g->opt_sel * 38 - 1, 287, 36);
    /* what the sound setting means right now */
    const char *note = 0; int warn = 0;
    if (g->opt_sel == OPT_SOUND || g->audio_status >= AUDIO_OLD_FIRMWARE) {
        if (g->sound_mode == SOUND_OFF) note = "NO EFFECTS. YOUR MUSIC PLAYS AS USUAL.";
        else if (g->sound_mode == SOUND_JINGLES && g->audio_status != AUDIO_OLD_FIRMWARE) note = "MUSIC PAUSES A MOMENT FOR CATCH JINGLES.";
        else if (g->audio_status == AUDIO_OLD_FIRMWARE) { note = "SOUND NEEDS A NEWER Q2 POD"; warn = 1; }
        else if (g->audio_status == AUDIO_FAILED) { note = "COULDN'T OPEN THE SOUND. MUSIC KEEPS PLAYING."; warn = 1; }
        else if (g->sound_mode == SOUND_MUSIC) note = "GAME SOUNDTRACK. PLAY/PAUSE: YOUR MUSIC BACK.";
        else note = "MUSIC PAUSES. PLAY/PAUSE BRINGS IT BACK.";
    }
    if (note) text_c(c, WIDTH / 2, 274, note, 1, warn ? 0xffa080 : 0xbfe8ff);
    text_c(c, WIDTH / 2, 288, "WHEEL: MOVE   CENTRE: CHANGE", 1, 0xa8c8e0);
    text_c(c, WIDTH / 2, 300, "Q2 FISHING V" FISH_VERSION, 1, 0x6f8aa0);
}

static void pause_menu(canvas c, const struct fish *g) {
    dim(c, 130);
    panel(c, 62, 28, 251, 286, 0x183a5a, 0x0a1424);
    text_c(c, WIDTH / 2, 36, "PAUSED", 2, 0xffe070);
    static const char *items[PAUSE_ITEMS] = { "RESUME", "DAILY CHALLENGES", "TACKLE BOX", "FISHPEDIA", "TACKLE SHOP", "TRAVEL", "OPTIONS", "TITLE SCREEN" };
    int left = 0;
    for (int i = 0; i < DAILY_COUNT; i++) left += g->daily[i].kind && !g->daily[i].done;
    for (int i = 0; i < PAUSE_ITEMS; i++) {
        int ry = 56 + i * 31;
        if (i == g->pause_sel) panel(c, 74, ry, 227, 28, 0x3a8ab8, 0xe8f4ff);
        text_c(c, WIDTH / 2, ry + 7, items[i], 2, 0xffffff);
        if (i == PAUSE_DAILY && left) {   /* how many are still open */
            char n[4] = { (char)('0' + left), 0 };
            ellipse(c, 304, ry + 14, 7, 7, 0xe8403a, 256);
            text_raw(c, 302, ry + 11, n, 1, 0xffffff);
        }
    }
    row_fx(c, g, 72, 56 + g->pause_sel * 31 - 1, 231, 30);
}

/* ---- daily challenges ---- */
static void reward_icon(canvas c, const struct daily *d, int x, int y) {
    if (d->reward == REWARD_COINS) { coin(c, x + 10, y + 10); coin(c, x + 4, y + 14); coin(c, x + 14, y + 16); }
    else if (d->reward == REWARD_LURE) item_icon(c, 0, d->reward_item, x, y);
    else if (d->reward == REWARD_BALL) item_icon(c, 1, d->reward_item, x, y);
    else gear_icon(c, GEAR_ROD, 0, x, y);
}

static void daily_screen(canvas c, const struct fish *g) {
    char buf[64], n[12];
    blit(c, scene_lit(g));
    dim(c, 150);
    panel(c, 10, 8, 355, 304, 0x183a5a, 0x0a1424);
    rect(c, 14, 12, 347, 38, 0x6a3a8a);
    rect(c, 14, 48, 347, 2, 0x3a1a5a);
    text(c, 24, 16, "DAILY CHALLENGES", 2, 0xffe070);
    if (g->day_sec >= 0) {   /* time to the next set */
        int left = 86400 - g->day_sec;
        buf[0] = 0; cat(buf, "NEW IN "); fmt_u(n, (unsigned)(left / 3600)); cat(buf, n); cat(buf, "H ");
        fmt_u(n, (unsigned)(left % 3600 / 60)); cat(buf, n); cat(buf, "M");
        text(c, 24, 36, buf, 1, 0xd8c8f0);
    } else text(c, 24, 36, "WAITING FOR THE CLOCK", 1, 0xd8c8f0);
    if (g->daily_day < 0) { text_c(c, WIDTH / 2, 150, "NO CHALLENGES YET", 2, 0xffffff); return; }
    for (int i = 0; i < DAILY_COUNT; i++) {
        const struct daily *d = &g->daily[i];
        int y = 58 + i * 64;
        panel(c, 18, y, 339, 58, d->done ? 0x1f4a2a : 0x0f2438, d->done ? 0x8ae070 : 0x0a1424);
        fish_daily_text(d, buf);
        text(c, 28, y + 8, buf, 1, d->done ? 0xb8ffa0 : 0xffffff);
        /* progress */
        int bw = 170;
        rect(c, 28, y + 24, bw, 9, 0x050a10);
        rect(c, 29, y + 25, (bw - 2) * (d->need ? d->have : 0) / (d->need ? d->need : 1), 7, d->done ? 0x6ad65a : 0x5ac0ff);
        buf[0] = 0; fmt_u(n, d->have); cat(buf, n); cat(buf, "/"); fmt_u(n, d->need); cat(buf, n);
        text(c, 28 + bw + 8, y + 25, buf, 1, 0xd8f0ff);
        /* reward */
        rect(c, 300, y + 22, 30, 30, 0x0a1a2c);
        reward_icon(c, d, 301, y + 23);
        fish_daily_reward_text(d, buf);
        text(c, 28, y + 42, buf, 1, 0xffd86a);
        if (d->done) {   /* tick */
            line(c, 334, y + 10, 338, y + 15, 0x8ae070, 256); line(c, 338, y + 15, 346, y + 5, 0x8ae070, 256);
            line(c, 334, y + 11, 338, y + 16, 0x8ae070, 256); line(c, 338, y + 16, 346, y + 6, 0x8ae070, 256);
        }
    }
    /* bonus for all three */
    static const char *bonus[3] = { "A GOLDEN LURE", "A GOLDEN BALL", "500 COINS" };
    int k = fish_daily_bonus_kind(g->daily_day), by = 252;
    panel(c, 18, by, 339, 40, g->daily_bonus_done ? 0x5a4a10 : 0x2a2a3a, 0xffc83a);
    rect(c, 300, by + 5, 30, 30, 0x0a1a2c);
    if (k == 0) item_icon(c, 0, LURE_GOLDEN, 301, by + 6); else if (k == 1) item_icon(c, 1, 2, 301, by + 6); else { coin(c, 309, by + 14); coin(c, 314, by + 20); }
    text(c, 28, by + 8, g->daily_bonus_done ? "ALL DONE! BONUS COLLECTED:" : "FINISH ALL THREE FOR A BONUS:", 1, 0xffe9a8);
    text(c, 28, by + 22, bonus[k], 1, 0xffd86a);
    text_c(c, WIDTH / 2, 298, "RETURN: BACK", 1, 0xa8c8e0);
}

static void trophy(canvas c, int x, int y, int earned);
/* "Fishpedia reward" banner: what was finished, then what it paid */
static void dex_toast(canvas c, const struct fish *g) {
    char r[64], t[48];
    int k = g->dex_toast, tt = g->dex_toast_t;
    int slide = tt > DEX_TOAST_TICKS - 8 ? (tt - (DEX_TOAST_TICKS - 8)) * 5 : tt < 8 ? (8 - tt) * 5 : 0;
    int y = 26 - slide;
    t[0] = 0; cat(t, k == DEX_REWARDS - 1 ? "FISHPEDIA COMPLETE! MASTER ANGLER!" : "FISHPEDIA REWARD: "); if (k != DEX_REWARDS - 1) cat(t, dex_rewards[k].name);
    fish_dex_reward_text(k, r);
    int w = text_w(t, 1) > text_w(r, 1) ? text_w(t, 1) : text_w(r, 1);
    w += 44;
    panel(c, (WIDTH - w) / 2, y, w, 32, 0x6a4a12, 0xffe070);
    trophy(c, (WIDTH - w) / 2 + 8, y + 6, 1);
    text(c, (WIDTH - w) / 2 + 34, y + 6, t, 1, 0xffffff);
    text(c, (WIDTH - w) / 2 + 34, y + 19, r, 1, 0xffd86a);
}

/* "challenge done" banner under the top bar */
static void daily_toast(canvas c, const struct fish *g) {
    if (g->toast < 0 || g->toast_t <= 0) return;
    char buf[64], r[40];
    int slide = g->toast_t > DAILY_TOAST_TICKS - 8 ? (g->toast_t - (DAILY_TOAST_TICKS - 8)) * 4 : g->toast_t < 8 ? (8 - g->toast_t) * 4 : 0;
    int y = 26 - slide;
    if (g->toast == 3) {
        static const char *bonus[3] = { "+1 GOLDEN LURE", "+1 GOLDEN BALL", "+500 COINS" };
        buf[0] = 0; cat(buf, "ALL DAILY CHALLENGES DONE! "); cat(buf, bonus[fish_daily_bonus_kind(g->daily_day)]);
    } else {
        fish_daily_reward_text(&g->daily[g->toast], r);
        buf[0] = 0; cat(buf, "CHALLENGE DONE! "); cat(buf, r);
    }
    int w = text_w(buf, 1) + 20;
    panel(c, (WIDTH - w) / 2, y, w, 20, 0x6a3a8a, 0xffe070);
    text_c(c, WIDTH / 2, y + 6, buf, 1, 0xffffff);
}

static void lock_icon(canvas c, int x, int y) {
    ring(c, x + 7, y + 5, 5, 6, 0xe8f0f8, 256);
    rect(c, x, y + 6, 15, 12, 0x0a1424); rect(c, x + 1, y + 7, 13, 10, 0xf0c840);
    rect(c, x + 6, y + 10, 3, 4, 0x5a3a10);
}

static void travel_screen(canvas c, const struct fish *g) {
    char buf[40], n[12];
    blit(c, scene_fb[g->travel_sel]);
    dim(c, 120);
    text_c(c, WIDTH / 2, 18, "WHERE TO FISH?", 2, 0xffe070);
    int first_scene = g->travel_sel < 3 ? 0 : SCENE_COUNT - 3;
    for (int i = first_scene; i < first_scene + 3; i++) {
        int x = 10 + (i - first_scene) * 120, y = 56, sel = i == g->travel_sel, open = fish_scene_unlocked(g, i);
        int lift = sel ? 8 : 0;
        panel(c, x, y - lift, 116, 158, sel ? 0xe8f4ff : 0x0a1424, sel ? 0xffe070 : 0x0a1424);
        for (int yy = 0; yy < THUMB_H; yy++) for (int xx = 0; xx < THUMB_W; xx++) {
            u32 col = thumbs[i][yy * THUMB_W + xx];
            if (!open) col = mixc(col, 0x101820, 170);
            put(c, x + 4 + xx, y + 4 - lift + yy, col);
        }
        rect(c, x + 4, y + 96 - lift, THUMB_W, 58, sel ? 0x2f6a94 : 0x183a5a);
        text_c(c, x + 58, y + 104 - lift, scene_names[i], 1, 0xffffff);
        int total, found = fish_habitat_found(g, i, &total);
        if (open) {
            buf[0] = 0; fmt_u(n, (unsigned)found); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)total); cat(buf, n); cat(buf, " FISH");
            text_c(c, x + 58, y + 122 - lift, buf, 1, found == total ? 0x8ae070 : 0xbfe8ff);
            if (i == g->scene) text_c(c, x + 58, y + 138 - lift, "YOU ARE HERE", 1, 0xffe9a8);
        } else {
            int lk = sel && g->fx.lock_t > 0 ? (g->fx.lock_t % 4 < 2 ? 3 : -3) : 0;
            lock_icon(c, x + 50 + lk, y + 30 - lift);
            buf[0] = 0; cat(buf, "CATCH "); fmt_u(n, (unsigned)fish_scene_needs(i)); cat(buf, n);
            text_c(c, x + 58, y + 120 - lift, buf, 1, 0xffc070);
            text_c(c, x + 58, y + 134 - lift, "KINDS OF FISH", 1, 0xffc070);
        }
    }
    const char *msg = "CENTRE: GO   RETURN: BACK";
    u32 col = 0xa8c8e0;
    if (g->travel_msg_t < 45) { msg = "LOCKED! KEEP FISHING TO UNLOCK"; col = 0xffa080; }
    hint(c, msg, 1, col, 236);
    text_c(c, WIDTH / 2, 257, g->travel_sel < 3 ? "1-3 / 5  >" : "<  3-5 / 5", 1, 0xbfe8ff);
    buf[0] = 0; cat(buf, "SPECIES FOUND "); fmt_u(n, (unsigned)fish_species_found(g)); cat(buf, n);
    cat(buf, "/"); fmt_u(n, (unsigned)fish_dex_total()); cat(buf, n);
    text_c(c, WIDTH / 2, 278, buf, 1, 0xffffff);
}

/* "DUSK-NIGHT  SUMMER": when a fish is about; green while it is about now */
static void when_text(char *buf, const struct species_info *sp) {
    static const char *const tn[PERIODS] = { "DAWN", "DAY", "DUSK", "NIGHT" };
    static const char *const sn[SEASONS] = { "SPRING", "SUMMER", "AUTUMN", "WINTER" };
    buf[0] = 0;
    if (sp->times == (1u << PERIODS) - 1) cat(buf, "ANY TIME");
    else for (int t = 0; t < PERIODS; t++) if (sp->times >> t & 1) { if (buf[0]) cat(buf, "-"); cat(buf, tn[t]); }
    cat(buf, "  ");
    int ns = 0;
    for (int t = 0; t < SEASONS; t++) ns += sp->seasons >> t & 1;
    if (ns == SEASONS) { cat(buf, "ALL YEAR"); return; }
    int first = 1;
    for (int t = 0; t < SEASONS; t++) if (sp->seasons >> t & 1) {
        if (!first) cat(buf, "/");
        char sh[4] = { sn[t][0], sn[t][1], sn[t][2], 0 };
        cat(buf, ns == 1 ? sn[t] : sh); first = 0;
    }
}
static void when_line(canvas c, const struct fish *g, int si, int x, int y) {
    char buf[48];
    when_text(buf, &species_table[si]);
    int now = fish_active(g, si);
    text(c, x, y, "WHEN:", 1, 0x7fa0b8);
    text(c, x + 36, y, buf, 1, now ? 0x8ae070 : 0xd8f0ff);
}

static void crown(canvas c, int x, int y) {
    rect(c, x, y + 4, 12, 6, 0xffc83a); rect(c, x, y + 9, 12, 2, 0xb8862a);
    rect(c, x, y, 2, 4, 0xffc83a); rect(c, x + 5, y - 1, 2, 5, 0xffc83a); rect(c, x + 10, y, 2, 4, 0xffc83a);
    rect(c, x + 5, y + 6, 2, 2, 0xe0405a);
}

static void trophy(canvas c, int x, int y, int earned) {
    u32 gold = earned ? 0xffc83a : 0x4a5868, dark = earned ? 0xb8862a : 0x34404c;
    rect(c, x + 3, y, 14, 9, gold); rect(c, x + 5, y + 9, 10, 2, gold); rect(c, x + 8, y + 11, 4, 4, dark);
    rect(c, x + 4, y + 15, 12, 3, gold);
    rect(c, x, y + 1, 3, 2, gold); rect(c, x, y + 1, 2, 6, gold); rect(c, x + 17, y + 1, 3, 2, gold); rect(c, x + 18, y + 1, 2, 6, gold);
    if (earned) rect(c, x + 6, y + 2, 2, 5, 0xfff0b0);
}

/* the rewards list (Centre in the Fishpedia) */
static void dex_rewards_view(canvas c, const struct fish *g) {
    char buf[64], n[12];
    int top = scroll_top(g->dex_rsel, DEX_REWARDS, DEX_VISIBLE);
    for (int v = 0; v < DEX_VISIBLE; v++) {
        int k = top + v, ry = 36 + v * 45, sel = k == g->dex_rsel;
        if (k >= DEX_REWARDS) break;
        int have, need, earned = g->dex_claimed >> k & 1;
        fish_dex_progress(g, k, &have, &need);
        if (sel) panel(c, 10, ry, WIDTH - 20, 42, earned ? 0x6a5a2a : 0x2f6a94, 0xe8f4ff);
        else panel_blend(c, 10, ry, WIDTH - 20, 42, 0x000000, 90, earned ? 0x5a4a1e : 0x0a1424);
        trophy(c, 20, ry + 11, earned);
        text(c, 50, ry + 6, dex_rewards[k].name, 1, earned ? 0xffe070 : 0xffffff);
        fish_dex_reward_text(k, buf);
        text(c, 50, ry + 30, buf, 1, earned ? 0xc8b070 : 0xa8c8e0);
        int bw = 180, fill = need ? bw * have / need : 0;
        rect(c, 50, ry + 18, bw, 7, 0x0a1424);
        rect(c, 51, ry + 19, fill > 2 ? fill - 2 : 0, 5, earned ? 0xffc83a : 0x5ab0e0);
        buf[0] = 0; fmt_u(n, (unsigned)have); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)need); cat(buf, n);
        text(c, 238, ry + 18, buf, 1, 0xd8f0ff);
        if (earned) text(c, WIDTH - 20 - text_w("PAID", 2), ry + 13, "PAID", 2, 0x8ae070);
    }
    if (top > 0) text_raw(c, WIDTH / 2 - 2, 30, "^", 1, 0xffe070);
    if (top + DEX_VISIBLE < DEX_REWARDS) text_raw(c, WIDTH / 2 - 2, 309, "v", 1, 0xffe070);
}

static void dex_screen(canvas c, const struct fish *g) {
    static const char *shadow_names[10] = { "", "TINY", "SMALL", "MEDIUM", "LARGE", "VERY LARGE", "HUGE", "NARROW", "FIN", "MASSIVE" };
    static const char *rarity_names[6] = { "", "COMMON", "UNCOMMON", "RARE", "EPIC", "LEGENDARY" };
    char buf[48], n[16];
    rect(c, 0, 0, WIDTH, HEIGHT, 0x10283e);
    for (int y = 0; y < HEIGHT; y += 4) rect(c, 0, y, WIDTH, 1, 0x132e46);
    rect(c, 0, 0, WIDTH, 26, 0x8a5a2e); rect(c, 0, 26, WIDTH, 2, 0x5a3a1e);
    text(c, SAFE_X + 4, 6, "FISHPEDIA", 2, 0xffe070);
    buf[0] = 0; fmt_u(n, (unsigned)fish_species_found(g)); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)fish_dex_total()); cat(buf, n);
    text(c, WIDTH - SAFE_X - 4 - text_w(buf, 2), 6, buf, 2, 0xffffff);
    {   /* rewards paid so far; a crown once the Fishpedia is complete */
        int paid = 0;
        for (int k = 0; k < DEX_REWARDS; k++) paid += g->dex_claimed >> k & 1;
        text(c, 146, 5, g->dex_view ? "CENTRE: FISH" : "CENTRE: REWARDS", 1, 0xffe9a8);
        buf[0] = 0; fmt_u(n, (unsigned)paid); cat(buf, n); cat(buf, "/"); fmt_u(n, DEX_REWARDS); cat(buf, n); cat(buf, " PAID");
        text(c, 146, 15, buf, 1, 0xc8b070);
        if (g->dex_claimed >> (DEX_REWARDS - 1) & 1) crown(c, 214, 13);
    }
    if (g->dex_view) { dex_rewards_view(c, g); return; }
    int count = fish_dex_total();
    const int cols = 10, cw = 35, ch = 25, gx = 13, gy = 33;
    int start = (g->dex_sel / 60) * 60;
    for (int i = start; i < count && i < start + 60; i++) {
        int si = fish_dex_order(i), caught = g->rec[si].count > 0;
        int x = gx + ((i - start) % cols) * cw, y = gy + ((i - start) / cols) * ch, sel = i == g->dex_sel;
        static const u32 hab[HABITAT_COUNT] = { 0x2a5a7a, 0x2a6a5a, 0x2a5a8a, 0x4d805a, 0x59683a };
        rect(c, x, y, cw - 3, ch - 3, sel ? 0xffe070 : 0x0a1424);
        rect(c, x + 1, y + 1, cw - 5, ch - 5, sel ? 0x3a8ab8 : hab[species_table[si].habitat]);
        const struct sprite_asset *gs = species_table[si].sprite;   /* a sprite too big for the cell uses its smoothed thumbnail */
        if (gs->w > cw - 7 || gs->h > ch - 6) gs = species_table[si].thumb;
        sprite_fit(c, gs, x + (cw - 3) / 2, y + (ch - 3) / 2, cw - 7, ch - 6, 2, 0, caught ? 0 : 0x0a1a28);
        if (species_table[si].legendary) rect(c, x + 1, y + 1, 3, 3, 0xffc83a);
    }
    /* details for the selected fish */
    int si = fish_dex_order(g->dex_sel);
    const struct species_info *sp = &species_table[si];
    const struct record *r = &g->rec[si];
    int caught = r->count > 0, py = 188;
    panel(c, 8, py, WIDTH - 16, 124, 0x183a5a, 0x0a1424);
    rect(c, 14, py + 6, 122, 112, 0x0f2438);
    sprite_fit(c, sp->sprite, 75, py + 62, 116, 100, 4, 0, caught ? 0 : 0x050d16);
    int tx = 146;
    buf[0] = 0; fmt_u(n, (unsigned)(g->dex_sel + 1)); if (g->dex_sel + 1 < 10) cat(buf, "0"); cat(buf, n);
    text(c, tx, py + 8, buf, 1, 0x7fa0b8);
    text(c, tx + 18, py + 6, caught ? sp->name : "???", sp->name[0] && text_w(sp->name, 2) <= 200 ? 2 : 1, 0xffe070);
    static const char *const short_hab[] = { "LAKE", "RIVER", "SEA", "POND", "SWAMP" };
    char places[40] = {0};
    int unlocked = 0;
    for (int h = 0; h < HABITAT_COUNT; h++) if (sp->habitat_mask & (1u << h)) {
        if (places[0]) cat(places, "/");
        cat(places, short_hab[h]);
        unlocked |= fish_scene_unlocked(g, h);
    }
    text(c, tx, py + 28, places, 1, 0xbfe8ff);
    {   /* how deep it swims and how heavy it is (which hook) */
        static const char *const dn[4] = { "SHALLOW", "MID", "DEEP", "ANY DEPTH" };
        static const char *const sz[4] = { "LIGHT", "MEDIUM", "HEAVY", "GIANT" };
        buf[0] = 0; cat(buf, dn[sp->depth & 3]); cat(buf, " - "); cat(buf, sz[fish_size_class(si)]);
        text(c, WIDTH - 14 - text_w(buf, 1), py + 28, buf, 1, 0x9ad0ff);
    }
    if (caught) {
        const char *rn = sp->legendary ? "LEGENDARY" : rarity_names[sp->rarity];   /* the Magical Carp: a 4-star legendary */
        text(c, tx, py + 42, rn, 1, sp->legendary ? 0xffd040 : sp->rarity >= 3 ? 0xffc070 : 0xd8f0ff);
        for (int k = 0; k < sp->rarity; k++) text_raw(c, tx + text_w(rn, 1) + 8 + k * 10, py + 42, "*", 1, 0xffd040);
        when_line(c, g, si, tx, py + 58);
        buf[0] = 0; cat(buf, "LONGEST: "); fmt_size(n, r->best_mm); cat(buf, n);
        cat(buf, "   CAUGHT: "); fmt_u(n, r->count); cat(buf, n);
        text(c, tx, py + 72, buf, 1, 0xffffff);
        buf[0] = 0; cat(buf, "VALUE: ~"); fmt_u(n, sp->value); cat(buf, n);
        coin(c, tx, py + 86); text(c, tx + 12, py + 86, buf + 7, 1, 0xffd86a);
        static const char *bn[BAIT_KINDS] = { "NO LURE", "WORM", "DOUGH", "SHRIMP", "SPINNER", "JIG", "BIG GAME" };
        buf[0] = 0; cat(buf, "BITES: ");
        int first = 1;
        for (int b = 0; b < BAIT_KINDS; b++) if ((sp->bait >> b) & 1) { if (!first) cat(buf, ", "); cat(buf, bn[b]); first = 0; }
        text(c, tx + 76, py + 86, buf, 1, 0xffe9a8);
        text(c, tx, py + 102, sp->quip, 1, 0xa8c8e0);
    } else {
        text(c, tx, py + 50, "NOT CAUGHT YET.", 1, 0xffffff);
        text(c, tx, py + 66, "LOOK FOR ITS SHADOW AT", 1, 0xa8c8e0);
        text(c, tx, py + 80, shadow_names[sp->shadow], 1, 0xa8c8e0);
        when_line(c, g, si, tx, py + 94);
        if (!unlocked) text(c, tx, py + 108, "(LOCATION LOCKED)", 1, 0xffa080);
    }
}

static void escaped_banner(canvas c, const struct fish *g) {
    static const char *msgs[] = { "", "TOO EARLY!", "TOO SLOW!", "IT GOT AWAY...", "", "SNAP!", "HOOK BENT!" };
    static const char *subs[] = { "", "THE FISH GOT SPOOKED", "WAIT FOR THE BIG SPLASH, THEN PRESS", "KEEP THE FISH INSIDE THE GREEN BAR", "", "THE LINE BROKE - EASE OFF WHEN IT RUNS", "TOO BIG FOR THAT HOOK - USE A BIGGER ONE" };
    int e = clampi(g->escape, 0, 6);
    int slide = g->state_t < 6 ? (6 - g->state_t) * 8 : 0;
    panel(c, 40, 110 - slide, 295, 62, 0x18304a, 0x0a1424);
    text_c(c, WIDTH / 2, 122 - slide, msgs[e], 3, 0xffb080);
    text_c(c, WIDTH / 2, 152 - slide, subs[e], 1, 0xd0e4f4);
    catch_notes(c, g, 176 - slide);
}

static void qte_panel(canvas c, const struct fish *g) {
    char buf[24], n[12];
    if (!g->qte) {
        if (g->qte_flash > 0) {   /* result banner */
            static const char *res[4] = { "", "NICE!", "MISSED!", "PERFECT!" };
            static const u32 col[4] = { 0, 0x8ae070, 0xff8060, 0xffe070 };
            int r = g->qte_result & 3, lift = g->qte_flash > 24 ? (g->qte_flash - 24) * 3 : 0;
            int w = text_w(res[r], 3) + 24;
            panel(c, (322 - w) / 2, 70 + lift, w, 36, 0x0a1a2c, col[r]);
            text_c(c, 161, 80 + lift, res[r], 3, col[r]);
        }
        return;
    }
    static const char *title[QTE_KINDS] = { "", "JUMP!", "IT'S RUNNING!", "REEL! REEL! REEL!", "TUG OF WAR!" };
    static const char *how[QTE_KINDS] = { "", "PRESS CENTRE WHEN THE RINGS MEET", "STOP REELING - TURN BACK TO GIVE LINE",
                                          "SPIN CLOCKWISE AS FAST AS YOU CAN", "PRESS CENTRE AGAIN AND AGAIN" };
    int x = 12, y = 32, w = 306, h = 112;
    int shake = (g->qte == QTE_RUN || g->qte == QTE_MASH) ? (g->frame % 2 ? 1 : -1) : 0;
    panel(c, x + shake, y, w, h, 0x0a1a2c, 0xffe070);
    text_c(c, x + w / 2 + shake, y + 8, title[g->qte], 2, g->qte == QTE_RUN ? 0xff9070 : 0xffe070);
    text_c(c, x + w / 2, y + 28, how[g->qte], 1, 0xd8f0ff);
    int cx = x + w / 2, cy = y + 70;
    switch (g->qte) {
    case QTE_JUMP: {
        int r = fish_jump_ring(g);
        const float k = 0.075f;                     /* ring units -> px */
        ellipse(c, cx, cy, JUMP_HI * k, JUMP_HI * k, 0xb08a20, 256);            /* good band */
        ellipse(c, cx, cy, JUMP_PERFECT_HI * k, JUMP_PERFECT_HI * k, 0xffe070, 256); /* perfect band */
        ellipse(c, cx, cy, JUMP_PERFECT_LO * k, JUMP_PERFECT_LO * k, 0xb08a20, 256);
        ellipse(c, cx, cy, JUMP_LO * k, JUMP_LO * k, 0x0a1a2c, 256);
        text_c(c, cx, cy - 3, "!", 1, 0xffffff);
        int inside = r >= JUMP_LO && r <= JUMP_HI;
        if (r > 0) for (int t = 0; t < 3; t++) ring(c, cx, cy, r * k + t - 1, r * k + t - 1, inside ? 0x8ae070 : 0xffffff, 256);
        break;
    }
    case QTE_RUN: {
        int bw = 220, bx = cx - bw / 2, by = cy - 8;
        rect(c, bx - 2, by - 2, bw + 4, 20, 0x050a10);
        for (int i = 0; i < bw; i++) rect(c, bx + i, by, 1, 16, i > bw * 3 / 4 ? 0x5a1a14 : 0x1a3a2a);
        int f = bw * (g->qte_val < g->qte_need ? g->qte_val : g->qte_need) / g->qte_need;
        u32 col = f > bw * 3 / 4 ? 0xff5040 : f > bw / 2 ? 0xf0c040 : 0x6ad65a;
        rect(c, bx, by, f, 16, col);
        text(c, bx, by + 22, "LINE TENSION", 1, 0xa8c8e0);
        text(c, bx + bw - text_w("SNAP!", 1), by + 22, "SNAP!", 1, 0xff8060);
        break;
    }
    case QTE_SPRINT: {
        int bw = 220, bx = cx - bw / 2, by = cy - 8;
        rect(c, bx - 2, by - 2, bw + 4, 20, 0x050a10);
        rect(c, bx, by, bw, 16, 0x183a5a);
        int f = bw * (g->qte_val < g->qte_need ? g->qte_val : g->qte_need) / g->qte_need;
        rect(c, bx, by, f, 16, 0x5ac0ff);
        rect(c, bx, by, f, 4, 0xb8e8ff);
        for (int k = 0; k < 3; k++) {   /* spinning arrows */
            float a = g->frame * 0.5f + k * 2.094f;
            ellipse(c, cx + fcos(a) * 10, by + 34 + fsin(a) * 6, 2, 2, 0xffffff, 230);
        }
        break;
    }
    case QTE_MASH: {
        int nn = g->qte_need > 16 ? 16 : g->qte_need, pw = 14;
        int x0 = cx - nn * pw / 2;
        for (int i = 0; i < nn; i++) {
            int on = i < g->qte_val;
            rect(c, x0 + i * pw, cy - 10, pw - 3, 18, on ? 0xffe070 : 0x183a5a);
            if (on) rect(c, x0 + i * pw, cy - 10, pw - 3, 4, 0xfff4c0);
        }
        buf[0] = 0; fmt_u(n, (unsigned)g->qte_val); cat(buf, n); cat(buf, "/"); fmt_u(n, (unsigned)g->qte_need); cat(buf, n);
        text_c(c, cx, cy + 14, buf, 1, 0xffffff);
        int pulse = (g->frame / 3) % 2;
        ellipse(c, cx + 112, cy, 9 + pulse, 9 + pulse, 0xe8f4ff, 256);
        ellipse(c, cx + 112, cy, 7 + pulse, 7 + pulse, 0x9aa4ae, 256);
        break;
    }
    default: break;
    }
    /* time left */
    int left = g->qte_len - g->qte_t;
    if (left < 0) left = 0;
    rect(c, x + 6, y + h - 8, w - 12, 3, 0x183a5a);
    rect(c, x + 6, y + h - 8, (w - 12) * left / (g->qte_len > 0 ? g->qte_len : 1), 3, left * 3 < g->qte_len ? 0xff8060 : 0xa8c8e0);
}

/* ---- effects (fx.c) ---- */
static void star_shape(canvas c, float x, float y, int r, u32 col, int t) {
    int xi = iround(x), yi = iround(y);
    for (int k = -r; k <= r; k++) {
        int a = t * (r + 1 - absi(k)) / (r + 1);
        blend(c, xi + k, yi, col, a);
        blend(c, xi, yi + k, col, a);
    }
    blend(c, xi, yi, 0xffffff, t);
}

static void fx_world(canvas c, const struct fish *g) {   /* in the scene: water, sparks, splinters */
    for (int i = 0; i < MAX_PARTS; i++) {
        const struct particle *p = &g->fx.p[i];
        if (!p->life) continue;
        int fade = 256 - 200 * p->age / p->life;
        switch (p->kind) {
        case PART_DROP:
            ellipse(c, p->x, p->y, p->size + 0.6f, p->size + 1.2f, 0x3a6a8a, fade / 3);
            ellipse(c, p->x, p->y, p->size, p->size + 0.6f, p->col, fade * 7 / 8);
            break;
        case PART_BUBBLE:
            ring(c, p->x, p->y, 2.2f, 2.2f, p->col, fade * 3 / 4);
            blend(c, iround(p->x) - 1, iround(p->y) - 1, 0xffffff, fade);
            break;
        case PART_SPARK:
            line(c, iround(p->x), iround(p->y), iround(p->x - p->vx * 1.5f), iround(p->y - p->vy * 1.5f), p->col, fade);
            break;
        case PART_SPLINTER:
            line(c, iround(p->x), iround(p->y), iround(p->x + (p->age % 4 < 2 ? 3 : 1)), iround(p->y + (p->age % 4 < 2 ? 1 : 3)), p->col, 256);
            blend(c, iround(p->x), iround(p->y), 0x5a3414, 200);
            break;
        default: break;
        }
    }
}

static void fx_top(canvas c, const struct fish *g) {      /* over everything: confetti, stars, coins */
    for (int i = 0; i < MAX_PARTS; i++) {
        const struct particle *p = &g->fx.p[i];
        if (!p->life) continue;
        int left = p->life - p->age, fade = left < 12 ? left * 21 : 256;
        switch (p->kind) {
        case PART_CONFETTI: {
            int ph = (p->age / 4 + i) % 4;                  /* a paper strip tumbling: wide, edge-on, tall, edge-on */
            int w = ph == 0 ? p->size : ph == 2 ? 2 : (p->size + 2) / 2, h = ph == 0 ? 2 : ph == 2 ? p->size : (p->size + 2) / 2;
            if (fade >= 256) rect(c, iround(p->x), iround(p->y), w, h, p->col);
            else for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) blend(c, iround(p->x) + xx, iround(p->y) + yy, p->col, fade);
            break;
        }
        case PART_STAR: {
            int tw = (p->age / 2 + i) % 3;
            star_shape(c, p->x, p->y, tw == 0 ? 3 : 2, p->col, fade);
            break;
        }
        case PART_COIN: {
            int spin = (p->age / 3 + i) % 4;                 /* edge-on every so often */
            float rx = spin == 1 ? 1.2f : spin == 3 ? 2.6f : 3.6f;
            ellipse(c, p->x, p->y, rx + 0.8f, 4.4f, 0x7a4e10, fade);
            ellipse(c, p->x, p->y, rx, 3.6f, p->col, fade);
            if (spin != 1) blend(c, iround(p->x - 1), iround(p->y - 1), 0xfff8c0, fade);
            break;
        }
        default: break;
        }
    }
}

static void legend_shimmer(canvas c, const struct fish *g) {   /* a legendary arrives: the water darkens, light runs over it */
    int t = g->fx.legend_t;
    if (t <= 0) return;
    int a = t > 80 ? (100 - t) * 5 : t < 20 ? t * 5 : 100;
    rect_blend(c, 0, WATER_Y0 - 30, WIDTH, HEIGHT - WATER_Y0 + 30, 0x000a18, a);
    int band = (100 - t) * 5 - 60;
    for (int y = WATER_Y0 - 20; y < HEIGHT; y++)
        for (int k = 0; k < 18; k++) {
            int x = band + k + (y - WATER_Y0) / 3;
            if ((x + y) % 3 == 0) blend(c, x, y, 0xffe9a0, 200 - k * 12);
        }
}

static void draw_frame(const struct fish *g, u32 *fb, unsigned stride) {
    canvas c = { fb, stride };
    if (g->state == ST_TITLE) {
        title_screen(c, g);
        text_c(c, WIDTH / 2, HEIGHT - 10, "V" FISH_VERSION, 1, 0xa8c8e0);   /* testers report this; clear of the round corners */
        return;
    }
    if (g->state == ST_OPTIONS) { options_screen(c, g); return; }
    if (g->state == ST_SHOP) { shop_screen(c, g); return; }
    if (g->state == ST_TRAVEL) { travel_screen(c, g); return; }
    if (g->state == ST_DEX) { dex_screen(c, g); return; }
    if (g->state == ST_BOX) { box_screen(c, g); return; }
    if (g->state == ST_DAILY) { daily_screen(c, g); return; }
    const struct fish *v = g;
    int st = g->state == ST_PAUSE ? g->back_state : g->state;

    blit(c, scene_lit(g));
    sparkles(c, g->frame, g->scene);
    chum_cloud(c, g);
    for (int i = 0; i < MAX_SHADOWS; i++) draw_shadow(c, &v->sh[i], g->frame);
    draw_ripples(c, g);
    legend_shimmer(c, g);

    float tx, ty;
    struct fish tmp_state;  /* rod_tip reads state; use the underlying one while paused */
    const struct fish *rs = g;
    if (g->state == ST_PAUSE) { tmp_state = *g; tmp_state.state = st; rs = &tmp_state; }
    rod_tip(rs, &tx, &ty);

    if (st == ST_AIM) {
        float ax, ay;
        fish_aim_point(g, &ax, &ay);
        if (g->aim_step == 0) {     /* setting the distance: a dashed line across the water */
            for (int x = WATER_X0 + 4; x < WATER_X1 - 4; x += 8)    /* marching yellow dashes, unlike the water's white streaks */
                if (((x / 8) + g->frame / 4) % 2) {
                    line(c, x, iround(ay) - 1, x + 5, iround(ay) - 1, 0x3a2a10, 140);
                    line(c, x, iround(ay), x + 5, iround(ay), 0xffe070, 240);
                    line(c, x, iround(ay) + 1, x + 5, iround(ay) + 1, 0xe8b840, 240);
                }
            for (int k = 0; k < 2; k++) {   /* up/down arrows */
                int yy = iround(ay) + (k ? 13 : -13), d = k ? 1 : -1;
                for (int i = 0; i < 5; i++) line(c, iround(ax) - 4 + i, yy + d * i, iround(ax) + 4 - i, yy + d * i, 0xffe070, 240);
            }
        } else {                    /* sliding left/right */
            for (int k = 0; k < 2; k++) {
                int xx = iround(ax) + (k ? 15 : -15), d = k ? 1 : -1;
                for (int i = 0; i < 5; i++) line(c, xx + d * i, iround(ay) - 4 + i, xx + d * i, iround(ay) + 4 - i, 0xffe070, 240);
            }
        }
        if (g->aim_snap >= 0 && g->sh[g->aim_snap].mode != SH_EMPTY) {   /* the fish under the cursor */
            const struct shadow *s = &g->sh[g->aim_snap];
            int p2 = (g->frame / 3) % 6;
            ring(c, s->x, s->y, 16 + p2, 8 + p2 * 0.5f, 0xffe070, 160);
        }
        /* dotted arc preview */
        for (int i = 1; i < 14; i++) {
            float t = i / 14.0f;
            float x = tx + (ax - tx) * t, y = ty + (ay - ty) * t - sin_0pi(PI * t) * 46;
            if ((i + g->frame / 3) % 2) ellipse(c, x, y, 1.5f, 1.5f, 0xffffff, 200);
        }
        int p = (g->frame / 2) % 10;
        ring(c, ax, ay, 9 + p * 0.3f, 4 + p * 0.15f, 0xffffff, 220);
        ring(c, ax, ay, 4, 2, 0xffe070, 240);
        line(c, iround(ax), iround(ay) - 10, iround(ax), iround(ay) - 5, 0xffffff, 230);
    }
    int line_out = st == ST_CAST || st == ST_WAIT || st == ST_BITE || st == ST_FIGHT;
    if (st == ST_CAST) {
        float t = g->state_t / 16.0f;
        float x = tx + (g->cast_x - tx) * t, y = ty + (g->cast_y - ty) * t - sin_0pi(PI * t) * 60;
        draw_line(c, tx, ty, x, y, 1);
        draw_bobber(c, x, y - 4, 0, 0, gear_table[GEAR_BOBBER][g->gear[GEAR_BOBBER]].color);
    } else if (line_out) {
        int taut = st == ST_FIGHT || st == ST_BITE;
        draw_line(c, tx, ty, g->bob_x, g->bob_y, taut);
        if (st == ST_FIGHT) {
            /* splashing fish */
            for (int k = 0; k < 5; k++) {
                float a = g->frame * 0.6f + k * 1.3f;
                float sx = g->bob_x + fcos(a) * (5 + k), sy = g->bob_y - 2 - absi((int)(fsin(a * 1.7f) * 6));
                ellipse(c, sx, sy, 1.2f, 1.2f, 0xffffff, 220);
            }
            ellipse(c, g->bob_x, g->bob_y + 1, 7, 2.5f, 0xffffff, 120);
            if (g->qte == QTE_JUMP) {     /* it leaps clear of the water: still only a silhouette */
                const struct sprite_asset *spr = species_table[g->sh[g->hooked].species].sprite;
                float k = (float)g->qte_t / (g->qte_len > 0 ? g->qte_len : 1);
                if (k > 1) k = 1;
                float hy = g->bob_y - 6 - sin_0pi(PI * k) * 46;
                sprite_fit(c, spr, iround(g->bob_x + (k - 0.5f) * 30), iround(hy), 70, 34, 2, k > 0.5f, 0x0e2a40);
                if (k < 0.2f || k > 0.85f) ring(c, g->bob_x, g->bob_y + 1, 10 + k * 6, 4, 0xffffff, 200);
            }
        } else {
            float jig = g->fx.jiggle_t > 0 ? (g->fx.jiggle_t % 4 < 2 ? 1.5f : -1.5f) : 0;
            draw_bobber(c, g->bob_x + jig, g->bob_y, g->dip, g->frame, gear_table[GEAR_BOBBER][g->gear[GEAR_BOBBER]].color);
        }
        if (st == ST_BITE) {
            int bx = iround(g->bob_x), by = iround(g->bob_y) - 34;
            int jump = g->state_t < 4 ? (4 - g->state_t) * 3 : 0;
            panel(c, bx - 10, by - jump, 20, 24, 0xffffff, 0x2a1418);
            text_raw(c, bx - 4, by + 3 - jump, "!", 2, 0xe2463a);
        }
    }
    if (st == ST_LANDING) landing(c, g, tx, ty);
    if (st == ST_ESCAPED && g->fx.snap_t > 0) {   /* the snapped line whips back towards the rod and falls slack */
        float k = (24 - g->fx.snap_t) / 24.0f, amp = 12 * (1 - k);
        float ex = tx + (g->bob_x - tx) * (1 - 0.6f * k), ey = ty + (g->bob_y - ty) * (1 - 0.6f * k) + 20 * k;
        float px = tx, py = ty;
        for (int j = 1; j <= 20; j++) {
            float u = j / 20.0f;
            float x = tx + (ex - tx) * u + fsin(u * 12 + k * 20) * amp * u;
            float y = ty + (ey - ty) * u + sin_0pi(PI * u) * (14 + 30 * k) + fcos(u * 9 + k * 16) * amp * 0.5f * u;
            line(c, iround(px), iround(py), iround(x), iround(y), 0xf0f6ff, 140 + 4 * g->fx.snap_t);
            px = x; py = y;
        }
    }
    if (st == ST_ESCAPED && g->fx.bent_t > 0 && (g->fx.bent_t / 3) % 2) {   /* the bent hook glints */
        float hx = g->bob_x, hy = g->bob_y - 10;
        thick(c, hx, hy - 6, hx, hy + 2, 1.2f, 0xfff0a0);
        thick(c, hx, hy + 2, hx + 6, hy - 1, 1.2f, 0xfff0a0);
        star_shape(c, hx + 6, hy - 2, 4, 0xffffff, 230);
    }
    fx_world(c, g);
    draw_rod(c, rs, tx, ty);
    hud(c, g);
    if (st == ST_FIGHT) { draw_meter(c, g); qte_panel(c, g); }

    if ((st == ST_WAIT || st == ST_BITE) && g->state != ST_PAUSE) depth_gauge(c, g);   /* over the reeds */
    if (g->state != ST_PAUSE) switch (st) {
    case ST_AIM:
        if (g->hints) hint(c, g->aim_step == 0 ? "TURN: HOW FAR - CENTRE: SET" : "TURN: LEFT/RIGHT - CENTRE: CAST", 1, 0xffffff, 292);
        break;
    case ST_WAIT:
        if (g->hints || g->wait_t > 600) hint(c, g->hooked >= 0 ? "STEADY... WAIT FOR THE BITE" : g->wait_t > 600 ? "NO BITES? TRY ANOTHER DEPTH, HOOK OR BAIT" : "TURN: DEPTH - CENTRE: REEL IN", 1, 0xffffff, 292);
        break;
    case ST_BITE: hint(c, "NOW! PRESS CENTRE!", 2, 0xffe070, 284); break;
    case ST_FIGHT:
        if (g->hints && !g->qte) hint(c, g->in_bar ? "KEEP IT IN THE GREEN!" : "TURN CLOCKWISE TO REEL UP", 1, g->in_bar ? 0xb8ffa0 : 0xffffff, 292);
        break;
    case ST_CAUGHT: catch_card(c, g); break;
    case ST_ESCAPED: escaped_banner(c, g); break;
    default: break;
    }
    if (g->state == ST_PAUSE) pause_menu(c, g);
    else if (g->music_toast_t > 0) {
        const char *m = "MUSIC IS BACK - JINGLES STILL PLAY";
        int w = text_w(m, 1) + 20;
        panel(c, (WIDTH - w) / 2, 26, w, 20, 0x1f4a2a, 0x8ae070);
        text_c(c, WIDTH / 2, 32, m, 1, 0xffffff);
    } else if (g->dex_toast >= 0 && g->dex_toast_t > 0) dex_toast(c, g);
    else daily_toast(c, g);
}

/* The Q2's display controller (Ingenic X2000) reads a pixel's top byte as
 * alpha: 0 shows black. Everything above draws plain 0xRRGGBB, so the frame is
 * made opaque in one pass at the end (as QUIIZ, 2048 and Arcade do). */
static void shift_frame(u32 *fb, unsigned stride, int dx, int dy) {
    /* stored rotated: fb[x * stride + HEIGHT-1-y]; the edges repeat */
    for (int k = 0; dx && k < WIDTH; k++) {          /* columns, each read before it is overwritten */
        int x = dx > 0 ? WIDTH - 1 - k : k, sx = clampi(x - dx, 0, WIDTH - 1);
        u32 *d = fb + (unsigned)x * stride, *src = fb + (unsigned)sx * stride;
        for (int i = 0; i < HEIGHT; i++) d[i] = src[i];
    }
    if (dy) for (int x = 0; x < WIDTH; x++) {
        u32 *col = fb + (unsigned)x * stride;              /* index HEIGHT-1-y: a move down is towards index 0 */
        if (dy > 0) { for (int i = 0; i < HEIGHT - dy; i++) col[i] = col[i + dy]; }
        else { for (int i = HEIGHT - 1; i >= -dy; i--) col[i] = col[i + dy]; }
    }
}

void fish_render(const struct fish *g, u32 *fb, unsigned stride) {
    draw_frame(g, fb, stride);
    canvas c = { fb, stride };
    if (g->fx.shake_t > 0 && g->state != ST_PAUSE) {
        static const signed char px[8] = { 1, -1, 1, 0, -1, 1, -1, 0 }, py[8] = { 0, 1, -1, 1, 0, -1, 1, -1 };
        int k = g->fx.shake_t % 8, a = g->fx.shake_amp * (g->fx.shake_t > 4 ? 4 : g->fx.shake_t) / 4;
        shift_frame(fb, stride, px[k] * a, py[k] * a);
    }
    fx_top(c, g);
    if (g->fx.flash_t > 0) {
        int t = g->fx.flash_t * 8; if (t > 110) t = 110;
        for (int x = 0; x < WIDTH; x++) {
            u32 *row = fb + (unsigned)x * stride;
            for (int y = 0; y < HEIGHT; y++) row[y] = mixc(row[y], g->fx.flash_col, t);
        }
    }
    for (int x = 0; x < WIDTH; x++) {
        u32 *row = fb + (unsigned)x * stride;
        for (int y = 0; y < HEIGHT; y++) row[y] |= 0xff000000u;
    }
}
