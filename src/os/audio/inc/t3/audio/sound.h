#pragma once

#include "t3/core.h"
#include "t3/audio/core.h"
#include "t3/audio/music.h"
#include "t3/core/time.h"
#include "t3/audio/sn76489.h"


#if OS_CAPS(AUDIO_SOUND)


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
    ticks_t start;
    ticks_t end;
    float volume;
    impl_t impl;
} noise_sound_t;

#if OS_CAPS(AUDIO_SN76489)
typedef struct {
    noise_sound_t *base;
    sn76489_noise_t type;
    sn76489_shift_t rate;
    float volume;
    ticks_t start;
    ticks_t end;
} sn76489_noise_sound_t;
#endif

typedef struct __sound {
    note_sound_t note;
    // TODO: make this totally abstract
#if OS_CAPS(AUDIO_SN76489)
    sn76489_noise_sound_t noise;
#else
    noise_sound_t noise;
#endif
    tone_sound_t tone;
    volume_t volume;
    ticks_t start;
    ticks_t end;
    impl_t impl;
    bool (*is_active)(struct __sound *self);
} sound_t;


sound_t *sound_create();
sound_t *sound_init(sound_t *self);
void sound_change_note(sound_t *self, music_note_t *note);
void sound_change_tone(sound_t *self, freq_base_t freq);
bool note_sound_is_active(note_sound_t *note_sound);
float note_sound_freq(note_sound_t *note_sound);
bool tone_sound_is_active(tone_sound_t *tone_sound);
bool noise_sound_is_active(noise_sound_t *noise);
bool sound_has_freq(sound_t *self);
float sound_get_freq(sound_t *self);

//**** VOLUME ****//
void volume_set(volume_t *self, float target);
void volume_adjust(volume_t *self, float rel_amt);
void volume_update(volume_t *self, stopwatch_t *clock);
float volume_get_level(volume_t *self);
volume_t *volume_init(volume_t *self, float level);

#endif