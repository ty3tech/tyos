#include "t3/audio/effects.h"


#if OS_CAPS(AUDIO_EFFECTS)


//**** ENVELOPE ****//
void __envelope_plot_on(envelope_plugin_t *self) {
    if (self->attack_ctrl != NULL) {
        self->attack = invoke_ctrl_pot(self->attack_ctrl);
    }
    if (self->decay_ctrl != NULL) {
        self->decay = invoke_ctrl_pot(self->decay_ctrl);
    }

    self->state.on_plot.pts[0].x = 0;
    self->state.on_plot.pts[0].y = self->attack == 0 ? (self->decay == 0 ? self->sustain : 1) : 0;
    self->state.on_plot.pts[1].x = self->attack;
    self->state.on_plot.pts[1].y = self->decay == 0 ? self->sustain : 1;
    self->state.on_plot.pts[2].x = self->attack + self->decay;
    self->state.on_plot.pts[2].y = self->sustain;

    plot_calc_range(&self->state.on_plot);

        // plot_add_pts(&self->state.on_plot, 3, (plot_pt_t[]){
    //     { .x = 0, .y = 0 },
    //     { .x = self->attack, .y = 1 },
    //     { .x = self->attack + self->decay, .y = self->sustain },
    // });
    
    // plot_add_pts(&self->state.off_plot, 3, (plot_pt_t[]){
    //     { .x = 0, .y = self->sustain },
    //     { .x = self->release, .y = 0 }
    // });
}

void __envelope_plot_off(envelope_plugin_t *self) {
    self->state.off_plot.pts[0].x = 0;
    self->state.off_plot.pts[0].y = self->sustain;
    self->state.off_plot.pts[1].x = self->release;
    self->state.off_plot.pts[1].y = 0;

    plot_calc_range(&self->state.off_plot);
}

code_t __envelope_update(audio_plugin_t *plugin, audio_player_t *player, sound_t *sound) {
    envelope_plugin_t *self = (envelope_plugin_t*)plugin->impl;

    bool note_active = note_sound_is_active(&sound->note);
    bool tone_active = tone_sound_is_active(&sound->tone);

    if (!note_active && !tone_active && self->state.was_on) {
        self->state.release_remain = self->state.off_plot.xrange.y;
        // debug("env ended, release=%.3f", self->state.release_remain);
    } else if (note_active || tone_active) {
        if (!self->state.was_on) {
            // debug("env started, tone_freq=%.3f, tone_start=%i", sound->tone.freq, sound->note.start);
            self->state.prev_note = sound->note.music_note;
            self->state.prev_note_start = sound->note.start;
            self->state.prev_freq = sound->tone.freq;
            self->state.prev_freq_start = sound->note.start;
        } else {
            if ((note_active && sound->note.start > self->state.prev_note_start) || 
                (tone_active && sound->tone.start > self->state.prev_freq_start)) {
                // note changed
                self->state.release_remain = 0;
                self->state.prev_note = sound->note.music_note;
                self->state.prev_note_start = sound->note.start;
                self->state.prev_freq = sound->tone.freq;
                self->state.prev_freq_start = sound->tone.start;
                // debug("env changed, tone_freq=%.3f, tone_start=%i", sound->tone.freq, sound->note.start);
            }
            // if (note_active && sound->note.music_note != self->state.prev_note) {
            //     // note changed

            // } else if (tone_active && sound->tone.freq != self->state.prev_freq) {
            //     float rng = 25 * avgf(2, freq_get_curve(self->state.prev_freq), freq_get_curve(sound->tone.freq));
            //     if (!in_rangef_abs(self->state.prev_freq, sound->tone.freq, rng, rng)) {
            //         // freq changed
            //     }
            // }
        }
    } 

    if (self->state.release_remain > 0) {
        if (note_active || tone_active) {
            self->state.release_remain = 0;
            // debug("env activated during release, resetting release");
        } else {
            self->state.release_remain -= time_convert(player->clock->elapsed, player->clock->prec, TIME_PREC_S);

            if (self->state.release_remain <= 0) {
                self->state.release_remain = 0;
                self->state.prev_note = NULL;
                self->state.prev_freq = 0;
                // debug("release ended");
            } else {
                float volume = plot_get_value(&self->state.off_plot, self->state.off_plot.xrange.y - self->state.release_remain);
                self->state.prev_note = sound->note.music_note;
                self->state.prev_freq = sound->tone.freq;
                // TODO: set volume here or adjust? (= or *=)
                sound->note.volume = volume;
                sound->tone.volume = volume;
                // debug("release_remain=%.3f, v=%.3f", self->state.release_remain, volume);
            }
        }
    }
    
    if (note_active) {
        float note_elapsed = sound->note.start == 0 ? 0 : time_convert(stopwatch_ticks_elapsed(player->clock, sound->note.start), TIME_PREC_TICKS, TIME_PREC_S);
        float volume = 0;
        if (note_elapsed <= self->state.off_plot.xrange.y) {
            __envelope_plot_on(self);
            volume = plot_get_value(&self->state.on_plot, note_elapsed);
        } else {
            volume = self->sustain;
        }
        // debug("note_elapsed=%.4f, v=%.3f", note_elapsed, volume);
        sound->note.volume = volume;
    } else if (tone_active) {
        float tone_elapsed = sound->tone.start == 0 ? 0 : time_convert(stopwatch_ticks_elapsed(player->clock, sound->tone.start), TIME_PREC_TICKS, TIME_PREC_S);
        float volume = 0;
        if (tone_elapsed <= self->state.off_plot.xrange.y) {
            __envelope_plot_on(self);
            volume = plot_get_value(&self->state.on_plot, tone_elapsed);
        } else {
            volume = self->sustain;
        }
        // debug("tone_elapsed=%.4f, v=%.3f", tone_elapsed, volume);
        sound->tone.volume = volume;
    }

    self->state.was_on = note_active || tone_active;

    return CODE_SUCCESS;
}

