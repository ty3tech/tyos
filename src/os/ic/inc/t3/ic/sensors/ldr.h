#pragma once


#include "t3/core.h"
#include "t3/convert.h"
#include "t3/nullable.h"
#include "t3/io/pins.h"
#include "t3/io/adc.h"
#include "t3/io/board.h"


typedef enum {
    LDR_SERIES_UNKNOWN,
    LDR_SERIES_5516,
    LDR_SERIES_5528
} ldr_series_t;

typedef struct {
    input_adc_t *in_adc;
    si_range_t ldo_resistance;
    io_pin_t *out_pin;
    si_value_t max_power; // maximum power rating of the LDR
    si_value_t dark_resistance;
    // si_value_t spectrum_peak;
    si_value_t output_voltage;
    si_value_t voltage_div_resistance;
    si_value_t last_value;
    si_value_t value_diff;
    // the factor to use when returning the voltage value
    si_factor_t out_factor;
#if OS_CAPS(CORE_EVENTS)
    event_manager_t events;
#endif
} ldr_t;


typedef struct {
    io_pin_t *out_pin;
    si_value_t max_power; // maximum power rating of the LDR
    si_value_t dark_resistance;
    // si_value_t spectrum_peak;
    si_factor_t out_factor;
    si_value_t output_voltage;
    si_value_t voltage_div_resistance;
} ldr_config_t;
#define LDR_CONFIG_DEFAULTS \
    .out_pin = NULL, \
    .dark_resistance = SI_VALUE_INVALID, \
    .max_power = SI_VALUE_INVALID, \
    .output_voltage = SI_VALUE_INVALID, \
    .voltage_div_resistance = SI_VALUE_INVALID, \
    .out_factor = SI_FACTOR_BASE
#define LDR_CONFIG(...) CONFIG(ldr_config_t, LDR_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


code_t ldr_init_series(ldr_t *self, ldr_series_t series, input_adc_t *in_adc, ldr_config_t *config);
code_t ldr_init(ldr_t *self, si_range_t ldo_resistance, input_adc_t *in_adc, ldr_config_t *config);
// read the raw voltage value from the LDR
si_value_t ldr_read(ldr_t *self);
// get the light level as a percentage (0.0 to 1.0) based on the LDR/VDR resistance and output voltage
float ldr_get_value(ldr_t *self);
