#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"


struct __board {
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    uint8_t uart_cnt;
    void *impl;
};

#ifdef HAL_CAPS_GPIO

extern void hal_board_init(struct __board *self);

#endif
