#include "t3/audio/song.h"
#include "t3/rand.h"
#include "t3/core/log.h"


#if OS_CAPS(AUDIO_SONG)


typedef struct {
    uint8_t interval;
    int8_t dir;
    uint8_t octave;
    time_base_t elapsed;
    time_base_t duration;
} scale_state_t;

typedef struct {
    uint8_t interval;
    int8_t dir;
    uint8_t octave;
} scale_channel_state_t;

#if HAL_CAPS(RAND)
#if OS_CAPS(CORE_RAND)

static sound_t *__music_generator_get_channel(playback_source_t *src, uint8_t channel) {
    music_generator_t *self = (music_generator_t*)src->impl;

    if (channel < self->channel_count) {
        return self->channels[channel].sound;
    } else {
        return NULL;
    }
}

static music_generator_t *__music_generator_create(uint8_t channel_count) {
    music_generator_t *self = (music_generator_t*)mem->alloc(sizeof(music_generator_t));
    return self;
}

static music_generator_t *__music_generator_init(music_generator_t *self, music_meta_t *meta, uint8_t channel_count) {
    self->base.impl = self;
    self->meta = meta;
    self->base.get_channel = &__music_generator_get_channel;
    self->base.update = NULL;

    self->channel_count = channel_count;
    self->channels = (music_generator_channel_t*)mem->alloc(sizeof(music_generator_channel_t) * channel_count);
    self->scale = NULL;

    for (int i = 0; i < channel_count; i++) {
        self->channels[i].ch_num = i;
        self->channels[i].sound = sound_create();
        self->channels[i].octave = 0;
        self->channels[i].duration = 0;
        self->channels[i].elapsed = 0;

        self->channels[i].rhythm.note_type = QUARTER_NOTE;
        self->channels[i].rhythm.triplet = false;
        self->channels[i].rhythm.dotted = false;
        self->channels[i].state = NULL;
    }

    return self;
}


//**** SONG GENERATOR ****//
static void __song_generator_change_scale(music_generator_t *self) {
    if (self->scale != NULL) {
        scale_dispose(&self->scale);
    }

    self->scale = scale_random(self->meta, NULL, true, true, 5);
    
    for (int i = 0; i < self->channel_count; i++) {
        self->channels[i].octave = 1 + rand_int32(1 + (i * 2), 2 + (i * 2));
    }
    debug("scale changed to %s, key=%s, intervals=%i", self->scale->name, self->scale->key->name, self->scale->length);
#if OS_CAPS(CORE_EVENTS)
    event_manager_emit(&self->events, MUSIC_GENERATOR_SCALE_CHANGED, self, self->scale);
#endif
}

static void __song_generator_change_note(music_generator_t *self, audio_player_t *player, music_generator_channel_t *channel, uint8_t i) {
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
        channel->sound->start = player->clock->ticks;
        debug("    channel %i note changed:", i);
        note_print(channel->sound->note.music_note);
#if OS_CAPS(CORE_EVENTS)
        event_manager_emit(&self->events, MUSIC_GENERATOR_NOTE_CHANGED, self, channel);
#endif
    }

    channel->rhythm.note_type = (note_type_t)rand_byte(1, NOTE_TYPE_COUNT);
    channel->rhythm.dotted = rand_chance(.05);
    channel->rhythm.triplet = rand_chance(.05);
    channel->note_end = player->clock->ticks + rhythm_get_duration(&player->rhythm, channel->rhythm.note_type, channel->rhythm.triplet, channel->rhythm.dotted);
}

static void __song_generator_update(playback_source_t *src, audio_player_t *player) {
    music_generator_t *self = (music_generator_t*)src->impl;

    for (uint8_t i = 0; i < self->channel_count; i++) {
        music_generator_channel_t *channel = &self->channels[i];
        // channel->elapsed += player->clock->elapsed_ticks;
        if (player->clock->ticks > channel->note_end) {
        // if (channel->elapsed > channel->duration) {
            if (channel->duration > 0) {
                channel->elapsed -= channel->duration;
            } else {
                channel->elapsed = 0;
            }
            __song_generator_change_note(self, player, channel, i);
        }
    }
}

music_generator_t *song_generator_create(music_meta_t *meta, uint8_t channel_count) {
    music_generator_t *self = __music_generator_create(channel_count);
    return song_generator_init(self, meta, channel_count);
}

music_generator_t *song_generator_init(music_generator_t *self, music_meta_t *meta, uint8_t channel_count) {
    __music_generator_init(self, meta, channel_count);
    self->base.update = &__song_generator_update;
    self->state = NULL;
    __song_generator_change_scale(self);
    return self;
}



