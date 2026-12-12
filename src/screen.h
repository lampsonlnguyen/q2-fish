#pragma once
#include "game.h"
enum { WIDTH = 375, HEIGHT = 320, TW = 34, TH = 38 };
struct rect {
    int x, y, w, h;
};
static inline struct rect tile_rect(int i)
{
    int top = i >= BASE;
    int col = top ? 2 + i % 6 : i % 10, row = top ? 2 + (i - BASE) / 6 : i / 10;
    return (struct rect){17 + TW * col - 5 * top, 42 + TH * row - 6 * top, TW, TH};
}
static inline int options(enum mode m) { return m == MENU ? 6 : 2; }
static inline struct rect option_rect(enum mode m, int i)
{
    return (struct rect){90, (m == MENU ? 58 : 134) + i * 39, 195, 36};
}
int app_input(struct app *, const char *);
void render(const struct app *, u32 *, unsigned);
