#include "t3/core.h"
#include "t3/rand.h"
#include "t3/core/time.h"
#include "t3/audio/rhythm.h"
#include "t3/containers/sortlist.h"


#if OS_CAPS(AUDIO_RHYTHM)

tuplet_t tuplet_random(beat_t note_duration) {
    uint8_t rationals[6] = {2, 3, 4, 6, 8, 9};
    uint8_t irrational_max = 16;

    uint8_t rational = rationals[rand_range8(0, 5)];
    uint8_t irrational = rand_byte(rational + 1, irrational_max);

    return (tuplet_t){
        .duration = note_duration,
        .rational = rational,
        .irrational = irrational
    };
}



static void __rhythmic_pos_beats_from_ticks(rhythmic_pos_t *pos, rhythm_t *rhythm) {
    if (pos == NULL || rhythm == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_calc_ticks: pos or rhythm is NULL");
        return;
    }
    
    divmodu32_result_t divmod = divmodu32(pos->ticks, rhythm_get_bar_duration(rhythm));
    pos->bar = divmod.quotient;
    pos->beat = divmod.remainder / rhythm->beat_duration;
}

static void __rhythmic_pos_frame_from_beats(rhythmic_pos_t *pos, rhythm_t *rhythm) {
    if (pos == NULL || rhythm == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_calc_ticks: pos or rhythm is NULL");
        return;
    }

    // TODO: this doesn't look like it was finished or tested properly...
    // we aren't even using the divmod result here, so it seems like a bug
    divmodu32_result_t divmod = divmodu32((pos->bar * rhythm->meter.bottom * rhythm->beat_precision) + pos->beat, rhythm->timecode_precision);
    pos->frame = pos->beat * rhythm->timecode_precision;
}

static void __rhythmic_pos_ticks_from_frame(rhythmic_pos_t *pos, rhythm_t *rhythm) {
    if (pos == NULL || rhythm == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_calc_ticks: pos or rhythm is NULL");
        return;
    }

    pos->ticks = pos->frame * rhythm->frame_duration;
}

void rhythmic_pos_set_ticks(rhythmic_pos_t *pos, rhythm_t *rhythm, ticks_t ticks) {
    if (pos == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_from_ticks: pos is NULL");
        return;
    }

    pos->ticks = ticks;
    __rhythmic_pos_beats_from_ticks(pos, rhythm);
    __rhythmic_pos_frame_from_beats(pos, rhythm);
}

void rhythmic_pos_set_frame(rhythmic_pos_t *pos, rhythm_t *rhythm, timecode_t frame) {
    if (pos == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_from_ticks: pos is NULL");
        return;
    }

    pos->frame = frame;
    __rhythmic_pos_ticks_from_frame(pos, rhythm);
    __rhythmic_pos_beats_from_ticks(pos, rhythm);
}

void rhythmic_pos_set_bar_beat(rhythmic_pos_t *pos, rhythm_t *rhythm, beat_t bar, beat_t beat) {
    if (pos == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_from_ticks: pos is NULL");
        return;
    }

    pos->bar = bar;
    pos->beat = beat;
    __rhythmic_pos_frame_from_beats(pos, rhythm);
    __rhythmic_pos_ticks_from_frame(pos, rhythm);
}

void rhythmic_pos_set_beats(rhythmic_pos_t *pos, rhythm_t *rhythm, beat_t beats) {
    if (pos == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_from_ticks: pos is NULL");
        return;
    }

    divmodu32_result_t divmod = divmodu32(beats, rhythm->meter.bottom);
    rhythmic_pos_set_bar_beat(pos, rhythm, divmod.quotient, divmod.remainder);
}

void rhythmic_pos_add(rhythmic_pos_t *pos, rhythmic_pos_t *add) {
    if (pos == NULL || add == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_add: pos or add is NULL");
        return;
    }

    pos->ticks += add->ticks;
    pos->frame += add->frame;
    pos->beat += add->beat;
    pos->bar += add->bar;
}

void rhythmic_pos_sub(rhythmic_pos_t *pos, rhythmic_pos_t *sub) {
    if (pos == NULL || sub == NULL) {
        error(CODE_NULL_REF, "rhythmic_pos_add: pos or add is NULL");
        return;
    }

    pos->ticks -= sub->ticks;
    pos->frame -= sub->frame;
    pos->beat -= sub->beat;
    pos->bar -= sub->bar;
}

