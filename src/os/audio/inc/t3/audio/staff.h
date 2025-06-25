#pragma once


#include "t3/core.h"
#include "t3/containers/sortlist.h"
#include "t3/audio/music.h"
#include "t3/audio/playback.h"
#include "t3/audio/rhythm.h"


#if OS_CAPS(AUDIO_STAFF)

#define MUSIC_STAFF_LINE_COUNT 5
#define MUSIC_STAFF_SPACE_COUNT (MUSIC_STAFF_LINE_COUNT - 1)

#define CFG_MUSIC_STAFF_EVENT_POOL_ENABLED 1
#define CFG_MUSIC_STAFF_NOTE_POOL_ENABLED 1


typedef struct __music_staff music_staff_t;


// TODO: define additional cleffs as needed
typedef enum {
    MUSIC_CLEF_ROOT_G,
    MUSIC_CLEF_ROOT_F,
    MUSIC_CLEF_ROOT_C,
    MUSIC_CLEF_ROOT_CUSTOM,
}  music_clef_root_t;

typedef enum {
    MUSIC_CLEF_NONE,
    MUSIC_CLEF_FRENCH_VIOLIN,
    MUSIC_CLEF_TREBLE,
    MUSIC_CLEF_SOPRANO,
    MUSIC_CLEF_MEZZO_SOPRANO,
    MUSIC_CLEF_ALTO,
    MUSIC_CLEF_TENOR,
    MUSIC_CLEF_BARITONE,
    MUSIC_CLEF_BARITONE_C,
    MUSIC_CLEF_BASS,
    MUSIC_CLEF_SUBBASS,
    MUSIC_CLEF_NEUTRAL,
    MUSIC_CLEF_TAB,
    MUSIC_CLEF_CUSTOM
}  music_clef_t;

typedef enum {
    MUSIC_STAFF_ARTICULATION_NONE = 0,
    MUSIC_STAFF_ARTICULATION_STACCATO,
    MUSIC_STAFF_ARTICULATION_SPICCATO,
    MUSIC_STAFF_ARTICULATION_TENUTO,
    MUSIC_STAFF_ARTICULATION_FERMATA,
    MUSIC_STAFF_ARTICULATION_ACCENT,
    MUSIC_STAFF_ARTICULATION_MARCATO,
} music_staff_articulation_t;

typedef enum {
    MUSIC_STAFF_ORNAMENT_NONE = 0,
    MUSIC_STAFF_ORNAMENT_TREMOLO,
    MUSIC_STAFF_ORNAMENT_TRILL,
    MUSIC_STAFF_ORNAMENT_MORDENT_UPPER,
    MUSIC_STAFF_ORNAMENT_MORDENT_LOWER,
    MUSIC_STAFF_ORNAMENT_GRUPPETTO,
    MUSIC_STAFF_ORNAMENT_APPOGGIATURA,
    MUSIC_STAFF_ORNAMENT_ACCIACCATURA,
} music_staff_ornament_t;

typedef enum {
    MUSIC_STAFF_ACCIDENTAL_NONE = 0,
    MUSIC_STAFF_ACCIDENTAL_FLAT,
    MUSIC_STAFF_ACCIDENTAL_SHARP,
    MUSIC_STAFF_ACCIDENTAL_NATURAL,
    MUSIC_STAFF_ACCIDENTAL_DOUBLE_FLAT,
    MUSIC_STAFF_ACCIDENTAL_DOUBLE_SHARP,
} music_staff_accidental_t;

typedef enum {
    MUSIC_STAFF_MICROTONE_NONE = 0,
    MUSIC_STAFF_MICROTONE_DEMIFLAT,
    MUSIC_STAFF_MICROTONE_SESQUIFLAT,
    MUSIC_STAFF_MICROTONE_DEMISHARP,
    MUSIC_STAFF_MICROTONE_SESQUISHARP,
    MUSIC_STAFF_MICROTONE_HARMONIC_FLAT,
} music_staff_microtone_t;

typedef enum {
    MUSIC_STAFF_NOTE_RELATION_NONE = 0,
    MUSIC_STAFF_NOTE_RELATION_TIE,
    MUSIC_STAFF_NOTE_RELATION_SLUR,
    MUSIC_STAFF_NOTE_RELATION_GLISSANDO,
    MUSIC_STAFF_NOTE_RELATION_TUPLET,
    MUSIC_STAFF_NOTE_RELATION_CHORD,
    MUSIC_STAFF_NOTE_RELATION_ARPEGGIATED_CHORD,
} music_staff_note_relation_t;

