// https://github.com/maxint-rd/mxUnifiedSN76489/tree/master
// https://github.com/allenhuffman/MusicSequencerTest/tree/master

#include "t3/core.h"
#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/math.h"
#include "t3/audio/sn76489.h"
#include "t3/audio/sound.h"
#include "t3/io/pwm.h"
#include "t3/io/board.h"
// TODO: HAL
// #include "hardware/divider.h"
// #include "hardware/clocks.h"
// #include "pico/divider.h"

#if OS_CAPS(AUDIO_SN76489)


#define TIMEOUT_US      1000000
#define MAX_FREQ_N      0b1111111111
#define LATCH_BYTE      0b1
#define DATA_BYTE       0b0
#define REG_NOISE       0b11
#define MODE_TONE       0b0
#define MODE_ATTEN      0b1



/******** AUDIO_IMPL ********/


static bool __sn76489_noise_sound_is_active(noise_sound_t *noise) {
    sn76489_noise_sound_t *noise_impl = (sn76489_noise_sound_t*)noise->impl;
    return noise_impl->type < SN76489_NOISE_NONE && noise_sound_is_active(noise);
}

static bool __sn76489_sound_is_active(sound_t *sound) {
    sn76489_sound_t *sn76489_sound = (sn76489_sound_t*)sound->impl;
    return note_sound_is_active(&sound->note) || tone_sound_is_active(&sound->tone) || __sn76489_noise_sound_is_active(&sound->noise);
}

static code_t __sn76489_init_playback(audio_player_t *player, stopwatch_t *clock) {
    // this gets called from audio_player_init if the audio impl has been set
    sn76489_t *self = (sn76489_t *)player->audio->impl;

    player->mixer.channel_count = 4;

    return CODE_SUCCESS;
}

static code_t __sn76489_player_update(audio_player_t *player) {
    sn76489_player_t *self = (sn76489_player_t *)player->impl;

    // this now gets called from audio_player_update if the audio impl has been set
    bool noise_active = false;

    for (int i = 0; i < self->base.mixer.channel_count; i++) {
        playback_channel_t *channel = &self->base.mixer.channels[i];

        if (channel == NULL || channel->sound == NULL) {
            continue;
        }

        sound_t *sound = channel->sound;

        if (sound->impl == NULL) {
            warn("sn76489_player_update: sound->impl is NULL");
            continue;
        }
        
        sn76489_sound_t *sn76489_sound = (sn76489_sound_t*)sound->impl;
        
        if (sound == NULL || !__sn76489_sound_is_active(sound) || channel->is_muted || self->base.mixer.master.is_muted) {
            sn76489_set_atten(self->hw, i, SN76489_ATTEN_MUTE);
        } else {
            if (note_sound_is_active(&sound->note)) {
                sn76489_set_tone(self->hw, i, (uint16_t)note_sound_freq(&sound->note));
                sn76489_set_atten(self->hw, i, (uint8_t)(SN76489_ATTEN_MUTE - (uint8_t)(sound->note.volume * volume_get_level(&sound->volume) * (float)SN76489_ATTEN_MUTE)));
            } else if (tone_sound_is_active(&sound->tone)) {
                sn76489_set_tone(self->hw, i, (uint16_t)sound->tone.freq);
                sn76489_set_atten(self->hw, i, (uint8_t)(SN76489_ATTEN_MUTE - (uint8_t)(sound->tone.volume * volume_get_level(&sound->volume) * (float)SN76489_ATTEN_MUTE)));
            } else {
                sn76489_set_atten(self->hw, i, SN76489_ATTEN_MUTE);
            }

            if (__sn76489_noise_sound_is_active(&sound->noise)) {
                // TODO: add noise up across channels?
                sn76489_set_atten(self->hw, i, SN76489_CH_NOISE - (uint8_t)(sound->noise.volume * volume_get_level(&sound->volume) * SN76489_ATTEN_MUTE));
                sn76489_noise_sound_t *noise = (sn76489_noise_sound_t*)sound->noise.impl;
                sn76489_set_noise(self->hw, noise->type, noise->rate);
                noise_active = true;
            }
        }
    }

    if (!noise_active) {
        sn76489_set_atten(self->hw, SN76489_CH_NOISE, SN76489_ATTEN_MUTE);
    }

    return CODE_SUCCESS;
}

