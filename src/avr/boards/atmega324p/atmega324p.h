#pragma once


#include "t3/hal/core.h"
#include "t3/hal/board.h"
#include "t3/hal/io.h"
#include "t3/hal/uart.h"
#include "t3/io/pins.h"
#include "t3/io/board.h"

// #define BOARD_PIN_COUNT 32
// #define BOARD_ADC_COUNT 8
// #define BOARD_DAC_COUNT 0
// #define BOARD_UART_COUNT 2
// #define BOARD_SPI_COUNT 1
// #define BOARD_I2C_COUNT 0

typedef struct {
    struct __board base;
    struct __io_pin pa0;
    struct __io_pin pa1;
    struct __io_pin pa2;
    struct __io_pin pa3;
    struct __io_pin pa4;
    struct __io_pin pa5;
    struct __io_pin pa6;
    struct __io_pin pa7;
    struct __io_pin pb0;
    struct __io_pin pb1;
    struct __io_pin pb2;
    struct __io_pin pb3;
    struct __io_pin pb4;
    struct __io_pin pb5;
    struct __io_pin pb6;
    struct __io_pin pb7;
    struct __io_pin pc0;
    struct __io_pin pc1;
    struct __io_pin pc2;
    struct __io_pin pc3;
    struct __io_pin pc4;
    struct __io_pin pc5;
    struct __io_pin pc6;
    struct __io_pin pc7;
    struct __io_pin pd0;
    struct __io_pin pd1;
    struct __io_pin pd2;
    struct __io_pin pd3;
    struct __io_pin pd4;
    struct __io_pin pd5;
    struct __io_pin pd6;
    struct __io_pin pd7;
    struct __input_adc adc0;
    struct __input_adc adc1;
    struct __input_adc adc2;
    struct __input_adc adc3;
    struct __input_adc adc4;
    struct __input_adc adc5;
    struct __input_adc adc6;
    struct __input_adc adc7;
    struct __uart uart0;
    struct __uart uart1;
    struct __io_pin *pins[BOARD_PIN_COUNT];
    struct __input_adc *adc[BOARD_ADC_COUNT];
    struct __uart *uart[BOARD_UART_COUNT];
} avr_board_t;
