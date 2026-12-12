#include "screen.h"
#include "font.h"
static void fill(u32 *pixels, unsigned stride, struct rect area, u32 color)
{
    /* Logical (x, y) becomes (HEIGHT - 1 - y, x) on the portrait panel. */
    int left = HEIGHT - area.y - area.h;
    int right = HEIGHT - area.y;
    for (int x = area.x; x < area.x + area.w; ++x) {
        u32 *row = pixels + x * stride;
        for (int column = left; column < right; ++column)
            row[column] = 0xff000000u | color;
    }
}

static void text(u32 *pixels, unsigned stride, struct rect area, const char *str, u32 color)
{
    int width = 0;
    for (const char *p = str; *p; ++p)
        width += f20_adv[*p - 32];
    int x = area.x + (area.w - width) / 2;
    int y = area.y + (area.h - F20_H) / 2;
    for (; *str; ++str) {
        int glyph = *str - 32;
        int w = f20_adv[glyph];
        int glyph_offset = f20_off[glyph];
        for (int row = 0; row < F20_H; ++row) {
            for (int column = 0; column < w; ++column) {
                int bit = glyph_offset + row * w + column;
                if (f20_px[bit / 8] & (1u << (bit % 8)))
                    pixels[(x + column) * stride + (HEIGHT - 1 - y - row)] = 0xff000000u | color;
            }
        }
        x += w;
    }
}

static void decimal(char *str, u32 value)
{
    char reverse[10];
    int n = 0;
    do {
        reverse[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    while (n)
        *str++ = reverse[--n];
    *str = '\0';
}

static u32 *buffer;
static unsigned pitch;
static void box(int x, int y, int w, int h, u32 c)
{
    fill(buffer, pitch, (struct rect){x, y, w, h}, c);
}
static void round_box(int x, int y, int w, int h, u32 c)
{
    box(x + 2, y, w - 4, h, c);
    box(x, y + 2, w, h - 4, c);
    box(x + 1, y + 1, w - 2, h - 2, c);
}
static void label(int x, int y, int w, const char *s, u32 c)
{
    text(buffer, pitch, (struct rect){x, y, w, 32}, s, c);
}

enum { RED = 0xbc3137, BLUE = 0x184a84, GREEN = 0x087355, GOLD = 0xffc44e, WHITE = 0xfff8e6 };
static void pip(int x, int y, int r, u32 c)
{
    for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++) {
            int d = i * i + j * j;
            if (d <= r * r)
                box(x + i, y + j, 1, 1, d <= (r - 2) * (r - 2) ? WHITE : c);
        }
    if (r > 4)
        round_box(x - 1, y - 1, 3, 3, RED);
    else
        box(x, y, 1, 1, c);
}

static void face(int x, int y, int t)
{
    if (t > 12) {
        const char *winds[] = {"E", "S", "W", "N"};
        label(x - 15, y - 17, 30, winds[t - 13], t % 2 ? RED : BLUE);
        box(x - 6, y + 9, 13, 2, t % 2 ? RED : BLUE);
        return;
    }
    int n = (t - 1) % 6 + 1;
    if (n == 1 && t == 1) {
        pip(x, y, 10, BLUE);
        pip(x, y, 6, GREEN);
        return;
    }
    for (int i = 0; i < n; i++) {
        int dx = i % 2 ? 7 : -7, dy = i < 2 ? -9 : i < 4 ? 9 : 0;
        if (n <= 3)
            dy = i ? 8 : -8;
        if (n == 2)
            dx = i ? 5 : -5;
        if (n % 2 && i == n - 1)
            dx = dy = 0;
        int px = x + dx, py = y + dy;
        if (t <= 6)
            pip(px, py, n == 2 ? 6 : 4, (n % 2 && i == n - 1) ? RED : (dy == 0 ? GREEN : BLUE));
        else {
            u32 color = n % 2 && i == n - 1 ? RED : GREEN;
            int h = n == 1 ? 21 : n == 2 ? 12 : 8;
            box(px - 3, py - h / 2, 7, h, color);
            box(px - 4, py, 9, 2, color);
            box(px - 1, py - h / 2 + 1, 1, h - 2, WHITE);
        }
    }
}

static void tile(const struct app *a, int i)
{
    struct rect r = tile_rect(i);
    int x = r.x, y = r.y, open = free_tile(&a->game, i);
    int selected = a->selected == i, focus = a->cursor == i;
    u32 paper = open ? WHITE : 0xcbd0ba;
    round_box(x, y + 2, 33, 36, 0x072e2a);
    round_box(x, y, 33, 36, open ? 0xca974e : 0x70897b);
    round_box(x, y, 32, 33, selected ? GOLD : focus ? 0x42e3dd : paper);
    if (focus || selected)
        round_box(x + 3, y + 3, 27, 28, selected ? 0xffe69e : 0xe8fffc);
    face(x + 16, y + 16, a->game.tile[i]);
}

void render(const struct app *a, u32 *pixels, unsigned stride)
{
    buffer = pixels;
    pitch = stride;
    u32 bg = a->light ? 0xe6f1dd : 0x082f2e, fg = a->light ? 0x113f35 : WHITE;
    box(0, 0, WIDTH, HEIGHT, bg);
    if (a->mode != PLAY) {
        const char *menu[] = {"Resume", "Hint", "Undo", "Shuffle", "New game", "Exit"};
        const char *confirm[] = {"Cancel", "New game"};
        int pause = a->mode == MENU;
        label(0, pause ? 15 : 87, WIDTH, pause ? "Mahjong" : "Replace this game?", fg);
        for (int i = 0; i < options(a->mode); i++) {
            struct rect r = option_rect(a->mode, i);
            int active = i == a->choice;
            round_box(r.x, r.y, r.w, r.h, active ? GOLD : 0x196253);
            label(r.x, r.y + 2, r.w, (pause ? menu : confirm)[i], active ? 0x173634 : WHITE);
        }
        return;
    }
    box(0, 37, WIDTH, 239, a->light ? 0x26806b : 0x104e46);
    int n = remaining(&a->game), i, j;
    const char *title = a->save_failed            ? "Save failed"
                        : !n                      ? "Board clear"
                        : !pair(&a->game, &i, &j) ? "No pairs - shuffle"
                        : a->blocked              ? "Blocked"
                        : a->hint >= 0            ? "Hint"
                        : a->selected >= 0        ? "Find a match"
                                                  : "Mahjong";
    label(28, 3, 185, title, fg);
    char count[12];
    decimal(count, n / 2);
    label(222, 3, 43, count, fg);
    label(264, 3, 66, "pairs", fg);
    for (int k = 0; k < N; k++) {
        if (k == BASE) {
            for (int j = BASE; j < N; j++)
                if (a->game.tile[j]) {
                    struct rect r = tile_rect(j);
                    round_box(r.x - 1, r.y - 1, 38, 43, 0x073630);
                }
        }
        if (a->game.tile[k])
            tile(a, k);
    }
    if (!n) {
        label(0, 116, WIDTH, "You won!", WHITE);
        label(0, 163, WIDTH, "Tap to play again", WHITE);
    }
    label(35, 279, 93, "Hint", fg);
    label(128, 279, 119, "Undo", a->undo ? fg : 0x75978b);
    label(247, 279, 93, "Menu", fg);
}
