// TODO: HAL
#include "t3/core/time.h"
#include "t3/math.h"
#include "t3/rand.h"
#include "t3/audio/music.h"
#include "t3/core/log.h"


#if OS_CAPS(AUDIO_MUSIC)


#define SCALE_PENTATONIC_LEN 5
#define SCALE_MODAL_LEN 7

// TODO: cleanup 
static char *__pitch_names[12] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
static char *__mode_names[7] =  { "Ionian", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian" };
static uint8_t INTERVALS_MODAL[SCALE_MODAL_LEN] = { 2, 2, 1, 2, 2, 2, 1 };
static uint8_t INTERVALS_NATURAL_MINOR[SCALE_MODAL_LEN] = { 2, 1, 2, 2, 1, 2, 2 };
static uint8_t INTERVALS_HARMONIC_MINOR[SCALE_MODAL_LEN] = { 2, 1, 2, 2, 1, 3, 1 };
static uint8_t INTERVALS_PENTATONIC_MAJ[SCALE_PENTATONIC_LEN] = { 2, 2, 3, 2, 3 };
static uint8_t INTERVALS_PENTATONIC_MIN[SCALE_PENTATONIC_LEN] = { 3, 2, 2, 3, 2 };
// plot_t __octave_curve;
// static music_note_t __all_notes[NOTE_COUNT];
// static music_key_t __all_keys[KEY_COUNT];
static scale_intervals_t __modal_scale = { .name="modal", .is_builtin = true, .intervals_asc = INTERVALS_MODAL, .intervals_desc = NULL, .length = SCALE_MODAL_LEN };
static scale_intervals_t __scale_harmonic_min = { .name = "harmonic_min", .is_builtin = true, .intervals_asc = INTERVALS_HARMONIC_MINOR, .intervals_desc = NULL, .length = SCALE_MODAL_LEN };
static scale_intervals_t __scale_melodic_min = { .name = "melodic_min", .is_builtin = true, .intervals_asc = INTERVALS_HARMONIC_MINOR, .intervals_desc = INTERVALS_NATURAL_MINOR, .length = SCALE_MODAL_LEN };
static scale_intervals_t __scale_pentatonic_maj =  { .name = "pentatonic_maj", .is_builtin = true, .intervals_asc = INTERVALS_PENTATONIC_MAJ, .intervals_desc = NULL, .length = SCALE_PENTATONIC_LEN };
static scale_intervals_t __scale_pentatonic_min = { .name = "pentatonic_min", .is_builtin = true, .intervals_asc = INTERVALS_PENTATONIC_MIN, .intervals_desc = NULL, .length = SCALE_PENTATONIC_LEN };
static scale_intervals_t *__std_scales[SCALE_STD_COUNT] = { 
    &__scale_harmonic_min,
    &__scale_melodic_min,
    &__scale_pentatonic_maj,
    &__scale_pentatonic_min,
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
        itoa(scale->intervals->intervals_asc[i], ibuf, 10);
        strcat(buf, ibuf);
        strcat(buf, ", ");
    }
    strcat(buf, "]");

    debug("  [Scale]%s, %s", scale->name, scale->key->name, buf);
}


// TODO: hard-code all notes/keys instead of generating at runtime (i.e. generate header files or something)
static void __create_all_notes(music_meta_t *meta) {
    float r12 = powf(2.0, 1.0 / 12.0);
    divmodu32_result_t oct_pitch;
    uint8_t octave;
    uint8_t pitch;
    music_note_t *first = NULL;
    music_note_t *prev = NULL;
    music_note_t *note = NULL;

    for (int i = 0; i < MIDI_MAX; i++) {
        oct_pitch = divmodu32(i, 12);
        pitch = (uint8_t)(oct_pitch.remainder);
        octave = (uint8_t)(oct_pitch.quotient);
        // pitch = (uint8_t)(oct_pitch >> 32);
        // octave = (uint8_t)(oct_pitch & UINT32_MAX);
        
        meta->all_notes[i] = (music_note_t){ 
            .name = __pitch_names[pitch],
            .freq = (float)CONCERT_PITCH * 2.0 * powf(r12, (float)i - 69.0),
            .midi = i,
            .octave = octave,
            .pitch = pitch,
        };

        music_note_t *note = &meta->all_notes[i];

        note->octave_curve = plot_get_value(&freq_curve, note->freq / 20000);

        if (first == NULL) {
            first = note;
        }
        if (prev != NULL) {
            prev->next = note;
            note->prev = prev;
        }
        if (i == MIDI_MAX) {
            // should the note ref loop around? or use NULL to determine first/last note?
            first->prev = note;
            note->next = first;
        }
        
        prev = note;
    }
}

