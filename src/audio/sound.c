#include "t3/sound.h"


sound_t *sound_create() {
    sound_t *sound = (sound_t*)talloc(sizeof(sound_t));
    sound->noise.type = SN76489_NOISE_NONE;
    sound->noise.rate = SN76489_SHIFT_512;
    sound->noise.volume = 1.0;
    sound->note.music_note = NULL;
    sound->note.freq_adj = 0;
    sound->note.note_start = 0;
    sound->note.volume = 1.0;
    sound->sound_start = get_ticks();
    return sound;
}

void sound_change_note(sound_t *self, music_note_t *note) {
    self->note.music_note = note;
    self->note.note_start = get_ticks();
}

bool note_sound_is_active(note_sound_t *note_sound) {
    return note_sound->music_note != NULL && note_sound->note_start > 0 && note_sound->volume > 0;
}

float note_sound_freq(note_sound_t *note_sound) {
    return note_sound->music_note->freq + note_sound->freq_adj;
}

bool noise_sound_is_active(sn76489_noise_sound_t *noise) {
    return noise->type != SN76489_NOISE_NONE && noise->volume > 0;
}