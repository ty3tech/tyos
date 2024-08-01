#include "t3/dev/ina219.h"


void ina219_init(ina219_t *self, i2c_t *i2c, i2c_addr_t addr, float max_current) {
    i2c_dev_init(&self->dev, i2c, addr, I2C_MODE_SLAVE, I2C_DEV_FLAG_NONE);
    self->max_current = max_current;
}


void read_reg(ina219_t *self, ina219_reg_t reg) {
    
}