#pragma once
typedef unsigned int u32;
enum { COLS = 10, BASE = 60, N = 72, TYPES = 16 };
struct game {
    unsigned char tile[N];
};
enum mode { PLAY, MENU, CONFIRM, EXIT };
struct app {
    struct game game, backup;
    u32 rng;
    enum mode mode;
    int light, save_failed, undo, cursor, selected, hint, choice, wheel, tx, ty, touching, blocked;
};
int valid(const struct game *);
int free_tile(const struct game *, int);
int pair(const struct game *, int *, int *);
int remaining(const struct game *);
void deal(struct app *, int);
void reset_focus(struct app *);
