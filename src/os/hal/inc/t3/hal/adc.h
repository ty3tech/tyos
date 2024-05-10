#pragma once

#include "t3/hal/core.h"

typedef unsigned int adc_channel_t;

typedef struct __input_adc {
    void *parent;
    adc_channel_t channel;
    float (*get_value)(void*);
    float last_value;
} input_adc_t;



#ifdef HAL_CAPS_ADC

extern void hal_adc_init(adc_channel_t channel);
extern float hal_adc_readf(adc_channel_t channel);
extern float hal_adc_calc_clock_div(uint32_t sample_rate);
extern void hal_adc_deinit(adc_channel_t channel);
extern void hal_adc_set_clock_div(float div);

#endif