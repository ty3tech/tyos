#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/adc.h"
#include "t3/hal/uart.h"
#include "t3/hal/spi.h"
#include "t3/hal/dma.h"
#include "t3/hal/proc.h"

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
    inst_num_t dma_ch_cnt;
    inst_num_t cpu_cnt;
    pin_number_t start_pin;
    io_pin_t gpio[BOARD_PIN_COUNT];
    hw_claim_t gpio_claims;
    input_adc_t adc[BOARD_ADC_COUNT];
    uart_t uart[BOARD_UART_COUNT];
    spi_t spi[BOARD_SPI_COUNT];
    cpu_t cpu[BOARD_CPU_COUNT];
    struct __dma_ctrl dma;
} board_t;

#ifdef HAL_CAPS_GPIO

extern board_t *hal_board_create();
extern code_t hal_board_claim_available_dma_ch(struct __board *self, inst_num_t *dma_ch_out);

#endif
