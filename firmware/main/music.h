#pragma once
#include "buddy.h"
#include <stdio.h>
#define LIMIT 512
typedef struct {
    int band[16], level, bass, hit, peak, blocks, beats;
} Sound;
typedef struct {
    char *path, *title, *artist, *album;
    uint32_t start, art, length, hash;
    bool favorite, wav;
} Track;
enum { LIVE, START, SEARCH, RESULTS, HELP, FACES, FULL, COLORS };
typedef struct {
    Sound audio;
    int choice, return_screen, fx, zoom, glow;
    bool clip, sample;
    int period_ms, beat_age, beat_count, beat_phase, locked, phrase;
    int kick_ms, side, seeking, target, motion, menu, ms, theme, led, scene, screen, pose, jump, volume,
        brightness, pose_ms;
    bool sd, codec, keyboard, light, paused, playing, cover, shuffle;
    int repeat, seconds, total, current, count, sel, hits, mode, queued, frames, elapsed, peakbeat;
    int index[LIMIT];
    char query[48], notice[36];
    uint16_t art[84 * 84], accent;
} Studio;
extern Studio ui;
extern Track tracks[LIMIT];
enum { COLOR_COUNT = 100, FROM_ART = 100 };
uint16_t theme_color(const Studio *s);
const char *theme_name(int id);
void sync_stats(void);
bool sample_cover(void);
void sound_init(Studio *s);
Sound sound_read(void);
void light_update(const Studio *s);
void analyze(const int32_t *data, Sound *o);
bool pcm(const short *samples, int n, int channels, int rate, int volume);
void silence(void);
void monitor_tx(bool active);
void reset_tx_stats(void);
int tx_drops(void);
void audio_stats(void);
bool audio_ahead(void);
// Timing is expressed in milliseconds. Plain, zoom and rim keep 10 fps.
static inline int cover_effect(Studio *s) {
    int age = s->kick_ms;
    int pulse = (s->clip && s->playing && !s->paused && s->audio.beats > 0 && age >= 0 && age < 250)
                    ? 250 - age
                    : 0;
    s->glow = (s->fx == 1 || s->fx == 2) ? (pulse * 100 / 250) : 0;
    s->zoom = s->fx == 1 ? (pulse * pulse * 5 + 31250) / 62500 : 0;
    if (s->fx != 3)
        return 100;
    int period = s->period_ms > 0 ? s->period_ms : 500;
    int delay = period / 5 + 12 - pulse * 40 / 250;
    return delay < 55 ? 55 : delay > 165 ? 165 : delay;
}
void video_tick(void);
void video_stats(void);
void scan(void);
void filter(void);
bool load_cover(Track *t);
void player_init(void);
void start_track(int n, int skip);
void halt(void);
void seek_to(int sec);
void scrub_audio(bool hold);
void toggle(void);
void tick(void);
void step(int delta);
void paint(const Studio *v, int stripe, uint16_t *pixels);
void show(const char *msg);
void persist(void);
int install_demo(void);
void headset(int lift, int tint);
void sprite30(int pose, int ms, uint16_t *out);