ptr_t __envelope_dispose(audio_plugin_t *plugin) {
    if (plugin == NULL) return NULL;

    envelope_plugin_t *self = (envelope_plugin_t*)plugin->impl;
    return self;
}

envelope_plugin_t *envelope_create(float attack, float decay, float sustain, float release) {
    envelope_plugin_t *self = (envelope_plugin_t*)mem->alloc(sizeof(envelope_plugin_t));
    return envelope_init(self, attack, decay, sustain, release);
}

envelope_plugin_t *envelope_init(envelope_plugin_t *self, float attack, float decay, float sustain, float release) {
    self->attack_ctrl = NULL;
    self->attack = attack;
    self->decay = decay;
    self->sustain = sustain;
    self->release = release;
    self->state.prev_freq = 0;
    self->state.prev_note = NULL;
    self->state.prev_note_start = 0;
    self->state.prev_freq_start = 0;
    self->state.release_remain = 0;
    self->state.was_on = false;
    plot_init(&self->state.on_plot, 3, NULL, NULL, NULL);
    plot_init(&self->state.off_plot, 2, NULL, NULL, NULL);
    audio_plugin_init(&self->base, "envelope", self);
    self->base.update = &__envelope_update;
    self->base.dispose = &__envelope_dispose;
    __envelope_plot_on(self);
    __envelope_plot_off(self);

    return self;
}


//**** CHORUS ****//
code_t __chorus_update(audio_plugin_t *plugin, audio_player_t *player, sound_t *sound) {
    if (sound->note.music_note != NULL) {
        chorus_plugin_t *self = (chorus_plugin_t*)plugin->impl;

        if (self->speed_ctrl != NULL) {
            self->speed = self->speed_ctrl(self, self->speed, sound);
        }
        if (self->depth_ctrl != NULL) {
            self->depth = self->depth_ctrl(self, self->depth, sound);
        }
        if (self->level_ctrl != NULL) {
            self->level = self->level_ctrl(self, self->level, sound);
        }

        self->state.elapsed += time_convert(player->clock->elapsed, player->clock->prec, TIME_PREC_S);
        float x = (self->state.elapsed * self->speed) * 10;

        if (x > 1) {
            x -= 1;
            self->state.elapsed -= 1;
            if (self->state.elapsed < 0) {
                self->state.elapsed = 0;
            }
        }

        sound->note.freq_adj = (plot_get_value(&self->state.plot, x) - .5) * (6000 * sound->note.music_note->octave_curve) * self->depth;
    }

    return CODE_SUCCESS;
}

