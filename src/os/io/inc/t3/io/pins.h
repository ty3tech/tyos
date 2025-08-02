#pragma once

#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"


#if OS_CAPS(IO_GPIO)

typedef struct __led led_t;

typedef struct __led {
    io_pin_t *pin;
    prop(bool, led_t, is_active);
} led_t;

typedef struct {
    serial_interface_t base;
    io_pin_t *clk;
    io_pin_t *cs;
    io_pin_t *data_out;
    io_pin_t *data_in;
    serial_config_t serial_config;
    bool use_irq_clk;
    bool is_reading;
    bool is_writing;
} gpio_serial_interface_t;


// TODO: idea: remote/proxy pins, able to remote control pin on separate board/mcu as if it were local


//**** PIN FUNCTIONS ****//
void never_reset_pin_number(uint8_t pin_number);
inst_num_t pin_nums_get_pin(pin_nums_t *self, pin_num_scheme_t scheme);
bool pin_nums_equal(pin_nums_t *self, pin_nums_t *other);
bool pin_nums_equals(pin_nums_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);


//**** IO PIN ****//
io_pin_t *io_pin_create(void *parent, pin_number_t pin_num, bool active_high);
code_t io_pin_init(io_pin_t *self, pin_nums_t *pins, io_pin_config_t *config);
code_t io_pin_reset(io_pin_t *self);
bool io_pin_has_caps(io_pin_t *self, gpio_caps_t caps);
code_t io_pin_init_reserved(io_pin_t *self, gpio_ctrl_t *gpio, pin_nums_t *pins);
bool io_pin_is_reserved(pin_number_t pin_num, pin_num_scheme_t scheme);
// void io_pin_set_value(io_pin_t *self, bool value);
// bool io_pin_get_value(io_pin_t *self);
// TODO: remove these in favor of using the is_active prop?
bool io_pin_get_active(io_pin_t *self);
void io_pin_set_active(io_pin_t *self, bool value);
io_pin_t *io_pin_config_in(io_pin_t *self, io_pin_function_t function, io_pull_t pull, bool active_high);
io_pin_t *io_pin_config_out(io_pin_t *self, io_pin_function_t function, io_drive_t drive, bool active_high, bool init_value);
// void io_pin_set_dir(io_pin_t *self, io_dir_t dir);
// void io_pin_set_pull(io_pin_t *self, io_pull_t pull);
// io_drive_t io_pin_get_drive(io_pin_t *self);
// void io_pin_set_drive(io_pin_t *self, io_drive_t drive);
void io_pin_toggle(io_pin_t *self);
// bool io_pin_lock(pin_number_t pin_num);
// void io_pin_unlock(pin_number_t pin_num);
// bool io_pin_is_locked(pin_number_t pin_num);
// io_pin_function_t io_pin_get_function(pin_number_t pin_num);
// bool io_pin_set_function(io_pin_t *self, io_pin_function_t function);
// void io_pin_dispose(io_pin_t *pin);
void io_pin_dispose(io_pin_t *self);


// these three functions are implemented in io/board.c since pins can't reference the board without a circular dependency
code_t io_pin_irq_set_enabled(io_pin_t *self, bool enabled);
code_t io_pin_irq_add_callback(io_pin_t *self, event_handler_t callback, void *state);
code_t io_pin_irq_remove_callback(io_pin_t *self, event_handler_t callback);



/********* GPIO_SERIAL_INTERFACE *********/
serial_interface_t *gpio_serial_interface_create(io_pin_t *clk, io_pin_t *cs, io_pin_t *data_out, io_pin_t *data_in, bool use_irq_clk, serial_config_t *config);
code_t gpio_serial_interface_init(gpio_serial_interface_t *self, io_pin_t *clk, io_pin_t *cs, io_pin_t *data_out, io_pin_t *data_in, bool use_irq_clk, serial_config_t *config);



//**** LED ****//
led_t *led_init(led_t *self, io_pin_t *pin, bool init_active);
void led_toggle(led_t *self);
code_t led_set_active(led_t *self, bool active);


#endif