music_note_t *note_half_step(music_note_t *self, uint8_t n) {
    if (n == 0) {
        return self;
    } else if (self->midi + n < 0 || self->midi + n > NOTE_COUNT) {
        return NULL;
    } else {
        music_note_t *hs = self->next;
        while (hs != NULL && n > 1) {
            n--;
            hs = hs->next;
        }
        return hs;
    }
}

music_note_t *note_step(music_note_t *self, uint8_t n) {
    return note_half_step(self, n * 2);
}

music_note_t *note_octave_step(music_note_t *self, uint8_t n) {
    return note_half_step(self, n * 12);
}

float note_get_octave_curve(music_note_t *self) {
    return self->octave_curve;
    // return plot_get_value(&__octave_curve, self->freq / 20000);
}

music_note_t *note_from_tone(music_meta_t *meta, freq_base_t freq, float threshold) {
    music_note_t *result = NULL;
    float min_dist = 0;
    float dist = 0;
    music_note_t *note = NULL;

    for (uint8_t i = 0; i < NOTE_COUNT; i++) {
        note = &meta->all_notes[i];
        dist = fabsf(note->freq - freq);
        if (threshold == 0 || dist < threshold) {
            if (min_dist == 0 || dist < min_dist) {
                min_dist = dist;
                result = note;
            }
        }
    }

    return result;
}




//**** KEYS ****//
static void __create_all_keys(music_meta_t *meta) {
    for (uint8_t ik = 0; ik < OCTAVE_SIZE; ik++) {
        music_key_t *key = &meta->all_keys[ik];
        key->name = __pitch_names[ik];

        // debug("generating key %s:", __pitch_names[ik]);

        for (uint8_t ip = 0; ip < OCTAVE_COUNT; ip++) {
            uint8_t offset = (ip * OCTAVE_SIZE);
            music_note_t *note = &meta->all_notes[ik + offset];
            key->root_notes[ip] = note;
            // note_print(note);
        }
    }
}

#if HAL_CAPS(RAND)
music_key_t *key_random(music_meta_t *meta) {
    return &meta->all_keys[rand_len(0, KEY_COUNT)];
}
#endif


//**** INTERVALS ****//
scale_intervals_t *intervals_create(uint8_t len, uint8_t *asc, uint8_t *desc) {
    scale_intervals_t *intervals = (scale_intervals_t*)mem->alloc(sizeof(scale_intervals_t));
    intervals->length = len;
    intervals->is_builtin = false;
    intervals->name = "Custom";
    intervals->root_interval = 0;
    intervals->intervals_asc = (uint8_t*)mem->alloc(sizeof(uint8_t) * len);
    if (asc) {
        memcpy(intervals->intervals_asc, asc, sizeof(uint8_t) * len);
    } else {
        // TODO: alloc? or leave null?
    }
    if (desc) {
        // TODO: alloc desc as well? or neither?
        intervals->intervals_desc = (uint8_t*)mem->alloc(sizeof(uint8_t) * len);
        memcpy(intervals->intervals_desc, desc, sizeof(uint8_t) * len);
    } else {
        intervals->intervals_desc = NULL;
    }
    return intervals;
}

void intervals_shift(uint8_t *source, uint8_t *output, int8_t shift, uint8_t len) {
    if (output != NULL) {
        if (shift < 0) {
            shift += len;
        }
        for (uint8_t i = 0; i < len; i++) {
            output[i] = source[(shift + i) % len];
        }
    }
}

