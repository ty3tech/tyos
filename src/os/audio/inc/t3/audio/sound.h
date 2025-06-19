#pragma once

#include "t3/core.h"
#include "t3/audio/core.h"
#include "t3/audio/music.h"
#include "t3/core/time.h"
#include "t3/props.h"


#if OS_CAPS(AUDIO_SOUND)


#define VOLUME_LOG_RANGE_INPUT 1096.0
#define VOLUME_LOG_RANGE_OUTPUT 7.0


typedef enum {
    SOUND_SOURCE_NONE,
    SOUND_SOURCE_FREQ,
    SOUND_SOURCE_NOTE,
    SOUND_SOURCE_TONE,
    SOUND_SOURCE_NOISE,
    SOUND_SOURCE_SAMPLE,
} sound_source_t;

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

// typedef struct {
//     float volume;
//     ticks_t start;
//     ticks_t end;
// } sound_t;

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
    note_rhythm_t note_rhythm;
    ticks_t start;
    ticks_t end;
} note_sound_t;

typedef struct {
    ticks_t start;
    ticks_t end;
    float volume;
    impl_t impl;
} noise_sound_t;

// TODO: separate out the implementations of sound into sub-types
typedef struct __sound {
    id32_t id;
    note_sound_t note;
    tone_sound_t tone;
    noise_sound_t noise;
    volume_t volume;
    ticks_t start;
    ticks_t end;
    impl_t impl;
    bool (*is_active)(struct __sound *self);
#if OS_CAPS(CORE_PROPS)
    prop_t volume_prop;
#endif
} sound_t;


sound_t *sound_create();
sound_t *sound_init(sound_t *self);
void sound_change_note(sound_t *self, music_note_t *note);
void sound_change_tone(sound_t *self, freq_base_t freq);
bool note_sound_is_active(note_sound_t *note_sound);
float note_sound_freq(note_sound_t *note_sound);
bool tone_sound_is_active(tone_sound_t *tone_sound);
bool noise_sound_is_active(noise_sound_t *noise);
bool sound_is_active(sound_t *self);
bool sound_has_freq(sound_t *self);
float sound_get_freq(sound_t *self);
sound_source_t sound_get_source(sound_t *self);
void sound_dispose(ptr_t sound);

//**** VOLUME ****//
void volume_set(volume_t *self, float target);
void volume_adjust(volume_t *self, float rel_amt);
void volume_update(volume_t *self, stopwatch_t *clock);
float volume_get_level(volume_t *self);
volume_t *volume_init(volume_t *self, float level);

#endif