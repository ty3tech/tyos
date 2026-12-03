// https://github.com/microbuilder/LPC1343CodeBase/blob/master/drivers/sensors/ina219/ina219.c
// https://github.com/adafruit/Adafruit_INA219/blob/master/Adafruit_INA219.cpp


#include "t3/ic/voltage/ina219.h"
#include "t3/core/time.h"
#include "math.h"


#if OS_CAPS(IC_VOLTAGE_INA219)

#define INA219_READ 0x01
// 0.04096 is an internal fixed value used to ensure scaling is maintained properly
#define INA219_CALIBRATION_FACTOR 0.04096F
// Shunt voltage is calculated by multiplying the Shunt Voltage Register contents with the Shunt Voltage LSB of 10µV.
#define INA219_VSHUNT_LSB_uV 10
// The Bus Voltage register bits are not right-aligned. In order to compute the value of the Bus Voltage, Bus Voltage
// Register contents must be shifted right by three bits. This shift puts the BD0 bit in the LSB position so that the
// contents can be multiplied by the Bus Voltage LSB of 4-mV to compute the bus voltage measured by the device.
#define INA219_VBUS_LSB 4
#define INA219_POWER_FACTOR 20
// 12-bit, powu16(2, 12)
#define INA219_MIN_BIT_PREC 4096 
// 15-bit, powu16(2, 15)
#define INA219_MAX_BIT_PREC 32767 

ina219_config_t ina219_default_config(float rshunt_ohms, float max_expected_current_amps) {
    return (ina219_config_t) {
        .brng = INA219_BRNG_32V_FSR,
        .pga = INA219_PGA_DIV8_320MV,
        .badc = INA219_ADC_RES_12BIT,
        .sadc = INA219_ADC_RES_12BIT,
        .mode = INA219_MODE_SHUNT_BUS_CONTINUOUS,
        .config_reg = INA219_CONFIG_REG_DEFAULT,
    };
}

bool ina219_config_reg_is_empty(ina219_config_reg_t config_reg) {
    return has_all_flags(config_reg, INA219_CONFIG_EMPTY_MASK);
}

ina219_config_reg_t ina219_config_to_reg(ina219_config_t *config) {
    ina219_config_reg_t reg = 0;
    reg |= (config->brng << INA219_CONFIG_BRNG_OFFSET) & INA219_CONFIG_BRNG_MASK;
    reg |= (config->pga << INA219_CONFIG_PGA_OFFSET) & INA219_CONFIG_PGA_MASK;
    reg |= (config->badc << INA219_CONFIG_BADC_OFFSET) & INA219_CONFIG_BADC_MASK;
    reg |= (config->sadc << INA219_CONFIG_SADC_OFFSET) & INA219_CONFIG_SADC_MASK;
    reg |= (config->mode << INA219_CONFIG_MODE_OFFSET) & INA219_CONFIG_MODE_MASK;
    return reg;
}

ina219_config_t ina219_reg_to_config(ina219_config_reg_t reg) {
    return (ina219_config_t) {
        .config_reg = reg,
        .brng = (reg & INA219_CONFIG_BRNG_MASK) >> INA219_CONFIG_BRNG_OFFSET,
        .pga = (reg & INA219_CONFIG_PGA_MASK) >> INA219_CONFIG_PGA_OFFSET,
        .badc = (reg & INA219_CONFIG_BADC_MASK) >> INA219_CONFIG_BADC_OFFSET,
        .sadc = (reg & INA219_CONFIG_SADC_MASK) >> INA219_CONFIG_SADC_OFFSET,
        .mode = (reg & INA219_CONFIG_MODE_MASK) >> INA219_CONFIG_MODE_OFFSET,
    };
}



static code_t __ina219_update_config_reg(ina219_t *self) {
    return ina219_write_reg(self, INA219_REG_CONFIG, self->config_reg);
}

// turns the byte count that the i2c_slave_ calls return into a code
static code_t __ina219_io_result(int moved, len_t expected) {
    if (moved < 0) {
        return moved;
    }
    return (len_t)moved == expected ? CODE_SUCCESS : CODE_TRUNCATED;
}

