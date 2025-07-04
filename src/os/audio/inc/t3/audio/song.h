#pragma once

#include "t3/core.h"
#include "t3/audio/music.h"
#include "t3/audio/sound.h"
#include "t3/audio/playback.h"
#include "t3/audio/staff.h"

// TODO: assuming this could eventually exist without requiring RAND,
// but as of now it only exists to generate random scales and sequences.
#if OS_CAPS(AUDIO_SONG)


#define SCALE_NOTE_LENGTH NOTE_DURATION_EIGHTH

#if OS_CAPS(CORE_EVENTS)
extern id32_t MUSIC_GENERATOR_NOTE_CHANGED_EVENT;
extern id32_t MUSIC_GENERATOR_SCALE_CHANGED_EVENT;
extern id32_t MUSIC_GENERATOR_RHYTHM_CHANGED_EVENT;
#endif

typedef enum {
    MUSIC_GENERATOR_MODE_SONG,
    MUSIC_GENERATOR_MODE_SCALE,
} music_generator_mode_t;

typedef struct {
    inst_num_t ch_num;
    sound_t *sound;
    uint8_t octave;
    ticks_t duration;
    ticks_t elapsed;
    linklist_t notes;
    music_staff_note_t *current_note;
    void *state;
} music_generator_channel_t;

typedef struct {
    uint8_t channel_count;
    music_staff_t *staff;
    music_meta_t *meta;
    music_scale_t *scale;
    timespan_t scale_change_interval;
    timespan_t rhythm_change_interval;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} music_generator_config_t;

typedef struct {
    playback_source_t base;
    music_staff_t *staff;
    music_generator_config_t config;
    music_generator_mode_t mode;
    music_generator_channel_t *channels;
    music_scale_t *scale;
    ticks_t next_scale_change;
    ticks_t next_rhythm_change;
    void *state;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
#endif
#if OS_CAPS(CORE_EVENTS)
    event_manager_t events;
#endif
} music_generator_t;

#define MUSIC_GENERATOR_CONFIG_DEFAULT \
    .channel_count = 1, \
    .staff = NULL, \
    .meta = NULL, \
    .scale = NULL, \
    .scale_change_interval = { .start = 0, .length = 0, .measure = TIME_MEASURE_RELATIVE }, \
    .rhythm_change_interval = { .start = 0, .length = 0, .measure = TIME_MEASURE_RELATIVE } 
#define MUSIC_GENERATOR_CONFIG(...) CONFIG(music_generator_config_t, MUSIC_GENERATOR_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


#if HAL_CAPS(RAND)
#if OS_CAPS(CORE_RAND)

music_generator_t *song_generator_create(audio_player_t *player, music_generator_config_t *config);
code_t song_generator_init(music_generator_t *self, audio_player_t *player, music_generator_config_t *config);
void song_generator_dispose(music_generator_t *self);

music_generator_t *scale_generator_create(audio_player_t *player, music_generator_config_t *config);
code_t scale_generator_init(music_generator_t *self, audio_player_t *player, music_generator_config_t *config);
void scale_generator_dispose(music_generator_t *self);

#endif
#endif

#endif