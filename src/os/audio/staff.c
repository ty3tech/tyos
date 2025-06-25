#include "t3/audio/staff.h"
#include "t3/containers/pool.h"


#if OS_CAPS(AUDIO_STAFF)


#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
static pool_t __staff_event_pool;
#endif
#if MUSIC_STAFF_NOTE_POOL_ENABLED
static pool_t __staff_note_pool;
#endif


music_staff_event_t *music_staff_event_create(music_staff_t *self) {
    music_staff_event_t *event = NULL;

#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
    event = pool_take(&__staff_event_pool);
#endif
    if (event == NULL) {
        event = (music_staff_event_t *)MALLOC(sizeof(music_staff_event_t));

        if (event == NULL) {
            error(CODE_ALLOC_FAIL, "Failed to allocate memory for music_staff_event_t");
            return NULL;
        }
    }

    music_staff_event_init(self, event);

    return event;
}

code_t music_staff_event_init(music_staff_t *self, music_staff_event_t *event) {
    validatec(event != NULL, CODE_NULL_REF);

    rhythmic_event_init(&event->base);
    event->base.event_type = RHYTHMIC_EVENT_TYPE_STAFF;
    event->base.timeline = self->timeline.base;
    event->base.impl = event;
    event->base.event_pos = self->timeline.base->pos; // set the event position to the current timeline position

    event->staff_event_type = MUSIC_STAFF_EVENT_NONE; // default to no specific staff event type
    event->eargs = NULL; // event arguments, can be set later
    event->base.impl = event;
    event->is_active = false;
    event->channel = 0;

    return CODE_SUCCESS;
}

void music_staff_event_dispose(music_staff_event_t *event) {
    if (event == NULL) {
        return;
    }
#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
    if (!pool_return(&__staff_event_pool, event)) {
        // If returning to pool fails, free the memory
        TRY_FREE(event);
    }
#else
    TRY_FREE(event);
#endif
}




music_clef_root_t music_clef_get_root(music_clef_t clef) {
    switch (clef) {
        case MUSIC_CLEF_FRENCH_VIOLIN:
        case MUSIC_CLEF_TREBLE:
            return MUSIC_CLEF_ROOT_G; // G clef
        case MUSIC_CLEF_SOPRANO:
        case MUSIC_CLEF_MEZZO_SOPRANO:
        case MUSIC_CLEF_ALTO:
        case MUSIC_CLEF_TENOR:
        case MUSIC_CLEF_BARITONE_C:
            return MUSIC_CLEF_ROOT_C; // C clef
        case MUSIC_CLEF_BARITONE:
        case MUSIC_CLEF_BASS:
        case MUSIC_CLEF_SUBBASS:
            return MUSIC_CLEF_ROOT_F; // F clef
        default:
            return MUSIC_CLEF_ROOT_CUSTOM; // Default to G clef
    }
}

music_note_t *music_clef_get_root_note(music_clef_t clef) {
    music_clef_root_t root = music_clef_get_root(clef);

    switch (root) {
        case MUSIC_CLEF_ROOT_G:
            return music_note_find(MUSIC_PITCH_G, MUSIC_OCTAVE_4); // G clef
        case MUSIC_CLEF_ROOT_F:
            return music_note_find(MUSIC_PITCH_F, MUSIC_OCTAVE_3); // F clef
        case MUSIC_CLEF_ROOT_C:
            return music_note_find(MUSIC_PITCH_C, MUSIC_OCTAVE_4); // C clef
        default:
            return NULL; // not sure what to return for custom clefs or unknown clefs...
    }
}

code_t music_staff_init(music_staff_t *self, music_staff_config_t *config) {
    validatec(self != NULL, CODE_NULL_REF);

    if (config == NULL) {
        config = &MUSIC_STAFF_CONFIG();
    }

    self->clef = config->clef;
    self->timeline.base = config->timeline;
    // self->timeline->base->pos = config->elapsed;
    self->measure_count = config->measure_count;
    self->key = config->key;

    if (self->key == NULL) {
        music_meta_t *meta = music_meta_get();

        if (meta == NULL) {
            return error(CODE_NULL_REF, "music_staff_init: music_meta is NULL");
        }

        // choose a default key, CMAJ?
        self->key = &meta->all_keys[0];
    }
    
    if (self->timeline.base == NULL) {
        warn("__music_staff_init: timeline.base is NULL, allocating default rhythmic_timeline");
        self->timeline.base = (rhythmic_timeline_t *)MALLOC(sizeof(rhythmic_timeline_t));
        if (self->timeline.base == NULL) {
            return error(CODE_ALLOC_FAIL, "Failed to allocate memory for music_timeline_t");
        }
    }

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_key_changed);
#endif
    
    rhythmic_timeline_set_elapsed(self->timeline.base, config->elapsed);

    return CODE_SUCCESS;
}

