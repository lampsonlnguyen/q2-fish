/* q2-fish-sfx: the sound worker. The game itself stays a static program with
 * no libc; sound needs alsa-lib, so this small program, linked against the
 * Q2's own glibc and libasound, runs beside it while the game has the sound.
 *
 *   q2-fish-sfx FD DEVICE [VOLUME]
 *   q2-fish-sfx FD mix
 *
 * FD is a socket from the game: each byte is an effect from sfx.h; the
 * worker ends when the game closes it (or dies). DEVICE and VOLUME are Q2
 * Pod's answer to the game's audio request, opened as Q2 Pod's docs
 * (internals.md, "A game with the sound") lay out: "usb" is the card
 * /proc/asound/cards lists as USB-Audio; the open is retried while the
 * player lets go of the PCM (2 s on the jack, 5 s elsewhere, plus up to 5 s
 * at set_params off the jack); on the jack the DAC's PCM mode and mute are
 * cleared after the open and the mute set again at the end; VOLUME "NN" is
 * applied as hciplayer's soft volume, "hNN" is the DAC's (unity here).
 * "mix" (Options > Sound > OVER MUSIC) is the game without the sound: the
 * music player keeps it, so the jack and a USB DAC, one stream each, are never
 * opened. Bluetooth's daemon takes a stream beside the player's, so the worker
 * opens plug:bluealsa only while effects play (and closes it after a few
 * quiet seconds), at the Q2's volume through the player's soft-volume curve
 * (PLAYSET VOLUME in /mnt/data/config.ini). No Bluetooth: effects are dropped,
 * and the open is tried again on the next effect after 3 s.
 * Every effect is mono, sent the same to both channels, so Mono Audio and
 * Swap L/R (/tmp/q2mono, /tmp/q2swap) already hold and need no work. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "sfx.h"

/* The alsa-lib calls used, declared here so the build needs only libasound.so. */
typedef struct _snd_pcm snd_pcm_t;
int snd_pcm_open(snd_pcm_t **pcm, const char *name, int stream, int mode);
int snd_pcm_set_params(snd_pcm_t *pcm, int format, int access, unsigned channels, unsigned rate,
                       int soft_resample, unsigned latency_us);
long snd_pcm_writei(snd_pcm_t *pcm, const void *buf, unsigned long frames);
int snd_pcm_recover(snd_pcm_t *pcm, int err, int silent);
int snd_pcm_drop(snd_pcm_t *pcm);
int snd_pcm_close(snd_pcm_t *pcm);
enum { PCM_PLAYBACK = 0, FORMAT_S16_LE = 2, ACCESS_RW_INTERLEAVED = 3 };

#define DAC "/dev/shanling_dac"
#define DAC_PCM 0xc0044d1bu
#define DAC_MUTE 0xc0044d1fu
enum { PERIOD = 256, VOICES = 6, POOL = SFX_RATE * 12 };

static short pool[POOL];
static int start[SFX_COUNT], length[SFX_COUNT];
static struct { int id, pos; } voice[VOICES];
static int gain = 65536;   /* 16.16 */

static void dac_set(unsigned long request, int value) {
    int fd = open(DAC, O_RDWR | O_CLOEXEC);
    if (fd >= 0) { ioctl(fd, request, &value); close(fd); }
}

/* "usb": the card /proc/asound/cards lists as "N [id]: USB-Audio - name" */
static const char *usb_device(char *out) {
    char cards[2048];
    int fd = open("/proc/asound/cards", O_RDONLY | O_CLOEXEC), n = fd >= 0 ? (int)read(fd, cards, sizeof cards - 1) : 0;
    if (fd >= 0) close(fd);
    cards[n > 0 ? n : 0] = 0;
    char *p = strstr(cards, ": USB-Audio - ");
    if (!p) return "plughw:1,0";
    while (p > cards && p[-1] != '\n') p--;
    int card = atoi(p);
    memcpy(out, "plughw:", 7);
    out[7] = (char)('0' + card % 10);
    memcpy(out + 8, ",0", 3);
    return out;
}

