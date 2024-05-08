#include "hardware/adc.h"
#include "t3/rp2/adc.h"
#include "t3/log.h"



//**** ADC ****//
void hal_adc_init(adc_channel_t channel) {
    adc_gpio_init(ADC_BASE_PIN + channel);

    if (!(adc_hw->cs & ADC_CS_READY_BITS)) {
        adc_init();
    } else {
        info("adc pin %i already initialized", channel);
    }

    adc_select_input(channel);
}

float hal_adc_readf(adc_channel_t channel) {
    if (adc_get_selected_input() != channel) { // necessary?
        adc_select_input(channel);
    }
    uint16_t val = adc_read();
    return (float)val * ADC_CONVERT;
}

uint32_t hal_adc_calc_clock_div(uint32_t sample_rate) {
    return ADC_BASE_CLOCK / sample_rate;
}

void hal_adc_deinit(adc_channel_t channel) {
    gpio_deinit(ADC_BASE_PIN + channel);
}
