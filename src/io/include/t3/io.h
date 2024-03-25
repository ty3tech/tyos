#pragma once

#include "t3/core.h"
#include "t3/hal/io.h"
#include "t3/hal/board.h"


typedef struct __io_pin io_pin_t;
typedef struct __board board_t;
typedef struct __input_adc input_adc_t;


// typedef struct {
//     pin_number_t pin;
//     bool active_high;
//     void (*set_value)(void *pin, bool value);
// } output_pin_t;

// typedef struct {
//     pin_number_t pin;
//     bool active_high;
//     bool (*get_value)(void *pin);
// } input_pin_t;

typedef struct __led {
    io_pin_t *pin;
    prop(bool, __led, is_active);
} led_t;


//**** PIN FUNCTIONS ****//
void never_reset_pin_number(uint8_t pin_number);

//**** OUTPUT PIN ****//
// output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active);
// output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active);
// bool output_pin_get_active(output_pin_t *output);
// bool output_pin_get_value(output_pin_t *output);
// void output_pin_set_value(output_pin_t *output, bool value);
// void output_pin_set_active(output_pin_t *output, bool is_active);
// void output_pin_dispose(output_pin_t *output);

// //**** INPUT PIN ****//
// input_pin_t *input_pin_create(pin_number_t pin, bool active_high);
// input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high);
// bool input_pin_get_value(input_pin_t *output);
// bool input_pin_get_active(input_pin_t *output);
// void input_pin_dispose(input_pin_t *input);

//**** IO PIN ****//
io_pin_t *io_pin_create(void *parent, pin_number_t pin_num, bool active_high);
io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin_num, bool active_high);
io_pin_t * io_pin_output(io_pin_t *self, bool active_high, bool init_value);
io_pin_t * io_pin_input(io_pin_t *self, bool active_high, int8_t pull);
void io_pin_dispose(io_pin_t *pin);

/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(adc_channel_t ch);
input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
uint32_t adc_calc_clock_div(uint32_t sample_rate);

//**** LED ****//
void led_toggle(led_t *self);
led_t *led_init(led_t *self, io_pin_t *pin, bool init_active);

