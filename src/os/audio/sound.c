#include "t3/audio/sound.h"
#include "t3/core/log.h"


#if OS_CAPS(AUDIO_SOUND)


static idgen_t __sound_idgen = { .__next_id = 1 };


sound_t *sound_create() {
    sound_t *self = (sound_t*)mem->alloc(sizeof(sound_t));
    return sound_init(self);
}

void noise_sound_init(noise_sound_t *self) {
    self->volume = 1.0;
    self->start = 0;
    self->end = 0;
    self->impl = NULL;
}

sound_t *sound_init(sound_t *self) {
    self->id = idgen_next(&__sound_idgen);
    volume_init(&self->volume, 1.0);
    noise_sound_init(&self->noise);
    self->note.music_note = NULL;
    self->note.freq_adj = 0;
    self->note.start = 0;
    self->note.end = 0;
    self->note.volume = 1.0;
    self->note.note_rhythm.duration = NOTE_DURATION_QUARTER;
    self->note.note_rhythm.flags = NOTE_RHYTHM_FLAG_NONE;
    self->start = get_ticks();
    self->tone.freq = 0;
    self->tone.volume = 0;
    self->tone.start = 0;
    self->is_active = sound_is_active;
#if OS_CAPS(CORE_PROPS)
    char buf[32];
    sprintf(buf, "sound%i_volume", self->id);
    prop_config_t pconfig = PROP_CONFIG_DEFAULT();
    pconfig.name = buf;
    pconfig.description = "volume level for sound";
    pconfig.datatype = DATATYPE_FLOAT32;
    pconfig.impl = self;
    pconfig.pvalue = &self->volume;
    prop_init(&self->volume_prop, &pconfig);
#endif

    return self;
}

void sound_change_note(sound_t *self, music_note_t *note) {
    self->note.music_note = note;
    self->note.start = get_ticks();
    sound_change_tone(self, note->freq); // TODO: allow freq to differ from note?
}

void sound_change_tone(sound_t *self, freq_base_t freq) {
    self->tone.freq = freq;
    self->tone.start = get_ticks();
}

bool note_sound_is_active(note_sound_t *note_sound) {
    return note_sound->music_note != NULL && note_sound->start > 0 && note_sound->volume > 0;
}

bool tone_sound_is_active(tone_sound_t *tone_sound) {
    return tone_sound->freq > 0 && tone_sound->start > 0 && tone_sound->volume > 0;
}

float note_sound_freq(note_sound_t *note_sound) {
    return note_sound->music_note->freq + note_sound->freq_adj;
}

bool noise_sound_is_active(noise_sound_t *noise) {
    return noise->volume > 0;
}

bool sound_is_active(sound_t *self) {
    return sound_get_source(self) != SOUND_SOURCE_NONE;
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

sound_source_t sound_get_source(sound_t *self) {
    // TODO: how to determine priority of sound sources when multiple are active?
    if (note_sound_is_active(&self->note)) {
        return SOUND_SOURCE_NOTE;
    } else if (tone_sound_is_active(&self->tone)) {
        return SOUND_SOURCE_TONE;
    } else if (noise_sound_is_active(&self->noise)) {
        return SOUND_SOURCE_NOISE;
    // } else if (self->impl != NULL) {
    //     return SOUND_SOURCE_SAMPLE;
    } else {
        return SOUND_SOURCE_NONE;
    }
}

void sound_dispose(ptr_t sound) {
    sound_t *self = (sound_t*)sound;

    if (self == NULL) {
        return;
    }
    if (self->note.music_note != NULL) {
        mem->try_free(self->note.music_note);
    }
    
    self->impl = NULL;
    self->start = 0;
    self->end = 0;
    self->note.music_note = NULL;
    self->note.freq_adj = 0;
    self->note.start = 0;
    self->note.end = 0;
    self->note.volume = 0;
    self->tone.freq = 0;
    self->tone.volume = 0;
    self->tone.start = 0;
    self->tone.end = 0;
    self->noise.start = 0;
    self->noise.end = 0;
    self->noise.volume = 0;
    self->is_active = NULL;
    self->id = 0;

    prop_dispose(&self->volume_prop);
}




//**** VOLUME ****//
void volume_set(volume_t *self, float target) {
    self->target = target;
    // debug("volume target set to: %0.3f, current level: %0.3f", target, self->level);
}

void volume_adjust(volume_t *self, float rel_amt) {
    self->target += rel_amt;
}

void volume_update(volume_t *self, stopwatch_t *clock) {
    if (self->level != self->target) {
        self->level = self->target;

        // float elapsed = time_convert(clock->elapsed, clock->prec, TIME_PREC_S);
        // float diff = self->target - self->level;
        // float adj = diff * elapsed;
        // self->level += adj;

        // float v = (logf((self->target - self->level) * VOLUME_LOG_RANGE_INPUT) / VOLUME_LOG_RANGE_OUTPUT) * elapsed;
        // debug("level=%0.3f, target=%0.3f, elapsed=%0.3f, diff=%0.3f, adj=%0.3f", self->level, self->target, elapsed, diff, adj);
        // self->level += v;
    }
}

float volume_get_level(volume_t *self) {
    return self->level * self->mix;
}

volume_t *volume_init(volume_t *self, float level) {
    self->level = level;
    self->target = level;
    self->prev = level;
    return self;
}

#endif