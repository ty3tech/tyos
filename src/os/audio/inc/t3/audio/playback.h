#pragma once

#include "t3/core.h"
#include "t3/props.h"
#include "t3/core/events.h"
#include "t3/audio/core.h"
#include "t3/audio/sound.h"
#include "t3/audio/rhythm.h"


#if OS_CAPS(AUDIO_PLAYBACK)


#define PLUGINS_PER_CHANNEL 6
#define PLUGINS_PER_PLAYER 8


typedef uint8_t audio_plugin_slot_t;

#define AUDIO_PLUGIN_SLOT_NONE 0xff
#define AUDIO_PLUGIN_SLOT_ANY 0xfe
#define AUDIO_PLUGIN_SLOT_MAX 0xfd
#define AUDIO_PLUGIN_SLOT_MIN 0x00

typedef enum {
    AUDIO_PLAYER_STATE_UNINITIALIZED,
    AUDIO_PLAYER_STATE_STOPPED,
    AUDIO_PLAYER_STATE_PLAYING,
    AUDIO_PLAYER_STATE_PAUSED,
} audio_player_state_t;

typedef enum {
    PLAYBACK_CHANNEL_TYPE_AUDIO,
    PLAYBACK_CHANNEL_TYPE_AUX,
    PLAYBACK_CHANNEL_TYPE_MASTER,
} playback_channel_type_t;

extern id32_t AUDIO_PLAYER_STATE_CHANGED_EVENT;
extern id32_t AUDIO_PLAYER_RHYTHM_CHANGED_EVENT;

typedef struct __audio_player audio_player_t;
typedef struct __playback_channel playback_channel_t;
typedef struct __audio_plugin audio_plugin_t;

typedef float(*ctrl_map_f)(void *parent, float current_value, sound_t *sound);

typedef enum {
    AUDIO_PLUGIN_TYPE_NONE,
    AUDIO_PLUGIN_TYPE_EFFECT,
    AUDIO_PLUGIN_TYPE_GENERATOR,
} audio_plugin_type_t;

typedef enum {
    AUDIO_PLUGIN_SLOT_TYPE_NONE = 0,
    AUDIO_PLUGIN_SLOT_TYPE_SINGLE_CHANNEL = 1,
    AUDIO_PLUGIN_SLOT_TYPE_MULTI_CHANNEL = 2,
    AUDIO_PLUGIN_SLOT_TYPE_ALL_CHANNELS = 4,
    AUDIO_PLUGIN_SLOT_TYPE_AUDIO_PLAYER = 8,
} audio_plugin_slot_types_t;

typedef enum {
    AUDIO_PLUGIN_STATUS_UNINITIALIZED,
    AUDIO_PLUGIN_STATUS_INITIALIZED,
    AUDIO_PLUGIN_STATUS_STARTED,
    AUDIO_PLUGIN_STATUS_STOPPED,
} audio_plugin_status_t;


typedef enum {
    // multiple instances of the plugin can be created
    // and each instance will have its own state
    AUDIO_PLUGIN_PERSISTENCE_INSTANCED,
    // a single instance of the plugin exists in static memory and can not be disposed of,
    // but can be removed and re-initialized
    AUDIO_PLUGIN_PERSISTENCE_STATIC,
    // only one singleton instance of the plugin can be created and is created at runtime, 
    // so can therefore be disposed of and re-created
    AUDIO_PLUGIN_PERSISTENCE_SINGLETON
} audio_plugin_persistence_t;

typedef enum {
    // if a plugin is already in the slot, it will create a cascading shift to the next available 
    // slot for all subsequent plugins until the added plugin fits. if this causes a plugin to be
    // removed (shifted out of the channel), the insert operation will be aborted
    // and the plugin will not be added
    AUDIO_PLUGIN_INSERT_SHIFT_NON_DESTRUCTIVE,
    // if a plugin is already in the slot, it will create a cascading shift to the next available 
    // slot for all subsequent plugins until the added plugin fits. if this causes a plugin to be
    // removed (shifted out of the channel), the plugin will be removed and the new plugin
    // will be added. this is a destructive operation and will cause any plugins that are removed
    // to be disposed of.
    AUDIO_PLUGIN_INSERT_SHIFT_DESTRUCTIVE,
    // whill only add a plugin if there is no other plugin in the slot
    AUDIO_PLUGIN_INSERT_ADD,
    // will replace any existing plugin in the slot
    AUDIO_PLUGIN_INSERT_REPLACE,
} audio_plugin_insert_t;

#define INTERFACE typedef struct

INTERFACE {
    linklist_t plugins;
    audio_plugin_slot_types_t compatible_slots;
} audio_plugin_host_t;