code_t ina219_init(ina219_t *self, i2c_bus_t *i2c, i2c_addr_t addr, ina219_config_t *config) {
    validatec(self != NULL && i2c != NULL, CODE_NULL_REF);
    validatecs(i2c_bus_is_active(i2c) && i2c_bus_is_master(i2c), CODE_INVALID_STATE, "i2c bus is not an active master");

    // TODO: addr validation (there is a list of valid addresses in the datasheet)
    
    if (config == NULL) {
        config = &INA219_CONFIG();
    }
    
    // the chip supports fast mode (400 kHz). its high-speed mode (up to 2.56 MHz) needs
    // a master code first, which the I2C layer doesn't send.
    try_fail(i2c_device_init(&self->device, i2c));
    try_fail(i2c_slave_init(&self->dev, i2c, &self->device, addr, I2C_SLAVE_FLAG_NONE, "ina219",
        &SERIAL_CONFIG(.baudrate = 400000)));
    try_fail(i2c_master_add_slave(i2c->local_device.master, &self->dev));
    
    self->rshunt = config->rshunt_ohms;
    self->max_expected_current = config->max_expected_current_amps;

    if (ina219_config_reg_is_empty(config->config_reg)) {
        self->config_reg = ina219_config_to_reg(config);
    } else {
        self->config_reg = config->config_reg;
    }

    return ina219_calibrate(self);
}

code_t ina219_calibrate(ina219_t *self) {
    // TODO: clean this calibration up and document better, it's pretty messy
    float vbus_max = ina219_brng_get(self) == INA219_BRNG_16V_FSR ? 16.0 : 32.0;
    ina219_pga_t pga = ina219_pga_get(self);
    float vshunt_max = 
        pga == INA219_PGA_DIV1_40MV ? 0.04 : 
        pga == INA219_PGA_DIV2_80MV ? 0.08 : 
        pga == INA219_PGA_DIV4_160MV ? 0.16 : 0.32; // INA219_PGA_DIV8_320MV
    float max_possible_current = vshunt_max / self->rshunt;

    if (self->max_expected_current > max_possible_current) {
        self->max_expected_current = self->max_expected_current;
    }

    float min_lsb = self->max_expected_current / INA219_MAX_BIT_PREC; // 15-bit current LSB
    float max_lsb = self->max_expected_current / INA219_MIN_BIT_PREC; // 12-bit current LSB

    debug("current min_lsb: %f, max_lsb: %f", min_lsb, max_lsb);

    self->current_lsb = min_lsb;
    uint16_t pdec = 0;
    while (self->current_lsb < 1) {
        self->current_lsb *= 10;
        pdec++;
    }
    // float rounded = roundf(self->current_lsb);
    float rounded = self->current_lsb + 1;
    rounded = trunc(rounded);
    rounded /= pow(10, pdec);
    if (rounded > max_lsb) rounded = max_lsb;
    self->current_lsb = rounded;
    debug("ina219 current_lsb set to %f", self->current_lsb);
    // self->config.current_lsb = (float)trunc(roundf(self->config.current_lsb)) / pdec;
    
    // self->config.max_current = max_expected_current;
    // self->config.current_lsb = max_expected_current / (powu16(2, 15));
    self->pow_lsb = self->current_lsb * INA219_POWER_FACTOR;
    self->cal = trunc(INA219_CALIBRATION_FACTOR / (self->current_lsb * self->rshunt));
    debug("ina219 calibration set to %u", self->cal);

    float max_ovf_current = self->current_lsb * INA219_MAX_BIT_PREC;

    if (max_ovf_current > max_possible_current) {
        max_ovf_current = max_possible_current;
    }

    float max_ovf_vshunt = max_ovf_current * self->rshunt;

    if (max_ovf_vshunt > vshunt_max) {
        self->max_vshunt = vshunt_max;
    }

    self->max_pow = max_ovf_current * vbus_max;

    self->current_div_ma = 1.0F / (self->current_lsb * 1000);
    self->power_mult_mw = self->pow_lsb * 1000;
    
    // Corrected_Full_Scale_Cal = trunc((Cal * MeasShuntCurrent) / INA219_Current))

    try_fail_seq(
        ina219_write_reg(self, INA219_REG_CALIBRATION, self->cal),
        __ina219_update_config_reg(self)
    );

    return CODE_SUCCESS;
}

