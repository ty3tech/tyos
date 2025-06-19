#include "t3/audio/song.h"
#include "t3/rand.h"
#include "t3/core/log.h"


#if OS_CAPS(AUDIO_SONG)

#define SONG_GEN_DEBUG_LOG 0

id32_t MUSIC_GENERATOR_NOTE_CHANGED_EVENT = 1000;
id32_t MUSIC_GENERATOR_SCALE_CHANGED_EVENT = 1001;
id32_t MUSIC_GENERATOR_RHYTHM_CHANGED_EVENT = 1002;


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



//**** COMMON ****//
static sound_t *__music_generator_get_channel(playback_source_t *src, uint8_t channel) {
    music_generator_t *self = (music_generator_t*)src->impl;

    if (channel < self->config.channel_count) {
        return self->channels[channel].sound;
    } else {
        return NULL;
    }
}

static music_generator_t *__music_generator_create(audio_player_t *player, music_generator_config_t *config) {
    music_generator_t *self = (music_generator_t*)MALLOC(sizeof(music_generator_t));
    return self;
}

static code_t __music_generator_init(music_generator_t *self, audio_player_t *player, 
    music_generator_config_t *config, music_generator_mode_t mode) {
    if (config == NULL) {
        music_generator_config_t tmp = MUSIC_GENERATOR_CONFIG();
        config = &tmp;
    }

    if (config->channel_count < 1) {
        return error(CODE_INVALID_ARGS, "__music_generator_init: channel count must be at least 1");
    }

    if (config->meta == NULL) {
        warn("__music_generator_init: music meta is NULL, allocating default meta");
        config->meta = MALLOC(sizeof(music_meta_t));
        try_fail(music_init(config->meta));
    }
    
    self->base.impl = self;
    self->mode = mode;
    self->config = *config;
    self->base.get_channel = &__music_generator_get_channel;
    self->base.update = NULL;

    try_fail(music_staff_init(&self->staff, &MUSIC_STAFF_CONFIG(
        .clef = MUSIC_CLEF_TREBLE, 
        .timeline = &player->timeline,
        .measure_count = 0, // infinite timeline
        .elapsed = 0
    )));
    
    self->channels = (music_generator_channel_t*)MALLOC(sizeof(music_generator_channel_t) * self->config.channel_count);
    self->scale = NULL;

#if OS_CAPS(CORE_EVENTS)
    event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_PTR));

    event_manager_add_event(&self->events, &MUSIC_GENERATOR_SCALE_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_RHYTHM_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_NOTE_CHANGED_EVENT);
#endif

    for (int i = 0; i < self->config.channel_count; i++) {
        self->channels[i].ch_num = i;
        // use the audio impl to create the sound if it exists
        self->channels[i].sound = (player->audio != NULL && player->audio->create_sound != NULL) ? 
            player->audio->create_sound(player->audio) : sound_create();
        self->channels[i].octave = 0;
        self->channels[i].duration = 0;
        self->channels[i].elapsed = 0;

        self->channels[i].sound->note.note_rhythm.duration = NOTE_DURATION_QUARTER;
        note_rhythm_set_tuplet(&self->channels[i].sound->note.note_rhythm, false);
        note_rhythm_set_dotted(&self->channels[i].sound->note.note_rhythm, 0);
        self->channels[i].state = NULL;
    }

    return CODE_SUCCESS;
}

void music_generator_dispose(music_generator_t *self) {
    if (self->scale != NULL) {
        scale_dispose(&self->scale);
    }

    for (int i = 0; i < self->config.channel_count; i++) {
        music_generator_channel_t *channel = &self->channels[i];
        sound_dispose(channel->sound);
        mem->try_free(channel->state);
    }

    mem->try_free(self->channels);
    mem->try_free(self->state);
    mem->try_free(self);
}