/* hciplayer's soft volume: 0.1 + 0.018 (v - 50) from 50 up, v * 0.002 below, 1 at 100 */
static int soft_gain(const char *volume) {
    if (!volume || !*volume || *volume == 'h') return 65536;
    int v = atoi(volume);
    if (v <= 0) return 0;
    if (v >= 100) return 65536;
    return v < 50 ? 65536 * v * 2 / 1000 : 65536 * (18 * v - 800) / 1000;
}

/* The Q2's volume, PLAYSET VOLUME in config.ini (stock's ini: [SECTION], KEY=value) */
static int q2_volume(void) {
    static char ini[16384];
    int fd = open("/mnt/data/config.ini", O_RDONLY | O_CLOEXEC), n = fd >= 0 ? (int)read(fd, ini, sizeof ini - 1) : 0;
    if (fd >= 0) close(fd);
    ini[n > 0 ? n : 0] = 0;
    char *sec = strstr(ini, "[PLAYSET]");
    if (!sec) return 50;
    for (char *line = strchr(sec, '\n'); line && line[1] && line[1] != '['; line = strchr(line + 1, '\n')) {
        char *p = line + 1;
        while (*p == ' ' || *p == '\t') p++;
        if (strncmp(p, "VOLUME", 6)) continue;
        p += 6;
        while (*p == ' ' || *p == '\t') p++;
        if (*p++ != '=') continue;
        return atoi(p);
    }
    return 50;
}

static long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000L + t.tv_nsec / 1000000;
}

static int voices_busy(void) {
    for (int i = 0; i < VOICES; i++) if (voice[i].id) return 1;
    return 0;
}

static void play(int id) {
    if (id <= 0 || id >= SFX_COUNT || !length[id]) return;
    int slot = 0;
    for (int i = 0; i < VOICES; i++) {
        if (voice[i].id == id && voice[i].pos < 2205) { slot = i; break; }   /* restart a repeat, don't stack it */
        if (!voice[i].id) { slot = i; break; }
        if (voice[i].pos > voice[slot].pos) slot = i;                        /* else steal the oldest */
    }
    voice[slot].id = id;
    voice[slot].pos = 0;
}

static void mix(short *out) {
    for (int f = 0; f < PERIOD; f++) {
        int acc = 0;
        for (int i = 0; i < VOICES; i++) {
            if (!voice[i].id) continue;
            acc += pool[start[voice[i].id] + voice[i].pos];
            if (++voice[i].pos >= length[voice[i].id]) voice[i].id = 0;
        }
        acc = (int)((long long)acc * gain >> 16);
        if (acc > 24000) acc = 24000 + (acc - 24000) / 4;     /* soft knee before clipping */
        if (acc < -24000) acc = -24000 + (acc + 24000) / 4;
        if (acc > 32767) acc = 32767;
        if (acc < -32768) acc = -32768;
        out[2 * f] = out[2 * f + 1] = (short)acc;
    }
}

static int open_bluetooth(snd_pcm_t **pcm) {
    if (snd_pcm_open(pcm, "plug:bluealsa", PCM_PLAYBACK, 0)) { *pcm = 0; return 0; }
    if (snd_pcm_set_params(*pcm, FORMAT_S16_LE, ACCESS_RW_INTERLEAVED, 2, SFX_RATE, 1, 4 * PERIOD * 1000000 / SFX_RATE)) {
        snd_pcm_close(*pcm); *pcm = 0; return 0;
    }
    char v[12];
    int vol = q2_volume(), i = 11;
    v[i] = 0;
    do { v[--i] = (char)('0' + vol % 10); vol /= 10; } while (vol && i);
    gain = soft_gain(v + i);
    return 1;
}

