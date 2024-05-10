#pragma once

#include "t3/hal/core.h"

typedef struct __input_adc {
    void *parent;
    inst_num_t channel;
    float (*get_value)(void*);
    float last_value;
} input_adc_t;



#ifdef HAL_CAPS_ADC

extern void hal_adc_init(inst_num_t channel);
extern code_t hal_adc_select(inst_num_t channel);
extern float hal_adc_readf(inst_num_t channel);
extern unsigned int hal_adc_read(inst_num_t channel);
extern float hal_adc_calc_clock_div(unsigned int sample_rate);
extern void hal_adc_deinit(inst_num_t channel);
extern void hal_adc_set_clock_div(float div);

#endif