//**** SONG GENERATOR ****//
static void __song_generator_change_scale(music_generator_t *self, music_scale_t *scale) {
    if (self->scale != NULL) {
        scale_dispose(&self->scale);
    }

    if (scale != NULL) {
        self->scale = scale;
    } else {
        self->scale = scale_random(self->config.meta, NULL, true, true, 5);
    }

    for (int i = 0; i < self->config.channel_count; i++) {
        self->channels[i].octave = 1 + rand_range32(1 + (i * 2), 2 + (i * 2));
    }
#if SONG_GEN_DEBUG_LOG
    debug("scale changed to %s, key=%s, intervals=%i", self->scale->name, self->scale->key->name, self->scale->length);
#endif

#if OS_CAPS(CORE_EVENTS)
    event_manager_emit(&self->events, &MUSIC_GENERATOR_SCALE_CHANGED_EVENT, self, self->scale);
#endif

    if (self->config.scale_change_interval.start > 0) {
        ticks_t scale_change;
        if (self->config.scale_change_interval.length > 0) {
            scale_change = self->config.scale_change_interval.start + rand_range64(0, self->config.scale_change_interval.length);
        } else {
            scale_change = self->config.scale_change_interval.start;
        }
        self->next_scale_change = get_ticks() + scale_change;
    }
}

static void __song_generator_change_rhythm(music_generator_t *self, audio_player_t *player) {
    rhythm_t tmp;
    rhythm_random(&tmp);
    audio_player_change_rhythm(player, tmp.tempo, tmp.meter.top, tmp.meter.bottom);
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

        sound_change_note(channel->sound, scale_get_note(self->scale, rand_len(0, self->scale->length), channel->octave + oct_adj, true));
        channel->sound->start = player->clock->ticks;
        channel->sound->note.start = channel->sound->start;
#if SONG_GEN_DEBUG_LOG
        debug("    channel %i note changed:", i);
        note_print(channel->sound->note.music_note);
#endif

#if OS_CAPS(CORE_EVENTS)
        event_manager_emit(&self->events, &MUSIC_GENERATOR_NOTE_CHANGED_EVENT, self, channel);
#endif
    }

    uint8_t types_per_ch = NOTE_TYPE_COUNT / self->config.channel_count;
    uint8_t unused_types = NOTE_TYPE_COUNT % self->config.channel_count;
    uint8_t type_start = 1 + (types_per_ch * channel->ch_num);
    uint8_t type_end = type_start + types_per_ch + unused_types;
    
    channel->sound->note.note_rhythm.duration = (note_duration_t)rand_byte(type_start, type_end);
    note_rhythm_set_dotted(&channel->sound->note.note_rhythm, rand_chance(.05));
    note_rhythm_set_tuplet(&channel->sound->note.note_rhythm, rand_chance(.05));
    note_rhythm_set_tied(&channel->sound->note.note_rhythm, rand_chance(.05));
    // channel->note_end = player->clock->ticks + rhythm_get_note_duration(&player->rhythm, channel->rhythm.duration, channel->rhythm.triplet, channel->rhythm.dotted);
    channel->sound->end = player->clock->ticks + rhythm_get_note_duration(&player->rhythm, 
        channel->sound->note.note_rhythm.duration, 
        note_rhythm_is_tuplet(&channel->sound->note.note_rhythm), 
        note_rhythm_is_dotted(&channel->sound->note.note_rhythm, 1));
    channel->sound->note.end = channel->sound->end;
}

