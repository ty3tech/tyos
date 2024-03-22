#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "t3/core.h"


#define ADC_BASE_CLOCK 48000000

// TODO: differentiate between optional and required pins in functions
typedef int pin_number_t;
typedef int pin_opt_t;
typedef uint pin_req_t;

typedef uint adc_channel_t;

static const pin_number_t IO_PIN_NULL = -1;

// typedef float (*adc_get_value(input_adc_t*));

typedef struct {
    pin_number_t pin;
    bool active_high;
} output_pin_t;

typedef struct {
    pin_number_t pin;
    bool active_high;
} input_pin_t;

typedef struct {
    void *parent;
    adc_channel_t channel;
    float (*get_value)(void*);
    float last_value;
} input_adc_t;


//**** BUS FUNCTIONS ****//
spi_inst_t *spi_inst_create(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);
spi_inst_t *spi_inst_init(spi_inst_t *self, pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);

//**** PIN FUNCTIONS ****//
output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active);
output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active);
bool output_pin_get_active(output_pin_t *output);
bool output_pin_get_value(output_pin_t *output);
void output_pin_set_value(output_pin_t *output, bool value);
void output_pin_set_active(output_pin_t *output, bool is_active);
void output_pin_dispose(output_pin_t *output);

input_pin_t *input_pin_create(pin_number_t pin, bool active_high);
input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high);
bool input_pin_get_active(input_pin_t *output);
void input_pin_dispose(input_pin_t *input);

void never_reset_pin_number(uint8_t pin_number);

/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(adc_channel_t ch);
input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
uint32_t adc_calc_clock_div(uint32_t sample_rate);
