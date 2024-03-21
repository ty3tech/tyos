#pragma once

#include "t3/core.h"
#include "t3/music.h"
#include "t3/time.h"
#include "t3/sn76489.h"

typedef struct {
    float freq;
    float volume;
    ticks_t start;
} tone_sound_t;

typedef struct {
    music_note_t *music_note;
    float freq_adj;
    float volume;
    ticks_t note_start;
} note_sound_t;

typedef struct {
    sn76489_noise_t type;
    sn76489_shift_t rate;
    float volume;
} sn76489_noise_sound_t;

typedef struct {
    note_sound_t note;
    sn76489_noise_sound_t noise;
    tone_sound_t tone;
    ticks_t sound_start;
} sound_t;


sound_t *sound_create();
sound_t *sound_init(sound_t *self);
void sound_change_note(sound_t *self, music_note_t *note);
void sound_change_tone(sound_t *self, freq_base_t freq);
bool note_sound_is_active(note_sound_t *note_sound);
float note_sound_freq(note_sound_t *note_sound);
bool tone_sound_is_active(tone_sound_t *tone_sound);
bool noise_sound_is_active(sn76489_noise_sound_t *noise);
bool sound_has_freq(sound_t *self);
float sound_get_freq(sound_t *self);
