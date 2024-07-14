#pragma once


#include "t3/hal/core.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"


#define I2C_FLAG_NONE 0
#define I2C_FLAG_RBUFF 1

typedef enum {
    I2C_MODE_MASTER,
    I2C_MODE_SLAVE,
} i2c_mode_t;

typedef uint8_t i2c_addr_t;

typedef struct {
    i2c_addr_t addr;
} i2c_dev_t;

typedef struct {
    i2c_mode_t mode;
    baudrate_t baudrate;
    i2c_addr_t addr;
    flags8_t flags;
} i2c_config_t;

typedef struct {
    struct __board *board;
    i2c_config_t config;
    io_pin_t *sda;
    io_pin_t *scl;
    inst_num_t inst_num;
    void *impl;
    stream_t stream;
} i2c_t;


extern void hal_i2c_init(i2c_t *self);
extern i2c_config_t hal_i2c_default_config(inst_num_t inst_num);
extern void hal_i2c_reconfigure(i2c_t *self);
