#pragma once

#include "t3/core.h"
#include "t3/music.h"
#include "t3/sound.h"
#include "t3/playback.h"

typedef struct {
    sound_t *sound;
    uint8_t octave;
    note_rhythm_t rhythm;
    float duration;
    float elapsed;
} song_generator_channel_t;

typedef struct {
    playback_source_t base;
    song_generator_channel_t *channels;
    uint8_t channel_count;
    music_scale_t *scale;
} song_generator_t;