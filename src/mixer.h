#pragma once
/* The sound worker's mixer (mixer.c): effects and the soundtrack, from the
 * WAV files in sound_dir ("…/sound/": sfx/NAME.wav, music/NAME.wav). */
void mixer_init(const char *sound_dir, int preload);
void mixer_settings(float volume, int mono, int swap);
void mixer_event(int byte);                    /* one byte from the game (sfx.h) */
void mixer_render(short *stereo, int frames);  /* 44.1 kHz */
int mixer_busy(void);                          /* an effect or a jingle playing or queued */
int mixer_loaded(int id);                      /* frames of an effect once loaded, else 0 */
int mixer_music_track(void);