code_t rhythm_change_pos(rhythm_t *rhythm, rhythmic_pos_t *pos, rhythmic_measurement_t *amt) {
    validatec(rhythm != NULL && pos != NULL && amt != NULL, CODE_NULL_REF);

    if (amt->type == RHYTHMIC_MEASUREMENT_TYPE_TICKS) {
        rhythmic_pos_set_ticks(pos, rhythm, amt->is_relative ? pos->ticks + amt->ticks : amt->ticks);
    } else if (amt->type == RHYTHMIC_MEASUREMENT_TYPE_FRAME) {
        rhythmic_pos_set_frame(pos, rhythm, amt->is_relative ? pos->frame + amt->frame : amt->frame);
    } else if (amt->type == RHYTHMIC_MEASUREMENT_TYPE_BEAT) {
        rhythmic_pos_set_bar_beat(pos, rhythm, pos->bar, amt->is_relative ? pos->beat + amt->beat : amt->beat);
    } else if (amt->type == RHYTHMIC_MEASUREMENT_TYPE_BAR) {
        rhythmic_pos_set_bar_beat(pos, rhythm, amt->is_relative ? pos->bar + amt->bar : amt->bar, pos->beat);
    } else {
        return error(CODE_INVALID_TYPE, "rhythmic_pos_change: invalid measurement type %d", amt->type);
    }

    return CODE_SUCCESS;
}

rhythmic_pos_t rhythmic_pos_from_ticks(rhythm_t *rhythm, ticks_t ticks) {
    rhythmic_pos_t pos = {0};
    rhythmic_pos_set_ticks(&pos, rhythm, ticks);
    return pos;
}

rhythmic_pos_t rhythmic_pos_from_frame(rhythm_t *rhythm, timecode_t frame) {
    rhythmic_pos_t pos = {0};
    rhythmic_pos_set_frame(&pos, rhythm, frame);
    return pos;
}

rhythmic_pos_t rhythmic_pos_from_bar_beat(rhythm_t *rhythm, beat_t bar, beat_t beat) {
    rhythmic_pos_t pos = {0};
    rhythmic_pos_set_bar_beat(&pos, rhythm, bar, beat);
    return pos;
}

rhythmic_pos_t rhythmic_pos_from_beats(rhythm_t *rhythm, beat_t beats) {
    rhythmic_pos_t pos = {0};
    rhythmic_pos_set_beats(&pos, rhythm, beats);
    return pos;
}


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

rhythm_t *rhythm_create(uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t beat_precision, timecode_precision_t timecode_precision) {
    rhythm_t *self = mem->alloc(sizeof(rhythm_t));
    return rhythm_init(self, tempo, meter_top, meter_bottom, beat_precision, timecode_precision);
}

