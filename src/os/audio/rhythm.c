#include "t3/core.h"
#include "t3/rand.h"
#include "t3/core/time.h"
#include "t3/audio/rhythm.h"
#include "t3/containers/sortlist.h"


//**** RHYTHM ****//
static void __rhythm_calc_durations(rhythm_t *self) {
    self->beat_duration = time_convert(60.0 / self->tempo, TIME_PREC_S, TIME_PREC_TICKS);

    if (self->timecode_precision == 0) {
        error(CODE_INVALID_ARGS, "timecode_precision cannot be 0");
        self->timecode_precision = TIMECODE_PRECISION_DEFAULT;
    }

    if (self->timecode_precision > 0) {
        self->frame_duration = self->beat_duration / self->frame_duration;
    } else if (self->timecode_precision < 0) {
        self->frame_duration = self->beat_duration * -self->frame_duration;
    }

    // self->beat_duration = (ticks_t)(time_convert(60.0 / ((time_base_t)self->tempo / ((time_base_t)self->meter.bottom)), TIME_PREC_S, TIME_PREC_TICKS));
    // self->note_duration = (ticks_t)(time_convert(60.0 / ((time_base_t)self->tempo / ((time_base_t)self->meter.bottom / 4.0)), TIME_PREC_S, TIME_PREC_TICKS));
    // self->bar_duration = self->note_duration * self->meter.top;
}

rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, timecode_precision_t timecode_precision) {
    rhythm_t *self = mem->alloc(sizeof(rhythm_t));
    return rhythm_init(self, clock, tempo, meter_top, meter_bottom, timecode_precision);
}

rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, timecode_precision_t timecode_precision) {
    self->clock = clock == NULL ? stopwatch_create(TIME_PREC_S, true) : clock;
    rhythm_change(self, tempo, meter_top, meter_bottom, timecode_precision);
    return self;
}

ticks_t rhythm_get_beat_duration(rhythm_t *self, beat_t beat) {
    if (beat <= 0) {
        error(CODE_INVALID_ARGS, "beat must be greater than 0");
        return 0;
    }

    divmodu32_result_t divmod = divmodu32(beat, self->meter.bottom);
    ticks_t len = (divmod.quotient * self->beat_duration) + (self->beat_duration / divmod.remainder);
    
    return self->beat_duration * beat;
}

// ticks_t rhythm_get_note_duration(rhythm_t *self, note_duration_t note_len, bool triplet, bool dotted) {
ticks_t rhythm_get_note_duration(rhythm_t *self, beat_t note_len, bool triplet, bool dotted) {
    ticks_t len = rhythm_get_beat_duration(self, note_len);

    // ticks_t len = (ticks_t)(((double)self->meter.bottom / (double)note_len) * (double)self->note_duration);
    if (triplet) {
        len *= (2.0 / 3.0);
    }
    if (dotted) {
        len *= 1.5;
    }
    return len;
}

ticks_t rhythm_get_bar_duration(rhythm_t *self) {
    return self->beat_duration * self->meter.top;
}

ticks_t rhythm_get_timecode_duration(rhythm_t *self, timecode_t tc) {
    return tc * self->frame_duration;
}

void rhythm_change_tempo(rhythm_t *self, uint16_t tempo) {
    self->tempo = tempo;
    __rhythm_calc_durations(self);
}

void rhythm_change_meter(rhythm_t *self, uint8_t meter_top, uint8_t meter_bottom) {
    self->meter.top = meter_top;
    self->meter.bottom = meter_bottom;
    __rhythm_calc_durations(self);
}

void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, beat_precision_t precision) {
    self->tempo = tempo;
    self->meter.top = meter_top;
    self->meter.bottom = meter_bottom;
    self->beat_precision = precision;
    __rhythm_calc_durations(self);
}

#if OS_CAPS(CORE_RAND)

