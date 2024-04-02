#pragma once

#include "t3/core.h"
#include "t3/audio/music.h"
#include "t3/time.h"
#include "t3/audio/sn76489.h"

#define VOLUME_LOG_RANGE_INPUT 1096.0
#define VOLUME_LOG_RANGE_OUTPUT 7.0

typedef struct {
    float target;
    float level;
    float mix;
    float prev;
} volume_t;

typedef struct {
    float attack;
    float release;
    float threshold;
    float knee;
    float gain;
} compression_t;

typedef struct {
    float freq;
    float volume;
    ticks_t start;
    ticks_t end;
} tone_sound_t;

// TODO: does each sound node need a start/end field? or just assume the top level for all?
typedef struct {
    music_note_t *music_note;
    float freq_adj;
    float volume;
    ticks_t start;
    ticks_t end;
} note_sound_t;

typedef struct {
    sn76489_noise_t type;
    sn76489_shift_t rate;
    float volume;
    ticks_t start;
    ticks_t end;
} sn76489_noise_sound_t;

typedef struct {
    note_sound_t note;
    sn76489_noise_sound_t noise;
    tone_sound_t tone;
    volume_t volume;
    ticks_t start;
    ticks_t end;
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

//**** VOLUME ****//
void volume_set(volume_t *self, float target);
void volume_adjust(volume_t *self, float rel_amt);
void volume_update(volume_t *self, stopwatch_t *clock);
float volume_get_level(volume_t *self);
volume_t *volume_init(volume_t *self, float level);