typedef enum {
    MUSIC_STAFF_OCTAVE_SIGN_NONE = 0,
    MUSIC_STAFF_OCTAVE_SIGN_OTTAVE_ALTA,
    MUSIC_STAFF_OCTAVE_SIGN_OTTAVE_BASSA,
    MUSIC_STAFF_OCTAVE_SIGN_QUINDICESIMA_ALTA,
    MUSIC_STAFF_OCTAVE_SIGN_QUINDICESIMA_BASSA,
} music_staff_octave_sign_t;

typedef enum {
    MUSIC_STAFF_DYNAMICS_PIANISSISSIMO = 0, // ppp
    MUSIC_STAFF_DYNAMICS_PIANISSIMO, // pp
    MUSIC_STAFF_DYNAMICS_PIANO, // p
    MUSIC_STAFF_DYNAMICS_MEZZO_PIANO, // mp
    MUSIC_STAFF_DYNAMICS_MEZZO_FORTE, // mf
    MUSIC_STAFF_DYNAMICS_FORTE, // f
    MUSIC_STAFF_DYNAMICS_FORTISSIMO, // ff
    MUSIC_STAFF_DYNAMICS_FORTISSISSIMO, // fff
    MUSIC_STAFF_DYNAMICS_SFORZANDO, // sfz
    MUSIC_STAFF_DYNAMICS_FORTEPIANO, // fp
    MUSIC_STAFF_DYNAMICS_CRESCENDO, // cresc
    MUSIC_STAFF_DYNAMICS_DIMINUENDO, // dim
    MUSIC_STAFF_DYNAMICS_NIENTE, // n
} music_staff_dynamics_t;

typedef enum {
    MUSIC_STAFF_DIRECTION_NONE = 0,
    MUSIC_STAFF_DIRECTION_REPEAT,
    MUSIC_STAFF_DIRECTION_SIMILE,
    MUSIC_STAFF_DIRECTION_VOLTA,
    MUSIC_STAFF_DIRECTION_DA_CAPO,
    MUSIC_STAFF_DIRECTION_DAL_SEGNO,
    MUSIC_STAFF_DIRECTION_SEGNO,
    MUSIC_STAFF_DIRECTION_AL_CODA,
    MUSIC_STAFF_DIRECTION_CODA,
    MUSIC_STAFF_DIRECTION_AL_FINE,
    MUSIC_STAFF_DIRECTION_FINE,
    MUSIC_STAFF_DIRECTION_DIRECT,
} music_staff_direction_t;

typedef enum {
    MUSIC_STAFF_BOWED_NONE = 0,
    MUSIC_STAFF_BOWED_LEFT_HAND_PIZZICATO,
    MUSIC_STAFF_BOWED_SNAP_PIZZICATO,
    MUSIC_STAFF_BOWED_NATURAL_HARMONIC,
    MUSIC_STAFF_BOWED_UP_BOW,
    MUSIC_STAFF_BOWED_DOWN_BOW,
    MUSIC_STAFF_BOWED_CON_SORDINO,
    MUSIC_STAFF_BOWED_SENZA_SORDINO,
} music_staff_bowed_t;

typedef enum {
    MUSIC_STAFF_GUITAR_NONE = 0,
    MUSIC_STAFF_GUITAR_THUMB,
    MUSIC_STAFF_GUITAR_INDEX,
    MUSIC_STAFF_GUITAR_MIDDLE,
    MUSIC_STAFF_GUITAR_RING,
    MUSIC_STAFF_GUITAR_LITTLE,
} music_staff_guitar_finger_t;

// TODO: add more types as needed
// typedef enum {
//     MUSIC_STAFF_POS_TYPE_NONE = 0,
//     MUSIC_STAFF_POS_TYPE_NOTE,
//     MUSIC_STAFF_POS_TYPE_BAR,
//     MUSIC_STAFF_POS_TYPE_BEAT,
//     MUSIC_STAFF_POS_TYPE_TICKS,
// } music_staff_pos_type_t;


