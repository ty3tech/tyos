#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"


typedef struct __board {
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    uint8_t uart_cnt;
    void *impl;
} board_t;

#ifdef HAL_CAPS_GPIO

extern board_t *hal_board_create();
extern struct __io_pin *hal_board_get_pin(board_t *self, pin_number_t pin_num);

#endif
