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

static code_t __music_generator_channel_init(music_generator_channel_t *channel, 
    uint8_t ch_num, audio_player_t *player) {
    channel->ch_num = ch_num;
    // use the audio impl to create the sound if it exists
    channel->sound = (player->audio != NULL && player->audio->create_sound != NULL) ? 
        player->audio->create_sound(player->audio) : sound_create();
    channel->octave = 0;
    channel->duration = 0;
    channel->elapsed = 0;

    channel->sound->note.note_rhythm.duration = NOTE_DURATION_QUARTER;
    note_rhythm_set_tuplet(&channel->sound->note.note_rhythm, false);
    note_rhythm_set_dotted(&channel->sound->note.note_rhythm, 0);
    channel->state = NULL;

    linklist_config_t list_cfg = {
        .auto_expand = true,
        .init_capacity = 32,
    };
    return linklist_init(&channel->notes, &list_cfg);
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
    self->staff = config->staff;

    if (self->staff == NULL) {
        self->staff = (music_staff_t*)MALLOC(sizeof(music_staff_t));
        if (self->staff == NULL) {
            return error(CODE_ALLOC_FAIL, "__music_generator_init: failed to allocate memory for music staff");
        }

        try_fail(music_staff_init(self->staff, &MUSIC_STAFF_CONFIG(
            .clef = MUSIC_CLEF_TREBLE, 
            .timeline = &player->timeline,
            .measure_count = 0, // infinite timeline
        )));
    }
    
    self->channels = (music_generator_channel_t*)MALLOC(sizeof(music_generator_channel_t) * self->config.channel_count);
    self->scale = NULL;

    if (config->log != NULL) {
        self->log = config->log;
    } else if (config->log_config != NULL) {
        self->log = MALLOC0(sizeof(component_log_t));
    }

    if (self->log != NULL) {
        component_log_init(self->log, self, "music_generator", config->log_config);
    }
    
#if OS_CAPS(CORE_EVENTS)
    event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_PTR));

    event_manager_add_event(&self->events, &MUSIC_GENERATOR_SCALE_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_RHYTHM_CHANGED_EVENT);
    event_manager_add_event(&self->events, &MUSIC_GENERATOR_NOTE_CHANGED_EVENT);
