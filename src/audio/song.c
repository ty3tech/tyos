#include "t3/song.h"
#include "t3/rand.h"

void __song_generator_change_scale(song_generator_t *self) {
    self->scale = scale_generate(NULL, 2, 8);
    for (int i = 0; i < self->channel_count; i++) {
        self->channels[i].octave = rand_int(1 + (i * 2), 2 + (i * 2));
    }
}

void __song_generator_change_note(song_generator_t *self, audio_player_t *player, song_generator_channel_t *channel) {
    if (rand_chance(.25)) {
        channel->sound->note.music_note = NULL;
    } else {
        float r = randf();
        int8_t oct_adj;
        if (r < .1) oct_adj = -2;
        else if (r < .35) oct_adj = -1;
        else if (r < .65) oct_adj = 0;
        else if (r < .9) oct_adj = 1;
        else oct_adj = 2;

        sound_change_note(channel->sound, scale_get_note(self->scale, rand_range(0, self->scale->length), channel->octave + oct_adj, true));
    }

    channel->rhythm.note_type = rand_int(WHOLE_NOTE, SIXTYFOURTH_NOTE);
    channel->rhythm.dotted = rand_chance(.05);
    channel->rhythm.triplet = rand_chance(.05);
    channel->duration = rhythm_get_duration(player->rhythm, channel->rhythm.note_type, channel->rhythm.triplet, channel->rhythm.dotted);
}

void __song_generator_update(playback_source_t *src, audio_player_t *player) {
    song_generator_t *self = (song_generator_t*)src->impl;

    for (int i = 0; i < self->channel_count; i++) {
        song_generator_channel_t *channel = &self->channels[i];
        channel->elapsed += player->clock->elapsed;
        if (channel->elapsed > channel->duration) {
            if (channel->duration > 0) {
                channel->elapsed -= channel->duration;
            } else {
                channel->elapsed = 0;
            }
            __song_generator_change_note(self, player, channel);
        }
    }
}

sound_t *__song_generator_get_channel(playback_source_t *src, uint8_t channel) {
    song_generator_t *self = (song_generator_t*)src->impl;

    if (channel < self->channel_count) {
        return self->channels[channel].sound;
    } else {
        return NULL;
    }
}

song_generator_t *song_generator_create(uint8_t channel_count) {
    song_generator_t *self = talloc(sizeof(song_generator_t));
    self->channel_count = channel_count;
    self->channels = talloc(sizeof(song_generator_channel_t) * channel_count);
    for (int i = 0; i < channel_count; i++) {
        self->channels[i].sound = sound_create();
        self->channels[i].duration = 0;
        self->channels[i].elapsed = 0;

        self->channels[i].rhythm.note_type = QUARTER_NOTE;
        self->channels[i].rhythm.triplet = false;
        self->channels[i].rhythm.dotted = false;
    }

    self->base.impl = self;
    self->base.get_channel = &__song_generator_get_channel;
    self->base.update = &__song_generator_update;

    __song_generator_change_scale(self);

    return self;
}