scale_intervals_t *intervals_clone(scale_intervals_t *source, uint8_t shift) {
    scale_intervals_t *intervals = intervals_create(source->length, source->intervals_asc, source->intervals_desc);
    if (shift != 0) {
        if (source->intervals_asc != NULL) {
            intervals_shift(source->intervals_asc, intervals->intervals_asc, shift, source->length);
        } if (source->intervals_desc != NULL) {
            intervals_shift(source->intervals_desc, intervals->intervals_desc, shift, source->length);
        }
    }
    intervals->is_builtin = source->is_builtin;
    intervals->root_interval = source->root_interval;
    intervals->name = source->name;
    return intervals;
}


//**** SCALES ****//
music_scale_t *__scale_create(music_key_t *key, scale_intervals_t *intervals) {
    music_scale_t *scale = (music_scale_t*)mem->alloc(sizeof(music_scale_t));
    scale->length = intervals->length;
    scale->key = key;
    scale->intervals = intervals;
    scale->name = intervals->name;

    return scale;
}

music_scale_t *scale_create(music_key_t *key, uint8_t len, uint8_t *intervals_asc, uint8_t *intervals_desc) {
    scale_intervals_t *intervals = intervals_create(len, intervals_asc, intervals_desc);
    return __scale_create(key, intervals);
}

music_scale_t *scale_modal(music_key_t *key, music_mode_t mode) {
    // uint8_t step;
    // uint8_t *intervals = (uint8_t*)mem->alloc(sizeof(uint8_t) * SCALE_MODAL_LEN);
    // for (uint8_t i = 0; i < SCALE_MODAL_COUNT; i++) {
    //     intervals[i] = INTERVALS_MODAL[(mode + i) % SCALE_MODAL_COUNT];
    // }

    scale_intervals_t *intervals = intervals_clone(&__modal_scale, (int8_t)mode);
    intervals->name = __mode_names[mode];
    return __scale_create(key, intervals);
}

music_scale_t *__scale_std(music_key_t *key, scale_intervals_t *std_scale) {
    return __scale_create(key, intervals_clone(std_scale, 0));
}

music_scale_t *scale_std(music_key_t *key, std_scale_t std_scale) {
    return __scale_std(key, __std_scales[(uint8_t)std_scale]);
}

#if OS_CAPS(CORE_RAND)
music_scale_t *scale_generate(music_meta_t *meta, music_key_t *key, uint8_t min_steps, uint8_t max_steps) {
    uint8_t nsteps = rand_byte(min_steps, max_steps);
    uint8_t i;
    uint8_t r = 12;
    scale_intervals_t *intervals = intervals_create(nsteps, NULL, NULL);

    if (key == NULL) {
        key = key_random(meta);
    }

    // debug("generating scale in key=%s with %i steps", key->name, nsteps);

    for (i = 0; i < nsteps; i++) {
        intervals->intervals_asc[i] = 1;
        r--;
    }

    for (i = 0; i < r; i++) {
        intervals->intervals_asc[rand_len(0, nsteps)] += 1;
        r--;
    }

    if (rand_chance(0.0F)) {
        intervals->intervals_desc = (uint8_t*)mem->alloc(sizeof(uint8_t) * nsteps);
        // TODO: maybe unnecessary, but this logic needs testing thought through and tested
        // should the two scales be within a half-step or so? sane nsteps? should they be totally random?
        for (i = 0; i < nsteps; i++) {
            intervals->intervals_desc[i] = 1;
            r--;
        }

        for (i = 0; i < r; i++) {
            intervals->intervals_desc[rand_len(0, nsteps)] += 1;
            r--;
        }
        
        // uint8_t ioff = rand_len(01, nsteps);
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
        //     off_dir = rand_range32(-1, 1);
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
        intervals->intervals_desc = NULL;
    }

    return __scale_create(key, intervals);
}

music_scale_t *scale_random(music_meta_t *meta, music_key_t *key, bool include_modal, bool include_std, int gen_cnt) {
    uint32_t total = 0;

    if (include_modal) {
        total += SCALE_MODAL_COUNT;
    }
    if (include_std) {
        total += SCALE_STD_COUNT;
    }
    total += gen_cnt;

    uint32_t r = rand_len(0, total);

    if (key == NULL) {
        key = key_random(meta);
    }

    if (include_modal && r < SCALE_MODAL_COUNT) {
        return scale_modal(key, (music_mode_t)r);
    } else if (include_std && r < SCALE_MODAL_COUNT + SCALE_STD_COUNT) {
        r -= SCALE_MODAL_COUNT;
        return __scale_std(key, __std_scales[r]);
    } else {
        return scale_generate(meta, key, 3, 8);
    }
}
#endif

