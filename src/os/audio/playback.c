#include "t3/audio/playback.h"
#include "t3/math.h"
#include "t3/core/log.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


#if OS_CAPS(AUDIO_PLAYBACK)


id32_t AUDIO_PLAYER_STATE_CHANGED_EVENT = 2001;
id32_t AUDIO_PLAYER_RHYTHM_CHANGED_EVENT = 2002;

static code_t __remove_plugin(audio_plugin_host_t *host, audio_plugin_t *plugin, bool dispose) {
    // TODO: a standalone remove_plugin function that updates the host list etc.
    try_fail_seq(
        audio_plugin_stop(plugin),
        audio_plugin_dispose(plugin));
    return CODE_SUCCESS;
}

static code_t __insert_plugin(audio_plugin_host_t *host, audio_plugin_t *plugin, 
    audio_plugin_slot_types_t slot_type, audio_plugin_slot_t slot, audio_plugin_insert_t insert_behavior) {
    validatec(host != NULL, CODE_NULL_REF);

    validatecs(plugin != NULL, CODE_INVALID_ARGS, "plugin is null");
    validate(plugin->compatible_slots != AUDIO_PLUGIN_SLOT_TYPE_NONE);
    validatecsf(has_any_flags(slot_type, plugin->compatible_slots), CODE_INVALID_TYPE, "plugin %s is not compatible with slot type", plugin->name);
    validatecsf(has_any_flags(slot_type, host->compatible_slots), CODE_INVALID_TYPE, "host is not compatible with slot type: %i", slot_type);
    validatecsf(has_any_flags(host->compatible_slots, plugin->compatible_slots), CODE_INVALID_TYPE, "plugin %s is not compatible with host", plugin->name);
    validatecsf(slot != AUDIO_PLUGIN_SLOT_NONE, CODE_INVALID_ARGS, "invalid plugin slot: %i. AUDIO_PLUGIN_SLOT_NONE not a valid insert target", slot);

    
    linklist_t *plugin_list = &host->plugins;
    validate(plugin_list != NULL);

    if (slot == AUDIO_PLUGIN_SLOT_ANY) {
        uint8_t slot_num = 0;

        // TODO: find an empty slot in the list
        linked_item_t *item = plugin_list->head;
        while (item != NULL) {
            if (item->base.value == NULL) {
                slot = slot_num;
                break;
            }
            item = item->next;
            slot_num++;
        }
        if (item == NULL) {
            return error(CODE_RESOURCE_UNAVAILABLE, "no empty slot found for plugin");
        }
    }

    validatecsf(slot < plugin_list->base.capacity, CODE_INVALID_ARGS, "invalid plugin slot: %i", slot);

    code_t result = CODE_SUCCESS;
    debug("inserting plugin into slot %i...", slot);
    
    // TODO: verify plugin isn't already added to another host

    linked_item_t *item = linklist_get_item_at(plugin_list, slot);
    validatecsf(item != NULL, CODE_INVALID_ARGS, "invalid plugin slot: %i", slot);

    if (insert_behavior == AUDIO_PLUGIN_INSERT_ADD) {
        if (item->base.value != NULL) {
            return error(CODE_RESOURCE_UNAVAILABLE, "plugin slot %i already active and insert_behavior=ADD", slot);
        } else {
            item->base.value = plugin;
            debug("plugin inserted into slot %i", slot);
        }
    } else if (insert_behavior == AUDIO_PLUGIN_INSERT_REPLACE) {
        if (item->base.value != NULL) {
            try_fail_seq(
                audio_plugin_stop(item->base.value),
                audio_plugin_dispose((audio_plugin_t *)item->base.value));
            debug("plugin replaced in slot %i", slot);
        } else {
            debug("plugin inserted into slot %i", slot);
        }
        item->base.value = plugin;
    } else if (insert_behavior == AUDIO_PLUGIN_INSERT_SHIFT_DESTRUCTIVE || 
        insert_behavior == AUDIO_PLUGIN_INSERT_SHIFT_NON_DESTRUCTIVE) {
        linked_item_t *shift = item->next;
        // look for the next empty slot starting from the slot to be inserted
        while (shift != NULL && shift->base.value != NULL) {
            shift = shift->next;
        }

        if (shift == NULL) {
            // no empty slot was found
            if (insert_behavior == AUDIO_PLUGIN_INSERT_SHIFT_NON_DESTRUCTIVE) {
                return error(CODE_RESOURCE_UNAVAILABLE, "no empty slot found for plugin shift");
            } else {
                // destructive shift - if no empty slot was found, start from the tail
                // this will shift all proceeding plugins forward one slot, 
                // and shift one plugin off the end of the list
                shift = plugin_list->tail;
                try_fail_seq(
                    audio_plugin_stop(shift->base.value),
                    audio_plugin_dispose((audio_plugin_t *)shift->base.value));
            }
        } // else we found at least one empty slot so we can shift without removing any plugins

        do {
            int shift_slot = PLUGINS_PER_CHANNEL;
            linked_item_t *prev = shift->prev;

            if (prev->base.value != NULL) {
                shift->base.value = prev->base.value;
                prev->base.value = NULL;
                debug("plugin shifted from slot %i to slot %i", shift_slot - 1, shift_slot);
            }
            shift = prev;
            shift_slot--;
        }
        while (shift != NULL && shift->prev != NULL && shift != item);
    } else {
        return error(CODE_INVALID_ARGS, "invalid insert behavior: %i", insert_behavior);
    }

    plugin->slot_type = slot_type;
    plugin->slot = slot;
    plugin->host = host;
    // plugin->is_enabled = true; // TODO: enable by default when inserting?

    if (plugin->start != NULL) {
        result = plugin->start(plugin);
    }

    return result;
}


