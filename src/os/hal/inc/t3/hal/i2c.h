#pragma once


#include "t3/hal/core.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/hal/io.h"


#define I2C_FLAG_NONE 0
#define I2C_FLAG_RBUFF 1

#define I2C_DEV_FLAG_NONE 0
#define I2C_DEV_FLAG_HOST 1
#define I2C_DEV_FLAG_SLAVE 2
#define I2C_DEV_FLAG_NOSTOP 4

struct __i2c;

typedef enum {
    I2C_STATUS_UNINITIALIZED,
    I2C_STATUS_INITIALIZED,
    I2C_STATUS_DEACTIVATED,
    I2C_STATUS_ACTIVATED,
} i2c_status_t;

typedef enum {
    I2C_MODE_MASTER,
    I2C_MODE_SLAVE,
} i2c_mode_t;

typedef uint8_t i2c_addr_t;

#define I2C_ADDR_INVALID 0x7f

typedef struct {
    baudrate_t baudrate;
    flags8_t flags;
} i2c_config_t;

typedef struct {
    debug_name()
    struct __i2c *i2c;
    i2c_addr_t addr;
    i2c_mode_t mode;
    flags8_t flags;
    stream_t stream;
} i2c_dev_t; // TODO: i2c_slave?

typedef struct __i2c {
    struct __board *board;
    i2c_status_t status;
    i2c_config_t config;
    i2c_dev_t dev;
    io_pin_t *sda;
    io_pin_t *scl;
    inst_num_t inst_num;
    void *impl;
    // stream_t stream;
} i2c_t; // TODO: i2c_master?



extern code_t hal_i2c_init(i2c_t *self);
code_t hal_i2c_activate(i2c_t *self);
extern i2c_config_t hal_i2c_default_config(inst_num_t inst_num);
extern code_t hal_i2c_reconfigure(i2c_t *self);

extern code_t hal_i2c_dev_init(i2c_dev_t *self);
