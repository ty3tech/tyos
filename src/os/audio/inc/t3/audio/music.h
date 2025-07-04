#pragma once

#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/math.h"
#include "t3/audio/rhythm.h"
#include "t3/containers/sortlist.h"


#if OS_CAPS(AUDIO_MUSIC)


#define OCTAVE_SIZE 12
#define PITCH_COUNT 12
#define KEY_COUNT PITCH_COUNT
#define CONCERT_PITCH 440
#define MIDI_MIN 0
#define MIDI_MAX 120
#define OCTAVE_COUNT (MIDI_MAX / OCTAVE_SIZE)
#define NOTE_COUNT (MIDI_MAX - MIDI_MIN)
#define SCALE_MODAL_COUNT 7
#define SCALE_STD_COUNT 4
#define NOTE_TYPE_COUNT 8


typedef enum {
    MUSIC_PITCH_C,
    MUSIC_PITCH_C_SHARP,
    MUSIC_PITCH_D_FLAT = MUSIC_PITCH_C_SHARP,
    MUSIC_PITCH_D,
    MUSIC_PITCH_D_SHARP,
    MUSIC_PITCH_E_FLAT = MUSIC_PITCH_D_SHARP,
    MUSIC_PITCH_E,
    MUSIC_PITCH_F,
    MUSIC_PITCH_F_SHARP,
    MUSIC_PITCH_G_FLAT = MUSIC_PITCH_F_SHARP,
    MUSIC_PITCH_G,
    MUSIC_PITCH_G_SHARP,
    MUSIC_PITCH_A_FLAT = MUSIC_PITCH_G_SHARP,
    MUSIC_PITCH_A,
    MUSIC_PITCH_A_SHARP,
    MUSIC_PITCH_B_FLAT = MUSIC_PITCH_A_SHARP,
    MUSIC_PITCH_B,
} music_pitch_t;

typedef enum {
    MUSIC_OCTAVE_0 = 0,
    MUSIC_OCTAVE_1 = 1,
    MUSIC_OCTAVE_2 = 2,
    MUSIC_OCTAVE_3 = 3,
    MUSIC_OCTAVE_4 = 4,
    MUSIC_OCTAVE_5 = 5,
    MUSIC_OCTAVE_6 = 6,
    MUSIC_OCTAVE_7 = 7,
    MUSIC_OCTAVE_8 = 8,
    MUSIC_OCTAVE_9 = 9,
} music_octave_t;

typedef enum {
    MODE_IONIAN = 0,
    MODE_DORIAN = 1,
    MODE_PHRYGIAN = 2,
    MODE_LYDIAN = 3,
    MODE_MIXOLYDIAN = 4,
    MODE_AEOLIAN = 5,
    MODE_LOCRIAN = 6,
} music_mode_t;

typedef enum {
    STD_SCALE_HARMONIC_MIN = 0,
    STD_SCALE_MELODIC_MIN = 1,
    STD_SCALE_PENTATONIC_MAJ = 2,
    STD_SCALE_PENTATONIC_MIN = 3,
} std_scale_t;

typedef enum {
    NOTE_DURATION_WHOLE = 1,
    NOTE_DURATION_HALF = 2,
    NOTE_DURATION_QUARTER = 4,
    NOTE_DURATION_EIGHTH = 8,
    NOTE_DURATION_SIXTEENTH = 16,
    NOTE_DURATION_THIRTYSECOND = 32,
    NOTE_DURATION_SIXTYFOURTH = 64,
    NOTE_DURATION_ONETWENTYEIGHTH = 128,
} note_duration_t;

typedef struct __music_note {
    char *name;
    music_pitch_t pitch;
    music_octave_t octave;
    uint8_t midi;
    float freq;
    float octave_curve;
    struct __music_note *prev;
    struct __music_note *next;
} music_note_t;
#define MUSIC_NOTE_REST (NULL)

typedef struct {
    char *name;
    music_note_t *root_notes[OCTAVE_COUNT];
} music_key_t;

