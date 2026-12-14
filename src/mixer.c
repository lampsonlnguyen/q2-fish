/* The sound worker's mixer: effects from WAV files, the soundtrack streamed
 * from WAV files, both mixed to 44.1 kHz stereo. No ALSA here, so the host
 * tests run it (tests/check.c); sfx_worker.c feeds it and plays its output.
 *
 *   effects   up to VOICES at once; a repeat within 50 ms restarts rather
 *             than stacks; files load on first use (all at once with preload)
 *   jingles   (sfx_is_jingle) queue and play one after another, so a catch
 *             fanfare and a new-record fanfare don't play over each other
 *   music     WIRE_MUSIC | track: the old track fades out as the new one
 *             fades in (0.4 s); each track carries on from where it was left,
 *             loops at its end, and dips under a jingle */
#define _GNU_SOURCE
#include "mixer.h"
#include "sfx.h"
#include "wav.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { VOICES = 8, QUEUE = 8, CHUNK = 1024 };
#define MUSIC_LEVEL 0.5f      /* the soundtrack sits under the effects */
#define DUCK 0.3f             /* and lower still under a jingle */
#define FADE_FRAMES (0.4f * SFX_RATE)

static char dir[256];
static struct fx { short *pcm; long frames; int ch, tried; } fx[SFX_COUNT];
static struct voice { int id; long pos; } voice[VOICES];
static unsigned char queue[QUEUE];
static int queued, jingle_voice = -1;

struct stream {
    struct wav w;
    int track, open;
    float buf[2 * (CHUNK + 1)];
    int have;
    double frac, step;
    float gain, target;
};
static struct stream music[2];       /* [0] the one playing, [1] the one fading out */
static long track_pos[MUS_COUNT];
static float duck = 1, gain = 1;
static int mono, swap;

static void load(int id) {
    if (id <= 0 || id >= SFX_COUNT || fx[id].tried) return;
    fx[id].tried = 1;
    char path[512];
    snprintf(path, sizeof path, "%ssfx/%s.wav", dir, sfx_files[id]);
    short *pcm;
    int ch;
    long n = wav_load(path, SFX_RATE, &pcm, &ch);
    if (n > 0) { fx[id].pcm = pcm; fx[id].frames = n; fx[id].ch = ch; }
}

void mixer_init(const char *sound_dir, int preload) {
    snprintf(dir, sizeof dir, "%s", sound_dir);
    if (preload) for (int id = 1; id < SFX_COUNT; id++) load(id);
}

void mixer_settings(float volume, int mono_, int swap_) { gain = volume; mono = mono_; swap = swap_; }

int mixer_loaded(int id) { return id > 0 && id < SFX_COUNT && fx[id].pcm ? (int)fx[id].frames : 0; }

static int start_voice(int id) {
    load(id);
    if (!fx[id].pcm) return -1;
    int slot = 0;
    for (int i = 0; i < VOICES; i++) {
        if (voice[i].id == id && voice[i].pos < SFX_RATE / 20) { slot = i; break; }   /* restart a repeat */
        if (!voice[i].id) { slot = i; break; }
        if (i != jingle_voice && (slot == jingle_voice || voice[i].pos > voice[slot].pos)) slot = i;   /* else the oldest */
    }
    if (slot == jingle_voice) jingle_voice = -1;
    voice[slot].id = id;
    voice[slot].pos = 0;
    return slot;
}

static void stream_close(struct stream *s) {
    if (s->open) {
        long at = s->w.pos - (s->have - (long)s->frac);
        track_pos[s->track] = at > 0 && at < s->w.frames ? at : 0;
        wav_close(&s->w);
    }
    s->open = 0;
}

static void play_music(int track) {
    if (track < 0 || track >= MUS_COUNT) track = MUS_NONE;
    if (music[0].open && music[0].track == track) { music[0].target = 1; return; }
    stream_close(&music[1]);
    music[1] = music[0];                                  /* fades out */
    music[1].target = 0;
    music[0].open = 0;
    if (track == MUS_NONE) return;
    if (music[1].open && music[1].track == track) {       /* changed its mind: bring it back */
        music[0] = music[1]; music[1].open = 0; music[0].target = 1; return;
    }
    char path[512];
    snprintf(path, sizeof path, "%smusic/%s.wav", dir, music_files[track]);
    struct stream *s = &music[0];
    if (wav_open(&s->w, path)) return;
    s->track = track; s->open = 1; s->have = 0; s->frac = 0;
    s->step = (double)s->w.rate / SFX_RATE;
    s->gain = 0; s->target = 1;
    wav_seek(&s->w, track_pos[track]);
}