//**** PLAYBACK CHANNEL ****//
static void __channel_init(playback_channel_t *self, uint8_t channel_num, playback_channel_type_t channel_type) {

    self->channel = channel_num;
    self->channel_type = channel_type;
    self->compatible_slots = AUDIO_PLUGIN_SLOT_TYPE_SINGLE_CHANNEL | AUDIO_PLUGIN_SLOT_TYPE_MULTI_CHANNEL;
    self->is_muted = false;
    self->volume = 1.0;
    self->next = NULL;
    self->prev = NULL;
    self->sound = NULL;
#if OS_CAPS(IO_CONTROLS)
    self->volume_ctrl = NULL;
#endif
#if OS_CAPS(CORE_PROPS)
    char *name_buf;
    if (self->channel_type == PLAYBACK_CHANNEL_TYPE_MASTER) {
        name_buf = "master";
    } else {
        char buf[32];
        sprintf(buf, "ch%i_vol", channel_num);
        name_buf = buf;
    }
    prop_init(&self->volume_prop, &PROP_CONFIG(.name = name_buf, .datatype = DATATYPE_FLOAT32, .pvalue = &self->volume, .description = "volume level for channel"));
#endif

    linklist_config_t plug_list_cfg = LINKLIST_CONFIG();
    plug_list_cfg.auto_expand = false;
    plug_list_cfg.init_capacity = PLUGINS_PER_CHANNEL;
    debug_name_setf(&plug_list_cfg, "playback_channel_%d_plugins", channel_num);
    linklist_init(&self->plugins, &plug_list_cfg);

    // TODO: ensure this is working, list looks empty...
    // initialize the plugin list with empty slots so they can be traversed
    for (uint8_t i = 0; i < PLUGINS_PER_CHANNEL; i++) {
        linklist_push(&self->plugins, NULL, 0);
    }
}

static void __channel_update(audio_player_t *player, playback_channel_t *self, sound_t *sound) {
    if (sound != NULL) {
        iterator_t itr;
        container_get_iterator(&self->plugins.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);
        while (itr.next(&itr)) {
            audio_plugin_t *plugin = (audio_plugin_t *)itr.next(&itr);
            if (plugin != NULL && plugin->is_enabled) {
                plugin->update(plugin, player, sound);
            }
        }

#if OS_CAPS(IO_CONTROLS)
        if (self->volume_ctrl != NULL) {
            self->volume = (*self->volume_ctrl)(self, self->volume, sound);
        }
#endif
        sound->volume.mix *= self->volume;
        // sound->note.volume *= self->volume;
        // sound->noise.volume *= self->volume;
    }

    self->sound = sound;
}

code_t playback_channel_insert_plugin(playback_channel_t *self, audio_plugin_t *plugin, audio_plugin_slot_t slot, audio_plugin_insert_t insert_behavior) {
    return __insert_plugin((audio_plugin_host_t *)self, plugin, AUDIO_PLUGIN_SLOT_TYPE_SINGLE_CHANNEL, slot, insert_behavior);
}