bool scale_contains_note(music_scale_t *self, music_note_t *note) {
    music_note_t *root = self->key->root_notes[0];

    if (note->pitch == root->pitch) {
        return true;
    }

    for (uint8_t i = 0; i < self->length; i++) {
        if (note->pitch == note_half_step(root, self->intervals->intervals_asc[i])->pitch) {
            return true;
        }
    }

    return false;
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
        if (ascending || self->intervals->intervals_desc == NULL) {
            for (i = 0; i < interval; i++) {
                hs += self->intervals->intervals_asc[i % self->length];
            }
        } else {
            for (i = 0; i < interval; i++) {
                hs += self->intervals->intervals_desc[i % self->length];
            }
        }
        return note_half_step(note, hs);
    } else {
        raise_error_msgf("invalid scale note: scale=%s, int=%i, oct=%i", self->key->name, interval, octave);
    }

    return note;
}

void intervals_dispose(scale_intervals_t **intervals) {
    if (intervals) {
        scale_intervals_t *self = *intervals;
        if (self) {
            mem->free(self);
        }
        intervals = NULL;
    }
}

void scale_dispose(music_scale_t **scale) {
    if (scale) {
        music_scale_t *self = *scale;
        if (self) {
            intervals_dispose(&self->intervals);
            mem->free(self);
        }
        scale = NULL;
    }
}


//**** RHYTHM ****//
static void __rhythm_calc_durations(rhythm_t *self) {
    self->note_duration = (ticks_t)(time_convert(60.0 / ((time_base_t)self->tempo / ((time_base_t)self->meter.bottom / 4.0)), TIME_PREC_S, TIME_PREC_TICKS));
    self->bar_duration = self->note_duration * self->meter.top;
}

rhythm_t *rhythm_create(stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    rhythm_t *self = mem->alloc(sizeof(rhythm_t));
    return rhythm_init(self, clock, tempo, meter_top, meter_bottom);
}

rhythm_t *rhythm_init(rhythm_t *self, stopwatch_t *clock, uint16_t tempo, uint8_t meter_top, uint8_t meter_bottom) {
    self->clock = clock == NULL ? stopwatch_create(TIME_PREC_S, true) : clock;
    rhythm_change(self, tempo, meter_top, meter_bottom);
    return self;
}

ticks_t rhythm_get_duration(rhythm_t *self, note_type_t note_len, bool triplet, bool dotted) {
    ticks_t len = (ticks_t)(((double)self->meter.bottom / (double)note_len) * (double)self->note_duration);
    if (triplet) {
        len *= (2.0 / 3.0);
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

#if OS_CAPS(CORE_RAND)

static uint8_t __meter_tops[] = { 2, 3, 3, 4, 4, 4, 4, 4, 5, 6, 6, 7, 8, 8, 9 };
static uint8_t __meter_bottoms[] = { 2, 3, 3, 4, 4, 4, 4, 4, 5, 6, 6, 7, 8, 8, 9 };
static uint8_t __tempo_range[2] = { 40, 255 };

void rhythm_random(rhythm_t *self) {
    rhythm_change(self, 
        __meter_tops[rand_len(0, sizeof(__meter_tops))],
        __meter_bottoms[rand_len(0, sizeof(__meter_bottoms))],
        rand_rangeu16(__tempo_range[0], __tempo_range[1])
    );
}

#endif


//**** META ****//
void music_init(music_meta_t *meta) {
    plot_init(&freq_curve, 2, (plot_pt_t[2]){ { .x = 0, .y = 0 }, { .x = 1, .y = 1 }}, NULL, NULL);
    __create_all_notes(meta);
    __create_all_keys(meta);
}

music_key_t *music_key(music_meta_t *meta, char *name) {
    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        if (strstr(meta->all_keys[i].name, name) != NULL) {
            return &meta->all_keys[i];
        }
    }

    return NULL;
}

#endif