index_t music_staff_get_measure_at(music_staff_t *self, ticks_t ticks) {
    validatec(self != NULL, CODE_NULL_REF);

    ticks_t measure_duration = rhythm_get_bar_duration(self->timeline.base->rhythm);
    index_t measure_index = (index_t)(ticks / measure_duration);

    if (measure_index < 0 || (self->measure_count > 0 && measure_index >= self->measure_count)) {
        error(CODE_OUT_OF_BOUNDS, "music_staff_get_measure_at: measure index out of range");
        return INDEX_INVALID; // out of bounds
    }

    return measure_index;
}

code_t music_staff_change_key(music_staff_t *self, music_key_t *key) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(key != NULL, CODE_NULL_REF);

    self->key = key;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_key_changed, self, key);
#endif

    music_staff_event_t *event = music_staff_event_create(self);
    if (event == NULL) {
        return error(CODE_ALLOC_FAIL, "Failed to create music_staff_event_t for key change");
    }

    event->staff_event_type = MUSIC_STAFF_EVENT_KEY;
    event->channel = 0;
    event->is_active = true;

    return rhythmic_timeline_add_event(self->timeline.base, &event->base);
}

code_t music_staff_add_note(music_staff_t *self, music_staff_note_t *staff_note) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(staff_note != NULL, CODE_NULL_REF);

    music_staff_event_t *event = music_staff_event_create(self);
    if (event == NULL) {
        return error(CODE_ALLOC_FAIL, "Failed to create music_staff_event_t for note");
    }

    event->staff_event_type = MUSIC_STAFF_EVENT_NOTE;
    event->channel = 0; // set the channel from the note
    event->is_active = true;
    event->eargs = (impl_t)staff_note; // store the staff note as event arguments

    return rhythmic_timeline_add_event(self->timeline.base, &event->base);
}

code_t music_staff_update(music_staff_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->timeline.base != NULL, CODE_NULL_REF);

    rhythmic_timeline_update(self->timeline.base);
    
    return CODE_SUCCESS;
}

void music_staff_dispose(music_staff_t *self) {
    if (self == NULL) return;

    // Dispose of the rhythm if it was allocated by this staff
    // if (self->rhythm != NULL && self->rhythm->owner == self) {
    //     rhythm_dispose(self->rhythm);
    //     self->rhythm = NULL;
    // }

    // TODO: do we need to track ownership of the base timeline? it may not belong to this staff
    if (self->timeline.base != NULL) { // && self->timeline.base->owner == self) {
        rhythmic_timeline_dispose(self->timeline.base);
    }
}





music_staff_note_t *music_staff_note_create(music_staff_t *self) {
    music_staff_note_t *staff_note = NULL;

#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
    staff_note = pool_take(&__staff_event_pool);
#endif
    if (staff_note == NULL) {
        staff_note = (music_staff_note_t *)MALLOC(sizeof(music_staff_note_t));

        if (staff_note == NULL) {
            error(CODE_ALLOC_FAIL, "Failed to allocate memory for music_staff_event_t");
            return NULL;
        }
    }

    music_staff_note_init(self, staff_note);

    return staff_note;
}

code_t music_staff_note_init(music_staff_t *self, music_staff_note_t *staff_note) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(staff_note != NULL, CODE_NULL_REF);

    staff_note->note = NULL; // no note assigned yet
    staff_note->pos = self->timeline.base->pos; // set the position to the current timeline position
    staff_note->note_rhythm = NOTE_RHYTHM_QUARTER(); // default note rhythm
    staff_note->articulation = MUSIC_STAFF_ARTICULATION_NONE; // default articulation
    staff_note->ornament = MUSIC_STAFF_ORNAMENT_NONE; // default ornament
    staff_note->accidental = MUSIC_STAFF_ACCIDENTAL_NONE; // default accidental
    staff_note->microtone = MUSIC_STAFF_MICROTONE_NONE; // default microtone

    return CODE_SUCCESS;
}




static void __music_staff_init(void *args) {
#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
    pool_config_t pool_args = POOL_CONFIG(
        debug_name_init("music_staff_event_pool"),
        .item_type = {.datatype = DATATYPE_OBJECT, .size_hint = sizeof(music_staff_event_t)},
        .init_capacity = 24,
        .item_init.prealloc = true,
        .preserve_returned_values = true,
        .auto_expand = true,
    );
    try(pool_init(&__staff_event_pool, &pool_args));
#endif

#if MUSIC_STAFF_NOTE_POOL_ENABLED
    pool_config_t note_pool_args = POOL_CONFIG(
        debug_name_init("music_staff_note_pool"),
        .item_type = {.datatype = DATATYPE_OBJECT, .size_hint = sizeof(music_staff_note_t)},
        .init_capacity = 32,
        .item_init.prealloc = true,
        .preserve_returned_values = true,
        .auto_expand = true,
    );
    try(pool_init(&__staff_note_pool, &note_pool_args));
#endif
}

STARTUP_TASK(__music_staff_init, PRIORITY_MIN, NULL);

#endif
