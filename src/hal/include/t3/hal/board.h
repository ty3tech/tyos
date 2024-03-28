#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"


struct __board {
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    struct __io_pin **gpio;
};

#if HAL_CAPS_IO_PINS

extern struct __io_pin *board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num, bool active_high);

#endif