code_t playback_channel_rename(playback_channel_t *self, char *name) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(name != NULL, CODE_INVALID_ARGS);

    if (self->name != NULL) {
        TRY_FREE(self->name);
    }
    self->name = strdup(name);
    if (self->name == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to allocate memory for channel name");
    }
    return CODE_SUCCESS;
}



//**** PLAYBACK TIMELINE ****//
// static void __timeline_update(audio_player_t *player) {
//     playback_timeline_t *timeline = &player->timeline;
//     timeline->elapsed += player->clock->elapsed;
//     divmodf_result_t dm = divmodf(timeline->elapsed, player->rhythm.bar_duration);

//     uint32_t prev = timeline->bar;
//     timeline->bar = dm.quotient;
// #if OS_CAPS(CORE_EVENTS)
//     if (timeline->bar != prev) {
//         event_emit(timeline->bar_changed, timeline, NULL);
//     }
// #endif
//     prev = timeline->note;
//     timeline->note = (int)(dm.remainder / player->rhythm.note_duration);
// #if OS_CAPS(CORE_EVENTS)
//     if (timeline->note != prev) {
//         event_emit(timeline->note_changed, timeline, NULL);
//     }
// #endif
// }



//**** PLAYBACK MIXER ****//
static code_t __mixer_update(audio_player_t *player, playback_mixer_t *mixer, playback_source_t *source) {
    validatec(player != NULL, CODE_NULL_REF);
    validatec(mixer != NULL, CODE_NULL_REF);
    validatec(source != NULL, CODE_NULL_REF);
    validatec(mixer->channel_count > 0, CODE_INVALID_ARGS);
    validatec(mixer->channels != NULL, CODE_INVALID_ARGS);
    validatec(player->clock != NULL, CODE_INVALID_ARGS);

    for (uint8_t i = 0; i < mixer->channel_count; i++) {
        sound_t *sound = source->get_channel(source, i);
        sound->volume.mix = 1.0;
        // sound->note.volume = 1.0;
        __channel_update(player, &mixer->channels[i], sound);
        __channel_update(player, &mixer->master, sound);

        // sound->volume.target = 1.0;
        volume_update(&sound->volume, player->clock);
    }

    return CODE_SUCCESS;
}


//**** PLUGIN ****//
void audio_plugin_init(audio_plugin_t *self, char *name, void *impl) {
    self->name = name;
    self->impl = impl;
    self->compatible_slots = AUDIO_PLUGIN_SLOT_TYPE_NONE;
    self->plugin_type = AUDIO_PLUGIN_TYPE_NONE;
    self->persistence = AUDIO_PLUGIN_PERSISTENCE_INSTANCED;
    self->is_enabled = true;
    self->host = NULL;
    self->update = NULL;
    self->start = NULL;
    self->stop = NULL;
    self->enable = NULL;
    self->dispose = NULL;
    self->slot = AUDIO_PLUGIN_SLOT_NONE;
    self->slot_type = AUDIO_PLUGIN_SLOT_TYPE_NONE;
    prop_group_init(&self->props, name, impl);
}

code_t audio_plugin_start(audio_plugin_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    if (self->status == AUDIO_PLUGIN_STATUS_STARTED) {
        return CODE_NO_CHANGE;
    }

    if (self->status == AUDIO_PLUGIN_STATUS_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "plugin %s is not initialized", self->name);
    }

    if (self->start != NULL) {
        try_fail(self->start(self->impl));
    }

    self->status = AUDIO_PLUGIN_STATUS_STARTED;

    return CODE_SUCCESS;
}

code_t audio_plugin_stop(audio_plugin_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    if (self->status == AUDIO_PLUGIN_STATUS_STOPPED) {
        return CODE_NO_CHANGE;
    }

    if (self->status == AUDIO_PLUGIN_STATUS_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "plugin %s is not initialized", self->name);
    }

    if (self->stop != NULL) {
        try_fail(self->stop(self->impl));
    }

    self->status = AUDIO_PLUGIN_STATUS_STOPPED;

    return CODE_SUCCESS;
}

code_t audio_plugin_update(audio_plugin_t *self, audio_player_t *player, sound_t *sound) {
    if (self->status != AUDIO_PLUGIN_STATUS_STARTED) {
        return error(CODE_INVALID_STATE, "plugin %s is not running", self->name);
    } else if (!self->is_enabled) {
        return CODE_UNHANDLED;
    }

    if (self->update != NULL) {
        try_fail(self->update(self->impl, player, sound));
    }
    return CODE_SUCCESS;
}

