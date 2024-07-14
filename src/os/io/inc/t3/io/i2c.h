#pragma once


#include "t3/core.h"
#include "t3/hal/i2c.h"


void i2c_reset(i2c_t *self, inst_num_t inst_num);
void i2c_init_inst(i2c_t *self);
void i2c_deinit_inst(i2c_t *self);
i2c_config_t i2c_default_config(inst_num_t inst_num);