#include "hardware/adc.h"
#include "t3/rp2/adc.h"
#include "t3/log.h"



//**** ADC ****//
void hal_adc_init(inst_num_t channel) {
    adc_gpio_init(ADC_BASE_PIN + channel);

    adc_init();
    
    // if (!(adc_hw->cs & ADC_CS_READY_BITS)) {
    //     adc_init();
    // } else {
    //     info("adc already initialized");
    // }

    hal_adc_select(channel);
}

code_t hal_adc_select(inst_num_t channel) {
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
    return (float)hal_adc_read(channel) * ADC_CONVERT;
}

float hal_adc_calc_clock_div(unsigned int sample_rate) {
    return (float)ADC_BASE_CLOCK / sample_rate;
}

void hal_adc_set_clock_div(float div) {
    adc_set_clkdiv(div);
}

void hal_adc_deinit(inst_num_t channel) {
    gpio_deinit(ADC_BASE_PIN + channel);
}

void rp2_adc_fifo_dma_enable() {
    adc_fifo_setup(true, true, 1, false, true);
}