code_t audio_plugin_enable(audio_plugin_t *self, bool enabled) {
    if (self->is_enabled == enabled) {
        return CODE_NO_CHANGE;
    }

    if (self->enable != NULL) {
        try_fail(self->enable(self->impl, enabled));
    }
    self->is_enabled = enabled;
    return CODE_SUCCESS;
}

code_t audio_plugin_dispose(audio_plugin_t *self) {
    ptr_t dispose_impl = NULL;

    if (self->dispose != NULL) {
        dispose_impl = self->dispose(self->impl);
    }

    if (self->persistence == AUDIO_PLUGIN_PERSISTENCE_INSTANCED || self->persistence == AUDIO_PLUGIN_PERSISTENCE_SINGLETON) {
        if (dispose_impl == NULL) {
            dispose_impl = self->impl;
        }

        TRY_FREE(dispose_impl);
    } else if (self->persistence == AUDIO_PLUGIN_PERSISTENCE_STATIC) {
        // static plugins live in static memory and can not be fully disposed of
        // TODO: anything to do here?
    }

    return CODE_SUCCESS;
}

code_t audio_player_change_rhythm(audio_player_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    rhythm_change(&self->rhythm, tempo, meter_top, meter_bottom, self->rhythm.beat_precision, self->rhythm.timecode_precision);
#if OS_CAPS(CORE_EVENTS)
    event_manager_emit(&self->events, &AUDIO_PLAYER_RHYTHM_CHANGED_EVENT, self, NULL);
#endif
}

static bool __audio_player_change_state(audio_player_t *self, audio_player_state_t state) {
    if (self->state != state) {
        self->state = state;
#if OS_CAPS(CORE_EVENTS)
        event_manager_emit(&self->events, &AUDIO_PLAYER_STATE_CHANGED_EVENT, self, NULL);
#endif
        return true;
    }
    return false;
}


//**** AUDIO PLAYER ****//
// TODO: take in a config struct instead of impl and clock
code_t audio_player_init(audio_player_t *self, audio_impl_t *audio_impl, audio_player_config_t *config) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(audio_impl != NULL, CODE_INVALID_ARGS);

    if (config == NULL) {
        config = &AUDIO_PLAYER_CONFIG();
    }

#if OS_CAPS(CORE_EVENTS)
    event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_PTR));
    event_manager_add_event(&self->events, &AUDIO_PLAYER_STATE_CHANGED_EVENT);
    event_manager_add_event(&self->events, &AUDIO_PLAYER_RHYTHM_CHANGED_EVENT);
    // self->timeline.note_changed = event_create();
    // self->timeline.bar_changed = event_create();
