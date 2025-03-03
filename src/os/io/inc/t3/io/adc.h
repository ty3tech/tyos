#pragma once

#include "t3/core.h"
#include "t3/hal/adc.h"


#if OS_CAPS(IO_ADC)

/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(inst_num_t ch, adc_ctrl_t *ctrl);
input_adc_t *input_adc_init(input_adc_t *self, inst_num_t ch, adc_ctrl_t *ctrl);
code_t input_adc_select(input_adc_t *self);
unsigned int input_adc_read(input_adc_t *self);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
float adc_calc_clock_div(uint32_t sample_rate);
void adc_set_clock_div(float div);


code_t adc_ctrl_init(adc_ctrl_t *self, adc_ctrl_config_t *config);
input_adc_t *adc_ctrl_get_ch(adc_ctrl_t *self, inst_num_t ch);
code_t adc_ctrl_claim_ch(adc_ctrl_t *self, inst_num_t ch, input_adc_t *presult);
code_t adc_ctrl_release_ch(adc_ctrl_t *self, inst_num_t ch);

#endif


