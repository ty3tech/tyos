#pragma once

#include "t3/core.h"
#include "t3/audio/music.h"
#include "t3/audio/sound.h"
#include "t3/audio/playback.h"

// TODO: assuming this could eventually exist without requiring RAND,
// but as of now it only exists to generate random scales and sequences.
#if OS_CAPS(AUDIO_SONG)


#define SCALE_NOTE_LENGTH EIGHTH_NOTE

#if OS_CAPS(CORE_EVENTS)
typedef enum {
    MUSIC_GENERATOR_NOTE_CHANGED,
    MUSIC_GENERATOR_SCALE_CHANGED,
    MUSIC_GENERATOR_RHYTHM_CHANGED,
} music_generator_events_t;
#endif

typedef struct {
    inst_num_t ch_num;
    sound_t *sound;
    uint8_t octave;
    note_rhythm_t rhythm;
    ticks_t note_end;
    ticks_t duration;
    ticks_t elapsed;
    void *state;
} music_generator_channel_t;

typedef struct {
    playback_source_t base;
    music_meta_t *meta;
    music_generator_channel_t *channels;
    uint8_t channel_count;
    music_scale_t *scale;
    void *state;
#if OS_CAPS(CORE_EVENTS)
    event_manager_t events;
#endif
} music_generator_t;


#if HAL_CAPS(RAND)
#if OS_CAPS(CORE_RAND)

music_generator_t *song_generator_create(music_meta_t *meta, uint8_t channel_count);
music_generator_t *song_generator_init(music_generator_t *self, music_meta_t *meta, uint8_t channel_count);
music_generator_t *scale_generator_create(music_meta_t *meta, uint8_t channel_count);
music_generator_t *scale_generator_init(music_generator_t *self, music_meta_t *meta, uint8_t channel_count);

#endif
#endif

#endif