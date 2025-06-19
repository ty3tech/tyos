#pragma once


#include "t3/audio/core.h"
#include "t3/core/events.h"
#include "t3/containers/sortlist.h"


#define BEAT_PRECISION_DEFAULT 64

// beat represents a value of time within the fractional system of music time.
// different systems may use this value differently, 
// but it is generally used to represent unit of time within a bar.
// for example, in staff notation a beat of 1 is a whole note, or entire bar.
// whereas a 4 would be a quarter note, or 1/4 of a bar.
typedef int16_t beat_t;

// holds a value that represents some an amount of 'rhythmic units' that can be used to calculate note durations,
// music-to-real time conversions, movement speeds, etc. 
// value is the number of rhythmic units, multiplier is the multiplier for the rhythmic unit (i.e. 2 for double, -1 for half, etc.)
// in staff notation, this would be the fractional value of the note in a bar (i.e. 4 for quarter note, 8 for eighth note, etc.)
// the multiplier is used to adjust the rhythmic unit value for higher or lower precision (i.e. 2 for double, -1 for half, etc.)
typedef struct {
    beat_t value;
    int8_t multiplier;
} rhythmic_unit_t;

typedef struct {
    beat_t bar;
    beat_t beat;
    ticks_t ticks;
} rhythmic_pos_t;

// TODO: should rhythm be separated out from music.h?
typedef struct {
    uint8_t top;
    uint8_t bottom;
} rhythm_meter_t; // TODO: time_signature_t?

typedef enum {
    BEAT_PRECISION_WHOLE = 1,
    BEAT_PRECISION_HALF = 2,
    BEAT_PRECISION_QUARTER = 4,
    BEAT_PRECISION_EIGHTH = 8,
    BEAT_PRECISION_SIXTEENTH = 16,
    BEAT_PRECISION_THIRTYSECOND = 32,
    BEAT_PRECISION_SIXTYFOURTH = 64,
    BEAT_PRECISION_ONETWENTYEIGHTH = 128,
    BEAT_PRECISION_TWOFIFTYSIXTH = 0,
} beat_precision_t;

typedef struct {
    stopwatch_t *clock;
    uint16_t tempo;
    rhythm_meter_t meter;
    ticks_t note_duration;
    // the duration of a bar in ticks, calculated based on the tempo and meter
    // for example, in 4/4 time at 120 BPM, the bar duration would be 2000 ticks (2 seconds)
    // this is used to calculate the duration of notes and rests in the rhythm
    ticks_t bar_duration;
    // the precision of one 'beat' within the rhythm, also meaning this is the smallest unit of time 
    // and the smallest unit of rhythmic value in the rhythm.
    // for example, in 4/4 time at 120 BPM, with a beat precision of 64,
    // a single beat duration would be ~15ms (1/64th of a second).
    // but with a beat precision of 4, the beat duration would be 250ms (1/4th of a second).
    // more complex rhythms make this calculation more complex, but in general the higher the precision, 
    // the more accurate the rhythm is and more events can be scheduled within a bar.
    // this is used to calculate the final duration of notes and rests in the rhythm.
    beat_precision_t beat_precision;
} rhythm_t;

typedef enum {
    RHYTHMIC_TIMELINE_IMPL_NONE = 0,
    RHYTHMIC_TIMELINE_IMPL_PLAYBACK,
    RHYTHMIC_TIMELINE_IMPL_MUSIC,
    RHYTHMIC_TIMELINE_IMPL_STAFF,
    RHYTHMIC_TIMELINE_IMPL_MIDI,
    RHYTHMIC_TIMELINE_IMPL_CUSTOM,
} rhythmic_timeline_type_t;

typedef enum {
    RHYTHMIC_TIMELINE_EVENT_TYPE_NONE = 0,
    RHYTHMIC_TIMELINE_EVENT_TYPE_RHYTHM,
    RHYTHMIC_TIMELINE_EVENT_TYPE_PLAYBACK,
    RHYTHMIC_TIMELINE_EVENT_TYPE_SOUND,
    RHYTHMIC_TIMELINE_EVENT_TYPE_MUSIC,
    RHYTHMIC_TIMELINE_EVENT_TYPE_STAFF,
    RHYTHMIC_TIMELINE_EVENT_TYPE_MIDI,
} rhythmic_timeline_event_type_t;

typedef struct {
    stopwatch_t *clock;
    rhythm_t *rhythm;
    rhythmic_pos_t pos;
    rhythmic_timeline_type_t timeline_type;
    impl_t impl;
    // uint32_t bar;
    // uint32_t note;
    // event_t *bar_changed;
    // event_t *note_changed;
    sortlist_t events;
} rhythmic_timeline_t;

typedef struct {
    rhythmic_timeline_t *timeline;
    rhythmic_pos_t event_pos;
    // music_staff_event_type_t event_type;
    bool is_active;
    impl_t impl;
} rhythmic_timeline_event_t;


//**** RHYTHM ****//
rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, beat_precision_t precision);
rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, beat_precision_t precision);
ticks_t rhythm_get_duration(rhythm_t *self, beat_t note_len, bool triplet, bool dotted);
ticks_t rhythm_get_beat_duration(rhythm_t *self, beat_t beat);
void rhythm_change_tempo(rhythm_t *self, uint16_t tempo);
void rhythm_change_meter(rhythm_t *self, uint8_t meter_top, uint8_t meter_bottom);
void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, beat_precision_t precision);
#if OS_CAPS(CORE_RAND)
void rhythm_random(rhythm_t *self);
#endif

code_t rhythmic_timeline_event_init(rhythmic_timeline_event_t *event);

code_t rhythmic_timeline_init(rhythmic_timeline_t *self, rhythm_t *rhythm, stopwatch_t *clock);
code_t rhythmic_timeline_add_event(rhythmic_timeline_t *self, rhythmic_timeline_event_t *event);
code_t rhythmic_timeline_add_events(rhythmic_timeline_t *self, rhythmic_timeline_event_t **events, len_t event_count);
code_t rhythmic_timeline_set_elapsed(rhythmic_timeline_t *self, ticks_t elapsed);
code_t rhythmic_timeline_update(rhythmic_timeline_t *self);
void rhythmic_timeline_dispose(rhythmic_timeline_t *self);