#endif

    for (uint8_t i = 0; i < self->config.channel_count; i++) {
        __music_generator_channel_init(&self->channels[i], i, player);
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
static void __song_generator_change_key(music_generator_t *self, music_key_t *key) {
    if (key == NULL) {
        key = key_random(self->config.meta);
    }

    while (key == self->staff->key) {
        // if the key is the same as the current key, get a new one
        key = key_random(self->config.meta);
    }
    
    music_staff_change_key(self->staff, key);
}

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

static music_staff_note_t *__song_generator_add_note(music_generator_t *self, audio_player_t *player, music_generator_channel_t *channel,
    rhythmic_pos_t start_pos) {
    music_staff_note_t *staff_note = music_staff_note_create(self->staff);
    if (staff_note == NULL) {
        error(CODE_ALLOC_FAIL, "__song_generator_change_note: failed to allocate memory for music_staff_note_t");
        return NULL;
    }

    music_staff_note_t *prev_note = linklist_get_tail(&channel->notes);
    
    if (rand_chance(.25)) {
        // note is a rest
        channel->sound->note.music_note = NULL;
        staff_note->note = MUSIC_NOTE_REST;
    } else {
        float r = randf();
        int8_t oct_adj;
        if (r < .1) oct_adj = -2;
        else if (r < .35) oct_adj = -1;
        else if (r < .65) oct_adj = 0;
        else if (r < .9) oct_adj = 1;
        else oct_adj = 2;

        music_note_t *note = scale_get_note(self->scale, rand_len(0, self->scale->length), channel->octave + oct_adj, true);
        staff_note->note = note;
    }

    uint8_t types_per_ch = NOTE_TYPE_COUNT / self->config.channel_count;
    uint8_t unused_types = NOTE_TYPE_COUNT % self->config.channel_count;
    uint8_t type_start = 1 + (types_per_ch * channel->ch_num);
    uint8_t type_end = type_start + types_per_ch + unused_types;
    
    staff_note->note_rhythm.duration = (note_duration_t)rand_byte(type_start, type_end);
    staff_note->pos = start_pos;

    note_rhythm_set_dotted(&staff_note->note_rhythm, rand_chance(.05) ? (rand_chance(.025) ? 2 : 1) : 0);
    if (rand_chance(.05)) {
        // if the note is a tuplet, set the tuplet
        tuplet_t tuplet = tuplet_random(staff_note->note_rhythm.duration);
        note_rhythm_set_tuplet(&staff_note->note_rhythm, &tuplet);
    } else {
        // otherwise, clear the tuplet
        note_rhythm_set_tuplet(&staff_note->note_rhythm, NULL);
    }
    note_rhythm_set_tied(&staff_note->note_rhythm, rand_chance(.05));

    ticks_t note_duration = rhythm_get_note_duration(&player->rhythm, 
        staff_note->note_rhythm.duration, 
        &staff_note->note_rhythm.tuplet,
        note_rhythm_get_dot_count(&staff_note->note_rhythm));
    
    
    // update channel sound
    // channel->sound->end = player->clock->ticks + rhythm_get_note_duration(&player->rhythm, 
    //     staff_note->note_rhythm.duration, 
    //     note_rhythm_is_tuplet(&staff_note->note_rhythm), 
    //     note_rhythm_is_dotted(&staff_note->note_rhythm, 1));
    sound_change_note(channel->sound, staff_note->note);
    channel->sound->start = staff_note->pos.ticks;
    channel->sound->note.start = staff_note->pos.ticks;
    channel->sound->end = staff_note->pos.ticks + note_duration;
    channel->sound->note.end = channel->sound->end;

    channel->duration = channel->sound->end;

    music_staff_event_t *note_event = music_staff_event_create(self->staff);
    if (note_event == NULL) {
        error(CODE_ALLOC_FAIL, "__song_generator_add_note: failed to allocate memory for music_staff_note_event_t");
        return NULL;
    }
    note_event->eargs = staff_note;
    note_event->channel = channel->ch_num;
    note_event->staff_event_type = MUSIC_STAFF_EVENT_NOTE;
    note_event->base.impl = note_event;
    note_event->base.event_pos = staff_note->pos;
    note_event->base.duration.type = RHYTHMIC_MEASUREMENT_TYPE_TICKS;
    note_event->base.duration.ticks = note_duration;
    rhythmic_timeline_add_event(self->staff->timeline.base, &note_event->base);

    component_info(self->log, "__song_generator_add_note: added note [%s/%d] to channel %i at ticks pos %lu, duration %i",
        staff_note->note == MUSIC_NOTE_REST ? "rest" : staff_note->note->name, staff_note->note_rhythm.duration,
        channel->ch_num, staff_note->pos.ticks, staff_note->note_rhythm.duration);
    
    return staff_note;
}

static void __song_generator_add_notes(music_generator_t *self, audio_player_t *player, music_generator_channel_t *channel,
    rhythmic_measurement_t span) {
    
    music_staff_note_t *last_note = linklist_get_tail(&channel->notes);
    ticks_t end_ticks = 0;
    if (span.is_relative) {
        end_ticks = channel->duration + span.ticks;
    } else {
        end_ticks = span.ticks;
    }

    rhythmic_pos_t start_pos = rhythmic_pos_from_ticks(&player->rhythm, channel->duration);

    uint16_t attempts = 0;
    while (channel->duration < end_ticks && attempts < 1000) {
        // TODO: is this automatic rest insertion really needed?
        // if the last note is not a rest, add a rest before the new note
        // if (last_note != NULL && last_note->note != MUSIC_NOTE_REST) {
        //     start_pos.ticks += rhythm_get_note_duration(&player->rhythm, NOTE_DURATION_QUARTER, NULL, 0);
        // }

        music_staff_note_t *staff_note = __song_generator_add_note(self, player, channel, start_pos);
        if (staff_note == NULL) {
            error(CODE_ALLOC_FAIL, "__song_generator_add_notes: failed to allocate memory for music_staff_note_t");
            return;
        }

        rhythmic_pos_set_ticks(&start_pos, self->staff->timeline.base->rhythm, channel->duration);
        last_note = staff_note;
        attempts++;
    }
}

// static void __song_generator_change_note(music_generator_t *self, audio_player_t *player, music_generator_channel_t *channel) {
//     music_staff_note_t *staff_note = music_staff_note_create(self->staff);
//     if (staff_note == NULL) {
//         error(CODE_ALLOC_FAIL, "__song_generator_change_note: failed to allocate memory for music_staff_note_t");
//         return;
//     }
    
//     if (rand_chance(.25)) {
//         channel->sound->note.music_note = NULL;
//     } else {
//         float r = randf();
//         int8_t oct_adj;
//         if (r < .1) oct_adj = -2;
//         else if (r < .35) oct_adj = -1;
//         else if (r < .65) oct_adj = 0;
//         else if (r < .9) oct_adj = 1;
//         else oct_adj = 2;

//         music_note_t *note = scale_get_note(self->scale, rand_len(0, self->scale->length), channel->octave + oct_adj, true);
//         staff_note->note = note;
        
//         sound_change_note(channel->sound, note);
//         channel->sound->start = player->clock->ticks;
//         channel->sound->note.start = channel->sound->start;
// #if SONG_GEN_DEBUG_LOG
//         debug("    channel %i note changed:", i);
//         note_print(channel->sound->note.music_note);
// #endif

// #if OS_CAPS(CORE_EVENTS)
//         event_manager_emit(&self->events, &MUSIC_GENERATOR_NOTE_CHANGED_EVENT, self, channel);
// #endif
//     }

//     uint8_t types_per_ch = NOTE_TYPE_COUNT / self->config.channel_count;
//     uint8_t unused_types = NOTE_TYPE_COUNT % self->config.channel_count;
//     uint8_t type_start = 1 + (types_per_ch * channel->ch_num);
//     uint8_t type_end = type_start + types_per_ch + unused_types;
    
//     channel->sound->note.note_rhythm.duration = (note_duration_t)rand_byte(type_start, type_end);
//     note_rhythm_set_dotted(&channel->sound->note.note_rhythm, rand_chance(.05));
//     note_rhythm_set_tuplet(&channel->sound->note.note_rhythm, rand_chance(.05));
//     note_rhythm_set_tied(&channel->sound->note.note_rhythm, rand_chance(.05));
//     // channel->note_end = player->clock->ticks + rhythm_get_note_duration(&player->rhythm, channel->rhythm.duration, channel->rhythm.triplet, channel->rhythm.dotted);
//     channel->sound->end = player->clock->ticks + rhythm_get_note_duration(&player->rhythm, 
//         channel->sound->note.note_rhythm.duration, 
//         note_rhythm_is_tuplet(&channel->sound->note.note_rhythm), 
//         note_rhythm_is_dotted(&channel->sound->note.note_rhythm, 1));
//     channel->sound->note.end = channel->sound->end;

    

//     staff_note->note = channel->sound->note.music_note;
//     staff_note->note_rhythm = channel->sound->note.note_rhythm;
// }

ticks_t music_generator_get_duration(music_generator_t *self) {
    ticks_t duration = 0;
    for (uint8_t i = 0; i < self->config.channel_count; i++) {
        if (self->channels[i].duration > duration) {
            duration = self->channels[i].duration;
        }
    }
    return duration;
}

static void __song_generator_update(playback_source_t *src, audio_player_t *player) {
    music_generator_t *self = (music_generator_t*)src->impl;

    if (self->next_scale_change > 0 && get_ticks() >= self->next_scale_change) {
        __song_generator_change_scale(self, NULL);
    }

    if (self->next_rhythm_change > 0 && get_ticks() >= self->next_rhythm_change) {
        __song_generator_change_rhythm(self, player);
    }

    ticks_t duration = music_generator_get_duration(self);

    if (duration < player->timeline.clock->ticks || (duration - player->timeline.clock->ticks) < 10000) {
        component_info(self->log, "__song_generator_update: duration %lu is less than player clock ticks %lu, adding new notes",
            duration, player->timeline.clock->ticks);

        for (uint8_t i = 0; i < self->config.channel_count; i++) {
            music_generator_channel_t *channel = &self->channels[i];
            __song_generator_add_notes(self, player, channel, 
                (rhythmic_measurement_t){
                    .is_relative = true,
                    .ticks = rhythm_get_bar_duration(self->staff->timeline.base->rhythm) * 8,
                });
        }

    }

    // for (uint8_t i = 0; i < self->config.channel_count; i++) {
    //     music_generator_channel_t *channel = &self->channels[i];
    //     // channel->elapsed += player->clock->elapsed_ticks;
    //     if (player->clock->ticks > channel->sound->note.end) {
    //     // if (channel->elapsed > channel->duration) {
    //         if (channel->duration > 0) {
    //             channel->elapsed -= channel->duration;
    //         } else {
    //             channel->elapsed = 0;
    //         }
    //         __song_generator_change_note(self, player, channel);
    //     }
    // }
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
    for (uint8_t ich = 0; ich < config->channel_count; ich++) {
        // generate enough initial notes for each channel to fill at least the visible staff
        music_generator_channel_t *channel = &self->channels[ich];
        rhythmic_measurement_t span = {
            .is_relative = false,
            .ticks = rhythm_get_bar_duration(self->staff->timeline.base->rhythm) * 8,
        };
        __song_generator_add_notes(self, player, channel, span);
    }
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
                &channel->sound->note.note_rhythm.tuplet,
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