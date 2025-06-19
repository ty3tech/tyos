#include "t3/audio/staff.h"
#include "t3/containers/pool.h"


#if OS_CAPS(AUDIO_STAFF)


static pool_t __staff_event_pool;


music_staff_event_t *music_staff_event_create() {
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

    music_staff_event_init(event);

    return event;
}

code_t music_staff_event_init(music_staff_event_t *event) {
    validatec(event != NULL, CODE_NULL_REF);

    rhythmic_timeline_event_init(&event->base);
    event->eargs = NULL; // event arguments, can be set later
    event->base.impl = event;
    event->is_active = false;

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

    if (self->timeline.base == NULL) {
        warn("__music_staff_init: timeline.base is NULL, allocating default rhythmic_timeline");
        self->timeline.base = (rhythmic_timeline_t *)MALLOC(sizeof(rhythmic_timeline_t));
        if (self->timeline.base == NULL) {
            return error(CODE_ALLOC_FAIL, "Failed to allocate memory for music_timeline_t");
        }
    }
    
    rhythmic_timeline_set_elapsed(self->timeline.base, config->elapsed);

    return CODE_SUCCESS;
}

index_t music_staff_get_measure_at(music_staff_t *self, ticks_t ticks) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->measure_count > 0, CODE_INVALID_STATE);

    ticks_t measure_duration = rhythm_get_bar_duration(self->timeline.base->rhythm);
    index_t measure_index = (index_t)(ticks / measure_duration);

    if (measure_index < 0 || measure_index >= self->measure_count) {
        return INDEX_INVALID; // out of bounds
    }

    return measure_index;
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



static void __music_staff_init(void *args) {
#if CFG_MUSIC_STAFF_EVENT_POOL_ENABLED
    pool_config_t pool_args = POOL_CONFIG(
        debug_name_init("music_staff_event_pool"),
        .item_type = {.datatype = DATATYPE_OBJECT, .size_hint = sizeof(music_staff_event_t *)},
        .init_capacity = 24,
        .item_init.prealloc = true,
        .preserve_returned_values = true,
        .auto_expand = true,
    );
    try(pool_init(&__staff_event_pool, &pool_args));
#endif
}

STARTUP_TASK(__music_staff_init, PRIORITY_MIN, NULL);

#endif