static void __song_generator_update(playback_source_t *src, audio_player_t *player) {
    music_generator_t *self = (music_generator_t*)src->impl;

    if (self->next_scale_change > 0 && get_ticks() >= self->next_scale_change) {
        __song_generator_change_scale(self, NULL);
    }

    if (self->next_rhythm_change > 0 && get_ticks() >= self->next_rhythm_change) {
        __song_generator_change_rhythm(self, player);
    }

    for (uint8_t i = 0; i < self->config.channel_count; i++) {
        music_generator_channel_t *channel = &self->channels[i];
        // channel->elapsed += player->clock->elapsed_ticks;
        if (player->clock->ticks > channel->sound->note.end) {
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

music_generator_t *song_generator_create(audio_player_t *player, music_generator_config_t *config) {
    music_generator_t *self = __music_generator_create(player, config);
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "song_generator_create: failed to allocate memory for music_generator_t");
        return NULL;
    }
    if_not_try(song_generator_init(self, player, config)) {
        music_generator_dispose(self);
        return NULL;
    }

    return self;
}

code_t song_generator_init(music_generator_t *self, audio_player_t *player, music_generator_config_t *config) {
    try_fail(__music_generator_init(self, player, config, MUSIC_GENERATOR_MODE_SONG));
    self->base.update = &__song_generator_update;
    self->state = NULL;
    __song_generator_change_scale(self, self->config.scale);
    return CODE_SUCCESS;
}



void scale_generator_dispose(music_generator_t *self) {
    music_generator_dispose(self);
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

    self->scale = scale_random(self->config.meta, NULL, true, true, 5);
    for (int i = 0; i < self->config.channel_count; i++) {
        music_generator_channel_t *channel = &self->channels[i];
        scale_channel_state_t *channel_state = (scale_channel_state_t*)channel->state;
        channel_state->dir = 1;
        channel_state->interval = 0;
        channel_state->octave = 1 + rand_range32(1 + (i * 2), 2 + (i * 2));
    }
    
    debug("scale changed to %s, key=%s, intervals=%i", self->scale->name, self->scale->key->name, self->scale->length);
#if OS_CAPS(CORE_EVENTS)
    event_manager_emit(&self->events, &MUSIC_GENERATOR_SCALE_CHANGED_EVENT, self, self->scale);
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
        state->duration = rhythm_get_note_duration(&player->rhythm, SCALE_NOTE_LENGTH, false, false);
        for (uint8_t i = 0; i < self->config.channel_count; i++) {
            music_generator_channel_t *channel = &self->channels[i];
            // TODO: channel settings shouldn't be necessary
            channel->sound->note.note_rhythm.duration = SCALE_NOTE_LENGTH;
            note_rhythm_set_dotted(&channel->sound->note.note_rhythm, false);
            note_rhythm_set_tuplet(&channel->sound->note.note_rhythm, false);
            channel->duration = rhythm_get_note_duration(&player->rhythm, 
                channel->sound->note.note_rhythm.duration, 
                note_rhythm_is_tuplet(&channel->sound->note.note_rhythm),
                note_rhythm_is_dotted(&channel->sound->note.note_rhythm, 1));
        }
    }

    state->elapsed += player->clock->elapsed;

    if (state->elapsed > state->duration) {
        debug("scale note changing to interval %i", state->interval);

        for (uint8_t i = 0; i < self->config.channel_count; i++) {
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

music_generator_t *scale_generator_create(audio_player_t *player, music_generator_config_t *config) {
    music_generator_t *self = __music_generator_create(player, config);
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "scale_generator_create: failed to allocate memory for music_generator_t");
        return NULL;
    }
    if_not_try(scale_generator_init(self, player, config)) {
        music_generator_dispose(self);
        return NULL;
    }
    return self;
}

code_t scale_generator_init(music_generator_t *self, audio_player_t *player, music_generator_config_t *config) {
    try_fail(__music_generator_init(self, player, config, MUSIC_GENERATOR_MODE_SCALE));
    self->base.update = &__scale_generator_update;
    scale_state_t *state = (scale_state_t*)mem->alloc(sizeof(scale_state_t));
    self->state = state;
    state->dir = 1;
    state->interval = 0;
    state->duration = 0;

#if OS_CAPS(CORE_EVENTS)
    event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_PTR));

    event_manager_add_event(&self->events, &MUSIC_GENERATOR_SCALE_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_RHYTHM_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_NOTE_CHANGED_EVENT);
#endif

    for (int i = 0; i < self->config.channel_count; i++) {
        scale_channel_state_t *state = mem->alloc(sizeof(scale_channel_state_t));
        self->channels[i].state = state;
        state->dir = 0;
        state->interval = 0;
        state->octave = 0;
    }
    
    __scale_generator_change_scale(self);
    return CODE_SUCCESS;
}

void song_generator_dispose(music_generator_t *self) {
    music_generator_dispose(self);
}
    

#endif
#endif

#endif