// TODO: rename to audio_plugin_t
typedef struct __audio_plugin {
    // is the plugin enabled to actively process audio?
    const char *name;
    const char *description;
    bool is_enabled;
    audio_plugin_status_t status;
    audio_plugin_slot_types_t compatible_slots;
    audio_plugin_type_t plugin_type;
    audio_plugin_persistence_t persistence;
    // called once when the plugin is first loaded, any required resources should be allocated here
    // returns a pointer to the plugin's top-level implementation, which may be the base plugin struct
    // returns NULL if the plugin should not be loaded
    ptr_t (*init)(audio_plugin_t *plugin, audio_player_t *player);
    // called when the plugin is first added to the channel or activated for use
    code_t (*start)(audio_plugin_t *plugin);
    // called when the plugin is enabled or disabled. in either state, the plugin remains in memory and on the channel
    code_t (*enable)(audio_plugin_t *plugin, bool is_enabled);
    // called each audio frame to update the plugin
    code_t (*update)(audio_plugin_t *plugin, audio_player_t *player, sound_t *sound);
    // called when the plugin is removed from the channel or otherwise deactivated from use but should remain in memory
    code_t (*stop)(audio_plugin_t *plugin);
    // called when the plugin is no longer needed and the plugin and any related resources should be disposed of
    // returns a pointer to the plugin's implementation, which may be NULL if the plugin should not be freed from memory
    // if a ptr is returned, it should be freed by the caller
    ptr_t (*dispose)(audio_plugin_t *plugin);
    impl_t impl;
    prop_group_t props;
    audio_plugin_host_t *host;
    audio_plugin_slot_types_t slot_type;
    audio_plugin_slot_t slot;
} audio_plugin_t;

typedef struct __playback_source {
    void *impl;
    bool is_enabled;
    sound_t *(*get_channel)(struct __playback_source *src, uint8_t channel);
    void (*update)(struct __playback_source *src, audio_player_t *player);
    void (*dispose)(struct __playback_source *src);
} playback_source_t;

typedef struct __playback_channel {
    char *name;
    linklist_t plugins;
    audio_plugin_slot_types_t compatible_slots;
    uint8_t channel;
    playback_channel_type_t channel_type;
    // TODO: use linklist for plugins?
#if OS_CAPS(CORE_PROPS)
    prop_t volume_prop;
#endif
    float volume;
    bool is_muted;
    struct __playback_channel *next;
    struct __playback_channel *prev;
    sound_t *sound;
#if OS_CAPS(IO_CONTROLS)
    ctrl_map_f volume_ctrl;
#endif
} playback_channel_t;

typedef struct __playback_mixer {
    // TODO: use linklist for channels?
    playback_channel_t *channels;
    playback_channel_t master;
    uint8_t channel_count;
} playback_mixer_t;

// typedef struct {
//     time_base_t elapsed;
//     uint32_t bar;
//     uint32_t note;
//     event_t *bar_changed;
//     event_t *note_changed;
// } playback_timeline_t;

typedef struct __audio_player {
    linklist_t plugins;
    audio_plugin_slot_types_t compatible_slots;
    // TODO: don't recall why we have two clocks... need to clarify this
    stopwatch_t *clock;
    stopwatch_t *ext_clock;
    audio_player_state_t state;
    stopwatch_timer_t timer;
    playback_mixer_t mixer;
    rhythm_t rhythm;
    // type: playback_source_t
    arraylist_t sources;
    rhythmic_timeline_t timeline;
    audio_impl_t *audio;
    void *impl; // is this needed? is it meant to hold something other than the audio_impl?
    event_manager_t events;
} audio_player_t;

typedef struct {
    playback_channel_t *channels;
    uint8_t channel_count;
    stopwatch_t *clock;
    uint16_t tempo;
    rhythm_meter_t meter;
    void *impl; // is this needed? is it meant to hold something other than the audio_impl?
} audio_player_config_t;
#define AUDIO_PLAYER_CONFIG_DEFAULT \
    .clock = NULL, \
    .channels = NULL, \
    .channel_count = 0, \
    .tempo = 120, \
    .meter = {4, 4}, \
    .impl = NULL
#define AUDIO_PLAYER_CONFIG(...) CONFIG(audio_player_config_t, AUDIO_PLAYER_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


//**** CHANNEL ****//
code_t playback_channel_insert_plugin(playback_channel_t *self, audio_plugin_t *plugin, uint8_t slot, audio_plugin_insert_t insert_behavior);
code_t playback_channel_rename(playback_channel_t *self, char *name);

//**** PLUGIN ****//
void audio_plugin_init(audio_plugin_t *self, char *name, void *impl);
code_t audio_plugin_start(audio_plugin_t *self);
code_t audio_plugin_stop(audio_plugin_t *self);
code_t audio_plugin_update(audio_plugin_t *self, audio_player_t *player, sound_t *sound);
code_t audio_plugin_enable(audio_plugin_t *self, bool enabled);
code_t audio_plugin_dispose(audio_plugin_t *self);

//**** AUDIO PLAYER ****//
code_t audio_player_init(audio_player_t *self, audio_impl_t *audio_impl, audio_player_config_t *config);
code_t audio_player_update(audio_player_t *self);
code_t audio_player_insert_plugin(audio_player_t *self, audio_plugin_t *plugin, uint8_t slot, audio_plugin_insert_t insert_behavior);
code_t audio_player_remove_plugin(audio_player_t *self, audio_plugin_t *plugin);
code_t audio_player_add_source(audio_player_t *self, playback_source_t *src);
code_t audio_player_remove_source(audio_player_t *self, playback_source_t *src);
code_t audio_player_change_rhythm(audio_player_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom);
code_t audio_player_pause(audio_player_t *self, bool is_paused);
code_t audio_player_stop(audio_player_t *self);
code_t audio_player_start(audio_player_t *self);
void audio_player_dispose(audio_player_t *self);

void playback_source_dispose(playback_source_t *self);


#endif