#endif
    
    __audio_player_change_state(self, AUDIO_PLAYER_STATE_UNINITIALIZED);

    arraylist_config_t src_list_cfg = ARRAYLIST_CONFIG();
    src_list_cfg.item_type.datatype = DATATYPE_OBJECT;
    src_list_cfg.item_type.size_hint = sizeof(playback_source_t*);
    debug_name_set(&src_list_cfg, "audio_player_sources");
    arraylist_init(&self->sources, &src_list_cfg);

    linklist_config_t plug_list_cfg = LINKLIST_CONFIG();
    plug_list_cfg.auto_expand = false;
    plug_list_cfg.init_capacity = PLUGINS_PER_PLAYER;
    debug_name_set(&plug_list_cfg, "audio_player_plugins");
    linklist_init(&self->plugins, &plug_list_cfg);

    // TODO: ensure this is working, list looks empty...
    // initialize the plugin list with empty slots so they can be traversed
    for (uint8_t i = 0; i < PLUGINS_PER_PLAYER; i++) {
        linklist_push(&self->plugins, NULL, 0);
    }
    
    self->compatible_slots = AUDIO_PLUGIN_SLOT_TYPE_AUDIO_PLAYER | AUDIO_PLUGIN_SLOT_TYPE_ALL_CHANNELS;
    self->audio = audio_impl;
    self->impl = config->impl;
    self->ext_clock = config->clock;
    self->clock = config->clock == NULL ? stopwatch_create(TIME_PREC_S, false) : config->clock;
    if (self->clock->owner == NULL) {
        // take ownership of the clock if it is not already owned
        self->clock->owner = &self->timeline;
    } else if (self->clock->owner != &self->timeline) {
        error(CODE_ACCESS_DENIED, "audio_player_init: clock already has an owner (%p), not taking ownership. this means the clock must be updated externally to the timeline.", self->clock->owner);
    }

    // self->timeline.bar = 0;
    // self->timeline.note = 0;
    // self->timeline.elapsed = 0;
    self->mixer.channel_count = config->channel_count;
    self->mixer.channels = config->channels;

    rhythm_init(&self->rhythm, config->tempo, config->meter.top, config->meter.bottom, BEAT_PRECISION_DEFAULT, TIMECODE_PRECISION_DEFAULT);
    stopwatch_timer_init(&self->timer, self->clock, "audio_player", 100, TIME_PREC_MS , true);

    try_fail(rhythmic_timeline_init(&self->timeline, &self->rhythm, self->clock));

    code_t result = CODE_SUCCESS;

    if (self->audio != NULL && self->audio->init_playback != NULL) {
        result = self->audio->init_playback(self, self->clock);
    } else {
        return error(CODE_INVALID_ARGS, "audio_player_init: audio_player->audio->init_playback not set");
    }

    if (self->mixer.channel_count == 0) {
        return error(CODE_INVALID_STATE, "audio_player_init: channel_count must be > 0");
    }

    char name_buf[8];

    if (config->channels == NULL && config->channel_count > 0) {
        self->mixer.channels = (playback_channel_t*)mem->alloc0(sizeof(playback_channel_t) * self->mixer.channel_count);
    }
    
    __channel_init(&self->mixer.master, self->mixer.channel_count, PLAYBACK_CHANNEL_TYPE_MASTER);
    snprintf(name_buf, sizeof(name_buf), "master");
    playback_channel_rename(&self->mixer.master, name_buf);
    
    playback_channel_t *first = NULL;
    playback_channel_t *prev = NULL;
    playback_channel_t *channel = NULL;
    for (int i = 0; i < self->mixer.channel_count; i++) {
        channel = &self->mixer.channels[i];

        __channel_init(channel, i, PLAYBACK_CHANNEL_TYPE_AUDIO);
        snprintf(name_buf, sizeof(name_buf), "ch%d", self->mixer.channel_count);
        playback_channel_rename(channel, name_buf);

        if (first == NULL) {
            first = channel;
        } else {
            channel->prev = prev;
            prev->next = channel;

            // TODO: wrap channels? or keep NULLs to identify first/last?
            // if (i == self->base.mixer.channel_count - 1) {
            //     first->prev = channel;
            //     channel->next = first;
            // }
            
        }

        prev = channel;
    }

    __audio_player_change_state(self, AUDIO_PLAYER_STATE_STOPPED);

    return result;
}

code_t audio_player_update(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_PLAYING) {
        if (self->clock->owner == self) {
            stopwatch_update(self->clock);
        }

        if (stopwatch_timer_has_elapsed(&self->timer)) {
            rhythmic_timeline_update(&self->timeline);

            // __timeline_update(self);

            for (uint8_t s = 0; s < self->sources.count; s++) {
                playback_source_t *source = (playback_source_t*)arraylist_get(&self->sources, s);

                if (source != NULL && source->is_enabled) {
                    source->update(source, self);
                
                    try_fail(__mixer_update(self, &self->mixer, source));
                }
            }

            stopwatch_timer_reset(&self->timer);

            if (self->audio != NULL && self->audio->update_playback != NULL) {
                return self->audio->update_playback(self);
            } else {
                return CODE_SUCCESS;
            }
        }
    }
    return CODE_NO_CHANGE;
}

code_t audio_player_insert_plugin(audio_player_t *self, audio_plugin_t *plugin, audio_plugin_slot_t slot, audio_plugin_insert_t insert_behavior) {
    return __insert_plugin((audio_plugin_host_t *)self, plugin, AUDIO_PLUGIN_SLOT_TYPE_AUDIO_PLAYER, slot, insert_behavior);
}

