#pragma once

#include "t3/hal/core.h"
#include "t3/hal/claims.h"


#if HAL_CAPS(ADC)

typedef struct __adc_ctrl adc_ctrl_t;

typedef struct __input_adc {
    adc_ctrl_t *ctrl;
    inst_num_t channel;
    float (*get_value)(struct __input_adc *self);
    float last_value;
    impl_t impl;
} input_adc_t;

typedef struct __adc_ctrl {
    inst_num_t num_channels;
    inst_num_t active_channel;
    hw_claims_t claims;
    float clock_div;
    float vref;
    input_adc_t *channels;
    float (*read_channel)(struct __adc_ctrl *self, inst_num_t channel);
    impl_t impl;
} adc_ctrl_t;

typedef struct {
    float clock_div;
    float vref;
    inst_num_t num_channels;
    input_adc_t *channels;
    float (*read_channel)(adc_ctrl_t *self, inst_num_t channel);
    impl_t impl;
} adc_ctrl_config_t;

#define ADC_CTRL_CONFIG_DEFAULT \
    .clock_div = 0, \
    .vref = BOARD_ADC_VREF, \
    .num_channels = 0, \
    .channels = NULL, \
    .impl = NULL
#define ADC_CTRL_CONFIG(...) CONFIG(adc_ctrl_config_t, ADC_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern code_t hal_adc_init(inst_num_t channel);
extern code_t hal_adc_select(inst_num_t channel);
extern float hal_adc_readf(inst_num_t channel);
extern unsigned int hal_adc_read(inst_num_t channel);
extern float hal_adc_calc_clock_div(unsigned int sample_rate);
extern void hal_adc_deinit(inst_num_t channel);
extern void hal_adc_set_clock_div(float div);
extern float hal_adc_get_clock_div();

#endif