#include "t3/effects.h"
#include "t3/log.h"


//**** ENVELOPE ****//
void __envelope_plot(envelope_plugin_t *self) {
    self->state.on_plot.pts[0].x = 0;
    self->state.on_plot.pts[0].y = 0;
    self->state.on_plot.pts[1].x = self->attack;
    self->state.on_plot.pts[1].y = 1;
    self->state.on_plot.pts[2].x = self->decay;
    self->state.on_plot.pts[2].y = self->sustain;
    
    self->state.off_plot.pts[0].x = 0;
    self->state.off_plot.pts[0].y = self->sustain;
    self->state.off_plot.pts[1].x = self->release;
    self->state.off_plot.pts[1].y = 0;
}

void __envelope_update(plugin_t *plugin, audio_player_t *player, sound_t *sound) {
    envelope_plugin_t *self = (envelope_plugin_t*)plugin->impl;
    bool note_active = note_sound_is_active(&sound->note);

    if (!note_active && self->state.was_on) {
        self->state.release_remain = self->state.off_plot.xrange.y;
    } else if (note_active && !self->state.was_on) {
        self->state.prev_note = sound->note.music_note;
    }

    if (self->state.release_remain > 0) {
        if (note_active) {
            self->state.release_remain = 0;
        } else {
            self->state.release_remain -= time_convert(player->clock->elapsed, player->clock->prec, TIME_PREC_S);

            if (self->state.release_remain <= 0) {
                self->state.release_remain = 0;
                self->state.prev_note = NULL;
            } else {
                self->state.prev_note = sound->note.music_note;
                // TODO: set volume here or adjust? (= or *=)
                sound->note.volume *= plot_get_value(&self->state.off_plot, self->state.off_plot.xrange.y - self->state.release_remain);
            }
        }
    } else if (note_active) {
        float note_elapsed = time_convert(stopwatch_ticks_elapsed(player->clock, sound->note.start), TIME_PREC_TICKS, TIME_PREC_S);
        if (note_elapsed <= self->state.off_plot.xrange.y) {
                sound->note.volume *= plot_get_value(&self->state.on_plot, note_elapsed);
        } else {
            sound->note.volume *= self->sustain;
        }
    }
}

void __envelope_dispose(void *impl) {
    if (impl) {
        envelope_plugin_t *self = (envelope_plugin_t*)impl;
        tfree(self, sizeof(envelope_plugin_t));
    }
}

envelope_plugin_t *envelope_create(float attack, float decay, float sustain, float release) {
    envelope_plugin_t *self = (envelope_plugin_t*)talloc(sizeof(envelope_plugin_t));
    return envelope_init(self, attack, decay, sustain, release);
}

envelope_plugin_t *envelope_init(envelope_plugin_t *self, float attack, float decay, float sustain, float release) {
    self->attack = attack;
    self->decay = decay;
    self->sustain = sustain;
    self->release = release;
    self->state.prev_freq = 0;
    self->state.prev_note = NULL;
    self->state.release_remain = 0;
    self->state.was_on = false;
    plot_init(&self->state.on_plot, 3, NULL, NULL, NULL);
    plot_init(&self->state.off_plot, 2, NULL, NULL, NULL);
    plugin_init(&self->base, self);
    self->base.update = &__envelope_update;
    self->base.dispose = &__envelope_dispose;
    __envelope_plot(self);

    return self;
}



//**** CHORUS ****//
void __chorus_update(plugin_t *plugin, audio_player_t *player, sound_t *sound) {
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
}

void __chorus_dispose(void *impl) {
    if (impl) {
        chorus_plugin_t *self = (chorus_plugin_t*)impl;
        tfree(self, sizeof(chorus_plugin_t));
    }
}

void __chorus_change_params(chorus_plugin_t *self) {
    // any recalculations due to parameters changing, i.e. plot if it depends on depth, etc.
}

chorus_plugin_t *chorus_create(float speed, float depth, float level) {
    chorus_plugin_t *self = (chorus_plugin_t*)talloc(sizeof(chorus_plugin_t));
    return chorus_init(self, speed, depth, level);
}

chorus_plugin_t *chorus_init(chorus_plugin_t *self, float speed, float depth, float level) {
    plugin_init(&self->base, (void*)self);
    self->base.update = &__chorus_update;
    self->base.dispose = &__chorus_dispose;
    self->speed = speed;
    self->depth = depth;
    self->level = level;
    self->state.elapsed = 0;
    self->speed_ctrl = NULL;
    self->depth_ctrl = NULL;
    self->level_ctrl = NULL;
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
void __autotune_dispose(void *impl) {
    if (impl) {
        autotune_plugin_t *self = (autotune_plugin_t*)impl;
        tfree(self, sizeof(autotune_plugin_t));
    }
}

void __autotune_update(plugin_t *plugin, audio_player_t *player, sound_t *sound) {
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
}

autotune_plugin_t *autotune_create(music_meta_t *meta) {
    autotune_plugin_t *self = (autotune_plugin_t *)talloc(sizeof(autotune_plugin_t));
    return autotune_init(self, meta);
}

autotune_plugin_t *autotune_init(autotune_plugin_t *self, music_meta_t *meta) {
    self->meta = meta;
    self->scale = NULL;
    plugin_init(&self->base, self);
    self->base.update = &__autotune_update;
    self->base.dispose = &__autotune_dispose;
    return self;
}