#pragma once

#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/math.h"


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
#define NOTE_TYPE_COUNT 7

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
    WHOLE_NOTE = 1,
    HALF_NOTE = 2,
    QUARTER_NOTE = 4,
    EIGHTH_NOTE = 8,
    SIXTEENTH_NOTE = 16,
    THIRTYSECOND_NOTE = 32,
    SIXTYFOURTH_NOTE = 64,
} note_type_t;

typedef struct __music_note {
    char *name;
    uint8_t pitch;
    uint8_t octave;
    uint8_t midi;
    float freq;
    float octave_curve;
    struct __music_note *prev;
    struct __music_note *next;
} music_note_t;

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

typedef struct {
    uint8_t top;
    uint8_t bottom;
} rhythm_meter_t;

typedef struct {
    stopwatch_t *clock;
    uint16_t tempo;
    rhythm_meter_t meter;
    ticks_t note_duration;
    ticks_t bar_duration;
} rhythm_t;

typedef struct {
    note_type_t note_type;
    bool triplet;
    bool dotted;
    bool tied;
} note_rhythm_t;

typedef struct {
    // plot_t octave_curve;
    music_note_t all_notes[NOTE_COUNT];
    music_key_t all_keys[KEY_COUNT];
} music_meta_t;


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

//**** RHYTHM ****//
rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom);
rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom);
ticks_t rhythm_get_duration(rhythm_t *self, note_type_t note_len, bool triplet, bool dotted);
void rhythm_change_tempo(rhythm_t *self, uint16_t tempo);
void rhythm_change_meter(rhythm_t *self, uint8_t meter_top, uint8_t meter_bottom);
void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom);
#if OS_CAPS(CORE_RAND)
void rhythm_random(rhythm_t *self);
#endif

//**** META ****//
music_key_t *music_key(music_meta_t *meta, char *name);
void music_init(music_meta_t *meta);


#endif