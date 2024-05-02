#pragma once

#include "t3/core.h"
#include "t3/hal/io.h"


typedef struct __led {
    io_pin_t *pin;
    prop(bool, __led, is_active);
} led_t;


// TODO: idea: remote/proxy pins, able to remote control pin on separate board/mcu as if it were local


//**** PIN FUNCTIONS ****//
void never_reset_pin_number(uint8_t pin_number);

#define HAL_CAPS_GPIO 1

#ifdef HAL_CAPS_GPIO
//**** IO PIN ****//
io_pin_t *io_pin_create(void *parent, pin_number_t pin_num, bool active_high);
io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin_num, bool active_high);
void io_pin_set_value(io_pin_t *self, bool value);
bool io_pin_get_value(io_pin_t *self);
bool io_pin_get_active(io_pin_t *self);
void io_pin_set_active(io_pin_t *self, bool value);
void io_pin_toggle(io_pin_t *self);
bool io_pin_lock(pin_number_t pin_num);
void io_pin_unlock(pin_number_t pin_num);
bool io_pin_is_locked(pin_number_t pin_num);
io_pin_function_t io_pin_get_function(pin_number_t pin_num);
bool io_pin_set_function(pin_number_t pin_num, io_pin_function_t function);
io_pin_t * io_pin_output(io_pin_t *self, bool active_high, bool init_value);
io_pin_t * io_pin_input(io_pin_t *self, bool active_high, io_pull_t pull);
void io_pin_dispose(io_pin_t *pin);

//**** LED ****//
void led_toggle(led_t *self);
led_t *led_init(led_t *self, io_pin_t *pin, bool init_active);

//**** IRQ ****//
#ifdef HAL_CAPS_IRQ
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);
#endif

#endif

#ifdef HAL_CAPS_ADC
/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(adc_channel_t ch);
input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
uint32_t adc_calc_clock_div(uint32_t sample_rate);
#endif


