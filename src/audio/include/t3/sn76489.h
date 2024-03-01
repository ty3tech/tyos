#pragma once

#include "t3/core.h"
#include "t3/io.h"
#include "t3/pwm.h"
#include "t3/sn74hc595.h"


#define NUM_CHANNELS        4
#define MAX_ATTEN           0b1110
#define ATTEN_MUTE          0b1111
#define OUTPUT_PIN_COUNT    8
#define MIN_FREQ            div_u32u32(div_u32u32(CLK_SPEED, MAX_FREQ_N), 32)
#define MAX_FREQ            div_u32u32(CLK_SPEED, 32)

typedef struct {
    pwmout_t *clock;
    output_pin_t *ce;
    output_pin_t *we;
    input_pin_t *rdy;
    output_pin_t *outputs;
    sn74hc595_t *shift_reg;
    uint8_t buf[1];
} sn76489_t;

sn76489_t *sn76489_create(uint clock_pin, uint ce_pin, uint we_pin, uint rdy_pin, sn74hc595_t *shift_reg, output_pin_t outputs[8]);
void sn76489_set_atten(sn76489_t *self, uint8_t channel, uint8_t atten);
void sn76489_set_noise(sn76489_t *self, uint8_t noise_type, uint8_t shift_rate);
void sn76489_set_tone(sn76489_t *self, uint8_t channel, uint16_t freq);
void sn76489_dispose(sn76489_t *self);