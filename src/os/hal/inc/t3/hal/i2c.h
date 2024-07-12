#pragma once


#include "t3/hal/core.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"


#define I2C_STREAM_FLAG_RBUFF 1

typedef unsigned char i2c_addr_t;

typedef struct {
    i2c_addr_t addr;
} i2c_dev_t;

typedef struct {
    io_pin_t *sda;
    io_pin_t *scl;
    inst_num_t inst_num;
    baudrate_t baudrate;
    void *impl;
    stream_t stream;
    i2c_dev_t *dev;
} i2c_t;