typedef struct {
    uint8_t *intervals_asc;
    uint8_t *intervals_desc;
    uint8_t length;
    char *name;
    bool is_builtin;
    uint8_t root_interval;
} scale_intervals_t;

typedef struct {
    char *name;
    music_key_t *key;
    // uint8_t *intervals_asc;
    // uint8_t *intervals_desc;
    scale_intervals_t *intervals;
    uint8_t length;
} music_scale_t;


typedef enum {
    // no notes about the note
    NOTE_RHYTHM_FLAG_NONE = 0x00,
    // note is part of a tuplet sequence, i.e. 3 notes in the space of 2
    NOTE_RHYTHM_FLAG_TUPLET = 0x01,
    // note is dotted (i.e. 1.5x the duration). this flag can be multiplied, i.e. for double-dotted notes, use NOTE_RHYTHM_FLAG_DOTTED and NOTE_RHYTHM_FLAG_DOUBLE
    NOTE_RHYTHM_FLAG_DOTTED = 0x02,
    // note is part of a tied sequence of notes
    NOTE_RHYTHM_FLAG_TIED = 0x04,
    // for sixteenth notes, etc.
    NOTE_RHYTHM_FLAG_BEAMED = 0x08, 
    // change a note into a rest
    NOTE_RHYTHM_FLAG_REST = 0x10, 
    // for dotted notes, double_whole, etc.
    NOTE_RHYTHM_FLAG_DOUBLE = 0x20, 
    // for quadruple_whole, dividing 256th notes, etc.
    NOTE_RHYTHM_FLAG_QUADRUPLE = 0x40,
    // set to change multiplier flags into dividers (i.e. to get 128th notes, use NOTE_RHYTHM_FLAG_DOUBLE and NOTE_RHYTHM_FLAG_DIVIDE)
    NOTE_RHYTHM_FLAG_DIVIDE = 0x80,
} note_rhythm_flags_t;

// describes the rhythmic value of a single note, indluding it's base duration and additional modifiers.
// the base duration is first multiplied (or divided) by the multiplier, and then the flags are applied to modify the duration further.
// for example, a note with duration NOTE_DURATION_QUARTER, flags NOTE_RHYTHM_FLAG_DOTTED, and a multiplier of (0 or) 1 would be a dotted quarter note.
// however a note with duration NOTE_DURATION_QUARTER, flags NOTE_RHYTHM_FLAG_DOTTED | NOTE_RHYTHM_FLAG_DOUBLE, and a multiplier of 2 would be a double-dotted half note.
// and a note with duration NOTE_DURATION_QUARTER, flags NOTE_RHYTHM_FLAG_DOTTED | NOTE_RHYTHM_FLAG_DOUBLE, and a multiplier of -2 would be a double-dotted eighth note.
typedef struct {
    // the base duration of the note, i.e. whole, half, quarter, eighth, sixteenth, etc.
    // additional fields of this struct can be used to modify this base duration
    note_duration_t duration;
    // used to multiply or divide the base note duration to achieve calculated durations, or durations that are non-standard such double_whole, etc. negative value for divider (i.e. to get 128th notes, use note_duration 64th and a -1 multiplier)
    // a positive value represents a multiplier, i.e. 2 for double, 3 for triple, etc.
    // a negative value represents a divider, i.e. -2 for half, -3 for third, etc.
    // a multiplier of 1 (or -1) is the default, and represents the base duration
    // a 0 represents no multiplier, which is effectively treated as a 1 and the note duration is absolute
    int8_t multiplier; 
    // combination of 0 or more note_rhythm_flags_t that affect the note's rhythm
    note_rhythm_flags_t flags;
    tuplet_t tuplet;
} note_rhythm_t;
#define NOTE_RHYTHM_WHOLE() ((note_rhythm_t){ .duration = NOTE_DURATION_WHOLE, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})
#define NOTE_RHYTHM_HALF() ((note_rhythm_t){ .duration = NOTE_DURATION_HALF, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})
#define NOTE_RHYTHM_QUARTER() ((note_rhythm_t){ .duration = NOTE_DURATION_QUARTER, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})
#define NOTE_RHYTHM_EIGHTH() ((note_rhythm_t){ .duration = NOTE_DURATION_EIGHTH, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})
#define NOTE_RHYTHM_SIXTEENTH() ((note_rhythm_t){ .duration = NOTE_DURATION_SIXTEENTH, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})
#define NOTE_RHYTHM_THIRTYSECOND() ((note_rhythm_t){ .duration = NOTE_DURATION_THIRTYSECOND, .multiplier = 1, .flags = NOTE_RHYTHM_FLAG_NONE, .tuplet = TUPLET_NONE})


