#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/pwm.h"
#include "t3/hal/adc.h"
#include "t3/hal/uart.h"
#include "t3/hal/storage.h"
#include "t3/hal/spi.h"
#include "t3/hal/i2c.h"
#include "t3/hal/dma.h"
#include "t3/hal/cpu.h"
#include "t3/hal/claims.h"


#if OS_CAPS(IO_BOARD)

#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif

#define BOARD_MULTICORE (BOARD_CPU_COUNT > 1)
#define BOARD_SINGLECORE (BOARD_CPU_COUNT == 1)

// TODO: consolidate this with hal_io_pin_reserved
typedef struct {
    // TODO: this assumes no board will have more than 64 gpio...
    unsigned long reserved_gpio;
} board_config_t;

// TODO: these _cnt fields are a bit redundant since we have the BOARD_ defines
// but they do make iterating over the arrays easier without relying on the defines
// and they allow for boards that might have a variable number of certain peripherals...
typedef struct __board {
    board_config_t config;
    bool is_initialized;
    void *impl;
#if OS_CAPS(IO_CPU)
    inst_num_t cpu_cnt;
    cpu_t cpu[BOARD_CPU_COUNT];
#endif
#if OS_CAPS(IO_GPIO)
    inst_num_t io_pin_cnt;
    gpio_ctrl_t gpio;
#endif
#if OS_CAPS(IO_PWM_OUT)
#if defined(BOARD_PWMOUT_COUNT)
    pwm_ctrl_t pwm;
#endif
#endif
#if OS_CAPS(IO_ADC)
    inst_num_t adc_pin_cnt;
    // input_adc_t adc[BOARD_ADC_COUNT];
    adc_ctrl_t adc_ctrl;
#endif
#if OS_CAPS(IO_DAC)
    inst_num_t dac_pin_cnt;
#endif
#if OS_CAPS(IO_SPI)
    inst_num_t spi_bus_cnt;
    spi_bus_t spi[BOARD_SPI_COUNT];
#endif
#if OS_CAPS(IO_I2C)
    inst_num_t i2c_bus_cnt;
    i2c_bus_t i2c[BOARD_I2C_COUNT];
#endif
#if OS_CAPS(IO_UART)
    inst_num_t uart_cnt;
    uart_t uart[BOARD_UART_COUNT];
#endif
#if OS_CAPS(IO_DMA)
    inst_num_t dma_ch_cnt;
    struct __dma_ctrl dma;
#endif
#if OS_CAPS(IO_IRQ)
    // inst_num_t irq_cnt;
    irq_ctrl_t irq;
    // irq_t irq[BOARD_IRQ_COUNT];
#endif
#if OS_CAPS(IO_STORAGE)
#ifdef BOARD_STORAGE_DEVICE_COUNT
    inst_num_t storage_device_count;
    storage_device_t storage_devices[BOARD_STORAGE_DEVICE_COUNT];
#endif
#endif
} board_t;


extern board_t BOARD_LOCAL;


extern code_t hal_board_init(board_t *board);
extern code_t hal_board_after_init(board_t *board);
#if OS_CAPS(IO_DMA)
// hal_board_claim_available_dma_ch is gone: the board finds a free channel itself and asks
// the port through hal_dma_ch_is_available and hal_dma_ch_claim (t3/hal/dma.h).
#endif
#if OS_CAPS(IO_CPU)
extern cpu_core_t *hal_board_get_available_cpu_core(board_t *self);
extern code_t hal_board_get_available_cpu(board_t *self, cpu_t **out_cpu);
#endif

#endif