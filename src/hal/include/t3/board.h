#pragma once

#include "t3/core.h"

struct __io_pin;

typedef struct {
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    io_pin_t **gpio;
} board_t;