typedef struct {
    // plot_t octave_curve;
    music_note_t all_notes[NOTE_COUNT];
    music_key_t all_keys[KEY_COUNT];
} music_meta_t;


// TODO: prefix these functions/structs with music_?

// returns the name of the tuplet, if it is a common standard tuplet (i.e. 3/2, 5/4, etc.)
// otherwise, returns CODE_NOT_FOUND and the caller should determine a default name
mvlen_t tuplet_get_name(char *buf, size_t len, tuplet_t *tuplet);

//**** NOTES ****//
music_note_t *note_half_step(music_note_t *self, uint8_t n);
music_note_t *note_step(music_note_t *self, uint8_t n);
music_note_t *note_octave_step(music_note_t *self, uint8_t n);
float note_get_octave_curve(music_note_t *self);
void note_print(music_note_t *note);
// finds the closest note to the given frequency. if threshold is > 0, 
// it will only return a note if the frequency is within the threshold of the note's frequency
music_note_t *note_from_tone(music_meta_t *meta, freq_base_t freq, float threshold);

//**** KEYS ****//
#if OS_CAPS(CORE_RAND)
music_key_t *key_random(music_meta_t *meta);
#endif

//**** SCALES ****//
music_scale_t *scale_create(music_key_t *key, uint8_t len, uint8_t *intervals_asc, uint8_t *intervals_desc);
music_scale_t *scale_modal(music_key_t *key, music_mode_t mode);
music_scale_t *scale_std(music_key_t *key, std_scale_t std_scale);
#if OS_CAPS(CORE_RAND)
music_scale_t *scale_generate(music_meta_t *meta, music_key_t *key, uint8_t min_steps, uint8_t max_steps);
music_scale_t *scale_random(music_meta_t *meta, music_key_t *key, bool include_modal, bool include_std, int gen_cnt);
#endif
bool scale_contains_note(music_scale_t *self, music_note_t *note);
music_note_t *scale_get_note(music_scale_t *self, uint8_t interval, uint8_t octave, bool ascending);
void scale_print(music_scale_t *scale);
void scale_dispose(music_scale_t **scale);


bool note_rhythm_is_tuplet(note_rhythm_t *rhythm);
// returns true if the note is dotted. if dot_count is > 0, will only return true if note has that many dots (i.e. 2 == double-dotted)
bool note_rhythm_is_dotted(note_rhythm_t *rhythm, uint8_t dot_count);
bool note_rhythm_is_tied(note_rhythm_t *rhythm);
bool note_rhythm_is_beamed(note_rhythm_t *rhythm);
bool note_rhythm_is_rest(note_rhythm_t *rhythm);
rhythmic_unit_t note_rhythm_get_units(note_rhythm_t *rhythm);
void note_rhythm_set_rest(note_rhythm_t *rhythm, bool is_rest);
void note_rhythm_set_beamed(note_rhythm_t *rhythm, bool is_beamed);
void note_rhythm_set_tied(note_rhythm_t *rhythm, bool is_tied);
void note_rhythm_set_dotted(note_rhythm_t *rhythm, uint8_t dot_count);
uint8_t note_rhythm_get_dot_count(note_rhythm_t *rhythm);
void note_rhythm_set_tuplet(note_rhythm_t *rhythm, tuplet_t *tuplet);

//**** META ****//
music_key_t *music_key(music_meta_t *meta, char *name);
code_t music_init(music_meta_t *meta);
music_meta_t *music_meta_get();
music_note_t *music_note_find(music_pitch_t pitch, music_octave_t octave);


#endif