code_t select_reg(ina219_t *self, ina219_reg_t reg) {
    // writing only the register number sets the chip's register pointer
    byte_t reg_num = (byte_t)reg;
    code_t result = __ina219_io_result(i2c_slave_write(&self->dev, &reg_num, 1), 1);

    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
        sleep_us(4);
    }
    return result;
}

code_t ina219_write_reg(ina219_t *self, ina219_reg_t reg, uint16_t value) {
    // register values are sent MSB first

    byte_t data[3] = { reg , (value >> 8) & 0xff, value & 0xFF };
    code_t result = __ina219_io_result(i2c_slave_write(&self->dev, data, 3), 3);
    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
        sleep_us(4);
    }

    // TODO: keep track of last write time and prevent reading back the register too early?
    // Register contents are updated 4 μs after completion of the write command. Therefore, a 4-μs delay is required
    // between completion of a write to a given register and a subsequent read of that register (without changing the
    // pointer) when using SCL frequencies in excess of 1 MHz. so, we would also need to know the i2c clock speed to
    // accurately sleep, or risk oversleeping with 4us.

    return result;
}

code_t ina219_read_reg(ina219_t *self, ina219_reg_t reg, uint16_t *out_val) {
    ina219_write_reg(self, INA219_REG_CALIBRATION, self->cal);

    if (self->last_reg != reg) {
        select_reg(self, reg);
    }
    
    byte_t buf[2];
    code_t result = __ina219_io_result(i2c_slave_read(&self->dev, buf, 2), 2);
    if (result == CODE_SUCCESS) {
        self->last_reg = reg;
        *out_val = (buf[0] << 8) | buf[1];
    }
    return result;
}

// Setting this bit to '1' generates a system reset that is the same as power-on reset. Resets all registers to default
// values; this bit self-clears. therefore, it is not necessary to retain previous config value
code_t ina219_reset(ina219_t *self) {
    code_t result = ina219_write_reg(self, INA219_REG_CONFIG, INA219_CONFIG_RST_MASK);
    if (result == CODE_SUCCESS) {
        self->config_reg = INA219_CONFIG_REG_DEFAULT;
        return ina219_calibrate(self);
    }
    return result;
}

ina219_brng_t ina219_brng_get(ina219_t *self) {
    return (self->config_reg & INA219_CONFIG_BRNG_MASK) >> INA219_CONFIG_BRNG_OFFSET;
}

// Bus Voltage Range (BRNG)
// 0 = 16V FSR
// 1 = 32V FSR (default)
code_t ina219_set_brng(ina219_t *self, ina219_brng_t brng) {
    // TODO: there must be a bitwise way to do this in one operation?
    clear_flags(self->config_reg, INA219_CONFIG_BRNG_MASK);
    set_flags(self->config_reg, brng << INA219_CONFIG_BRNG_OFFSET, 1);
    return ina219_calibrate(self);
}

ina219_pga_t ina219_pga_get(ina219_t *self) {
    return (self->config_reg & INA219_CONFIG_PGA_MASK) >> INA219_CONFIG_PGA_OFFSET;
}
// Sets PGA gain and range. Note that the PGA defaults to ÷8 (320mV range). Table 4 shows the gain and range for
// the various product gain settings
// PG1 PG0 GAIN Range
// 0   0   1    ±40 mV
// 0   1   /2   ±80 mV
// 1   0   /4   ±160 mV
// 1   1   /8   ±320 mV (default)
code_t ina219_set_pga(ina219_t *self, ina219_pga_t pga) {
    clear_flags(self->config_reg, INA219_CONFIG_PGA_MASK);
    set_flags(self->config_reg, pga << INA219_CONFIG_PGA_OFFSET, 1);
    return ina219_calibrate(self);
}

ina219_adc_res_t ina219_get_bus_adc(ina219_t *self) {
    ina219_config_t cfg = ina219_reg_to_config(self->config_reg);
    return cfg.badc;
}