static uint8_t __meter_tops[] = { 2, 3, 3, 4, 4, 4, 4, 4, 5, 6, 6, 7, 8, 8, 9 };
static uint8_t __meter_bottoms[] = { 2, 3, 3, 4, 4, 4, 4, 4, 5, 6, 6, 7, 8, 8, 9 };
static uint8_t __tempo_range[2] = { 40, 255 };

void rhythm_random(rhythm_t *self) {
    rhythm_change(self, 
        __meter_tops[rand_len(0, sizeof(__meter_tops))],
        __meter_bottoms[rand_len(0, sizeof(__meter_bottoms))],
        rand_rangeu16(__tempo_range[0], __tempo_range[1]),
        self->beat_precision
    );
}

#endif







code_t rhythmic_timeline_event_init(rhythmic_timeline_event_t *event) {
    validatec(event != NULL, CODE_NULL_REF);

    event->timeline = NULL;
    event->event_pos = (rhythmic_pos_t){.bar = 0, .beat = 0, .ticks = 0};
    event->impl = NULL;
    event->is_active = false;

    return CODE_SUCCESS;
}

static int __music_staff_event_compare(datatype_comparison_t *comparison) {
    const rhythmic_timeline_event_t *event_a = *(const rhythmic_timeline_event_t **)comparison->a;
    const rhythmic_timeline_event_t *event_b = *(const rhythmic_timeline_event_t **)comparison->b;

    if (event_a == NULL || event_b == NULL) {
        return CODE_INVALID_ARGS; // invalid arguments
    }

    if (event_a->event_pos.ticks > 0 && event_b->event_pos.ticks > 0) {
        // if ticks are calculated, they are the easiest to compare
        if (event_a->event_pos.ticks < event_b->event_pos.ticks) {
            return -1;
        } else if (event_a->event_pos.ticks > event_b->event_pos.ticks) {
            return 1;
        }
    } else {
        if (event_a->event_pos.bar < event_b->event_pos.bar) {
            return -1;
        } else if (event_a->event_pos.bar > event_b->event_pos.bar) {
            return 1;
        } else {
            if (event_a->event_pos.beat > event_b->event_pos.beat) {
                return 1;
            } else if (event_a->event_pos.beat < event_b->event_pos.beat) {
                return -1;
            }
        }
    }
    return 0; // equal
}

code_t rhythmic_timeline_init(rhythmic_timeline_t *self, rhythm_t *rhythm, stopwatch_t *clock) {
    self->rhythm = rhythm;
    self->clock = clock;

    if (self->rhythm == NULL) {
        warn("rhythmic_timeline_init: rhythm is NULL, allocating default rhythm");
        self->rhythm = rhythm_create(NULL, 120, 4, 4, TIMECODE_PRECISION_DEFAULT); // default to 120 BPM, 4/4 time
        if (self->rhythm == NULL) {
            return error(CODE_ALLOC_FAIL, "Failed to create default rhythm");
        }
    }

    if (self->clock == NULL) {
        warn("rhythmic_timeline_init: clock is NULL, allocating default clock");
        self->clock = stopwatch_create(TIME_PREC_TICKS, false);

        if (self->clock == NULL) {
            return error(CODE_ALLOC_FAIL, "Failed to create default clock");
        }

        self->clock->owner = self; // set owner to self for easier management
    }

    sortlist_config_t sort_args = SORTLIST_CONFIG(
        debug_name_init("rhythmic_timeline_events"),
        .item_type = {.datatype = DATATYPE_OBJECT, .size_hint = sizeof(rhythmic_timeline_event_t *)},
        .auto_expand = true,
        .auto_sort = true, // TODO: configurable?
        .allow_duplicates = true,
        .compare = __music_staff_event_compare,
        .init_capacity = 32,
    );
}

code_t rhythmic_timeline_add_event(rhythmic_timeline_t *self, rhythmic_timeline_event_t *event) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(event != NULL, CODE_NULL_REF);

    event->timeline = self; // set the staff for the event

    return sortlist_add(&self->events, event);
}

