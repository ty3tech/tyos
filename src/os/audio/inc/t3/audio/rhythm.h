#pragma once


#include "t3/audio/core.h"
#include "t3/core/events.h"
#include "t3/containers/sortlist.h"



/**
TODO: disambiguate beat_t, ticks_t, and a third time unit such as "frame" or "rhythmic_time" or something better
* asdf

ticks_t: 
    represents real time in ticks, where 1 tick is the smallest unit of time in the system and system dependent.
    on most systems, this will be a millisecond, microsecond, or nanosecond.

beat_t: 
    represents a beat within a bar of musical time, where 1 "beat" is based on the time signature.
    the bottom meter number represents the precision of a "beat", and the top number is how many "beats" constiture a "bar"
    for example, in 4/4 a beat is a quarter note, and there are 4 quarter notes in a bar.
    
timecode_t: 
    represents a value that can be used to calculate music-to-real time conversions, note durations, movement speeds, etc.
    it needs to be precise enough to represent the smallest fraction of time(line) that is relevant
    a separate precision value is specified on the rhythm to determine the value of a single unit.
    an instance of the type holds a value that represents some amount of these "rhythmic_units", 
    and each unit is a fraction of a beat determined by the precision value, with 1 being the same as a beat, 
    and 2 being double the beat, -1 being half the beat, etc. 0 will use the default precision value.
    it allows for more concise representation and control of rhythmic values, and a simple conversion to ticks or beats.
    "beat_precision" affects this rhythmic value, as it is still based on the current time signature

*/
// BUG: 

// beat represents a value of time within the fractional system of music time.
// different systems may use this value differently, 
// but it is generally used to represent unit of time within a bar.
// for example, in staff notation a beat of 1 is a whole note, or entire bar.
// whereas a 4 would be a quarter note, 8 for eighth note, etc.
// but it can also be used to represent a position in time within a bar,
// where a beat of 1 represents the smallest unit of time in the bar based on it's beat_precision.
// in some contexts, a beat value can be negative, and what a negative value represents depends on the context, 
// often it is used to represent a multiplier or divider
// for example: in note length, to represent longer than a whole note (i.e. -2 for double whole note, -4 for quadruple whole note, etc.)
// it can also represent timeline positions, where a negative value represents a position before the current mark or start of the timeline.
// in contexts that should never be negative, it may represent an error or invalid value.
typedef int16_t beat_t;



typedef int16_t midi_frame_t;

typedef int32_t timecode_t;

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
    TIMECODE_PRECISION_24 = 24,
    TIMECODE_PRECISION_25 = 25,
    // TODO: would need to probably special case implement non-integer frame rates
    // TIMECODE_PRECISION_29_97 = 29,
    TIMECODE_PRECISION_30 = 30,
    TIMECODE_PRECISION_60 = 60,
    TIMECODE_PRECISION_64 = 64,
    TIMECODE_PRECISION_120 = 120,
    TIMECODE_PRECISION_128 = 128,
    TIMECODE_PRECISION_240 = 240,
    TIMECODE_PRECISION_256 = 0, // 256 is a special case, used for 2^8 precision, i.e. 256th notes
    TIMECODE_PRECISION_DEFAULT = TIMECODE_PRECISION_30, // default precision
} timecode_precision_t;

typedef enum {
    BEAT_PRECISION_WHOLE = 1,
    BEAT_PRECISION_HALF = 2,
    BEAT_PRECISION_QUARTER = 4,
    BEAT_PRECISION_EIGHTH = 8,
    BEAT_PRECISION_SIXTEENTH = 16,
    // BEAT_PRECISION_THIRTYSECOND = 32,
    // BEAT_PRECISION_SIXTYFOURTH = 64,
    // BEAT_PRECISION_ONETWENTYEIGHTH = 128,
    // BEAT_PRECISION_TWOFIFTYSIXTH = 0,
    BEAT_PRECISION_DEFAULT = BEAT_PRECISION_SIXTEENTH,
} beat_precision_t;

typedef struct {
    stopwatch_t *clock;
    uint16_t tempo;
    rhythm_meter_t meter;
    // TODO: note_duration is not really helpful anymore, maybe not bar_duration either
    // in fact probably all we need is beat_duration and the rest can be calculated on demand
    // ticks_t note_duration;
    // the duration of a bar in ticks, calculated based on the tempo and meter
    // for example, in 4/4 time at 120 BPM, the bar duration would be 2000 ticks (2 seconds)
    // this is used to calculate the duration of notes and rests in the rhythm
    // ticks_t bar_duration;
    // the precision of one 'beat' within the rhythm, also meaning this is the smallest unit of time 
    // and the smallest unit of rhythmic value in the rhythm.
    // for example, in 4/4 time at 120 BPM, with a beat precision of 64,
    // a single beat duration would be ~15ms (1/64th of a second).
    // but with a beat precision of 4, the beat duration would be 250ms (1/4th of a second).
    // more complex rhythms make this calculation more complex, but in general the higher the precision, 
    // the more accurate the rhythm is and more events can be scheduled within a bar.
    // this is used to calculate the final duration of notes and rests in the rhythm.
    beat_precision_t beat_precision;
    // the duration in ticks of a single beat, in ticks. based on the beat_precision and tempo
    ticks_t beat_duration;
    // the precision of the timecode, used to calculate the duration of a single frame of timecode
    timecode_precision_t timecode_precision; 
    // duration of a single frame of timecode, in ticks. based on the timecode_precision and tempo
    ticks_t frame_duration;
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
rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, timecode_precision_t timecode_precision);
rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, timecode_precision_t timecode_precision);
ticks_t rhythm_get_note_duration(rhythm_t *self, beat_t note_len, bool triplet, bool dotted);
ticks_t rhythm_get_beat_duration(rhythm_t *self, beat_t beat);
ticks_t rhythm_get_bar_duration(rhythm_t *self);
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
