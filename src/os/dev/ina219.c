#include "t3/dev/ina219.h"


void ina219_init(ina219_t *self, i2c_t *i2c, i2c_addr_t addr, float max_current) {
    i2c_dev_init(&self->dev, i2c, addr, I2C_MODE_SLAVE, I2C_DEV_FLAG_NONE);
    self->max_current = max_current;
}

code_t select_reg(ina219_t *self, ina219_reg_t reg) {
    code_t result = self->dev.stream.write_byte(&self->dev.stream, &reg);

    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
    }
    return result;
}

code_t write_reg(ina219_t *self, ina219_reg_t reg, uint16_t value) {
    // register values are sent MSB first
    byte_t data[3] = { reg , value >> 8, value & 0xFF };
    code_t result = self->dev.stream.write(&self->dev.stream, &data, 3);
    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
    }
    return result;
}

code_t read_reg(ina219_t *self, ina219_reg_t reg, uint16_t out_val) {
    if (self->last_reg != reg) {
        select_reg(self, reg);
    }

    code_t result = self->dev.stream.read(&self->dev.stream, &out_val, 2);
    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
    }
    return result;
}

code_t ina219_reset(ina219_t *self) {
}

code_t ina219_set_pga(ina219_t *self, ina219_pga_t pga) {
    return write_reg(self, INA219_REG_CONFIG, (uint16_t)pga);
}

code_t ina219_set_bvr(ina219_t *self, ina219_adc_res_t adc) {
}

code_t ina219_set_bus_adc(ina219_t *self, ina219_adc_res_t adc) {
}

code_t ina219_set_shunt_adc(ina219_t *self, ina219_adc_res_t adc) {
}

code_t ina219_set_mode(ina219_t *self, ina219_mode_t adc) {
}