static int mix_over_music(int fd) {
    snd_pcm_t *pcm = 0;
    short out[PERIOD * 2];
    pid_t parent = getppid();
    long next_try = 0;
    int quiet = 0;                                 /* periods with nothing playing */
    for (unsigned pass = 0; ; pass++) {
        if (!pcm) {                                /* sleep until the game sends something */
            struct pollfd p = { fd, POLLIN, 0 };
            if (poll(&p, 1, 1000) == 0) { if (getppid() != parent) break; continue; }
        }
        unsigned char ev[64];
        long n;
        while ((n = recv(fd, ev, sizeof ev, MSG_DONTWAIT)) > 0)
            for (long i = 0; i < n; i++) play(ev[i]);
        if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) break;
        if (!(pass % 200) && getppid() != parent) break;
        if (!pcm) {
            if (!voices_busy()) continue;
            long t = now_ms();
            if (t < next_try || !open_bluetooth(&pcm)) {     /* no Bluetooth: drop these */
                if (t >= next_try) next_try = t + 3000;
                memset(voice, 0, sizeof voice);
                continue;
            }
            quiet = 0;
        }
        quiet = voices_busy() ? 0 : quiet + 1;
        if (quiet > 4 * SFX_RATE / PERIOD) {        /* 4 s quiet: let the stream go */
            snd_pcm_drop(pcm); snd_pcm_close(pcm); pcm = 0;
            continue;
        }
        mix(out);
        long w = snd_pcm_writei(pcm, out, PERIOD);
        if (w < 0 && snd_pcm_recover(pcm, (int)w, 1) < 0) {  /* headset gone */
            snd_pcm_close(pcm); pcm = 0;
            memset(voice, 0, sizeof voice);
            next_try = now_ms() + 3000;
        }
    }
    if (pcm) { snd_pcm_drop(pcm); snd_pcm_close(pcm); }
    close(fd);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) return 1;
    int fd = atoi(argv[1]);
    char usb[16];
    const char *dev = argv[2];
    if (!strcmp(dev, "usb")) dev = usb_device(usb);
    int jack = !strcmp(dev, "plughw:0,0");
    gain = soft_gain(argc > 3 ? argv[3] : 0);

    int used = 0;
    for (int id = 1; id < SFX_COUNT; id++) {
        start[id] = used;
        length[id] = sfx_render(id, pool + used, POOL - used);
        used += length[id];
    }

    if (!strcmp(argv[2], "mix")) return mix_over_music(fd);
    snd_pcm_t *pcm = 0;
    int err = -1;
    for (int i = 0; i < (jack ? 20 : 50); i++) {
        if (!(err = snd_pcm_open(&pcm, dev, PCM_PLAYBACK, 0))) break;
        pcm = 0;
        usleep(100000);
    }
    if (err) return 2;
    for (int i = 0; ; i++) {
        err = snd_pcm_set_params(pcm, FORMAT_S16_LE, ACCESS_RW_INTERLEAVED, 2, SFX_RATE, 1, 4 * PERIOD * 1000000 / SFX_RATE);
        if (err != -EBUSY || jack || i >= 49) break;
        usleep(100000);
    }
    if (err) { snd_pcm_close(pcm); return 3; }
    if (jack) { dac_set(DAC_PCM, 0); dac_set(DAC_MUTE, 0); }

    short out[PERIOD * 2];
    pid_t parent = getppid();
    for (unsigned pass = 0; ; pass++) {
        unsigned char ev[64];
        long n;
        while ((n = recv(fd, ev, sizeof ev, MSG_DONTWAIT)) > 0)
            for (long i = 0; i < n; i++) play(ev[i]);
        if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) break;   /* game closed it */
        if (!(pass % 200) && getppid() != parent) break;      /* the game died */
        mix(out);
        long w = snd_pcm_writei(pcm, out, PERIOD);             /* blocks: paces the loop */
        if (w < 0 && snd_pcm_recover(pcm, (int)w, 1) < 0) break;
    }
    snd_pcm_drop(pcm);
    snd_pcm_close(pcm);
    if (jack) dac_set(DAC_MUTE, 1);
    close(fd);
    return 0;
}
