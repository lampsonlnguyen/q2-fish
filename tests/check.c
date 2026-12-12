#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "screen.h"

static u32 fb[WIDTH][HEIGHT + 4];
static void draw(struct app *a, int export)
{
    render(a, &fb[0][0], HEIGHT + 4);
    for (int x = 0; x < WIDTH; x++)
        for (int y = HEIGHT; y < HEIGHT + 4; y++)
            assert(!fb[x][y]);
    if (export) {
        FILE *file = fopen("build/preview.ppm", "wb");
        assert(file);
        fprintf(file, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
        for (int y = 0; y < HEIGHT; y++)
            for (int x = 0; x < WIDTH; x++) {
                u32 c = fb[x][HEIGHT - 1 - y];
                fputc(c >> 16, file);
                fputc(c >> 8, file);
                fputc(c, file);
            }
        fclose(file);
    }
}
static int tap(struct app *a, int x, int y)
{
    char msg[40];
    sprintf(msg, "t d %d %d", x, y);
    app_input(a, msg);
    msg[2] = 'u';
    return app_input(a, msg);
}
static int tile(struct app *a, int i)
{
    struct rect r = tile_rect(i);
    return tap(a, r.x + 15, r.y + 15);
}
int main(void)
{
    struct app a = {.rng = 42};
    deal(&a, 1);
    draw(&a, 1);
    assert(!free_tile(&a.game, 22) && !free_tile(&a.game, 61) && free_tile(&a.game, 60));
    int old = a.cursor;
    app_input(&a, "w -13");
    assert(a.cursor != old && free_tile(&a.game, a.cursor));
    app_input(&a, "k u 218");
    assert(a.selected == a.cursor);
    tile(&a, 61);
    assert(a.blocked);
    struct game saved = a.game;
    tap(&a, 80, 293);
    assert(a.hint >= 0);
    assert(tile(&a, a.hint) && remaining(&a.game) == 62);
    assert(tap(&a, 175, 293) && !memcmp(&a.game, &saved, sizeof saved));
    app_input(&a, "k u 170");
    assert(a.mode == MENU);
    draw(&a, 0);
    tap(&a, 150, 225);
    assert(a.mode == CONFIRM);
    draw(&a, 0);
    tap(&a, 150, 150);
    assert(a.mode == MENU);
    app_input(&a, "k u 170");
    assert(a.mode == EXIT);
    a.mode = PLAY;
    for (int round = 0; round < 500; round++) {
        deal(&a, 1);
        for (int n = 64; n; n -= 2) {
            assert(valid(&a.game) && remaining(&a.game) == n);
            int i, j;
            if (!pair(&a.game, &i, &j) || n == 46) {
                deal(&a, 0);
                assert(pair(&a.game, &i, &j));
            }
            tap(&a, 90, 292);
            assert(a.selected == i && a.hint == j);
            assert(app_input(&a, "k u 218"));
        }
        assert(remaining(&a.game) == 0);
    }
    draw(&a, 0);
    assert(app_input(&a, "k u 218") && remaining(&a.game) == 64);
    a.game.tile[0] = 255;
    assert(!valid(&a.game));
    puts("500 rounds and Q2 control checks passed");
}
