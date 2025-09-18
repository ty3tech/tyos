#include "t3/io/i2c.h"
#include "t3/core/stream.h"



#if OS_CAPS(IO_I2C)

bool i2c_addr_is_valid(i2c_addr_t addr) {
    return addr > 0x00 && addr < I2C_ADDR_INVALID;
}

i2c_config_t i2c_default_config(inst_num_t inst_num);


__attribute__((weak)) i2c_config_t hal_i2c_default_config(inst_num_t inst_num) {
    return i2c_default_config(inst_num);
}

i2c_config_t i2c_default_config(inst_num_t inst_num) {
    return (i2c_config_t){
        .baudrate = 100000,
        .flags = I2C_FLAG_NONE
    };
}

// static void i2c_dev_reset(i2c_dev_t *dev) {
//     dev->addr = 0x7f;
//     dev->mode = I2C_MODE_SLAVE;
//     dev->flags = I2C_FLAG_NONE;
// }

void i2c_init_inst(i2c_t *self, inst_num_t inst_num) {
    self->status = I2C_STATUS_UNINITIALIZED;
    self->inst_num = inst_num;
    self->config = hal_i2c_default_config(inst_num);
    // self->board = NULL;
    self->impl = NULL;
    self->scl = NULL;
    self->sda = NULL;
    // stream_init(&self->stream);
    i2c_dev_init(&self->dev, self, 0x00, I2C_MODE_MASTER, I2C_DEV_FLAG_HOST);
    hal_i2c_init(self);
    self->status = I2C_STATUS_INITIALIZED;
}

void i2c_deinit_inst(i2c_t *self);


code_t i2c_activate(i2c_t *self, io_pin_t *scl, io_pin_t *sda) {
    self->scl = scl;
    self->sda = sda;
    hal_i2c_activate(self);
    self->status = I2C_STATUS_ACTIVATED;
    return CODE_SUCCESS;
}

code_t i2c_reconfigure(i2c_t *self) {
    return hal_i2c_reconfigure(self);
}

code_t i2c_deactivate(i2c_t *self) {
    return error(CODE_UNIMPLEMENTED, "i2c_deactivate not yet implemented");
}

code_t i2c_dev_init(i2c_dev_t *self, i2c_t *i2c, i2c_addr_t addr, i2c_mode_t mode, flags8_t flags) {
    self->i2c = i2c;
    self->addr = I2C_ADDR_INVALID;
    self->mode = mode;
    self->flags = flags;

    if (mode == I2C_MODE_SLAVE) {
        if (i2c_addr_is_valid(addr)) {
            try_fail(i2c_dev_set_addr(self, addr));
        } else {
            return error(CODE_INVALID_PARAM, "i2c_dev_init: i2c SLAVE initialized with invalid address 0x%02x", addr);
        }
    }

    stream_init(&self->stream, NULL);
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;

    return hal_i2c_dev_init(self);
}

code_t i2c_dev_set_addr(i2c_dev_t *self, i2c_addr_t addr) {
    if (self->mode != I2C_MODE_SLAVE) {
        return error(CODE_INVALID_OPERATION, "i2c_dev_set_addr: cannot set address in master mode");
    }
    self->addr = addr;
    return CODE_SUCCESS;
}

code_t i2c_dev_dispose(i2c_dev_t *self) {
    stream_dispose(&self->stream);
    self->i2c = NULL;
    self->addr = 0x00;
    self->mode = I2C_MODE_MASTER;
    self->flags = I2C_DEV_FLAG_NONE;
    return CODE_SUCCESS;
}

#endif