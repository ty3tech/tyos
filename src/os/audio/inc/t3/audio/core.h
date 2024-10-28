#pragma once


typedef enum {
    SOUND_IMPL_SN76489,
    SOUND_IMPL_UNKNOWN
} audio_impl_type_t;


typedef struct {
    audio_impl_type_t type;
    void *impl;
    sound_t *(*sound_init)(sound_t *self);
} audio_impl_t;