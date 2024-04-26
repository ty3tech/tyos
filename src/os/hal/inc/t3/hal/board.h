#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/uart.h"
#include "t3/hal/spi.h"

#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif
typedef struct __board {
    void *impl;
    inst_num_t io_pin_cnt;
    inst_num_t adc_pin_cnt;
    inst_num_t dac_pin_cnt;
    inst_num_t spi_bus_cnt;
    inst_num_t i2c_bus_cnt;
    inst_num_t uart_cnt;
    pin_number_t start_pin;
    io_pin_t gpio[BOARD_PIN_COUNT];
    uart_t uart[BOARD_UART_COUNT];
    spi_t spi[BOARD_SPI_COUNT];
} board_t;

#ifdef HAL_CAPS_GPIO

extern board_t *hal_board_create();

#endif
