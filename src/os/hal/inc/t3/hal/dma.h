#pragma once


#include "t3/hal/core.h"
#include "t3/hal/irq.h"
#include "t3/hal/stream.h"

typedef enum {
    DMA_PERIPH_RAM,
    DMA_PERIPH_ADC,
    DMA_PERIPH_DAC,
    DMA_PERIPH_SPI,
    DMA_PERIPH_UART,
    DMA_PERIPH_I2C,
} dma_periph_type_t;

typedef enum {
    DMA_SIZE_8,
    DMA_SIZE_16,
    DMA_SIZE_32,
} dma_size_t;

typedef struct {
    dma_periph_type_t type;
    void *impl;
    stream_t *stream;
    bool auto_increment;
} dma_periph_t;

typedef struct {
    inst_num_t channel;
    dma_periph_t src;
    dma_periph_t dst;
    dma_size_t size;
    len_t len;
    void *cfg;
    void *impl;
} dma_channel_t;