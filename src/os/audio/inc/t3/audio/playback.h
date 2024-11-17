#pragma once

#include "t3/core.h"
#include "t3/props.h"
#include "t3/core/events.h"
#include "t3/audio/core.h"
#include "t3/audio/sound.h"


#if OS_CAPS(AUDIO_PLAYBACK)


#define PLUGINS_PER_CHANNEL 6

typedef enum {
    AUDIO_PLAYER_STATE_UNINITIALIZED,
    AUDIO_PLAYER_STATE_STOPPED,
    AUDIO_PLAYER_STATE_PLAYING,
    AUDIO_PLAYER_STATE_PAUSED,
} audio_player_state_t;

typedef struct __audio_player audio_player_t;

typedef float(*ctrl_map_f)(void *parent, float current_value, sound_t *sound);


struct __plugin {
    bool is_enabled;
    void (*update)(struct __plugin *plugin, audio_player_t *player, sound_t *sound);
    void (*dispose)(void *impl);
    void *impl;
    prop_group_t props;
    struct __plugin *next;
    struct __plugin *prev;
};
typedef struct __plugin plugin_t;

typedef struct __playback_source {
    void *impl;
    sound_t *(*get_channel)(struct __playback_source *src, uint8_t channel);
    void (*update)(struct __playback_source *src, audio_player_t *player);
} playback_source_t;

struct __playback_channel {
    uint8_t channel;
    plugin_t **plugins;
    float volume;
    bool is_muted;
    struct __playback_channel *next;
    struct __playback_channel *prev;
    sound_t *sound;
#if OS_CAPS(IO_CONTROLS)
    ctrl_map_f volume_ctrl;
#endif
};
typedef struct __playback_channel playback_channel_t;

struct __playback_mixer {
    playback_channel_t *channels;
    playback_channel_t master;
    uint8_t channel_count;
};
typedef struct __playback_mixer playback_mixer_t;

typedef struct {
    time_base_t elapsed;
    uint32_t bar;
    uint32_t note;
    event_t *bar_changed;
    event_t *note_changed;
} playback_timeline_t;

struct __audio_player {
    stopwatch_t *clock;
    stopwatch_t *ext_clock;
    audio_player_state_t state;
    stopwatch_timer_t timer;
    playback_mixer_t mixer;
    rhythm_t rhythm;
    playback_source_t *source;
    playback_timeline_t timeline;
    audio_impl_t *audio;
    void *impl;
};


//**** CHANNEL ****//
bool channel_insert_plugin(playback_channel_t *self, plugin_t *plugin, uint8_t slot, bool overwrite);

//**** PLUGIN ****//
void plugin_init(plugin_t *self, char *name, void *impl);
void plugin_dispose(plugin_t *self);

//**** AUDIO PLAYER ****//
code_t audio_player_init(audio_player_t *self, audio_impl_t *impl, playback_source_t *source, stopwatch_t *clock);
bool audio_player_update(audio_player_t *self);
void audio_player_change_source(audio_player_t *self, playback_source_t *src);


#if OS_CAPS(AUDIO_SN76489)
//**** SN76489 PLAYER ****//
typedef struct {
    audio_player_t base;
    sn76489_t *hw;
} sn76489_player_t;


sn76489_player_t *sn76489_player_create(sn76489_t *hw, playback_source_t *source, stopwatch_t *clock);
sn76489_player_t *sn76489_player_init(sn76489_player_t *self, sn76489_t *hw, playback_source_t *source, stopwatch_t *clock);
void sn76489_player_update(sn76489_player_t *self);
#endif


#endif