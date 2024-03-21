#include "t3/sound.h"


sound_t *sound_create() {
    sound_t *self = (sound_t*)talloc(sizeof(sound_t));
    return sound_init(self);
}

sound_t *sound_init(sound_t *self) {
    self->noise.type = SN76489_NOISE_NONE;
    self->noise.rate = SN76489_SHIFT_512;
    self->noise.volume = 1.0;
    self->note.music_note = NULL;
    self->note.freq_adj = 0;
    self->note.note_start = 0;
    self->note.volume = 1.0;
    self->sound_start = get_ticks();
    self->tone.freq = 0;
    self->tone.volume = 0;
    self->tone.start = 0;
    return self;
}

void sound_change_note(sound_t *self, music_note_t *note) {
    self->note.music_note = note;
    self->note.note_start = get_ticks();
}

void sound_change_tone(sound_t *self, freq_base_t freq) {
    self->tone.freq = freq;
    self->tone.start = freq;
}

bool note_sound_is_active(note_sound_t *note_sound) {
    return note_sound->music_note != NULL && note_sound->note_start > 0 && note_sound->volume > 0;
}

bool tone_sound_is_active(tone_sound_t *tone_sound) {
    return tone_sound->volume > 0 && tone_sound->freq > 0;
}

float note_sound_freq(note_sound_t *note_sound) {
    return note_sound->music_note->freq + note_sound->freq_adj;
}

bool noise_sound_is_active(sn76489_noise_sound_t *noise) {
    return noise->type != SN76489_NOISE_NONE && noise->volume > 0;
}

bool sound_has_freq(sound_t *self) {
    return note_sound_is_active(&self->note) || tone_sound_is_active(&self->tone);
}

float sound_get_freq(sound_t *self) {
    if (note_sound_is_active(&self->note)) {
        return note_sound_freq(&self->note);
    } else {
        return self->tone.freq;
    }
}