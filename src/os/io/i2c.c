#include "t3/io/i2c.h"


__attribute__((weak)) i2c_config_t hal_i2c_default_config(inst_num_t inst_num) {
    return i2c_default_config(inst_num);
}

i2c_config_t i2c_default_config(inst_num_t inst_num) {
    i2c_config_t config = {
        .baudrate = 100000,
        .flags = I2C_FLAG_NONE
    };
}

// static void i2c_dev_reset(i2c_dev_t *dev) {
//     dev->addr = 0x7f;
//     dev->mode = I2C_MODE_SLAVE;
//     dev->flags = I2C_FLAG_NONE;
// }

void i2c_reset(i2c_t *self, inst_num_t inst_num) {
    self->inst_num = inst_num;
    self->config = i2c_default_config(inst_num);
    self->board = NULL;
    self->impl = NULL;
    self->scl = NULL;
    self->sda = NULL;
    i2c_dev_init(&self->dev, self, 0x00, I2C_MODE_MASTER, I2C_DEV_FLAG_HOST);
    stream_init(&self->stream);
}

void i2c_init_inst(i2c_t *self) {
    hal_i2c_init(self);
}

void i2c_deinit_inst(i2c_t *self);
i2c_config_t i2c_default_config(inst_num_t inst_num);




void i2c_dev_init(i2c_dev_t *self, i2c_t *i2c, i2c_addr_t addr, i2c_mode_t mode, flags8_t flags) {
    self->i2c = i2c;
    self->addr = addr;
    self->mode = mode;
    self->flags = flags;
    stream_init(&self->stream);

    hal_i2c_dev_init(self);
}