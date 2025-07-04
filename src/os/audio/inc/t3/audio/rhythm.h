#pragma once


#include "t3/audio/core.h"
#include "t3/core/events.h"
#include "t3/containers/sortlist.h"


#if OS_CAPS(AUDIO_RHYTHM)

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

typedef enum {
    RHYTHMIC_MEASUREMENT_TYPE_NONE,
    RHYTHMIC_MEASUREMENT_TYPE_TICKS,
    RHYTHMIC_MEASUREMENT_TYPE_FRAME,
    RHYTHMIC_MEASUREMENT_TYPE_BEAT,
    RHYTHMIC_MEASUREMENT_TYPE_BAR,
} rhythmic_measurement_type_t;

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

// TODO: maybe rename this or determine if it can be handled by other types, such as rhythmic_measurement?
// it's goal was to allow representing complex beats and rhythmic values, theat require some equation to calculate
// for example, tuplets, dotted notes, double/half modifiers, etc.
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
    timecode_t frame;
} rhythmic_pos_t;

#define RHYTHMIC_POS_ZERO ((rhythmic_pos_t){0, 0, 0, 0})

typedef struct {
    rhythmic_measurement_type_t type;
    bool is_relative; // if true, the value is relative to the current position, otherwise it is absolute
    union {
        // in real-time ticks
        ticks_t ticks; 
        // in timecode frames
        midi_frame_t frame; 
        // in bars. if non-zero, any beats specified are relative to the bar
        beat_t bar;
        // in beats. if bar is 0, these are absolute beats, otherwise they are relative to the bar.
        // either way, it's possible for it to span multiple bars, or be a single beat.
        beat_t beat; 
    };
} rhythmic_measurement_t;
#define RHYTHMIC_MEASUREMENT_ZERO ((rhythmic_measurement_t){.type = RHYTHMIC_MEASUREMENT_TYPE_NONE, .is_relative = false, .ticks = 0, .frame = 0, .bar = 0, .beat = 0})
#define RHYTHMIC_MEASUREMENT_IS_ZERO(_m) ((_m) == NULL || ((_m)->type == RHYTHMIC_MEASUREMENT_TYPE_NONE || ((_m)->ticks == 0 && (_m)->frame == 0 && (_m)->bar == 0 && (_m)->beat == 0)))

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
    BEAT_PRECISION_THIRTYSECOND = 32,
    BEAT_PRECISION_SIXTYFOURTH = 64,
    BEAT_PRECISION_ONETWENTYEIGHTH = 128,
    // BEAT_PRECISION_TWOFIFTYSIXTH = 0, // 256 is a special case, used for 2^8 precision, i.e. 256th notes
    BEAT_PRECISION_DEFAULT = BEAT_PRECISION_SIXTEENTH,
} beat_precision_t;

