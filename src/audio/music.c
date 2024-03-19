#include <string.h>
#include "hardware/divider.h"
#include "t3/rand.h"
#include "t3/music.h"
#include "t3/log.h"

#define SCALE_PENTATONIC_LEN 5
#define SCALE_MODAL_LEN 7

static char *__pitch_names[12] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
static char *__mode_names[7] =  { "Ionian", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian" };
static uint8_t INTERVALS_MODAL[SCALE_MODAL_LEN] = { 2, 2, 1, 2, 2, 2, 1 };
static uint8_t INTERVALS_NATURAL_MINOR[SCALE_MODAL_LEN] = { 2, 1, 2, 2, 1, 2, 2 };
static uint8_t INTERVALS_HARMONIC_MINOR[SCALE_MODAL_LEN] = { 2, 1, 2, 2, 1, 3, 1 };
static uint8_t INTERVALS_PENTATONIC_MAJ[SCALE_PENTATONIC_LEN] = { 2, 2, 3, 2, 3 };
static uint8_t INTERVALS_PENTATONIC_MIN[SCALE_PENTATONIC_LEN] = { 3, 2, 2, 3, 2 };
static music_note_t __all_notes[NOTE_COUNT];
static music_key_t __all_keys[KEY_COUNT];
static scale_intervals_t __modal_scale = { .name="modal", .intervals_asc = INTERVALS_MODAL, .intervals_desc = NULL, .length = SCALE_MODAL_LEN };
static scale_intervals_t __std_scales[SCALE_STD_COUNT] = { 
    { .name = "harmonic_min", .intervals_asc = INTERVALS_HARMONIC_MINOR, .intervals_desc = NULL, .length = SCALE_MODAL_LEN },
    { .name = "melodic_min", .intervals_asc = INTERVALS_HARMONIC_MINOR, .intervals_desc = INTERVALS_NATURAL_MINOR, .length = SCALE_MODAL_LEN },
    { .name = "pentatonic_maj", .intervals_asc = INTERVALS_PENTATONIC_MAJ, .intervals_desc = NULL, .length = SCALE_PENTATONIC_LEN },
    { .name = "pentatonic_min", .intervals_asc = INTERVALS_PENTATONIC_MIN, .intervals_desc = NULL, .length = SCALE_PENTATONIC_LEN },
};

//**** NOTES ****//
static bool __note_is_pitch(music_note_t *note, uint8_t pitch) {
    return note->pitch == pitch;
}

void note_print(music_note_t *note) {
    if (note == NULL) {
        debug("(none)");
    } else {
        debug("    %s[%i]: freq=%f, pitch=%i, midi=%i", note->name, note->octave, note->freq, note->pitch, note->midi);
    }
}

void scale_print(music_scale_t *scale) {
    char buf[20 + scale->length * 2];
    strcpy(buf, "intervals=[");

    for (int i = 0; i < scale->length; i++) {
        char ibuf[3];
        itoa(scale->intervals_asc[i], ibuf, 10);
        strcat(buf, ibuf);
        strcat(buf, ", ");
    }
    strcat(buf, "]");

    debug("  [Scale]%s, %s", scale->name, scale->key->name, buf);
}


// TODO: hard-code all notes/keys instead of generating at runtime (i.e. generate header files or something)
static void __create_all_notes() {
    float r12 = powf(2.0, 1.0 / 12.0);
    divmod_result_t oct_pitch;
    char name_buf[2];
    uint8_t octave;
    uint8_t pitch;
    music_note_t *first = NULL;
    music_note_t *prev = NULL;

    for (int i = 0; i <= MIDI_MAX; i++) {
        oct_pitch = hw_divider_divmod_u32(i, 12);
        pitch = (uint8_t)(oct_pitch >> 32);
        octave = (uint8_t)(oct_pitch & UINT32_MAX);
        
        music_note_t note = { 
            .name = __pitch_names[pitch],
            .freq = (float)CONCERT_PITCH * 2.0 * powf(r12, (float)i - 69.0),
            .midi = i,
            .octave = octave,
            .pitch = pitch
         };

         if (first == NULL) {
            first = &note;
         }
         if (prev != NULL) {
            prev->next = &note;
            note.prev = prev;
         }
         if (i == MIDI_MAX) {
            // should the note ref loop around? or use NULL to determine first/last note?
            first->prev = &note;
            note.next = first;
         }
         __all_notes[i] = note;
         prev = &note;
    }
}

music_note_t *note_half_step(music_note_t *self, uint8_t n) {
    if (self->midi + n < 0 || self->midi + n > NOTE_COUNT) {
        return NULL;
    } else {
        return &__all_notes[self->midi + n];
    }
}

music_note_t *note_step(music_note_t *self, uint8_t n) {
    return note_half_step(self, n * 2);
}

music_note_t *note_octave_step(music_note_t *self, uint8_t n) {
    return note_half_step(self, n * 12);
}

//**** KEYS ****//
static void __create_all_keys() {
    for (uint8_t ik = 0; ik < OCTAVE_SIZE; ik++) {
        music_key_t key = {
            .name = __pitch_names[ik],
        };

        // debug("generating key %s:", __pitch_names[ik]);

        for (uint8_t ip = 0; ip < OCTAVE_COUNT; ip++) {
            uint8_t offset = (ip * OCTAVE_SIZE);
            music_note_t *note = &__all_notes[ik + offset];
            key.root_notes[ip] = note;
            // note_print(note);
        }

        __all_keys[ik] = key;
    }
}

music_key_t *key_random() {
    return &__all_keys[rand_range(0, KEY_COUNT)];
}


//**** SCALES ****//
music_scale_t *__scale_create(char *name, music_key_t *key, uint8_t len, uint8_t *intervals_asc, uint8_t *intervals_desc) {
    music_scale_t *scale = (music_scale_t*)talloc(sizeof(music_scale_t));
    scale->length = len;
    scale->key = key;
    scale->intervals_asc = intervals_asc;
    scale->intervals_desc = intervals_desc;

    if (intervals_asc == INTERVALS_PENTATONIC_MAJ) {
        scale->name = "pentatonic_maj";
    } else if (intervals_asc == INTERVALS_PENTATONIC_MIN) {
        scale->name = "pentatonic_min";
    } else if (intervals_asc == INTERVALS_MODAL) {
        scale->name = "modal";
    } else {
        scale->name = "custom";
    }

    return scale;
}

music_scale_t *scale_create(music_key_t *key, uint8_t len, uint8_t *intervals_asc, uint8_t *intervals_desc) {
    return __scale_create("Custom", key, len, intervals_asc, intervals_desc);
}

music_scale_t *scale_modal(music_key_t *key, music_mode_t mode) {
    uint8_t step;
    uint8_t *intervals = (uint8_t*)talloc(sizeof(uint8_t) * SCALE_MODAL_LEN);
    for (uint8_t i = 0; i < SCALE_MODAL_COUNT; i++) {
        intervals[i] = INTERVALS_MODAL[(mode + i) % SCALE_MODAL_COUNT];
    }

    return __scale_create(__mode_names[mode], key, SCALE_MODAL_LEN, intervals, NULL);
}

music_scale_t *scale_pentatonic_maj(music_key_t *key) {
    return __scale_create("Pentatonic Maj", key, SCALE_PENTATONIC_LEN, INTERVALS_PENTATONIC_MAJ, NULL);
}

music_scale_t *scale_pentatonic_min(music_key_t *key) {
    return __scale_create("Pentatonic Min", key, SCALE_PENTATONIC_LEN, INTERVALS_PENTATONIC_MIN, NULL);
}

music_scale_t *scale_generate(music_key_t *key, uint8_t min_steps, uint8_t max_steps) {
    uint8_t nsteps = rand_byte(min_steps, max_steps);
    uint8_t i;
    uint8_t r = 12;
    music_scale_t *scale = (music_scale_t*)talloc(sizeof(music_scale_t));
    scale->intervals_asc = (uint8_t*)talloc(sizeof(uint8_t) * nsteps);
    scale->length = nsteps;
    scale->name = "generated";

    if (key == NULL) {
        scale->key = key_random();
    } else {
        scale->key = key;
    }

    debug("generating scale in key=%s with %i steps", key->name, nsteps);


    for (i = 0; i < nsteps; i++) {
        scale->intervals_asc[i] = 1;
        r--;
    }

    for (i = 0; i < r; i++) {
        scale->intervals_asc[rand_range(0, nsteps)] += 1;
        r--;
    }

    if (rand_chance(0)) {
        scale->intervals_desc = (uint8_t*)talloc(sizeof(uint8_t) * nsteps);
        // TODO: maybe unnecessary, but this logic needs testing thought through and tested
        // should the two scales be within a half-step or so? sane nsteps? should they be totally random?
        for (i = 0; i < nsteps; i++) {
            scale->intervals_desc[i] = 1;
            r--;
        }

        for (i = 0; i < r; i++) {
            scale->intervals_desc[rand_range(0, nsteps)] += 1;
            r--;
        }
        
        // uint8_t ioff = rand_range(01, nsteps);
        // bool valid_up = false;
        // bool valid_down = false;
        // int off_dir = 0;

        // do {
        //     if (ioff > 0 && scale->intervals_desc[ioff - 1] > 1) {
        //         valid_down = true;
        //     } else if (ioff < nsteps - 1 && scale->intervals_desc[ioff + 1] > 1) {
        //         valid_up = true;
        //     }
        // } while (!valid_up && !valid_down);

        // if (valid_up && valid_down) {
        //     off_dir = rand_int(-1, 1);
        // } else if (valid_up) {
        //     off_dir = 1;
        // } else {
        //     off_dir = -1;
        // }

        // for (i = 0; i < nsteps; i++) {
        //     scale->intervals_desc[i] = scale->intervals_asc[i];
        //     if (i == ioff) {
        //         scale->intervals_desc[ioff + off_dir]--;
        //     }
        // }
    } else {
        scale->intervals_desc = NULL;
    }

    return scale;
}

music_scale_t *scale_random(music_key_t *key, bool include_modal, bool include_std, int gen_cnt) {
    uint32_t total = 0;

    if (include_modal) {
        total += SCALE_MODAL_COUNT;
    }
    if (include_std) {
        total += SCALE_STD_COUNT;
    }
    total += gen_cnt;

    uint32_t r = rand_range(0, total);

    if (key == NULL) {
        key = key_random();
    }

    if (include_modal && r < SCALE_MODAL_COUNT) {
        debug("choosing modal scale");
        return scale_modal(key, (music_mode_t)r);
    } else if (include_std && r < SCALE_MODAL_COUNT + SCALE_STD_COUNT) {
        r -= SCALE_MODAL_COUNT;
        debug("choosing standard scale");
        return scale_create(key, __std_scales[r].length, __std_scales[r].intervals_asc, __std_scales[r].intervals_desc); 
    } else {
        debug("choosing custom scale");
        return scale_generate(key, 3, 8);
    }
}

music_note_t *scale_get_note(music_scale_t *self, uint8_t interval, uint8_t octave, bool ascending) {
    if (interval > self->length) {
        raise_error_msgf("invalid scale interval: scale=%s, int=%i", self->key->name, interval);
    }

    music_note_t *note = NULL;
    uint8_t i;
    uint8_t hs = 0;

    for (i = 0; i < OCTAVE_COUNT; i++) {
        if (self->key->root_notes[i]->octave == octave) {
            note = self->key->root_notes[i];
            break;
        }
    }

    if (note != NULL) {
        if (ascending || self->intervals_desc == NULL) {
            for (i = 0; i < interval; i++) {
                hs += self->intervals_asc[i % self->length];
            }
        } else {
            for (i = 0; i < interval; i++) {
                hs += self->intervals_desc[i % self->length];
            }
        }
        return note_half_step(note, hs);
    } else {
        raise_error_msgf("invalid scale note: scale=%s, int=%i, oct=%i", self->key->name, interval, octave);
    }

    return note;
}


//**** RHYTHM ****//
static void __rhythm_calc_durations(rhythm_t *self) {
    self->note_duration = time_convert(60.0, TIME_PREC_S, self->clock->prec) / self->tempo / (self->meter.bottom / 4);
    self->bar_duration = self->note_duration * self->meter.top;
}

rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    rhythm_t *self = talloc(sizeof(rhythm_t));
    return rhythm_init(self, clock, tempo, meter_top, meter_bottom);
}

rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    self->clock = clock == NULL ? stopwatch_create(TIME_PREC_S, true) : clock;
    rhythm_change(self, tempo, meter_top, meter_bottom);
    return self;
}

time_base_t rhythm_get_duration(rhythm_t *self, note_type_t note_len, bool triplet, bool dotted) {
    time_base_t len = (self->meter.bottom / note_len) * self->note_duration;
    if (triplet) {
        len *= (2 / 3);
    }
    if (dotted) {
        len *= 1.5;
    }
    return len;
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

void rhythm_change(rhythm_t *self, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    self->tempo = tempo;
    self->meter.top = meter_top;
    self->meter.bottom = meter_bottom;
    __rhythm_calc_durations(self);
}

void music_init() {
    __create_all_notes();
    __create_all_keys();
}