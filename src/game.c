#include "game.h"

static int corner(int i) { return (i < 10 || (i >= 50 && i < 60)) && (i % 10 < 2 || i % 10 > 7); }

int valid(const struct game *g)
{
    int counts[TYPES + 1] = {0};
    for (int i = 0; i < N; i++) {
        int t = g->tile[i];
        if (!t)
            continue;
        if (t > TYPES || corner(i) || ++counts[t] > 4)
            return 0;
        if (i >= BASE && !g->tile[22 + (i - BASE) / 6 * 10 + (i - BASE) % 6])
            return 0;
    }
    for (int t = 1; t <= TYPES; t++)
        if (counts[t] % 2)
            return 0;
    return 1;
}

int free_tile(const struct game *g, int i)
{
    if (i < 0 || i >= N || !g->tile[i])
        return 0;
    int width = i < BASE ? 10 : 6, col = i % width;
    if (i >= 22 && i <= 37 && col >= 2 && col <= 7 && g->tile[BASE + (i / 10 - 2) * 6 + col - 2])
        return 0;
    return !col || col == width - 1 || !g->tile[i - 1] || !g->tile[i + 1];
}

int remaining(const struct game *g)
{
    int count = 0;
    for (int i = 0; i < N; i++)
        count += !!g->tile[i];
    return count;
}

int pair(const struct game *g, int *a, int *b)
{
    int seen[TYPES + 1] = {0};
    for (int i = N - 1; i >= 0; i--) {
        if (!free_tile(g, i))
            continue;
        int t = g->tile[i];
        if (seen[t]) {
            *a = seen[t] - 1;
            *b = i;
            return 1;
        }
        seen[t] = i + 1;
    }
    return 0;
}

static int random_index(struct app *a, int n)
{
    a->rng = a->rng * 1664525u + 1013904223u;
    return (a->rng >> 8) % n;
}

void reset_focus(struct app *a)
{
    a->selected = a->hint = -1;
    a->blocked = 0;
    a->cursor = N - 1;
    while (a->cursor >= 0 && !free_tile(&a->game, a->cursor))
        a->cursor--;
}

// Assign faces along a legal removal path. Clear the raised layer first,
// so the last two tiles can never be stacked on top of one another.
void deal(struct app *a, int fresh)
{
    struct game mask = a->game;
    int bag[32], n = 0, counts[TYPES + 1] = {0};
    for (int i = 0; i < N; i++) {
        if (fresh)
            mask.tile[i] = !corner(i);
        else if (mask.tile[i])
            counts[mask.tile[i]]++;
    }
    for (int t = 1; t <= TYPES; t++)
        for (int k = 0; k < (fresh ? 4 : counts[t]); k += 2)
            bag[n++] = t;
    while (n) {
        int list[N], len = 0;
        for (int i = N - 1; i >= 0; i--) {
            if (i == BASE - 1 && len >= 2)
                break;
            if (free_tile(&mask, i))
                list[len++] = i;
        }
        int j = random_index(a, n), face = bag[j];
        bag[j] = bag[--n];
        for (int k = 0; k < 2; k++) {
            int pick = list[0] >= BASE && list[len - 1] < BASE && k == 0 ? 0 : random_index(a, len);
            int i = list[pick];
            list[pick] = list[--len];
            mask.tile[i] = 0;
            a->game.tile[i] = face;
        }
    }
    reset_focus(a);
    a->undo = 0;
}
