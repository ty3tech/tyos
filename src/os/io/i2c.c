#include "t3/io/i2c.h"


__attribute__((weak)) i2c_config_t hal_i2c_default_config(inst_num_t inst_num) {
    return i2c_default_config(inst_num);
}

i2c_config_t i2c_default_config(inst_num_t inst_num) {
    i2c_config_t config = {
        .addr = 0x00,
        .baudrate = 100000,
        .mode = I2C_MODE_MASTER,
        .flags = I2C_FLAG_NONE
    };
}

void i2c_reset(i2c_t *self, inst_num_t inst_num) {
    self->inst_num = inst_num;
    self->config = i2c_default_config(inst_num);
    self->board = NULL;
    self->impl = NULL;
    self->scl = NULL;
    self->sda = NULL;
    stream_init(&self->stream);
}

void i2c_init_inst(i2c_t *self) {
    hal_i2c_init(self);
}

void i2c_deinit_inst(i2c_t *self);
i2c_config_t i2c_default_config(inst_num_t inst_num);