code_t ina219_set_bus_adc(ina219_t *self, ina219_adc_res_t badc) {
    clear_flags(self->config_reg, INA219_CONFIG_BADC_MASK);
    set_flags(self->config_reg, badc << INA219_CONFIG_BADC_OFFSET, 1);
    return __ina219_update_config_reg(self);
}

ina219_adc_res_t ina219_get_shunt_adc(ina219_t *self) {
    return (self->config_reg & INA219_CONFIG_SADC_MASK) >> INA219_CONFIG_SADC_OFFSET;
}

code_t ina219_set_shunt_adc(ina219_t *self, ina219_adc_res_t sadc) {
    clear_flags(self->config_reg, INA219_CONFIG_SADC_MASK);
    set_flags(self->config_reg, sadc << INA219_CONFIG_SADC_OFFSET, 1);
    return __ina219_update_config_reg(self);
}

ina219_mode_t ina219_get_mode(ina219_t *self) {
    return (self->config_reg & INA219_CONFIG_MODE_MASK) >> INA219_CONFIG_MODE_OFFSET;
}

code_t ina219_set_mode(ina219_t *self, ina219_mode_t mode) {
    clear_flags(self->config_reg, INA219_CONFIG_MODE_MASK);
    set_flags(self->config_reg, mode << INA219_CONFIG_MODE_OFFSET, 1);
    return __ina219_update_config_reg(self);
}

// Although the data from the last conversion can be read at any time, the INA219 Conversion Ready bit (CNVR)
// indicates when data from a conversion is available in the data output registers. The CNVR bit is set after all
// conversions, averaging, and multiplications are complete. CNVR will clear under the following conditions:
// 1.) Writing a new mode into the Operating Mode bits in the Configuration Register (except for Power-Down or
// Disable)
// 2.) Reading the Power Register
#define INA219_CONVERSION_READY_MASK 0b10
// The Math Overflow Flag (OVF) is set when the Power or Current calculations are out of range. It indicates that
// current and power data may be meaningless.
#define INA219_OVERFLOW_MASK 0b1

float ina219_get_bus_voltage(ina219_t *self, si_factor_t volt_factor) {
    uint16_t vbus;
    ina219_read_reg(self, INA219_REG_VBUS, &vbus);

    bool cnvr = has_flags(vbus, INA219_CONVERSION_READY_MASK);
    bool ovf = has_flags(vbus, INA219_OVERFLOW_MASK);

    if (cnvr && !ovf) {
        float mv = (vbus >> 3) * INA219_VBUS_LSB;
        return si_convertf(mv, SI_FACTOR_MILLI, volt_factor);
    } else {
        return NAN;
    }
}

float ina219_get_shunt_voltage(ina219_t *self, si_factor_t volt_factor) {
    uint16_t vshunt;
    ina219_read_reg(self, INA219_REG_VSHUNT, &vshunt);
    // vshunt / 100 == mV
    return si_convertf((float)vshunt / 100, SI_FACTOR_DECI, volt_factor);
}

float ina219_get_load_voltage(ina219_t *self, si_factor_t volt_factor) {
    // loadVoltage   = busvoltage + (shuntvoltage / 100);
    return ina219_get_bus_voltage(self, volt_factor) + ina219_get_shunt_voltage(self, volt_factor);
}

float ina219_get_current(ina219_t *self, si_factor_t afactor) {
    uint16_t cur;
    ina219_read_reg(self, INA219_REG_CURRENT, &cur);
    return si_convertf(cur / self->current_div_ma, SI_FACTOR_MILLI, afactor);
}

// The value expected in the Power register (03h) can be calculated by multiplying the Current register value by the
// Bus Voltage register value and then dividing by 5000 as shown in Equation 5. Power Register content is
// multiplied by Power LSB which is 20 times the Current_LSB for a power value in watts.
// PowerRegister = (CurrentRegister * BusVoltageRegister) / 5000
float ina219_get_power(ina219_t *self, si_factor_t watt_factor) {
    uint16_t pwr;
    ina219_read_reg(self, INA219_REG_POWER, &pwr);
    return si_convertf(pwr * self->power_mult_mw, SI_FACTOR_MILLI, watt_factor);
}

#endif