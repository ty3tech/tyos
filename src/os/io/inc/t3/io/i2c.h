#pragma once


#include "t3/core.h"
#include "t3/hal/i2c.h"
#include "t3/hal/io.h"


#if OS_CAPS(IO_I2C)

bool i2c_addr_is_valid(i2c_addr_t addr);

code_t i2c_activate(i2c_t *self, io_pin_t *scl, io_pin_t *sda);
void i2c_init_inst(i2c_t *self, inst_num_t inst_num);
void i2c_deinit_inst(i2c_t *self);
i2c_config_t i2c_default_config(inst_num_t inst_num);
code_t i2c_reconfigure(i2c_t *self);

code_t i2c_dev_init(i2c_dev_t *self, i2c_t *i2c, i2c_addr_t addr, i2c_mode_t mode, flags8_t flags);
code_t i2c_dev_dispose(i2c_dev_t *self);
code_t i2c_dev_set_addr(i2c_dev_t *self, i2c_addr_t addr);

#endif