code_t rhythmic_timeline_add_events(rhythmic_timeline_t *self, rhythmic_timeline_event_t **events, len_t event_count) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(events != NULL, CODE_NULL_REF);
    validatec(event_count > 0, CODE_INVALID_ARGS);

    bool auto_sort_revert = self->events.auto_sort;
    self->events.auto_sort = false; // temporarily disable auto-sorting

    code_t result = CODE_SUCCESS;
    for (len_t i = 0; i < event_count; i++) {
        if (events[i] == NULL) {
            warn("music_staff_add_event: skipping NULL event at index %d", i);
            continue; // skip null events
        }
        result = rhythmic_timeline_add_event(self, events[i]);
        if (result != CODE_SUCCESS) {
            return result; // return on first error
        }
    }

    if (auto_sort_revert) {
        // re-enable auto-sorting if it was enabled before and perform a sort on the list
        self->events.auto_sort = true; 
        result = sortlist_sort(&self->events);
    }
    
    return result;
}

static code_t __update_pos(rhythmic_timeline_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->clock != NULL, CODE_NULL_REF);

    // TODO: recalculate the current bar and beat based on the elapsed ticks
    divmodu64_result_t divmod = divmodu64(self->clock->elapsed_ticks, rhythm_get_bar_duration(self->rhythm));
    self->pos.bar = (beat_t)divmod.quotient;


}

code_t rhythmic_timeline_set_elapsed(rhythmic_timeline_t *self, ticks_t elapsed) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->clock != NULL, CODE_NULL_REF);

    if (self->clock->owner == self) {
        self->clock->elapsed_ticks = elapsed;
        self->clock->elapsed = time_convert(elapsed, TIME_PREC_TICKS, TIME_PREC_S);
    } else {
        return error(CODE_INVALID_STATE, "rhythmic_timeline_set_elapsed: clock is not owned by this timeline");
    }

    // TODO: update beat/bar based on the elapsed ticks

    self->pos.ticks = elapsed;
    __update_pos(self);
}

code_t rhythmic_timeline_update(rhythmic_timeline_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->clock != NULL, CODE_NULL_REF);

    if (self->clock->owner == self) {
        stopwatch_update(self->clock);
    }

    // TODO: should staff be aware of the clock and maintain a 'current position'?
    // or should that be the responsibility of the audio player or whatever higher-level manager is using the staff?
    // i.e. tyui/staff renderer, or audio player?
    // self->pos.ticks += self->clock->elapsed_ticks;
    self->pos.ticks = self->clock->elapsed_ticks;
    __update_pos(self);

    if (!self->events.auto_sort) {
        try_fail(sortlist_sort(&self->events));
    }

    return CODE_SUCCESS;
}

//**** PLAYBACK TIMELINE ****//
// static void __timeline_update(audio_player_t *player) {
//     playback_timeline_t *timeline = &player->timeline;
//     timeline->elapsed += player->clock->elapsed;
//     divmodf_result_t dm = divmodf(timeline->elapsed, player->rhythm.bar_duration);

//     uint32_t prev = timeline->bar;
//     timeline->bar = dm.quotient;
// #if OS_CAPS(CORE_EVENTS)
//     if (timeline->bar != prev) {
//         event_emit(timeline->bar_changed, timeline, NULL);
//     }
// #endif
//     prev = timeline->note;
//     timeline->note = (int)(dm.remainder / player->rhythm.note_duration);
// #if OS_CAPS(CORE_EVENTS)
//     if (timeline->note != prev) {
//         event_emit(timeline->note_changed, timeline, NULL);
//     }
// #endif
// }

void rhythmic_timeline_dispose(rhythmic_timeline_t *self) {
    if (self == NULL) return;

    // Dispose of the rhythm if it was allocated by this staff
    // if (self->rhythm != NULL && self->rhythm->owner == self) {
    //     rhythm_dispose(self->rhythm);
    //     self->rhythm = NULL;
    // }

    // Dispose of the clock if it was allocated by this staff
    if (self->clock != NULL && self->clock->owner == self) {
        FREE(self->clock);
        self->clock = NULL;
    }

    // Dispose of the events list
    sortlist_dispose(&self->events);
}
