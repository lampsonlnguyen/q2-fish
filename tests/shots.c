/* Render representative screens to PPM for docs/screenshots. */
#include "fish.h"
#include <stdio.h>
#include <string.h>
static u32 fb[WIDTH * HEIGHT];
static const char *dir;
static void shot(const struct fish *g, const char *name) {
    fish_render(g, fb, HEIGHT);
    char path[256]; snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; y++) for (int x = 0; x < WIDTH; x++) {
        u32 c = fb[x * HEIGHT + HEIGHT - 1 - y];
        unsigned char px[3] = { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}
static void ticks(struct fish *g, int n) { while (n-- > 0) fish_tick(g); }
int main(int argc, char **argv) {
    dir = argc > 1 ? argv[1] : ".";
    struct fish g;
    render_init();
    fish_init(&g, 7);
    ticks(&g, 10); shot(&g, "1-title");
    fish_input(&g, "k d 218"); fish_input(&g, "w -60"); ticks(&g, 40); shot(&g, "2-aim");
    fish_input(&g, "k d 218"); ticks(&g, 8); shot(&g, "3-cast");
    ticks(&g, 8);
    while (g.state == ST_WAIT && !(g.hooked >= 0 && g.sh[g.hooked].mode == SH_NIBBLE)) fish_tick(&g);
    ticks(&g, 3); shot(&g, "4-nibble");
    while (g.state == ST_WAIT) fish_tick(&g);
    ticks(&g, 2); shot(&g, "5-bite");
    fish_input(&g, "k d 218"); fish_input(&g, "k u 218");
    for (int i = 0; i < 70; i++) { if (g.fish_pos > g.bar_pos + 100) fish_input(&g, "w -14"); fish_tick(&g); }
    shot(&g, "6-reel");
    g.catch_species = 4; /* show the bass card */
    while (g.state == ST_FIGHT) { if (g.fish_pos > g.bar_pos + 100 || g.bar_vel < -12) fish_input(&g, "w -14"); fish_tick(&g); }
    if (g.state == ST_LANDING) { ticks(&g, 9); shot(&g, "7a-pullup"); ticks(&g, 20); shot(&g, "7b-reveal"); ticks(&g, LAND_TICKS); }
    if (g.state == ST_CAUGHT) { ticks(&g, 24); shot(&g, "7c-caught"); }
    fish_input(&g, "k d 218"); fish_input(&g, "k u 170"); ticks(&g, 2); shot(&g, "8-pause");
    fish_input(&g, "w -34"); fish_input(&g, "k d 218");
    g.coins = 520; g.gear[GEAR_ROD] = 1; g.gear[GEAR_BOBBER] = 2; fish_input(&g, "w -34"); shot(&g, "10-shop");
    fish_input(&g, "k d 218"); ticks(&g, 3); shot(&g, "11-shop-bought");
    fish_input(&g, "k u 170"); fish_input(&g, "w -34"); fish_input(&g, "k d 218"); shot(&g, "9-options");
    return 0;
}
