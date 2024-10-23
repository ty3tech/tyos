// https://github.com/maxint-rd/mxUnifiedSN76489/tree/master
// https://github.com/allenhuffman/MusicSequencerTest/tree/master

#include "t3/core.h"
#include "t3/time.h"
#include "t3/math.h"
#include "t3/audio/sn76489.h"
#include "t3/io/pwm.h"
// TODO: HAL
// #include "hardware/divider.h"
// #include "hardware/clocks.h"
// #include "pico/divider.h"



#define TIMEOUT_US      1000000
#define MAX_FREQ_N      0b1111111111
#define LATCH_BYTE      0b1
#define DATA_BYTE       0b0
#define REG_NOISE       0b11
#define MODE_TONE       0b0
#define MODE_ATTEN      0b1


#if HAL_CAPS(PWM_OUT)

static bool validate_channel(uint8_t channel) {
    if (channel > 3) {
        raise_error_msgf("invalid channel: %i, must be between 0 and 3", channel);
        return false;
    }
    return true;
}

static bool validate_atten(uint8_t atten) {
    if (atten > 15) {
        // printf("invalid atten: %i, must be between 0 and 15\n", atten);
        return false;
    }
    return true;
}

static bool validate_freq(sn76489_t *self, uint16_t freq) {
    if (freq < self->min_tone || freq > self->max_tone) {
        // printf("invalid freq: %i, must be between %i and %i\n", freq, self->min_tone, self->max_tone);
        return false;
    }
    return true;
}

static bool validate_noise(uint8_t noise_type, uint8_t shift_rate) {
    if (noise_type > 1) {
        printf("invalid noise_type: %i, must be between 0 and 1\n", noise_type);
        return false;
    }
    if (shift_rate > 3) {
        printf("invalid shift_rate: %i, must be between 0 and 3\n", shift_rate);
        return false;
    }
    return true;
}

static code_t await_ready(sn76489_t *self, bool value) {
    if (self->rdy != NULL) {
        ticks_t start = hal_get_ticks();
        ticks_t now = start;
    
        while (self->rdy->value.get(self->rdy) != value && now - start < TIMEOUT_US) {
            sleep_ticks(5);
            now = hal_get_ticks();

            if (now - start > TIMEOUT_US) {
                return error(CODE_TIMEOUT, "timeout in await_ready");
            }
        }
    }

    return CODE_SUCCESS;
}

static void write_next_byte(sn76489_t *self, uint8_t b) {
    await_ready(self, true);

    if (self->outputs != NULL) {
        for (uint8_t i = 0; i < SN76489_OUTPUT_PIN_COUNT; i++) {
            self->outputs[i]->value.set(self->outputs[i], ((b & (1 << i)) >> i) > 0);
        }
    } else if (self->shift_reg != NULL) {
        snx4595_write_byte(self->shift_reg, b);
    } else {
        raise_error_msg("SN76489AN requires either shift_reg or outputs");
    }

    sleep_ticks(10);
    if (self->ce != NULL) {
        self->ce->is_active.set(self->ce, true);
    }
    self->we->is_active.set(self->we, true);

    await_ready(self, true);
    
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

static void init_output_shift_reg() {
    // any init to do here?
}

static bool is_disposed(sn76489_t *self) {
    return self->clock == NULL;
}

sn76489_t *sn76489_create(io_pin_t *clk, uint32_t clock_freq, io_pin_t *we, io_pin_t *ce, 
    io_pin_t *rdy, snx4595_t *shift_reg, io_pin_t *outputs[8]) {
    sn76489_t *self = (sn76489_t*)talloc(sizeof(sn76489_t));
    return sn76489_init(self, clk, clock_freq, we, ce, rdy, shift_reg, outputs);
}

sn76489_t *sn76489_init(sn76489_t *self, io_pin_t *clk, uint32_t clock_freq, io_pin_t *we, io_pin_t *ce, 
    io_pin_t *rdy, snx4595_t *shift_reg, io_pin_t *outputs[8]) {
    // !!!REMINDER: Pins from the shift_register must be connected in reverse order to the sn76489
    // (i.e. snx4595.1 -> sn76489.8, snx4595.2 -> sn76489.7, etc.)
    // Maybe the byte creation logic can be reversed to allow the order to match
    
    
    self->ce = io_pin_config_out(ce, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    self->we = io_pin_config_out(we, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    self->rdy = io_pin_config_in(rdy, IO_PIN_FUNC_GPIO, IO_PULL_UP, true);
    self->outputs = outputs;
    self->shift_reg = shift_reg;

    if (clk != NULL) {
        pwmout_result_t result = PWMOUT_OK;
        self->clock = pwmout_create(clk, 0xffff / 2, clock_freq, false, &result);

        if (result != PWMOUT_OK) {
            raise_error_msgf("error creating pwmout: %i", result);
        }

        self->clock_freq = clock_freq;
        self->min_tone = div_u32u32(div_u32u32(clock_freq, MAX_FREQ_N), 32);
        self->max_tone = div_u32u32(clock_freq, 32);
    } else {
        // external clock
        self->clock = NULL;
    }

    if (self->outputs != NULL) {
        init_output_pins(self);
    } else if (self->shift_reg != NULL) {
        init_output_shift_reg(self);
    } else {
        raise_error_msg("SN76489AN requires either shift_reg or outputs");
    }

    return self;
}

void sn76489_mute(sn76489_t *self) {
    sn76489_set_atten(self, 0, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 1, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 2, SN76489_ATTEN_MUTE);
    sn76489_set_atten(self, 3, SN76489_ATTEN_MUTE);
}

void sn76489_set_atten(sn76489_t *self, uint8_t channel, uint8_t atten) {
    if (!validate_channel(channel) || !validate_atten(atten)) {
        return;
    }

    // printf("setting channel %i atten to %i\n", channel, atten);

    uint8_t b = (LATCH_BYTE << 7) | (channel << 5) | MODE_ATTEN << 4 | (0b00001111 & atten);
    write_next_byte(self, b);
}

void sn76489_set_noise(sn76489_t *self, uint8_t noise_type, uint8_t shift_rate) {
    if (!validate_noise(noise_type, shift_rate)) {
        return;
    }

    uint8_t b = (LATCH_BYTE << 7) | (REG_NOISE << 5) | (noise_type << 2) | shift_rate;
    write_next_byte(self, b);
}

void sn76489_set_tone(sn76489_t *self, uint8_t channel, uint16_t freq) {
    // printf("setting tone channel %i freq to %i\n", channel, freq);
    
    if (!validate_channel(channel) || !validate_freq(self, freq)) {
        return;
    }

    uint32_t n = div_u32u32(div_u32u32(self->clock_freq, freq), 32);

    if (n > MAX_FREQ_N) {
        raise_error_msgf("freq n must be less than %i", MAX_FREQ_N);
    }

    uint8_t lb = (LATCH_BYTE << 7) | (channel << 5) | (MODE_TONE << 4) | (n & 0b00001111);
    uint8_t db = ((n >> 4) & 0b00111111) | (DATA_BYTE << 7); // Unnecessary but demonstrates the data byte placement.

    write_next_byte(self, lb);
    write_next_byte(self, db);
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