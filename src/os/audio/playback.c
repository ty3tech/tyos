#include "t3/audio/playback.h"
#include "t3/math.h"
#include "t3/core/log.h"


#if OS_CAPS(AUDIO_PLAYBACK)


id32_t AUDIO_PLAYER_STATE_CHANGED_EVENT = 2001;
id32_t AUDIO_PLAYER_RHYTHM_CHANGED_EVENT = 2002;


//**** PLAYBACK CHANNEL ****//
static void __channel_init(playback_channel_t *self, uint8_t channel_num, playback_channel_type_t channel_type) {
    self->channel = channel_num;
    self->channel_type = channel_type;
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
    self->plugins = mem->alloc(sizeof(audio_plugin_t) * PLUGINS_PER_CHANNEL);

    for (uint8_t i = 0; i < PLUGINS_PER_CHANNEL; i++) {
        self->plugins[i] = NULL;
    }
}

static void __channel_update(audio_player_t *player, playback_channel_t *self, sound_t *sound) {
    if (sound != NULL) {
        for (uint8_t i = 0; i < PLUGINS_PER_CHANNEL; i++) {
            if (self->plugins[i] != NULL && self->plugins[i]->is_enabled) {
                self->plugins[i]->update(self->plugins[i], player, sound);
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

bool channel_insert_plugin(playback_channel_t *self, audio_plugin_t *plugin, uint8_t slot, bool overwrite) {
    debug("inserting plugin into slot %i...", slot);
    if (slot > PLUGINS_PER_CHANNEL) {
        raise_error_msgf("invalid plugin slot: %i. max per channel is %i", slot, PLUGINS_PER_CHANNEL);
        return false;
    }

    if (self->plugins[slot] != NULL) {
        if (!overwrite) {
            raise_error_msgf("plugin slot %i already active and overwrite=false", slot);
            return false;
        } else {
            plugin_dispose(self->plugins[slot]);
        }
    }

    self->plugins[slot] = plugin;
    debug("plugin inserted into slot %i", slot);
    return true;
}



//**** PLAYBACK TIMELINE ****//
static void __timeline_update(audio_player_t *player) {
    playback_timeline_t *timeline = &player->timeline;
    timeline->elapsed += player->clock->elapsed;
    divmodf_result_t dm = divmodf(timeline->elapsed, player->rhythm.bar_duration);

    uint32_t prev = timeline->bar;
    timeline->bar = dm.quotient;
#if OS_CAPS(CORE_EVENTS)
    if (timeline->bar != prev) {
        event_emit(timeline->bar_changed, timeline, NULL);
    }
#endif
    prev = timeline->note;
    timeline->note = (int)(dm.remainder / player->rhythm.note_duration);
#if OS_CAPS(CORE_EVENTS)
    if (timeline->note != prev) {
        event_emit(timeline->note_changed, timeline, NULL);
    }
#endif
}



//**** PLAYBACK MIXER ****//
static void __mixer_update(audio_player_t *player, playback_mixer_t *mixer) {
    if (player->source == NULL) {
        return;
    }
    if (mixer->channel_count == 0) {
        return;
    }
    if (mixer->channels == NULL) {
        return;
    }
    for (uint8_t i = 0; i < mixer->channel_count; i++) {
        sound_t *sound = player->source->get_channel(player->source, i);
        sound->volume.mix = 1.0;
        // sound->note.volume = 1.0;
        __channel_update(player, &mixer->channels[i], sound);
        __channel_update(player, &mixer->master, sound);

        // sound->volume.target = 1.0;
        volume_update(&sound->volume, player->clock);
    }
}


//**** PLUGIN ****//
void plugin_init(audio_plugin_t *self, char *name, void *impl) {
    self->impl = impl;
    self->is_enabled = true;
    self->next = NULL;
    self->prev = NULL;
    self->update = NULL;
    prop_group_init(&self->props, name, impl);
}

void plugin_dispose(audio_plugin_t *self) {
    if (self->dispose != NULL) {
        self->dispose(self->impl);
    }

    mem->free(self);
}

code_t audio_player_change_rhythm(audio_player_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    rhythm_change(&self->rhythm, tempo, meter_top, meter_bottom);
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
code_t audio_player_init(audio_player_t *self, audio_impl_t *impl, playback_source_t *source, stopwatch_t *clock) {
#if OS_CAPS(CORE_EVENTS)
    event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_PTR));
    event_manager_add_event(&self->events, &AUDIO_PLAYER_STATE_CHANGED_EVENT);
    event_manager_add_event(&self->events, &AUDIO_PLAYER_RHYTHM_CHANGED_EVENT);
    self->timeline.note_changed = event_create();
    self->timeline.bar_changed = event_create();
#endif
    
    __audio_player_change_state(self, AUDIO_PLAYER_STATE_UNINITIALIZED);
    
    self->audio = impl;
    self->ext_clock = clock;
    self->clock = clock == NULL ? stopwatch_create(TIME_PREC_S, true) : clock;
    self->source = source;

    self->timeline.bar = 0;
    self->timeline.note = 0;
    self->timeline.elapsed = 0;
    self->mixer.channel_count = 0;
    self->mixer.channels = NULL;

    rhythm_init(&self->rhythm, self->clock, 120, 4, 4);
    stopwatch_timer_init(&self->timer, self->clock, "audio_player", 100, TIME_PREC_MS , true);

    code_t result = CODE_SUCCESS;

    if (self->audio != NULL && self->audio->init_playback != NULL) {
        result = self->audio->init_playback(self, source, clock);
    } else {
        result = error(CODE_INVALID_ARGS, "audio_player_init: audio_player->audio->init_playback not set");
    }

    if (!FAILURE) {
        if (self->mixer.channel_count == 0) {
            return error(CODE_INVALID_STATE, "audio_player_init: channel_count must be > 0");
        }

        self->mixer.channels = (playback_channel_t*)mem->alloc(sizeof(playback_channel_t) * self->mixer.channel_count);
        __channel_init(&self->mixer.master, self->mixer.channel_count, PLAYBACK_CHANNEL_TYPE_MASTER);
        playback_channel_t *first = NULL;
        playback_channel_t *prev = NULL;
        playback_channel_t *channel = NULL;
        for (int i = 0; i < self->mixer.channel_count; i++) {
            channel = &self->mixer.channels[i];

            __channel_init(channel, i, PLAYBACK_CHANNEL_TYPE_AUDIO);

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

        __audio_player_change_state(self, AUDIO_PLAYER_STATE_PLAYING);
    }

    return result;
}

bool audio_player_update(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_PLAYING) {
        if (self->ext_clock == NULL) {
            stopwatch_update(self->clock);
        }

        if (stopwatch_timer_has_elapsed(&self->timer)) {
            __timeline_update(self);
            if (self->source != NULL) {
                self->source->update(self->source, self);
            }
            __mixer_update(self, &self->mixer);
            stopwatch_timer_reset(&self->timer);

            if (self->audio != NULL && self->audio->update_playback != NULL) {
                return self->audio->update_playback(self);
            } else {
                return true;
            }
        }
    }
    return false;
}

void audio_player_change_source(audio_player_t *self, playback_source_t *src) {
    if (self->source != NULL) {
        // TODO: dispose of/deactivate old source...
    }

    self->source = src;
    // TODO: probably need to reset some things here...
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
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

code_t audio_player_stop(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_pause: player is not initialized");
    }

    return __audio_player_change_state(self, AUDIO_PLAYER_STATE_STOPPED) ? CODE_SUCCESS : CODE_NO_CHANGE;
}

code_t audio_player_start(audio_player_t *self) {
    if (self->state == AUDIO_PLAYER_STATE_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "audio_player_pause: player is not initialized");
    }

    return __audio_player_change_state(self, AUDIO_PLAYER_STATE_PLAYING) ? CODE_SUCCESS : CODE_NO_CHANGE;
}

// #if OS_CAPS(AUDIO_SN76489)
// #include "t3/audio/sn76489.h"

// //**** SN76489 PLAYER ****//
// sn76489_player_t *sn76489_player_create(sn76489_t *hw, playback_source_t *source, stopwatch_t *clock) {
//     sn76489_player_t *self = (sn76489_player_t*)mem->alloc(sizeof(sn76489_player_t));
//     return sn76489_player_init(self, hw, source, clock);
// }

// sn76489_player_t *sn76489_player_init(sn76489_player_t *self, sn76489_t *hw, playback_source_t *source, stopwatch_t *clock) {
//     int i;
//     self->hw = hw;
//     audio_player_init(&self->base, source, clock, self);

//     // self->base.timer = stopwatch_timer_create(self->base.clock, "sn76489_player", 100, TIME_PREC_MS , true);
//     stopwatch_timer_init(&self->base.timer, self->base.clock, "sn76489_player", 100, TIME_PREC_MS , true);

//     self->base.mixer.channel_count = 4;
//     self->base.mixer.channels = (playback_channel_t*)mem->alloc(sizeof(playback_channel_t) * self->base.mixer.channel_count);
//     __channel_init(&self->base.mixer.master);
//     playback_channel_t *first = NULL;
//     playback_channel_t *prev = NULL;
//     playback_channel_t *channel = NULL;
//     for (i = 0; i < self->base.mixer.channel_count; i++) {
//         channel = &self->base.mixer.channels[i];

//         __channel_init(channel);

//         if (first == NULL) {
//             first = channel;
//         } else {
//             channel->prev = prev;
//             prev->next = channel;

//             // TODO: wrap channels? or keep NULLs to identify first/last?
//             // if (i == self->base.mixer.channel_count - 1) {
//             //     first->prev = channel;
//             //     channel->next = first;
//             // }
            
//         }

//         prev = channel;
//     }

//     self->base.state = AUDIO_PLAYER_STATE_PLAYING;

//     return self;
// }

// void sn76489_player_update(sn76489_player_t *self) {
//     if (audio_player_update(&self->base)) {
//         bool noise_active = false;

//         for (int i = 0; i < self->base.mixer.channel_count; i++) {
//             playback_channel_t *channel = &self->base.mixer.channels[i];
//             sound_t *sound = channel->sound;
//             if (sound == NULL || channel->is_muted || self->base.mixer.master.is_muted) {
//                 sn76489_set_atten(self->hw, i, SN76489_ATTEN_MUTE);
//             } else {
//                 if (note_sound_is_active(&sound->note)) {
//                     sn76489_set_tone(self->hw, i, (uint16_t)note_sound_freq(&sound->note));
//                     sn76489_set_atten(self->hw, i, (uint8_t)(SN76489_ATTEN_MUTE - (uint8_t)(sound->note.volume * volume_get_level(&sound->volume) * (float)SN76489_ATTEN_MUTE)));
//                 } else if (tone_sound_is_active(&sound->tone)) {
//                     sn76489_set_tone(self->hw, i, (uint16_t)sound->tone.freq);
//                     sn76489_set_atten(self->hw, i, (uint8_t)(SN76489_ATTEN_MUTE - (uint8_t)(sound->tone.volume * volume_get_level(&sound->volume) * (float)SN76489_ATTEN_MUTE)));
//                 } else {
//                     sn76489_set_atten(self->hw, i, SN76489_ATTEN_MUTE);
//                 }

//                 if (noise_sound_is_active(&sound->noise)) {
//                     // TODO: add noise up across channels?
//                     sn76489_set_atten(self->hw, i, SN76489_CH_NOISE - (uint8_t)(sound->noise.volume * volume_get_level(&sound->volume) * SN76489_ATTEN_MUTE));
//                     sn76489_set_noise(self->hw, sound->noise.type, sound->noise.rate);
//                     noise_active = true;
//                 }
//             }
//         }

//         if (!noise_active) {
//             sn76489_set_atten(self->hw, SN76489_CH_NOISE, SN76489_ATTEN_MUTE);
//         }
//     }
// }
// #endif

#endif
