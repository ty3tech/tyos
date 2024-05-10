#pragma once

#include "t3/core.h"
#include "t3/hal/adc.h"


#ifdef HAL_CAPS_ADC
/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(adc_channel_t ch);
input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
float adc_calc_clock_div(uint32_t sample_rate);
void adc_set_clock_div(float div);
#endif