rhythm_t *rhythm_init(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t beat_precision, timecode_precision_t timecode_precision) {
    rhythm_change(self, tempo, meter_top, meter_bottom, beat_precision, timecode_precision);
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
ticks_t rhythm_get_note_duration(rhythm_t *self, beat_t note_len, tuplet_t *tuplet, uint8_t dot_count) {
    ticks_t len = rhythm_get_beat_duration(self, note_len);

    if (tuplet != NULL && !TUPLET_IS_NONE(tuplet)) {
        // triplet notes are 2/3 of the duration
        len = (len * tuplet->rational) / tuplet->irrational;
    }

    if (dot_count > 2) {
        error(CODE_INVALID_ARGS, "rhythm_get_note_duration: too many dots (%d) for note length %d", dot_count, note_len);
        return 0;
    } else if (dot_count == 2) {
        // double-dotted notes are 1.75 times the duration
        len = (len * 7) / 4;
    } else if (dot_count == 1) {
        // dotted notes are 1.5 times the duration
        len = (len * 3) / 2;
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

void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t precision, timecode_precision_t timecode_precision) {
    self->tempo = tempo;
    self->meter.top = meter_top;
    self->meter.bottom = meter_bottom;
    self->beat_precision = precision;
    self->timecode_precision = timecode_precision;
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
        self->timecode_precision,
        self->beat_precision
    );
}

#endif

beat_t rhythm_duration_to_beats(rhythm_t *rhythm, beat_t duration, int8_t multiplier, tuplet_t *tuplet, uint8_t dot_count) {
    if (rhythm == NULL) {
        error(CODE_NULL_REF, "rhythm_duration_to_beats: rhythm is NULL");
        return 0;
    }
    if (duration <= 0) {
        error(CODE_INVALID_ARGS, "rhythm_duration_to_beats: duration must be greater than 0");
        return 0;
    }
    // positive multipliers will be calculated after conversion to beats
    if (multiplier < -1) {
        // negative multiplier means the duration is actually a fraction of the duration
        duration *= -multiplier;     
    }

    beat_t abs_beats = rhythm->beat_precision / duration;

    if (multiplier > 1) {
        // if the multiplier is positive, we multiply the beats by the multiplier
        abs_beats *= multiplier;
    }

    // TODO: should dots or tuplets be applied first?
    
    if (tuplet != NULL) {
        // triplet notes are 2/3 of the duration
        abs_beats = (abs_beats * tuplet->rational) / tuplet->irrational;
    }

    if (dot_count != 0) {
        // dotted notes are 1.5 times the duration
        for (uint8_t i = 0; i < dot_count; i++) {
            abs_beats += (abs_beats / 2);
        }

        if (dot_count > 1) {
            // if there are multiple dots, we need to adjust the beats accordingly
            // for example, a double-dotted note is 1.75 times the duration
            abs_beats += (abs_beats / 4);
        }

        if (dot_count > 2) {
            // triple-dotted notes are 1.875 times the duration
            abs_beats += (abs_beats / 8);
        }

        if (dot_count > 3) {
            error(CODE_INVALID_ARGS, "rhythm_duration_to_beats: too many dots (%d) for duration %d", dot_count, duration);
        }
    }

    return abs_beats;
}

rhythmic_measurement_t rhythm_get_duration(rhythm_t *self, rhythmic_pos_t *start, rhythmic_pos_t *end, 
    rhythmic_measurement_type_t duration_type) {
    if (self == NULL || start == NULL || end == NULL) {
        error(CODE_NULL_REF, "rhythm_get_duration: self, start or end is NULL");
        return RHYTHMIC_MEASUREMENT_ZERO;
    }

    rhythmic_measurement_t duration = { .type = RHYTHMIC_MEASUREMENT_TYPE_TICKS, .is_relative = false };

    switch (duration_type) {
        case RHYTHMIC_MEASUREMENT_TYPE_TICKS: {
            duration.ticks = end->ticks - start->ticks;
            break;
        }
        case RHYTHMIC_MEASUREMENT_TYPE_FRAME: {
            duration.frame = end->frame - start->frame;
            break;
        }
        case RHYTHMIC_MEASUREMENT_TYPE_BEAT: {
            duration.beat = (end->bar * self->meter.bottom + end->beat) - (start->bar * self->meter.bottom + start->beat);
            break;
        }
        case RHYTHMIC_MEASUREMENT_TYPE_BAR: {
            duration.bar = end->bar - start->bar;
            break;
        }
        default:
            error(CODE_INVALID_TYPE, "rhythm_get_duration: invalid measurement type %d", duration_type);
            return RHYTHMIC_MEASUREMENT_ZERO;
    }

    return duration;
}

rhythmic_pos_t rhythm_get_end_pos(rhythm_t *self, rhythmic_pos_t *start, rhythmic_measurement_t duration) {
    if (self == NULL || start == NULL) {
        error(CODE_NULL_REF, "rhythm_get_end_pos: self or start is NULL");
        return RHYTHMIC_POS_ZERO;
    }

    rhythmic_pos_t end_pos = *start;

    if (duration.type == RHYTHMIC_MEASUREMENT_TYPE_TICKS) {
        rhythmic_pos_set_ticks(&end_pos, self, start->ticks + duration.ticks);
    } else if (duration.type == RHYTHMIC_MEASUREMENT_TYPE_FRAME) {
        rhythmic_pos_set_frame(&end_pos, self, start->frame + duration.frame);
    } else if (duration.type == RHYTHMIC_MEASUREMENT_TYPE_BEAT) {
        rhythmic_pos_set_bar_beat(&end_pos, self, start->bar, start->beat + duration.beat);
    } else if (duration.type == RHYTHMIC_MEASUREMENT_TYPE_BAR) {
        rhythmic_pos_set_bar_beat(&end_pos, self, start->bar + duration.bar, start->beat);
    } else {
        error(CODE_INVALID_TYPE, "rhythm_get_end_pos: invalid measurement type %d", duration.type);
    }

    return end_pos;
}






code_t rhythmic_event_init(rhythmic_event_t *event) {
    validatec(event != NULL, CODE_NULL_REF);

    event->timeline = NULL;
    event->event_pos = (rhythmic_pos_t){.bar = 0, .beat = 0, .ticks = 0};
    event->duration = (rhythmic_measurement_t){.type = RHYTHMIC_MEASUREMENT_TYPE_TICKS, .ticks = 0, .is_relative = false};
    event->impl = NULL;
    event->is_active = false;

    return CODE_SUCCESS;
}

static int __rhythmic_event_compare(datatype_comparison_t *comparison) {
    const rhythmic_event_t *event_a = *(const rhythmic_event_t **)comparison->a;
    const rhythmic_event_t *event_b = *(const rhythmic_event_t **)comparison->b;

    if (event_a == NULL || event_b == NULL) {
        return CODE_INVALID_ARGS; // invalid arguments
    }

    if (event_a->event_pos.ticks > 0 && event_b->event_pos.ticks > 0) {
        // if ticks are calculated, they are easy to compare
        if (event_a->event_pos.ticks < event_b->event_pos.ticks) {
            return -1;
        } else if (event_a->event_pos.ticks > event_b->event_pos.ticks) {
            return 1;
        }
    } else if (event_a->event_pos.frame > 0 && event_b->event_pos.frame > 0) {
        // so are frames, but only if both events have frames set
        if (event_a->event_pos.frame < event_b->event_pos.frame) {
            return -1;
        } else if (event_a->event_pos.frame > event_b->event_pos.frame) {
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
        self->rhythm = rhythm_create(120, 4, 4, BEAT_PRECISION_DEFAULT, TIMECODE_PRECISION_DEFAULT); // default to 120 BPM, 4/4 time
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

    if (self->clock->owner == NULL) {
        // take ownership of the clock if it is not already owned
        self->clock->owner = self;
    } else if (self->clock->owner != self) {
        error(CODE_ACCESS_DENIED, "rhythmic_timeline_init: clock already has an owner (%p), not taking ownership. this means the clock must be updated externally to the timeline.", self->clock->owner);
    }

    sortlist_config_t sort_args = SORTLIST_CONFIG(
        debug_name_init("rhythmic_timeline_events")
        .item_type = {.datatype = DATATYPE_OBJECT, .size_hint = sizeof(rhythmic_event_t *)},
        .auto_expand = true,
        .auto_sort = false, // TODO: configurable?
        .allow_duplicates = true,
        .compare = __rhythmic_event_compare,
        .init_capacity = 32,
        .log_config = &LOG_CONFIG(
            .tag = "rhythmic_timeline_events"
        )
    );

    return sortlist_init(&self->events, &sort_args);
}

code_t rhythmic_timeline_add_event(rhythmic_timeline_t *self, rhythmic_event_t *event) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(event != NULL, CODE_NULL_REF);

    event->timeline = self; // set the staff for the event

    return sortlist_add(&self->events, event);
}

code_t rhythmic_timeline_add_events(rhythmic_timeline_t *self, rhythmic_event_t **events, len_t event_count) {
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

code_t rhythmic_timeline_get_pos(rhythmic_timeline_t *self, rhythmic_measurement_t *measurement, rhythmic_pos_t *out_pos) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_pos != NULL, CODE_NULL_REF);

    if (measurement == NULL) {
        // if measurement is NULL, just return the current position?
        *out_pos = self->pos;
        return CODE_SUCCESS;
    }

    if (measurement->is_relative) {
        if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_TICKS) {
            rhythmic_pos_set_ticks(out_pos, self->rhythm, self->pos.ticks + measurement->ticks);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_FRAME) {
            rhythmic_pos_set_frame(out_pos, self->rhythm, self->pos.frame + measurement->frame);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_BEAT) {
            rhythmic_pos_set_bar_beat(out_pos, self->rhythm, self->pos.bar, self->pos.beat + measurement->beat);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_BAR) {
            rhythmic_pos_set_bar_beat(out_pos, self->rhythm, self->pos.bar + measurement->bar, self->pos.beat);
        } else {
            return error(CODE_INVALID_TYPE, "rhythmic_timeline_get_pos: invalid measurement type %d", measurement->type);
        }
    } else {
        // if measurement is absolute, set the position directly
        if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_TICKS) {
            rhythmic_pos_set_ticks(out_pos, self->rhythm, measurement->ticks);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_FRAME) {
            rhythmic_pos_set_frame(out_pos, self->rhythm, measurement->frame);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_BEAT) {
            rhythmic_pos_set_bar_beat(out_pos, self->rhythm, measurement->bar, measurement->beat);
        } else if (measurement->type == RHYTHMIC_MEASUREMENT_TYPE_BAR) {
            rhythmic_pos_set_bar_beat(out_pos, self->rhythm, measurement->bar, 0);
        } else {
            return error(CODE_INVALID_TYPE, "rhythmic_timeline_get_pos: invalid measurement type %d", measurement->type);
        }
    }

    return CODE_SUCCESS;
}