code_t __sn76489_sound_init(audio_impl_t *audio, sound_t *sound) {
    sn76489_sound_t *sn76489_sound = (sn76489_sound_t*)sound;
    sn76489_t *self = (sn76489_t *)audio->impl;
    sound_init(sound);
    sound->impl = sn76489_sound;
    sound->is_active = __sn76489_sound_is_active;
    sound->noise.impl = &sn76489_sound->noise;
    sn76489_sound->noise.base = &sound->noise;
    sn76489_sound->noise.type = SN76489_NOISE_NONE;
    sn76489_sound->noise.rate = SN76489_SHIFT_512;
    
    return CODE_SUCCESS;
}

code_t sn76489_sound_init(sn76489_sound_t *sound, sn76489_t *hw) {
    return __sn76489_sound_init(&hw->audio_impl, &sound->base);
}

static sound_t *__sn76489_sound_create(audio_impl_t *audio) {
    sn76489_sound_t *sound = (sn76489_sound_t*)mem->alloc(sizeof(sn76489_sound_t));
    try(__sn76489_sound_init(audio, &sound->base));
    return &sound->base;
}

sn76489_sound_t *sn76489_sound_create(sn76489_t *self) {
    return (sn76489_sound_t*)__sn76489_sound_create(&self->audio_impl);
}

static void __sn76489_init_audio_impl(sn76489_t *self) {
    self->audio_impl.impl = self;
    self->audio_impl.type = AUDIO_IMPL_SN76489;
    self->audio_impl.init_playback = &__sn76489_init_playback;
    self->audio_impl.update_playback = &__sn76489_player_update;
    self->audio_impl.create_sound = &__sn76489_sound_create;
    self->audio_impl.init_sound = &__sn76489_sound_init;
}

sn76489_player_t *sn76489_player_create(sn76489_t *hw, audio_player_config_t *config) {
    sn76489_player_t *self = (sn76489_player_t*)mem->alloc0(sizeof(sn76489_player_t));
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate sn76489_player_t");
        return NULL;
    }
    try(sn76489_player_init(self, hw, config));
    return self;
}

code_t sn76489_player_init(sn76489_player_t *self, sn76489_t *hw, audio_player_config_t *config) {
    int i;
    self->hw = hw;

    if (config == NULL) {
        config = &AUDIO_PLAYER_CONFIG();
    }
    
    config->impl = self;

    if (config->channels != NULL) {
        if (config->channel_count < 0 && config->channel_count != 4) {
            return error(CODE_INVALID_ARGS, "sn76489_player_init: channel_count must be 4, got %d", config->channel_count);
        }
    }
    config->channel_count = 4;
    
    __sn76489_init_audio_impl(hw);

    audio_player_init(&self->base, &self->hw->audio_impl, config);

    // self->base.timer = stopwatch_timer_create(self->base.clock, "sn76489_player", 100, TIME_PREC_MS , true);
    // stopwatch_timer_init(&self->base.timer, self->base.clock, "sn76489_player", 100, TIME_PREC_MS , true);

    // self->base.mixer.channels = (playback_channel_t*)mem->alloc(sizeof(playback_channel_t) * self->base.mixer.channel_count);
    // __channel_init(&self->base.mixer.master);
    // playback_channel_t *first = NULL;
    // playback_channel_t *prev = NULL;
    // playback_channel_t *channel = NULL;
    // for (i = 0; i < self->base.mixer.channel_count; i++) {
    //     channel = &self->base.mixer.channels[i];

    //     __channel_init(channel);

    //     if (first == NULL) {
    //         first = channel;
    //     } else {
    //         channel->prev = prev;
    //         prev->next = channel;

    //         // TODO: wrap channels? or keep NULLs to identify first/last?
    //         // if (i == self->base.mixer.channel_count - 1) {
    //         //     first->prev = channel;
    //         //     channel->next = first;
    //         // }
            
    //     }

    //     prev = channel;
    // }

    // self->base.state = AUDIO_PLAYER_STATE_PLAYING;

    return CODE_SUCCESS;
}


