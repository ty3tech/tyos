#pragma once

#include "t3/rp2/core.h"
#include "t3/hal/adc.h"

#if HAL_CAPS(ADC)

#include "hardware/adc.h"

#define ADC_BASE_CLOCK 48000000
#ifndef ADC_BASE_PIN
#define ADC_BASE_PIN 26
#endif
#define ADC_VREF 3.3
#define ADC_MAX 1.0
#define ADC_RANGE (1 << 12)
#define ADC_CONVERT (ADC_MAX / (ADC_RANGE - 1))


void rp2_adc_init();
void rp2_adc_fifo_dma_enable();

#endif