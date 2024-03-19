#pragma once

#include "t3/core.h"
#include "t3/io.h"
#include "t3/pwm.h"
#include "t3/sn74595.h"


#define SN76489_NUM_CHANNELS        4
#define SN76489_CH_NOISE            3
#define SN76489_MAX_ATTEN           0b1110
#define SN76489_ATTEN_MUTE          0b1111
#define SN76489_OUTPUT_PIN_COUNT    8


typedef enum {
    SN76489_NOISE_PERIODIC = 0,
    SN76489_NOISE_WHITE = 1,
    SN76489_NOISE_NONE = 2,
} sn76489_noise_t;

typedef enum {
    SN76489_SHIFT_512 = 0,
    SN76489_SHIFT_1024 = 1,
    SN76489_SHIFT_2048 = 2,
    SN76489_SHIFT_TONE_3 = 3,
} sn76489_shift_t;


// TODO: necessary to allow more options?
// typedef struct {
//     pin_number_t clock;
//     uint clock_freq;
//     pin_number_t ce;
//     pin_number_t we;
//     pin_number_t rdy;
//     output_pin_t *outputs;
//     sn74595_t *shift_reg;
// } sn76489_config_t;
    
typedef struct {
    pwmout_t *clock;
    uint32_t clock_freq;
    uint32_t min_tone;
    uint32_t max_tone;
    output_pin_t *ce;
    output_pin_t *we;
    input_pin_t *rdy;
    output_pin_t *outputs;
    sn74595_t *shift_reg;
    uint8_t buf[1];
} sn76489_t;

sn76489_t *sn76489_create(pin_number_t clock_pin, uint32_t clock_freq, pin_number_t we_pin, pin_number_t ce_pin, 
    pin_number_t rdy_pin, sn74595_t *shift_reg, output_pin_t outputs[8]);
sn76489_t *sn76489_init(sn76489_t *self, pin_number_t clock_pin, uint32_t clock_freq, pin_number_t we_pin, pin_number_t ce_pin, 
    pin_number_t rdy_pin, sn74595_t *shift_reg, output_pin_t outputs[8]);
void sn76489_set_atten(sn76489_t *self, uint8_t channel, uint8_t atten);
void sn76489_set_noise(sn76489_t *self, uint8_t noise_type, uint8_t shift_rate);
void sn76489_set_tone(sn76489_t *self, uint8_t channel, uint16_t freq);
void sn76489_dispose(sn76489_t *self);