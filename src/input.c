#include "screen.h"
enum { Q2_RETURN = 170, Q2_CENTRE = 218, WHEEL_STEP = 13 };

static void mode(struct app *a, enum mode m)
{
    a->mode = m;
    a->choice = a->wheel = a->touching = 0;
}

static int action(struct app *a, int choice)
{
    enum mode m = a->mode;
    mode(a, PLAY);
    if (m == CONFIRM) {
        if (!choice) {
            mode(a, MENU);
            return 0;
        }
        deal(a, 1);
        return 1;
    }
    switch (choice) {
    case 1:
        reset_focus(a);
        if (pair(&a->game, &a->selected, &a->hint))
            a->cursor = a->hint;
        break;
    case 2:
        if (a->undo) {
            a->game = a->backup;
            a->undo = 0;
            reset_focus(a);
            return 1;
        }
        break;
    case 3:
        if (remaining(&a->game)) {
            deal(a, 0);
            return 1;
        }
        break;
    case 4:
        if (!remaining(&a->game)) {
            deal(a, 1);
            return 1;
        }
        mode(a, CONFIRM);
        break;
    case 5:
        mode(a, EXIT);
        break;
    }
    return 0;
}

static int pick(struct app *a, int i)
{
    struct game *g = &a->game;
    if (!free_tile(g, i)) {
        a->blocked = 1;
        return 0;
    }
    a->blocked = 0;
    a->cursor = i;
    a->hint = -1;
    int j = a->selected;
    if (i == j)
        a->selected = -1;
    else if (j < 0 || g->tile[i] != g->tile[j])
        a->selected = i;
    else {
        a->backup = *g;
        a->undo = 1;
        g->tile[i] = g->tile[j] = 0;
        reset_focus(a);
        return 1;
    }
    return 0;
}

static int inside(struct rect r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static int tap(struct app *a, int x, int y)
{
    if (a->mode != PLAY) {
        for (int i = 0; i < options(a->mode); i++)
            if (inside(option_rect(a->mode, i), x, y))
                return action(a, i);
    } else if (y >= 274) {
        if (x < 128)
            return action(a, 1);
        if (x < 247)
            return action(a, 2);
        mode(a, MENU);
    } else if (!remaining(&a->game))
        return action(a, 4);
    else
        for (int i = N - 1; i >= 0; i--)
            if (a->game.tile[i] && inside(tile_rect(i), x, y))
                return pick(a, i);
    return 0;
}
static int number(const char **cursor)
{
    const char *p = *cursor;
    while (*p == ' ')
        ++p;
    int negative = *p == '-';
    if (negative)
        ++p;
    if (*p < '0' || *p > '9')
        return 10000;
    int value = 0;
    while (*p >= '0' && *p <= '9') {
        if (value > 999)
            return 10000;
        value = value * 10 + *p++ - '0';
    }
    *cursor = p;
    return negative ? -value : value;
}

int app_input(struct app *a, const char *s)
{
    if (!s[0] || s[1] != ' ')
        return 0;
    if (*s == 'w') {
        const char *p = s + 2;
        int v = number(&p);
        if (v > 2000 || v < -2000)
            return 0;
        a->wheel -= v;
        int steps = a->wheel / WHEEL_STEP;
        a->wheel %= WHEEL_STEP;
        int dir = steps < 0 ? -1 : 1;
        for (; steps; steps -= dir) {
            if (a->mode != PLAY) {
                int n = options(a->mode);
                a->choice = (a->choice + n + dir) % n;
            } else if (a->cursor >= 0) {
                a->blocked = 0;
                do
                    a->cursor = (a->cursor + N + dir) % N;
                while (!free_tile(&a->game, a->cursor));
            }
        }
        return 0;
    }
    if (!s[2] || s[3] != ' ')
        return 0;
    const char *p = s + 4;
    int x = number(&p);
    if (*s == 't') {
        int y = number(&p);
        if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
            a->touching = 0;
            return 0;
        }
        if (s[2] == 'd') {
            a->tx = x;
            a->ty = y;
            a->touching = 1;
        }
        if (s[2] == 'u' && a->touching) {
            a->touching = 0;
            int dx = x - a->tx, dy = y - a->ty;
            if (dx * dx + dy * dy < 400)
                return tap(a, a->tx, a->ty);
        }
    } else if (*s == 'k' && s[2] == 'u') {
        if (x == Q2_RETURN)
            mode(a, a->mode == PLAY ? MENU : a->mode == MENU ? EXIT : MENU);
        if (x == Q2_CENTRE) {
            if (a->mode != PLAY)
                return action(a, a->choice);
            if (a->cursor < 0)
                return action(a, 4);
            return pick(a, a->cursor);
        }
    }
    return 0;
}
