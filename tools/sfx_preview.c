/* Render every sound effect to WAV for listening: sfx_preview OUTDIR
 * Writes one file per effect and all-effects.wav (each one, then a pause). */
#include "sfx.h"
#include <stdio.h>
#include <string.h>

static const char *names[SFX_COUNT] = { "", "cast", "plop", "nibble", "bite", "strike", "reel", "challenge",
    "perfect", "good", "miss", "snap", "splash", "catch", "new-species", "mythic", "escape", "coin",
    "menu-move", "menu-select", "menu-back", "daily-done" };

static void wav(const char *path, const short *pcm, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    unsigned data = (unsigned)n * 2, riff = 36 + data, rate = SFX_RATE, byterate = SFX_RATE * 2, fmt = 16;
    unsigned short pcmfmt = 1, ch = 1, align = 2, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f);
    fwrite(&pcmfmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&byterate, 4, 1, f);
    fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(pcm, 2, (size_t)n, f);
    fclose(f);
}

int main(int argc, char **argv) {
    static short one[SFX_RATE * 2], all[SFX_RATE * 60];
    int total = 0;
    const char *dir = argc > 1 ? argv[1] : ".";
    for (int id = 1; id < SFX_COUNT; id++) {
        int n = sfx_render(id, one, SFX_RATE * 2);
        char path[512];
        snprintf(path, sizeof path, "%s/%02d-%s.wav", dir, id, names[id]);
        wav(path, one, n);
        int peak = 0;
        for (int i = 0; i < n; i++) { int a = one[i] < 0 ? -one[i] : one[i]; if (a > peak) peak = a; }
        printf("%-12s %5d ms  peak %5d\n", names[id], n * 1000 / SFX_RATE, peak);
        if (total + n + SFX_RATE / 2 < (int)(sizeof all / sizeof all[0])) {
            memcpy(all + total, one, (size_t)n * 2);
            total += n + SFX_RATE * 2 / 5;
        }
    }
    char path[512];
    snprintf(path, sizeof path, "%s/all-effects.wav", dir);
    wav(path, all, total);
    return 0;
}
