#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/adc.h"
#include "t3/hal/uart.h"
#include "t3/hal/spi.h"
#include "t3/hal/i2c.h"
#include "t3/hal/dma.h"
#include "t3/hal/proc.h"
#include "t3/hal/cpu.h"
#include "t3/hal/claims.h"

#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif

#define BOARD_MULTICORE (BOARD_CPU_COUNT > 1)
#define BOARD_SINGLECORE (BOARD_CPU_COUNT == 1)



typedef struct {
    // TODO: this assumes no board will have more than 64 gpio...
    unsigned long reserved_gpio;
} board_config_t;

typedef struct __board {
    board_config_t config;
    void *impl;
    inst_num_t io_pin_cnt;
    inst_num_t adc_pin_cnt;
    inst_num_t dac_pin_cnt;
    inst_num_t spi_bus_cnt;
    inst_num_t i2c_bus_cnt;
    inst_num_t uart_cnt;
    inst_num_t dma_ch_cnt;
    inst_num_t cpu_cnt;
    inst_num_t irq_cnt;
    cpu_core_t cpu_cores[BOARD_CPU_COUNT];
    gpio_ctrl_t gpio;
    // io_pin_t gpio[BOARD_PIN_COUNT];
    // hw_claims_t gpio_claims;
    input_adc_t adc[BOARD_ADC_COUNT];
    uart_t uart[BOARD_UART_COUNT];
    spi_t spi[BOARD_SPI_COUNT];
    i2c_t i2c[BOARD_I2C_COUNT];
    cpu_t cpu[BOARD_CPU_COUNT];
    irq_t irq[BOARD_IRQ_COUNT];
    struct __dma_ctrl dma;
} board_t;

#ifdef HAL_CAPS_GPIO

extern board_t *hal_board_create();
extern code_t hal_board_claim_available_dma_ch(struct __board *self, inst_num_t *dma_ch_out);
extern bool hal_board_can_claim_pin(struct __board *self, pin_number_t pin_num);

#endif
