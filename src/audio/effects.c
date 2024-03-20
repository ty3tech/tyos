#include "t3/effects.h"
#include "t3/log.h"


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
