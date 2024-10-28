#pragma once


#include "t3/core.h"


#if OS_CAPS(AUDIO_CORE, CORE_TIME)

typedef struct __audio_player audio_player_t;
typedef struct __playback_source playback_source_t;
typedef struct __sound sound_t;


typedef enum {
    SOUND_IMPL_SN76489,
    SOUND_IMPL_UNKNOWN
} audio_impl_type_t;


typedef struct {
    audio_impl_type_t type;
    void *impl;
    code_t (*init_playback)(audio_player_t *player, playback_source_t *source, stopwatch_t *clock);
    code_t (*update_playback)(audio_player_t *player);
    sound_t *(*create_sound)(audio_impl_t *self);
    code_t (*init_sound)(audio_impl_t *self, sound_t *sound);
} audio_impl_t;

#endif