static code_t __validate_channel(uint8_t channel) {
    if (channel > (SN76489_NUM_CHANNELS - 1)) {
        return error(CODE_INVALID_ARGS, "invalid channel: %i, must be between 0 and %d", channel, SN76489_NUM_CHANNELS - 1);
    }
    return CODE_SUCCESS;
}

static code_t __validate_atten(uint8_t atten) {
    if (atten > SN76489_ATTEN_MUTE) {
        return error(CODE_INVALID_ARGS, "invalid atten: %i, must be between 0 and 15\n", atten);
    }
    return CODE_SUCCESS;
}

static code_t __validate_freq(sn76489_t *self, uint16_t freq) {
    if (freq < self->min_tone || freq > self->max_tone) {
        return error(CODE_INVALID_ARGS, "invalid freq: %i, must be between %i and %i\n", freq, self->min_tone, self->max_tone);
    }
    return CODE_SUCCESS;
}

static code_t __validate_noise(uint8_t noise_type, uint8_t shift_rate) {
    if (noise_type > SN76489_NOISE_NONE) {
        return error(CODE_INVALID_ARGS, "invalid noise_type: %i, must be between 0 and %i\n", noise_type, SN76489_NOISE_NONE);
    }
    if (shift_rate > 3) {
        return error(CODE_INVALID_ARGS, "invalid shift_rate: %i, must be between 0 and 3\n", shift_rate);
    }
    return CODE_SUCCESS;
}

static code_t __await_ready(sn76489_t *self, bool value) {
    if (self->rdy != NULL) {
        ticks_t start = hal_get_ticks();
        ticks_t now = start;
    
        while (self->rdy->value.get(self->rdy) != value && now - start < TIMEOUT_US) {
            sleep_ticks(5);
            now = hal_get_ticks();

            if (now - start > TIMEOUT_US) {
                return error(CODE_TIMEOUT, "timeout in __await_ready");
            }
        }
    }

    return CODE_SUCCESS;
}

static void __write_next_byte(sn76489_t *self, uint8_t b) {
    __await_ready(self, true);

    if (self->outputs[0] != NULL) {
        bool sr_auto_update_revert = false;
        if (self->shift_reg != NULL && has_flags(self->shift_reg->flags, SNx4595_FLAGS_AUTO_FLUSH)) {
            // temporarily disable auto-update to prevent the shift register from updating
            // the output pins while we are writing to them, we will flush the shift register
            // after we are done writing and re-enable auto-update
            sr_auto_update_revert = true;
            set_flags(self->shift_reg->flags, SNx4595_FLAGS_AUTO_FLUSH, false);
        }
        
        for (uint8_t i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
            self->outputs[i]->value.set(self->outputs[i], ((b & (1 << i)) >> i) > 0);
        }

        if (self->shift_reg != NULL) {
            snx4595_flush(self->shift_reg);

            if (sr_auto_update_revert) {
                set_flags(self->shift_reg->flags, SNx4595_FLAGS_AUTO_FLUSH, true);
            }
        }
#if OS_CAPS(IC_SNx4595)
    } else if (self->shift_reg != NULL) {
        // TODO: this call does not use the same auto-update/flush logic as the outputs
        // it should be updated to use the same logic as the outputs
        snx4595_write_byte(self->shift_reg, b);
#endif
    } else {
        raise_error_msg("SN76489AN requires either shift_reg or outputs");
    }

    sleep_ticks(10);
    if (self->ce != NULL) {
        self->ce->is_active.set(self->ce, true);
    }
    self->we->is_active.set(self->we, true);

    __await_ready(self, true);
    
    if (self->ce != NULL) {
        self->ce->is_active.set(self->ce, false);
    }
    self->we->is_active.set(self->we, false);
}

static void init_output_pins(sn76489_t *self) {
    for (int i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
        // any init to do here?
    }
}

