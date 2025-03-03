
#include "t3/rp2/adc.h"
#include "t3/core/log.h"

#if HAL_CAPS(ADC)

//**** ADC ****//
static float adc_clkdiv = 0;

// called from sys_init
void rp2_adc_init() {
    adc_init();
    adc_run(false);
    adc_fifo_drain();
}

void hal_adc_init(inst_num_t channel) {
    // TODO: should we be enabling all ADC by default? or leave them GPIO until specifically asked for as ADC?
    // adc_gpio_init(ADC_BASE_PIN + channel);

    // this happens in sys_init
    // adc_init();
    
    // hal_adc_select(channel);


}

code_t hal_adc_select(inst_num_t channel) {
    if (gpio_get_function(ADC_BASE_PIN + channel) != GPIO_FUNC_NULL) {
        adc_gpio_init(ADC_BASE_PIN + channel);
    }
    adc_select_input(channel);
    debug("adc input %i selected", channel);
}

unsigned int hal_adc_read(inst_num_t channel) {
    if (adc_get_selected_input() != channel) { // necessary?
        adc_select_input(channel);
    }
    return adc_read();
}

float hal_adc_readf(inst_num_t channel) {
    uint raw = hal_adc_read(channel);
    float value = (float)raw * ADC_CONVERT;
    return value;
}

float hal_adc_calc_clock_div(unsigned int sample_rate) {
    return (float)ADC_BASE_CLOCK / sample_rate;
}

void hal_adc_set_clock_div(float div) {
    adc_set_clkdiv(div);
}

float hal_adc_get_clock_div() {
    return adc_clkdiv;
}

void hal_adc_deinit(inst_num_t channel) {
    gpio_deinit(ADC_BASE_PIN + channel);
}

void rp2_adc_fifo_dma_enable() {
    adc_fifo_setup(true, true, 1, false, true);
}

#endif