//**** SCALE GENERATOR ****//
static void __scale_generator_change_scale(music_generator_t *self) {
    // self->scale = scale_generate(NULL, 3, 8);
    scale_state_t *state = (scale_state_t*)self->state;
    state->dir = 1;
    state->interval = 0;
    state->octave = 3;

    if (self->scale != NULL) {
        scale_dispose(&self->scale);
    }

    self->scale = scale_random(self->meta, NULL, true, true, 5);
    for (int i = 0; i < self->channel_count; i++) {
        music_generator_channel_t *channel = &self->channels[i];
        scale_channel_state_t *channel_state = (scale_channel_state_t*)channel->state;
        channel_state->dir = 1;
        channel_state->interval = 0;
        channel_state->octave = 1 + rand_int32(1 + (i * 2), 2 + (i * 2));
    }
    
    debug("scale changed to %s, key=%s, intervals=%i", self->scale->name, self->scale->key->name, self->scale->length);
#if OS_CAPS(CORE_EVENTS)
    event_manager_emit(&self->events, MUSIC_GENERATOR_SCALE_CHANGED, self, self->scale);
#endif
}

static void __scale_generator_change_note(music_generator_t *self, audio_player_t *player, music_generator_channel_t *channel, uint8_t i) {
    scale_state_t *state = (scale_state_t*)self->state;
    sound_change_note(channel->sound, scale_get_note(self->scale, state->interval, state->octave, state->dir > 0));
    channel->sound->start = player->clock->ticks;
}

static void __scale_generator_update(playback_source_t *src, audio_player_t *player) {
    music_generator_t *self = (music_generator_t*)src->impl;
    scale_state_t *state = (scale_state_t*)self->state;

    if (state->duration == 0) {
        state->duration = rhythm_get_duration(&player->rhythm, SCALE_NOTE_LENGTH, false, false);
        for (uint8_t i = 0; i < self->channel_count; i++) {
            music_generator_channel_t *channel = &self->channels[i];
            // TODO: channel settings shouldn't be necessary
            channel->rhythm.note_type = SCALE_NOTE_LENGTH;
            channel->rhythm.dotted = false;
            channel->rhythm.triplet = false;
            channel->duration = rhythm_get_duration(&player->rhythm, channel->rhythm.note_type, channel->rhythm.triplet, channel->rhythm.dotted);
        }
    }

    state->elapsed += player->clock->elapsed;

    if (state->elapsed > state->duration) {
        debug("scale note changing to interval %i", state->interval);

        for (uint8_t i = 0; i < self->channel_count; i++) {
            music_generator_channel_t *channel = &self->channels[i];
            __scale_generator_change_note(self, player, channel, i);
        }

        if (state->duration > 0) {
            state->elapsed -= state->duration;
        } else {
            state->elapsed = 0;
        }

        if (state->dir > 0 && state->interval >= self->scale->length) {
            state-> dir = -1;
            state->interval = self->scale->length - 1;
        } else if (state->dir < 0 && state->interval <= 0) {
            __scale_generator_change_scale(self);
            state-> dir = 1;
            state->interval = 0;
        } else {
            state->interval += state->dir;
        }
    }
}

music_generator_t *scale_generator_create(music_meta_t *meta, uint8_t channel_count) {
    music_generator_t *self = __music_generator_create(channel_count);
    return scale_generator_init(self, meta, channel_count);
}

music_generator_t *scale_generator_init(music_generator_t *self, music_meta_t *meta, uint8_t channel_count) {
    __music_generator_init(self, meta, channel_count);
    self->base.update = &__scale_generator_update;
    scale_state_t *state = (scale_state_t*)mem->alloc(sizeof(scale_state_t));
    self->state = state;
    state->dir = 1;
    state->interval = 0;
    state->duration = 0;

#if OS_CAPS(CORE_EVENTS)
    event_manager_add_event(&self->events, MUSIC_GENERATOR_SCALE_CHANGED);
    event_manager_add_event(&self->events, MUSIC_GENERATOR_RHYTHM_CHANGED);
    event_manager_add_event(&self->events, MUSIC_GENERATOR_NOTE_CHANGED);
#endif

    for (int i = 0; i < channel_count; i++) {
        scale_channel_state_t *state = mem->alloc(sizeof(scale_channel_state_t));
        self->channels[i].state = state;
        state->dir = 0;
        state->interval = 0;
        state->octave = 0;
    }
    
    __scale_generator_change_scale(self);
    return self;
}

#endif
#endif

#endif