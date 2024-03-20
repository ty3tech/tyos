#include "t3/effects.h"


//**** CHORUS ****//
void __chorus_update(plugin_t *plugin, audio_player_t *player, sound_t *sound) {
    chorus_plugin_t *self = (chorus_plugin_t*)plugin->impl;
    self->state.elapsed += player->clock->elapsed;
    float x = (self->state.elapsed * self->speed) * 10;

    if (x > 1) {
        x -= 1;
        self->state.elapsed -= 1;
    }

    sound->note.freq_adj = plot_get_value(&self->state.plot, x) * (6000 * note_get_octave_curve(sound->note.music_note)) * self->depth;
}

void __chorus_change_params(chorus_plugin_t *self) {
    // any recalculations due to parameters changing, i.e. plot if it depends on depth, etc.
}

chorus_plugin_t *chorus_create(float speed, float depth, float level) {
    chorus_plugin_t *self = (chorus_plugin_t*)talloc(sizeof(chorus_plugin_t));
    return chorus_init(self, speed, depth, level);
}

chorus_plugin_t *chorus_init(chorus_plugin_t *self, float speed, float depth, float level) {
    plugin_init(&self->base, self);
    self->base.update = &__chorus_update;
    self->speed = speed;
    self->depth = depth;
    self->level = level;
    self->state.elapsed = 0;
    plot_init(&self->state.plot, 5, (plot_pt_t[]){
        { .x = 0, .y = .5 },
        { .x = .25, .y = 1 },
        { .x = .5, .y = .5 },
        { .x = .75, .y = 0 },
        { .x = 1, .y = .5 },
    }, NULL, NULL);
    __chorus_change_params(self);
    return self;
}
