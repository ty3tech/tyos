#include "t3/io/adc.h"
#include "t3/core/mem.h"


#if HAL_CAPS(ADC)
#if OS_CAPS(IO_ADC)

/**** ADC FUNCTIONS ****/
static float _adc_pin_get_value(void *parent) {
    input_adc_t *self = (input_adc_t*)parent;
    self->last_value = hal_adc_readf(self->channel);
    return self->last_value;
}

input_adc_t *input_adc_create(inst_num_t ch) {
    input_adc_t *self = (input_adc_t*)mem->alloc(sizeof(input_adc_t));
    return input_adc_init(self, ch);
}

input_adc_t *input_adc_init(input_adc_t *self, inst_num_t ch) {
    self->parent = NULL;
    self->channel = ch;
    self->get_value = &_adc_pin_get_value;
    hal_adc_init(ch);

    return self;
}

code_t input_adc_select(input_adc_t *self) {
    return hal_adc_select(self->channel);
}

unsigned int input_adc_read(input_adc_t *self) {
    return hal_adc_read(self->channel);
}

float input_adc_get_value(input_adc_t *self) {
    return self->get_value(self);
}

void input_adc_dispose(input_adc_t **self) {
    if (self && *self) {
        hal_adc_deinit((*self)->channel);
        free(*self);
        self = NULL;
    }
}

float adc_calc_clock_div(uint32_t sample_rate) {
    // uint f_clk_adc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_ADC) * 10000;
    // return (float)f_clk_adc / sample_rate;
    return hal_adc_calc_clock_div(sample_rate);
}

#endif
#endif