void mixer_event(int byte) {
    if (byte & WIRE_MUSIC) { play_music(byte & 0x7f); return; }
    if (byte <= SFX_NONE || byte >= SFX_COUNT) return;
    if (sfx_is_jingle(byte)) {
        load(byte);
        if (!fx[byte].pcm) return;
        if (jingle_voice < 0 && !queued) jingle_voice = start_voice(byte);
        else if (queued < QUEUE) queue[queued++] = (unsigned char)byte;
        return;
    }
    start_voice(byte);
}

static int stream_frame(struct stream *s, float *l, float *r) {
    int idx = (int)s->frac;
    while (idx + 1 >= s->have) {
        if (s->have > 0) {
            s->buf[0] = s->buf[2 * (s->have - 1)];
            s->buf[1] = s->buf[2 * (s->have - 1) + 1];
            s->frac -= s->have - 1;
            s->have = 1;
        }
        int got = wav_read(&s->w, s->buf + 2 * s->have, CHUNK);
        if (!got) { wav_seek(&s->w, 0); got = wav_read(&s->w, s->buf + 2 * s->have, CHUNK); }   /* loop */
        if (!got) return 0;
        s->have += got;
        idx = (int)s->frac;
    }
    float t = (float)(s->frac - idx);
    *l = s->buf[2 * idx] * (1 - t) + s->buf[2 * idx + 2] * t;
    *r = s->buf[2 * idx + 1] * (1 - t) + s->buf[2 * idx + 3] * t;
    s->frac += s->step;
    return 1;
}

int mixer_busy(void) {
    if (queued || jingle_voice >= 0) return 1;
    for (int i = 0; i < VOICES; i++) if (voice[i].id) return 1;
    return 0;
}

void mixer_render(short *out, int frames) {
    const float fade = 1.0f / FADE_FRAMES;
    for (int f = 0; f < frames; f++) {
        float l = 0, r = 0;
        for (int i = 0; i < VOICES; i++) {
            struct voice *v = &voice[i];
            if (!v->id) continue;
            const struct fx *e = &fx[v->id];
            if (e->ch == 2) { l += e->pcm[2 * v->pos] / 32768.0f; r += e->pcm[2 * v->pos + 1] / 32768.0f; }
            else { float s = e->pcm[v->pos] / 32768.0f; l += s; r += s; }
            if (++v->pos >= e->frames) {
                v->id = 0;
                if (i == jingle_voice) {
                    jingle_voice = -1;
                    if (queued) {                         /* the next jingle */
                        int next = queue[0];
                        memmove(queue, queue + 1, (size_t)--queued);
                        jingle_voice = start_voice(next);
                    }
                }
            }
        }
        float want = jingle_voice >= 0 ? DUCK : 1;
        duck += (want - duck) * (want < duck ? 0.0005f : 0.00005f);   /* dip fast, come back slowly */
        for (int k = 0; k < 2; k++) {
            struct stream *s = &music[k];
            if (!s->open) continue;
            float ml, mr;
            if (!stream_frame(s, &ml, &mr)) { stream_close(s); continue; }
            s->gain += s->gain < s->target ? fade : s->gain > s->target ? -fade : 0;
            if (s->gain > 1) s->gain = 1;
            if (s->gain <= 0 && s->target == 0) { s->gain = 0; stream_close(s); continue; }
            float g = s->gain * MUSIC_LEVEL * duck;
            l += ml * g; r += mr * g;
        }
        if (mono) { float m = (l + r) * 0.5f; l = r = m; }
        if (swap) { float t = l; l = r; r = t; }
        float o[2] = { l * gain, r * gain };
        for (int c = 0; c < 2; c++) {
            float x = o[c];
            if (x > 0.75f) x = 0.75f + (x - 0.75f) / (1 + (x - 0.75f) * 4);       /* soft knee */
            if (x < -0.75f) x = -0.75f + (x + 0.75f) / (1 - (x + 0.75f) * 4);
            if (x > 0.999f) x = 0.999f;
            if (x < -0.999f) x = -0.999f;
            out[2 * f + c] = (short)(x * 32767);
        }
    }
}

int mixer_music_track(void) { return music[0].open ? music[0].track : MUS_NONE; }
