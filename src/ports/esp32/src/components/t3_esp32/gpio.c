#include "t3/esp32/core.h"
#include "t3/hal/io.h"
#include "driver/gpio.h"



void hal_io_pin_init(io_pin_t *pin) {
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    
    try_raise(gpio_config(&io_conf));
}

bool hal_io_pin_reserved(pin_number_t pin_num) {
    return false;
}

void hal_io_pin_write(pin_number_t pin_num, bool value) {
    gpio_set_level(pin_num, value);
}

bool hal_io_pin_read(pin_number_t pin_num);
// void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
io_dir_t hal_io_pin_get_dir(io_pin_t *pin);
void hal_io_pin_set_dir(io_pin_t *pin, io_dir_t dir);
io_pull_t hal_io_pin_get_pull(io_pin_t *pin);
void hal_io_pin_set_pull(io_pin_t *pin, io_pull_t pull);
io_pin_function_t hal_io_pin_get_func(io_pin_t *pin);
void hal_io_pin_set_func(io_pin_t *self, io_pin_function_t new_func);
io_drive_t hal_io_get_def_drive();
void hal_io_pin_set_drive(io_pin_t *self, io_drive_t drive);
io_drive_t hal_io_pin_get_drive(io_pin_t *self);
void hal_io_pin_deinit(io_pin_t *pin);