static bool is_disposed(sn76489_t *self) {
    return self->clock == NULL;
}

sn76489_t *sn76489_create(sn76489_config_t *config) {
    sn76489_t *self = (sn76489_t*)MALLOC(sizeof(sn76489_t));
    validate_allocn(self);
    if_not_try(sn76489_init(self, config)) {
        // if sn76489_init fails, free the memory and return NULL
        FREE(self);
        return NULL;
    }
    return self;
}

code_t sn76489_init(sn76489_t *self, sn76489_config_t *config) {
    // !!!REMINDER: Pins from the shift_register must be connected in reverse order to the sn76489
    // (i.e. snx4595.1 -> sn76489.8, snx4595.2 -> sn76489.7, etc.)
    // Maybe the byte creation logic can be reversed to allow the order to match
    validatec(config != NULL, CODE_NULL_REF);
    validatecs(config->clk_pin != NULL || config->clk_pwm != NULL, CODE_NULL_REF, "sn76489_init: clk_pin or clk_pwm must be set in config");
    
    self->ce = io_pin_config_out(config->ce, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    self->we = io_pin_config_out(config->we, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    self->rdy = io_pin_config_in(config->rdy, IO_PIN_FUNC_GPIO, IO_PULL_UP, true);
    self->shift_reg = NULL;
    self->flags = SN76489_FLAGS_NONE;
    set_flags(self->flags, SN76489_FLAGS_AUTO_UPDATE, config->auto_update);
    
    int pin_cnt = 0;
    for (int i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
        self->outputs[i] = config->outputs[i];
        if (self->outputs[i] != NULL) {
            pin_cnt++;
        }
    }

    if (config->clock_freq > 0) {
        // if clock_freq is set, calculate min/max tone from clock_freq
        self->clock_freq = config->clock_freq;
        self->min_tone = div_u32(div_u32(self->clock_freq, MAX_FREQ_N), 32) + 1;
        self->max_tone = div_u32(self->clock_freq, 32) - 1;
    } else if (config->min_tone > 0 && config->max_tone > 0) {
        // otherwise, attempt to calculate clock_freq from min/max tone
        // and also verify that min_tone and max_tone are valid and/or clamp them to a valid range
        // TODO: ensure that min_tone and max_tone are valid based on the calculated clock_freq
        // it is unlikely that the user will be able to set both min_tone and max_tone correctly,
        // so determine which one should win and then adjust the other accordingly
        self->min_tone = config->min_tone;
        self->max_tone = config->max_tone;
        // TODO: verify this calculation, this was copilot generated
        self->clock_freq = div_u32(config->max_tone, 32) * MAX_FREQ_N;
    } else {
        return error(CODE_INVALID_ARGS, "sn76489_init: clock_freq or min/max tone must be set");
    }
    self->clock_freq = config->clock_freq;

    if (config->clk_pwm != NULL) {
        self->clock = config->clk_pwm;
        if (!pwmout_is_configured(self->clock)) {
            return error(CODE_INVALID_ARGS, "sn76489_init: clk_pwm must be configured before passing to sn76489_init");
        }
    } else if (config->clk_pin != NULL) {
        try_fail(board_claim_available_pwmout(&BOARD_LOCAL, &self->clock));
        
        pwmout_result_t result = PWMOUT_OK;
        pwmout_config_t pwm_cfg = PWMOUT_CONFIG(
            .pin = config->clk_pin
        );
        try_fail(pwmout_configure(self->clock, &pwm_cfg, &result));
        
        // self->clock = pwmout_create(config->clk_pin, 0xffff / 2, self->clock_freq, false, &result);

        if (result != PWMOUT_OK) {
            return error(CODE_RESOURCE_UNAVAILABLE, "error creating pwmout: %i", result);
        }
    } else {
        // external clock connected directly to the SN76489AN
        info("sn76489_init: no clock configured, expecting external clock to be connected to SN76489AN");
        self->clock = NULL;
    }
    
    // if (clk != NULL) {
    //     pwmout_result_t result = PWMOUT_OK;
    //     self->clock = pwmout_create(clk, 0xffff / 2, self->clock_freq, false, &result);

    //     if (result != PWMOUT_OK) {
    //         return error(CODE_RESOURCE_UNAVAILABLE, "error creating pwmout: %i", result);
    //     }
    // } else {
    //     // external clock connected directly to the SN76489AN
    //     self->clock = NULL;
    // }

    if (pin_cnt > 0) {
        if (pin_cnt != SN76489_OUTPUT_PIN_COUNT) {
            return error(CODE_INVALID_ARGS, "SN76489AN requires all %i output pins", SN76489_OUTPUT_PIN_COUNT);
        }
        init_output_pins(self);
#if OS_CAPS(IC_SNx4595)
    } else if (config->shift_reg != NULL) {
        self->shift_reg = config->shift_reg;
        // self->shift_reg->auto_flush = false;
        self->shift_reg->bit_order = BIT_ORDER_MSB;
        if (self->shift_reg->snx4 == NULL) {
            debug("auto-creating snx4_gpio for snx4595");
            snx4595_create_gpio(config->shift_reg, true);
            if (config->shift_reg->snx4 == NULL) {
                return error(CODE_ALLOC_FAIL, "failed to allocate snx4595 gpio");
            }
        }
        
        for (int i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
            self->outputs[i] = &config->shift_reg->snx4->gpio.pins[i];
        }
#endif
    } else {
        return error(CODE_INVALID_ARGS, "SN76489AN requires either shift_reg or outputs");
    }

    for (uint8_t i = 0; i < SN76489_NUM_CHANNELS; i++) {
        self->channels[i].value = 0;
        self->channels[i].atten = SN76489_ATTEN_MUTE;
    }

    return CODE_SUCCESS;
}


void sn76489_mute(sn76489_t *self) {
    sn76489_set_atten(self, 0, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 1, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 2, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 3, SN76489_ATTEN_MUTE);
}

static void __write_atten_bytes(sn76489_t *self, uint8_t channel) {
    uint8_t atten = self->channels[channel].atten;
    uint8_t b = (LATCH_BYTE << 7) | (channel << 5) | MODE_ATTEN << 4 | (0b00001111 & atten);
    __write_next_byte(self, b);
}

uint8_t sn76489_get_atten(sn76489_t *self, uint8_t channel) {
    if_try(__validate_channel(channel)) {
        return self->channels[channel].atten;
    } else {
        return SN76489_ATTEN_MUTE; // return mute if channel is invalid
    }
}

code_t sn76489_set_atten(sn76489_t *self, uint8_t channel, uint8_t atten) {
    try_fail_seq(
        __validate_channel(channel),
        __validate_atten(atten)
    );

    // debug("setting channel %i atten to %i\n", channel, atten);

    if (atten > SN76489_ATTEN_MUTE) {
        // clamp atten to max atten
        warn("sn76489_set_atten: atten %i is greater than max atten %i, clamping to max", atten, SN76489_ATTEN_MUTE);
        atten = SN76489_ATTEN_MUTE;
    }

    if (self->channels[channel].atten == atten) {
        // no change, return early
        return CODE_NO_CHANGE;
    }

    self->channels[channel].atten = atten;

    if (has_flags(self->flags, SN76489_FLAGS_AUTO_UPDATE)) {
        // if auto-update is enabled, write the attenuation bytes immediately
        __write_atten_bytes(self, channel);
    }

    return CODE_SUCCESS;
}

static void __write_noise_bytes(sn76489_t *self) {
    uint8_t b = self->channels[SN76489_CH_NOISE].value;
    __write_next_byte(self, b);
}

sn76489_noise_t sn76489_get_noise_type(sn76489_t *self) {
    return (sn76489_noise_t)(self->channels[SN76489_CH_NOISE].value & 0x03);
}

sn76489_shift_t sn76489_get_noise_shift_rate(sn76489_t *self) {
    return (sn76489_shift_t)((self->channels[SN76489_CH_NOISE].value >> 2) & 0x03);
}

code_t sn76489_set_noise(sn76489_t *self, sn76489_noise_t noise_type, sn76489_shift_t shift_rate) {
    try_fail(__validate_noise(noise_type, shift_rate));

    // store the noise_type/shift_rate as it will be written for easier access later
    uint8_t b = (LATCH_BYTE << 7) | (REG_NOISE << 5) | (noise_type << 2) | shift_rate;
    
    if (b == self->channels[SN76489_CH_NOISE].value) {
        // no change, return early
        return CODE_NO_CHANGE;
    }
    
    self->channels[SN76489_CH_NOISE].value = b;
    
    if (has_flags(self->flags, SN76489_FLAGS_AUTO_UPDATE)) {
        // if auto-update is enabled, write the noise bytes immediately
        __write_noise_bytes(self);
    }

    return CODE_SUCCESS;
}

static void __write_tone_bytes(sn76489_t *self, uint8_t channel) {
    uint16_t freq = self->channels[channel].value;
    uint32_t n = div_u32(div_u32(self->clock_freq, freq), 32);

    if (n > MAX_FREQ_N) {
        // TODO: round to nearest freq?
        error(CODE_INVALID_ARGS, "sn76489_set_tone: invalid freq: %i, must be between %i and %i", freq, self->min_tone, self->max_tone);
        return;
    }
    
    uint8_t lb = (LATCH_BYTE << 7) | (channel << 5) | (MODE_TONE << 4) | (n & 0b00001111);
    uint8_t db = ((n >> 4) & 0b00111111) | (DATA_BYTE << 7); // Unnecessary but demonstrates the data byte placement.

    __write_next_byte(self, lb);
    __write_next_byte(self, db);
}

uint16_t sn76489_get_tone(sn76489_t *self, uint8_t channel) {
    if_try(__validate_channel(channel)) {
        return self->channels[channel].value;
    } else {
        return 0; // return 0 if channel is invalid
    }
}

code_t sn76489_set_tone(sn76489_t *self, uint8_t channel, uint16_t freq) {
    // debug("setting tone channel %i freq to %i\n", channel, freq);
    
    try_fail_seq(
        __validate_channel(channel),
        __validate_freq(self, freq));

    if (self->channels[channel].value == freq) {
        // no change, return early
        return CODE_NO_CHANGE;
    }

    self->channels[channel].value = freq;

    if (has_flags(self->flags, SN76489_FLAGS_AUTO_UPDATE)) {
        // if auto-update is enabled, write the tone bytes immediately
        __write_tone_bytes(self, channel);
    }

    return CODE_SUCCESS;
}

code_t sn76489_update(sn76489_t *self) {
    // flush all current channel values to the SN76489
    // if SN76489_FLAGS_AUTO_UPDATE is set, this call should not be necessary but will force an update of the output pins anyway
    for (uint8_t i = 0; i < SN76489_NUM_CHANNELS; i++) {
        sn76489_channel_t *channel = &self->channels[i];
        if (i == SN76489_CH_NOISE) {
            // noise channel
            sn76489_set_noise(self, (sn76489_noise_t)(channel->value & 0x03), (sn76489_shift_t)((channel->value >> 8) & 0x03));
        } else {
            sn76489_set_tone(self, i, channel->value);
            sn76489_set_atten(self, i, channel->atten);
        }
    }
    return CODE_SUCCESS;
}

void sn76489_dispose(sn76489_t *self) {
    if (!is_disposed(self)) {
        pwmout_dispose(self->clock);
        // io_pin_dispose(self->ce);
        // io_pin_dispose(self->we);
        // io_pin_dispose(self->rdy);
        self->clock = NULL;
        self->ce = NULL;
        self->we = NULL;
        self->rdy = NULL;

        // TODO: should we be disposing components we didn't create?
        // if (self->outputs != NULL) {
        //     for (int i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
        //         io_pin_t p = *self->outputs[i];
        //         io_pin_dispose(&p);
        //     }
        //     self->outputs = NULL;
        // }
        // TODO: should we be disposing components we didn't create?
        // if (self->shift_reg != NULL) {
        //     snx4595_dispose(self->shift_reg);
        //     self->shift_reg = NULL;
        // }
    }
}




#endif