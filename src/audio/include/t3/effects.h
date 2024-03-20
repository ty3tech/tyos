#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/music.h"
#include "t3/playback.h"

typedef struct {
    bool was_on;
    music_note_t *prev_note;
    float release_remain;
    plot_t on_plot;
    plot_t off_plot;
} envelope_state_t;

typedef struct {
    plugin_t base;
    float attack;
    float decay;
    float sustain;
    float release;
    envelope_state_t state;
} envelope_plugin_t;

typedef struct {
    float elapsed;
    plot_t plot;
} chorus_state_t;

typedef struct {
    plugin_t base;
    float speed;
    ctrl_map_f speed_ctrl;
    float depth;
    ctrl_map_f depth_ctrl;
    float level;
    ctrl_map_f level_ctrl;
    chorus_state_t state;
} chorus_plugin_t;



//**** CHORUS ****//
chorus_plugin_t *chorus_create(float speed, float depth, float level);
chorus_plugin_t *chorus_init(chorus_plugin_t *self, float speed, float depth, float level);
