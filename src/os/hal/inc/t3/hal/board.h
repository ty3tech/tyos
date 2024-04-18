#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/uart.h"

#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif
typedef struct __board {
    void *impl;
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    uint8_t uart_cnt;
    io_pin_t gpio[BOARD_PIN_COUNT];
    uart_t uart[BOARD_UART_COUNT];
} board_t;

#ifdef HAL_CAPS_GPIO

extern board_t *hal_board_create();


#endif
