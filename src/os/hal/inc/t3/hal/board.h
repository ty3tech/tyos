#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/uart.h"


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
extern io_pin_t *hal_board_get_pin(board_t *self, pin_number_t pin_num);
extern uart_t *hal_board_get_uart(board_t *self, pin_number_t inst_num);

#endif
