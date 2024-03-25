#pragma once

#include "t3/pico/core.h"
#include "t3/hal/io.h"

#define ADC_BASE_CLOCK 48000000
#define ADC_BASE_PIN 26
#define ADC_VREF 3.3
#define ADC_MAX 1.0
#define ADC_RANGE (1 << 12)
#define ADC_CONVERT (ADC_MAX / (ADC_RANGE - 1))