code_t rhythmic_timeline_get_events_from_to(rhythmic_timeline_t *self, rhythmic_measurement_t *from, 
    rhythmic_measurement_t *to, rhythmic_event_t **out_events, len_t *event_count, rhythmic_pos_t *last_pos) {

    rhythmic_pos_t start_pos;
    rhythmic_pos_t end_pos;

    try_fail_seq(
        rhythmic_timeline_get_pos(self, from, &start_pos),
        rhythmic_timeline_get_pos(self, to, &end_pos));
    
    return rhythmic_timeline_get_events_between(self, &start_pos, &end_pos, out_events, event_count, last_pos);
}

code_t rhythmic_timeline_get_events_between(rhythmic_timeline_t *self, rhythmic_pos_t *start_pos, 
    rhythmic_pos_t *end_pos, rhythmic_event_t **out_events, len_t *event_count, rhythmic_pos_t *last_pos) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_events != NULL && event_count != NULL, CODE_NULL_REF);
    validatecs(event_count > 0, CODE_INVALID_ARGS, "out_count must be greater than 0. it is used to limit the number of events returned. upon success, it will be set to the number of events returned.");

    code_t result = CODE_SUCCESS;
    
    mlen_t max_events = *event_count; // maximum number of events to return
    *event_count = 0;
    iterator_t itr;
    container_get_iterator(&self->events.base.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);
    while (iterator_next(&itr) && *event_count < max_events) {
        if (itr.current == NULL) {
            continue; // skip null items
        }

        rhythmic_event_t *event = *(rhythmic_event_t **)itr.current;
        
        if (event->event_pos.ticks < start_pos->ticks) {
            continue; // skip events outside the range
        } else if (event->event_pos.ticks > end_pos->ticks) {
            // if we passed the end of the search range, set the last position to the end position to 
            // indicate we did not reach the max_count
            rhythmic_pos_set_ticks(last_pos, self->rhythm, event->event_pos.ticks);
            break; // stop iterating if we passed the end position
        } else {
            out_events[*event_count] = event; // store the event in the output array
        }

        (*event_count)++;

        if (*event_count >= max_events) {
            // stop if we reached the maximum number of events to return
            // but fist set the last position to the current event's position
            // so the caller can continue searching from this position next time
            rhythmic_pos_set_ticks(last_pos, self->rhythm, event->event_pos.ticks);
            break; 
        }
    }

    if (*event_count < max_events) {
        // if less than the maximum events were found, set the last position to the end of the search range
        // this allows the caller to continue searching from the end of the search range next time
        rhythmic_pos_set_ticks(last_pos, self->rhythm, end_pos->ticks);
    }

    return result;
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

    rhythm_change_pos(self->rhythm, &self->pos, &(rhythmic_measurement_t){
        .type = RHYTHMIC_MEASUREMENT_TYPE_TICKS,
        .is_relative = false,
        .ticks = elapsed
    });
}

code_t rhythmic_timeline_update(rhythmic_timeline_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->clock != NULL, CODE_NULL_REF);

    if (self->clock->owner == self) {
        stopwatch_update(self->clock);
    }

    rhythm_change_pos(self->rhythm, &self->pos, &(rhythmic_measurement_t){
        .type = RHYTHMIC_MEASUREMENT_TYPE_TICKS,
        .is_relative = false,
        .ticks = self->clock->ticks
    });

    if (!self->events.is_sorted) {
        info("rhythmic_timeline_update: sorting events list");
        try_fail(sortlist_sort(&self->events));
    }

    return CODE_SUCCESS;
}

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

#endif