typedef enum {
    MUSIC_STAFF_EVENT_NONE = 0,
    MUSIC_STAFF_EVENT_START,
    MUSIC_STAFF_EVENT_NOTE,
    MUSIC_STAFF_EVENT_CHORD,
    MUSIC_STAFF_EVENT_CLEF,
    MUSIC_STAFF_EVENT_TIME,
    MUSIC_STAFF_EVENT_TEMPO,
    MUSIC_STAFF_EVENT_KEY,
    MUSIC_STAFF_EVENT_DYNAMICS,
    MUSIC_STAFF_EVENT_TIE_BEGIN,
    MUSIC_STAFF_EVENT_TIE_END,
    MUSIC_STAFF_EVENT_SLUR_BEGIN,
    MUSIC_STAFF_EVENT_SLUR_END,
    MUSIC_STAFF_EVENT_GLISSANDO_BEGIN,
    MUSIC_STAFF_EVENT_GLISSANDO_END,
    MUSIC_STAFF_EVENT_BEAM_BEGIN,
    MUSIC_STAFF_EVENT_BEAM_END,
    MUSIC_STAFF_EVENT_REPEAT_BEGIN,
    MUSIC_STAFF_EVENT_REPEAT_END,
    MUSIC_STAFF_EVENT_SEPARATOR,
    MUSIC_STAFF_EVENT_SUBDIVIDE_BEGIN,
    MUSIC_STAFF_EVENT_SUBDIVIDE_END,
    MUSIC_STAFF_END,
} music_staff_event_type_t;


typedef struct {
    // the music note that this staff note is based on.
    // if this is NULL, the staff note is a rest.
    music_note_t *note;
    rhythmic_pos_t pos;
    note_rhythm_t note_rhythm;
    music_staff_articulation_t articulation;
    music_staff_ornament_t ornament;
    music_staff_accidental_t accidental;
    music_staff_microtone_t microtone;
} music_staff_note_t;

typedef struct {
    music_staff_note_t **notes; // array of notes in this grouping
    len_t note_count;
    music_staff_note_relation_t note_relation;
    impl_t impl;
} music_staff_note_grouping_t;

typedef struct {
    rhythmic_timeline_t *base;
    // stopwatch_t *clock;
    // rhythm_t *rhythm;
    // sortlist_t events;
    // music_pos_t pos;
    // uint32_t bar;
    // uint32_t note;
    event_t bar_changed;
    event_t note_changed;
} music_staff_timeline_t;

typedef struct {
    rhythmic_event_t base;
    music_staff_event_type_t staff_event_type;
    bool is_active;
    // the "channel" that this event is associated with. what a channel means depends on 
    // the context and type of the event. for example, in a MIDI context, it could be the MIDI channel,
    // in a playback context, it could be the playback channel, etc.
    // in a music staff context, it could be the channel of the instrument or voice.
    uint8_t channel;
    impl_t eargs;
} music_staff_event_t;

typedef struct {
    music_staff_event_t base;
    music_staff_note_t *note; // the note associated with this event, if any
} music_staff_note_event_t;

typedef struct __music_staff {
    music_clef_t clef;
    music_key_t *key;
    music_staff_timeline_t timeline;
    len_t measure_count;
#if OS_CAPS(CORE_EVENTS)
    event_t on_key_changed;
#endif
} music_staff_t;

typedef struct {
    bool auto_sort_events;
    len_t measure_count;
    ticks_t elapsed;
    // rhythm_t *rhythm;
    // stopwatch_t *clock;
    rhythmic_timeline_t *timeline;
    music_key_t *key;
    music_clef_t clef;
} music_staff_config_t;
#define MUSIC_STAFF_CONFIG_DEFAULT \
    .auto_sort_events = true, \
    .measure_count = 0, \
    .elapsed = 0, \
    .timeline = NULL, \
    .key = NULL, \
    .clef = MUSIC_CLEF_TREBLE
#define MUSIC_STAFF_CONFIG(...) CONFIG(music_staff_config_t, MUSIC_STAFF_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))



music_clef_root_t music_clef_get_root(music_clef_t clef);
music_note_t *music_clef_get_root_note(music_clef_t clef);

// initialize the music staff. if measure_count is 0, the staff will be initialized as an infinite timeline
code_t music_staff_init(music_staff_t *self, music_staff_config_t *config);
index_t music_staff_get_measure_at(music_staff_t *self, ticks_t ticks);
code_t music_staff_change_key(music_staff_t *self, music_key_t *key);

code_t music_timeline_init(music_staff_timeline_t *self, rhythm_t *rhythm, stopwatch_t *clock);
code_t music_timeline_add_event(music_staff_timeline_t *self, music_staff_event_t *event);
code_t music_timeline_add_events(music_staff_timeline_t *self, music_staff_event_t **events, len_t event_count);

music_staff_event_t *music_staff_event_create(music_staff_t *self);
code_t music_staff_event_init(music_staff_t *self, music_staff_event_t *event);
void music_staff_event_dispose(music_staff_event_t *event);

music_staff_note_t *music_staff_note_create(music_staff_t *self);
code_t music_staff_note_init(music_staff_t *self, music_staff_note_t *staff_note);


#endif