ptr_t __chorus_dispose(audio_plugin_t *plugin) {
    if (plugin == NULL) return NULL;

    chorus_plugin_t *self = (chorus_plugin_t*)plugin->impl;
    return self;
}

void __chorus_change_params(chorus_plugin_t *self) {
    // any recalculations due to parameters changing, i.e. plot if it depends on depth, etc.
}

chorus_plugin_t *chorus_create(float speed, float depth, float level) {
    chorus_plugin_t *self = (chorus_plugin_t*)mem->alloc(sizeof(chorus_plugin_t));
    return chorus_init(self, speed, depth, level);
}

chorus_plugin_t *chorus_init(chorus_plugin_t *self, float speed, float depth, float level) {
    audio_plugin_init(&self->base, "chorus", (void*)self);
    self->base.update = &__chorus_update;
    self->base.dispose = &__chorus_dispose;
    self->speed = speed;
    self->depth = depth;
    self->level = level;
    self->state.elapsed = 0;
    self->speed_ctrl = NULL;
    self->depth_ctrl = NULL;
    self->level_ctrl = NULL;
    prop_group_create_prop(&self->base.props, &PROP_CONFIG(.name = "speed", .description = "speed of phase", .datatype = DATATYPE_FLOAT32, .pvalue = &self->speed));
    prop_group_create_prop(&self->base.props, &PROP_CONFIG(.name = "depth", .description = "depth of effect", .datatype = DATATYPE_FLOAT32, .pvalue = &self->depth));
    prop_group_create_prop(&self->base.props, &PROP_CONFIG(.name = "level", .description = "blend with instrument", .datatype = DATATYPE_FLOAT32, .pvalue = &self->level));
    plot_init(&self->state.plot, 5, (plot_pt_t[5]){
        { .x = 0, .y = .5 },
        { .x = .25, .y = 1 },
        { .x = .5, .y = .5 },
        { .x = .75, .y = 0 },
        { .x = 1, .y = .5 },
    }, NULL, NULL);
    __chorus_change_params(self);
    return self;
}



//**** AUTOTUNE ****//
ptr_t __autotune_dispose(audio_plugin_t *plugin) {
    if (plugin == NULL) return NULL;

    autotune_plugin_t *self = (autotune_plugin_t*)plugin->impl;
    return self;
}

code_t __autotune_update(audio_plugin_t *plugin, audio_player_t *player, sound_t *sound) {
    autotune_plugin_t *self = (autotune_plugin_t*)plugin->impl;

    if (tone_sound_is_active(&sound->tone)) {
        float freq = sound->tone.freq;
        music_note_t *low = NULL;
        music_note_t *high = NULL;
        music_note_t* note;

        for (uint8_t i = 0; i < NOTE_COUNT; i++) {
            note = &self->meta->all_notes[i];
            if (note->freq < freq && (low == NULL || note->freq > low->freq)) {
                if (self->scale == NULL || scale_contains_note(self->scale, note)) {
                    low = note;
                }
            }
            if (note->freq > freq && (high == NULL || note->freq < high->freq)) {
                if (self->scale == NULL || scale_contains_note(self->scale, note)) {
                    high = note;
                }
                break;
            }
        }

        if (low != NULL && high != NULL) {
            if (freq - low->freq > high->freq - freq) {
                // debug("AT-DOWN: %s, (-%fhz)", low->name, freq - low->freq);
                sound->tone.freq = low->freq;
                sound_change_note(sound, low);
            } else {
                // debug("AT-UP: %s, (-%fhz)", high->name, high->freq - freq);
                sound_change_note(sound, high);
                sound->tone.freq = high->freq;
            }
        } else {
            // error(-1, "found no matching note for scale %s", self->scale ? self->scale->name : "(none)");
        }
    }

    return CODE_SUCCESS;
}

autotune_plugin_t *autotune_create(music_meta_t *meta) {
    autotune_plugin_t *self = (autotune_plugin_t *)mem->alloc(sizeof(autotune_plugin_t));
    return autotune_init(self, meta);
}

autotune_plugin_t *autotune_init(autotune_plugin_t *self, music_meta_t *meta) {
    self->meta = meta;
    self->scale = NULL;
    audio_plugin_init(&self->base, "autotune", self);
    self->base.update = &__autotune_update;
    self->base.dispose = &__autotune_dispose;
    return self;
}


#endif