code_t audio_player_remove_plugin(audio_player_t *self, audio_plugin_t *plugin) {
    audio_plugin_host_t *host = (audio_plugin_host_t *)self;
    try_fail(audio_plugin_stop(plugin));

    if_try(linklist_remove_first(&host->plugins, plugin)) {
        plugin->slot_type = AUDIO_PLUGIN_SLOT_TYPE_NONE;
        plugin->slot = AUDIO_PLUGIN_SLOT_NONE;
        plugin->host = NULL;
        return CODE_SUCCESS;
    } else {
        return error(CODE_INVALID_STATE, "audio_player_remove_plugin: plugin not found in player plugins list");
    }
}

code_t audio_player_pause(audio_player_t *self, bool is_paused) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_pause: player is not initialized");
    }

    bool changed;
    if (is_paused) {
        changed = __audio_player_change_state(self, AUDIO_PLAYER_STATE_PAUSED);
    } else {
        changed = __audio_player_change_state(self, AUDIO_PLAYER_STATE_PLAYING);
    }

    if (changed) {
        if (is_paused) {
            stopwatch_stop(self->clock);
        } else {
            stopwatch_start(self->clock);
        }
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

code_t audio_player_stop(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_pause: player is not initialized");
    }

    stopwatch_stop(self->clock);
    stopwatch_reset(self->clock);

    return __audio_player_change_state(self, AUDIO_PLAYER_STATE_STOPPED) ? CODE_SUCCESS : CODE_NO_CHANGE;
}

code_t audio_player_start(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_pause: player is not initialized");
    }

    stopwatch_start(self->clock);

    return __audio_player_change_state(self, AUDIO_PLAYER_STATE_PLAYING) ? CODE_SUCCESS : CODE_NO_CHANGE;
}

#define AUDIO_PLAYER_MAX_SOURCES 8

code_t audio_player_add_source(audio_player_t *self, playback_source_t *src) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_add_source: player is not initialized");
    }

    if (self->sources.count >= AUDIO_PLAYER_MAX_SOURCES) {
        return error(CODE_INVALID_STATE, "audio_player_add_source: sources list is at max capacity (%d)", AUDIO_PLAYER_MAX_SOURCES);
    }

    if_try(arraylist_add(&self->sources, src)) {
        // TODO: trigger any activation events for the source? auto-enable?
        src->is_enabled = true;
        return CODE_SUCCESS;
    } else {
        return error(_os_code, "audio_player_add_source: failed to add source to sources list");
    }
}

code_t audio_player_remove_source(audio_player_t *self, playback_source_t *src) {
    index_t index = arraylist_index_of(&self->sources, src);

    if (index >= 0) {
        // TODO: trigger any deactivation events for the source?
        ptr_t removed = arraylist_remove_at(&self->sources, (container_size_t)index);

        if (removed == src) {
            src->is_enabled = false;
            return CODE_SUCCESS;
        } else {
            return error(CODE_INVALID_STATE, "audio_player_remove_source: source not found in sources list");
        }
    } else {
        return error(CODE_INVALID_STATE, "audio_player_remove_source: source not found in sources list");
    }
}

void audio_player_dispose(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return;
    }

    __audio_player_change_state(self, AUDIO_PLAYER_STATE_UNINITIALIZED);

    // Dispose of all sources
    for (int i = 0; i < self->sources.count; i++) {
        playback_source_t *src = (playback_source_t*)arraylist_get(&self->sources, i);
        if (src != NULL) {
            playback_source_dispose(src);
        }
    }
    arraylist_clear(&self->sources, false);

    // Dispose of all plugins
    linked_item_t *item = self->plugins.head;
    while (item != NULL) {
        audio_plugin_t *plugin = (audio_plugin_t*)item->base.value;
        if (plugin != NULL) {
            audio_plugin_dispose(plugin);
        }
        item = item->next;
    }
    linklist_clear(&self->plugins);
    self->audio = NULL;
    self->impl = NULL;
    self->clock = NULL;
    self->ext_clock = NULL;
    self->state = AUDIO_PLAYER_STATE_UNINITIALIZED;
    // self->timeline.bar = 0;
    // self->timeline.note = 0;
    // self->timeline.elapsed = 0;
    self->mixer.channel_count = 0;
    self->mixer.channels = NULL;
    rhythmic_timeline_dispose(&self->timeline);
    event_manager_dispose(&self->events);
    arraylist_dispose(&self->sources);
    linklist_dispose(&self->plugins);
}



//**** PLAYBACK SOURCE ****//

// implementation specific
void playback_source_dispose(playback_source_t *self) {
    if (self == NULL || self->dispose == NULL) {
        return;
    }
    self->dispose(self);
}

#endif
