#pragma once

#include "t3/core.h"
#include "t3/core/log.h"
#include "t3/math.h"
#include "t3/audio/music.h"
#include "t3/audio/playback.h"
#include "t3/io/controls.h"


#if OS_CAPS(AUDIO_EFFECTS)


typedef struct {
    bool was_on;
    music_note_t *prev_note;
    freq_base_t prev_freq;
    ticks_t prev_note_start;
    ticks_t prev_freq_start;
    float release_remain;
    plot_t on_plot;
    plot_t off_plot;
} envelope_state_t;

typedef struct {
    audio_plugin_t base;
    float attack;
    ctrl(pot, attack);
    float decay;
    ctrl(pot, decay);
    float sustain;
    ctrl_map_f sustain_ctrl;
    float release;
    ctrl_map_f release_ctrl;
    envelope_state_t state;
} envelope_plugin_t;

typedef struct {
    float elapsed;
    plot_t plot;
} chorus_state_t;

typedef struct {
    audio_plugin_t base;
    float speed;
    ctrl_map_f speed_ctrl;
    float depth;
    ctrl_map_f depth_ctrl;
    float level;
    ctrl_map_f level_ctrl;
    chorus_state_t state;
} chorus_plugin_t;

typedef struct {
    audio_plugin_t base;
    music_meta_t *meta;
    music_scale_t *scale;
} autotune_plugin_t;



//**** ENVELOPE ****//
envelope_plugin_t *envelope_create(float attack, float decay, float sustain, float release);
envelope_plugin_t *envelope_init(envelope_plugin_t *self, float attack, float decay, float sustain, float release);

//**** CHORUS ****//
chorus_plugin_t *chorus_create(float speed, float depth, float level);
chorus_plugin_t *chorus_init(chorus_plugin_t *self, float speed, float depth, float level);

//**** AUTOTUNE ****//
autotune_plugin_t *autotune_create(music_meta_t *meta);
autotune_plugin_t *autotune_init(autotune_plugin_t *self, music_meta_t *meta);


#endif