// a rhythmic construct that represents an non-standard grouping of beats,such as triplets, quintuplets, etc.
// the "irrational" value represents the number of beats in the tuplet,
// while the "rational" value represents the number of beats that the tuplet replaces in the standard rhythm.
// for example, a triplet would have an irrational value of 3 and a rational value of 2,
// meaning it replaces 2 beats with 3 beats, and the duration of the notes within the tuplet is specified by the "duration" field.
// so if this triplet is quarter notes, the duration of each note in the tuplet would be a third of a quarter note,
typedef struct {
    // the number of beats in the tuplet (i.e. 3 for triplet, 5 for quintuplet, etc.)
    beat_t irrational;
    // the number of beats that the tuplet replaces (i.e. 2 for triplet, 4 for quintuplet, etc.)
    beat_t rational;
    // the duration of the notes within the tuplet, specified as a "duration" beat value, meaning a
    // fraction of a bar based on the rhythm's time signature and beat precision.
    // i.e. 1 for whole note, 2 for half note, 4 for quarter note, 8 for eighth note, etc.
    beat_t duration;
} tuplet_t;
#define TUPLET_NONE ((tuplet_t){0, 0, 0})
#define TUPLET_DUPLET(_note_duration) ((tuplet_t){.irrational = 2, .rational = 1, .duration = _note_duration}) // triplet: 3 beats in the space of 2
#define TUPLET_DUOLET(_note_duration) ((tuplet_t){.irrational = 2, .rational = 3, .duration = _note_duration}) // duplet: 2 beats in the space of 3
#define TUPLET_TRIPLET(_note_duration) ((tuplet_t){.irrational = 3, .rational = 2, .duration = _note_duration}) // triplet: 3 beats in the space of 2
#define TUPLET_QUADRUPLET(_note_duration) ((tuplet_t){.irrational = 4, .rational = 3, .duration = _note_duration}) // triplet: 3 beats in the space of 2
#define TUPLET_QUINTUPLET(_note_duration) ((tuplet_t){.irrational = 5, .rational = 4, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_SEXTUPLET(_note_duration) ((tuplet_t){.irrational = 6, .rational = 4, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_SEPTUPLET(_note_duration) ((tuplet_t){.irrational = 7, .rational = 4, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_OCTUPLET(_note_duration) ((tuplet_t){.irrational = 8, .rational = 6, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_NONUPLET(_note_duration) ((tuplet_t){.irrational = 9, .rational = 8, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_DECUPLETS(_note_duration) ((tuplet_t){.irrational = 10, .rational = 8, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_UNDECUPLETS(_note_duration) ((tuplet_t){.irrational = 11, .rational = 8, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_DODECUPLETS(_note_duration) ((tuplet_t){.irrational = 12, .rational = 8, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_TREDECUPLETS(_note_duration) ((tuplet_t){.irrational = 13, .rational = 8, .duration = _note_duration}) // quintuplet: 5 beats in the space of 4
#define TUPLET_IS_NONE(_t) (_t == NULL || ((_t)->irrational == 0 && (_t)->rational == 0 && (_t)->duration == 0))

typedef struct {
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
    RHYTHMIC_EVENT_TYPE_NONE = 0,
    RHYTHMIC_EVENT_TYPE_RHYTHM,
    RHYTHMIC_EVENT_TYPE_PLAYBACK,
    RHYTHMIC_EVENT_TYPE_SOUND,
    RHYTHMIC_EVENT_TYPE_MUSIC,
    RHYTHMIC_EVENT_TYPE_STAFF,
    RHYTHMIC_EVENT_TYPE_MIDI,
} rhythmic_event_type_t;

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
    // TODO: should just have start/end pos instead of pos/duration?
    rhythmic_measurement_t duration;
    rhythmic_event_type_t event_type;
    bool is_active;
    impl_t impl;
} rhythmic_event_t;


tuplet_t tuplet_random(beat_t note_duration);

void rhythmic_pos_add(rhythmic_pos_t *pos, rhythmic_pos_t *add);
void rhythmic_pos_sub(rhythmic_pos_t *pos, rhythmic_pos_t *sub);
void rhythmic_pos_set_beats(rhythmic_pos_t *pos, rhythm_t *rhythm, beat_t beats);
void rhythmic_pos_set_bar_beat(rhythmic_pos_t *pos, rhythm_t *rhythm, beat_t bar, beat_t beat);
void rhythmic_pos_set_frame(rhythmic_pos_t *pos, rhythm_t *rhythm, timecode_t frame);
void rhythmic_pos_set_ticks(rhythmic_pos_t *pos, rhythm_t *rhythm, ticks_t ticks);
rhythmic_pos_t rhythmic_pos_from_ticks(rhythm_t *rhythm, ticks_t ticks);
rhythmic_pos_t rhythmic_pos_from_frame(rhythm_t *rhythm, timecode_t frame);
rhythmic_pos_t rhythmic_pos_from_bar_beat(rhythm_t *rhythm, beat_t bar, beat_t beat);
rhythmic_pos_t rhythmic_pos_from_beats(rhythm_t *rhythm, beat_t beats);

