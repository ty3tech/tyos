#include "t3/dev/ina219.h"
#include "t3/time.h"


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

    // TODO: keep track of last write time and prevent reading back the register too early?
    // Register contents are updated 4 μs after completion of the write command. Therefore, a 4-μs delay is required
    // between completion of a write to a given register and a subsequent read of that register (without changing the
    // pointer) when using SCL frequencies in excess of 1 MHz. so, we would also need to know the i2c clock speed to
    // accurately sleep, or risk oversleeping with 4us.
    sleep_us(4);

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
    // Setting this bit to '1' generates a system reset that is the same as power-on reset. Resets all registers to default
    // values; this bit self-clears. therefore, it is not necessary to retain previous config value
    code_t result = write_reg(self, INA219_REG_CONFIG, INA219_CONFIG_RST_MASK);
    if (result == CODE_SUCCESS) {
        self->config_reg = INA219_CONFIG_DEFAULT;
    }
    return result;
}

static code_t __ina219_update_config(ina219_t *self) {
    return write_reg(self, INA219_REG_CONFIG, self->config_reg);
}

code_t ina219_set_bvr(ina219_t *self, ina219_brng_t bvr) {
    // TODO: there must be a bitwise way to do this in one operation?
    clear_flags(self->config_reg, INA219_CONFIG_BRNG_MASK);
    set_flags(self->config_reg, bvr << INA219_CONFIG_BRNG_OFFSET, 1);
    return __ina219_update_config(self);
}

code_t ina219_set_pga(ina219_t *self, ina219_pga_t pga) {
    clear_flags(self->config_reg, INA219_CONFIG_PGA_MASK);
    set_flags(self->config_reg, pga << INA219_CONFIG_PGA_OFFSET, 1);
    return __ina219_update_config(self);
}

code_t ina219_set_bus_adc(ina219_t *self, ina219_adc_res_t badc) {
    clear_flags(self->config_reg, INA219_CONFIG_BADC_MASK);
    set_flags(self->config_reg, badc << INA219_CONFIG_BADC_OFFSET, 1);
    return __ina219_update_config(self);
}

code_t ina219_set_shunt_adc(ina219_t *self, ina219_adc_res_t sadc) {
    clear_flags(self->config_reg, INA219_CONFIG_SADC_MASK);
    set_flags(self->config_reg, sadc << INA219_CONFIG_SADC_OFFSET, 1);
    return __ina219_update_config(self);
}

code_t ina219_set_mode(ina219_t *self, ina219_mode_t mode) {
    clear_flags(self->config_reg, INA219_CONFIG_MODE_MASK);
    set_flags(self->config_reg, mode << INA219_CONFIG_MODE_OFFSET, 1);
    return __ina219_update_config(self);
}

float ina219_read_shunt_voltage(ina219_t *self) {
    uint16_t vshunt;
    read_reg(self, INA219_REG_VSHUNT, &vshunt);

    vshunt = ~vshunt + 1;

}