// converts a note duration, which represents the fractional value of a note within a bar,
// to absolute beats based on the rhythm's beat precision, which represent how much of a bar the note occupies
// including spanning multiple bars. the beat_precision of the rhythm determines the smallest unit of "beats",
// so for example, in 4/4 time with a beat precision of 32, a note duration of 1 would be a whole note,
// and would be converted into 32 beats (one whole bar). with a beat precision of 4, the same note duration would return 4 beats (one quarter note).
beat_t rhythm_duration_to_beats(rhythm_t *rhythm, beat_t duration, int8_t multiplier, tuplet_t *tuplet, uint8_t dot_count);

//**** RHYTHM ****//
rhythm_t *rhythm_create(uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t beat_precision, timecode_precision_t timecode_precision);
rhythm_t *rhythm_init(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t beat_precision, timecode_precision_t timecode_precision);
ticks_t rhythm_get_note_duration(rhythm_t *self, beat_t note_len, tuplet_t *tuplet, uint8_t dot_count);
ticks_t rhythm_get_beat_duration(rhythm_t *self, beat_t beat);
ticks_t rhythm_get_bar_duration(rhythm_t *self);
void rhythm_change_tempo(rhythm_t *self, uint16_t tempo);
void rhythm_change_meter(rhythm_t *self, uint8_t meter_top, uint8_t meter_bottom);
void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom, 
    beat_precision_t precision, timecode_precision_t timecode_precision);
code_t rhythm_change_pos(rhythm_t *rhythm, rhythmic_pos_t *pos, rhythmic_measurement_t *amt);
rhythmic_measurement_t rhythm_get_duration(rhythm_t *self, rhythmic_pos_t *start, rhythmic_pos_t *end, rhythmic_measurement_type_t duration_type);
rhythmic_pos_t rhythm_get_end_pos(rhythm_t *self, rhythmic_pos_t *start, rhythmic_measurement_t duration);
#if OS_CAPS(CORE_RAND)
void rhythm_random(rhythm_t *self);
#endif

code_t rhythmic_event_init(rhythmic_event_t *event);
// event_count servers two purposes - inbound, it determines the max result count and must be greater than 0. 
// outbound, it will be set to the number of events returned if successful.
// end_pos is set to the position the search ended at, which can be used to continue searching from that position in the future.
// if event_count (inbound) is reached, this will be the position of the last event found.
// if no events are found, or the search ends before reaching the max cound, it will be set to the end position of the search.
code_t rhythmic_timeline_get_events_from_to(rhythmic_timeline_t *self, rhythmic_measurement_t *from, 
    rhythmic_measurement_t *to, rhythmic_event_t **out_events, len_t *event_count, rhythmic_pos_t *last_pos);
code_t rhythmic_timeline_get_events_between(rhythmic_timeline_t *self, rhythmic_pos_t *start_pos, 
    rhythmic_pos_t *end_pos, rhythmic_event_t **out_events, len_t *event_count, rhythmic_pos_t *last_pos);
code_t rhythmic_timeline_init(rhythmic_timeline_t *self, rhythm_t *rhythm, stopwatch_t *clock);
code_t rhythmic_timeline_add_event(rhythmic_timeline_t *self, rhythmic_event_t *event);
code_t rhythmic_timeline_add_events(rhythmic_timeline_t *self, rhythmic_event_t **events, len_t event_count);
code_t rhythmic_timeline_set_elapsed(rhythmic_timeline_t *self, ticks_t elapsed);
code_t rhythmic_timeline_update(rhythmic_timeline_t *self);
code_t rhythmic_timeline_get_pos(rhythmic_timeline_t *self, rhythmic_measurement_t *measurement, rhythmic_pos_t *out_pos);
void rhythmic_timeline_dispose(rhythmic_timeline_t *self);

#endif