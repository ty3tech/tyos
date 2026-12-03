#pragma once


#include "t3/core.h"
#include "t3/convert.h"
#include "t3/io/i2c.h"


#if OS_CAPS(IC_VOLTAGE_INA219)

typedef uint16_t ina219_config_reg_t;

#define INA219_CONFIG_REG_DEFAULT     0b0011100110011111

#define INA219_CONFIG_RST_MASK    0b1000000000000000
#define INA219_CONFIG_EMPTY_MASK  0b0100000000000000
#define INA219_CONFIG_BRNG_MASK   0b0010000000000000
#define INA219_CONFIG_PGA_MASK    0b0001100000000000
#define INA219_CONFIG_BADC_MASK   0b0000011110000000
#define INA219_CONFIG_SADC_MASK   0b0000000001111000
#define INA219_CONFIG_MODE_MASK   0b0000000000000111

#define INA219_CONFIG_RST_OFFSET    15
#define INA219_CONFIG_BRNG_OFFSET   13
#define INA219_CONFIG_PGA_OFFSET    12
#define INA219_CONFIG_BADC_OFFSET   10
#define INA219_CONFIG_SADC_OFFSET   6
#define INA219_CONFIG_MODE_OFFSET   2

// Register contents are updated 4 μs after completion of the write command. Therefore, a 4-μs delay is required
// between completion of a write to a given register and a subsequent read of that register (without changing the
// pointer) when using SCL frequencies in excess of 1 MHz
// All INA219 16-bit registers are actually two 8-bit bytes through the I2C interface
typedef enum {
    // All-register reset, settings for bus voltage range, PGA gain, and bus ADC resolution.
    // Default: 0x399F
    //
    // **** Configuration Register Bits ****
    // ****LEGEND: R/W = Read/Write; R = Read only; -n = value after reset ****
    // -------------------------------------------------------------------------------------------------
    // 15    14    13    12    11    10    9     8     7     6     5     4     3     2     1     0
    //                               BADC  BADC  BADC  BADC  SADC  SADC  SADC  SADC  MODE  MODE  MODE  
    // RST   ----- BRNG  PG1   PG0   4     3     2     1     4     3     2     1     3     2     1
    // R/W-0 R/W-0 R/W-1 R/W-1 R/W-1 R/W-0 R/W-0 R/W-1 R/W-1 R/W-0 R/W-0 R/W-1 R/W-1 R/W-1 R/W-1 R/W-1
    // -------------------------------------------------------------------------------------------------
    //
    // RST: Reset Bit
    // Bit 15 Setting this bit to '1' generates a system reset that is the same as power-on reset. Resets all registers to default
    // values; this bit self-clears
    //
    // BRNG: Bus Voltage Range
    // Bit 13 0 = 16V FSR
    // 1 = 32V FSR (default value)
    //
    // PG: PGA (Shunt Voltage Only)
    // Bits 11, 12 Sets PGA gain and range. Note that the PGA defaults to ÷8 (320mV range). 
    // Table 4 shows the gain and range for the various product gain settings
    //
    // BADC: BADC Bus ADC Resolution/Averaging
    // Bits 7–10 These bits adjust the Bus ADC resolution (9-, 10-, 11-, or 12-bit) or set the number of samples used when
    // averaging results for the Bus Voltage Register (02h).
    //
    // SADC: SADC Shunt ADC Resolution/Averaging
    // Bits 3–6 These bits adjust the Shunt ADC resolution (9-, 10-, 11-, or 12-bit) or set the number of samples used when
    // averaging results for the Shunt Voltage Register (01h).
    // BADC (Bus) and SADC (Shunt) ADC resolution/averaging and conversion time settings are shown in Table 5.
    //
    // ADC4 ADC3 ADC2 ADC1 Mode        Conversion Time
    // 0    X    0    0    9 bit       84 μs
    // 0    X    0    1    10 bit      148 μs
    // 0    X    1    0    11 bit      276 μs
    // 0    X    1    1    12 bit      532 μs
    // 1    0    0    0    12 bit      532 μs
    // 1    0    0    1    2 samples   1.06 ms
    // 1    0    1    0    4 samples   2.13 ms
    // 1    0    1    1    8 samples   4.26 ms
    // 1    1    0    0    16 samples  8.51 ms
    // 1    1    0    1    32 samples  17.02 ms
    // 1    1    1    0    64 samples  34.05 ms
    // 1    1    1    1    128 samples 68.10 ms
    //
    // MODE: Operating Mode
    // Bits 0–2 Selects continuous, triggered, or power-down mode of operation. These bits default to continuous shunt and bus
    // measurement mode. The mode settings are shown in Table 6.
    // MODE3    MODE2   MODE1   MODE
    // 0        0       0       Power-down
    // 0        0       1       Shunt voltage, triggered
    // 0        1       0       Bus voltage, triggered
    // 0        1       1       Shunt and bus, triggered
    // 1        0       0       ADC off (disabled)
    // 1        0       1       Shunt voltage, continuous
    // 1        1       0       Bus voltage, continuous
    // 1        1       1       Shunt and bus, continuous
    INA219_REG_CONFIG = 0x00,
    // Shunt voltage measurement data
    // Default: ------
    INA219_REG_VSHUNT = 0x01,
    // Bus voltage measurement data
    // Default: ------
    INA219_REG_VBUS = 0x02,
    // Power measurement data
    // Default: 0x0000
    INA219_REG_POWER = 0x03,
    // Contains the value of the current flowing through the shunt resistor
    // Default: 0x0000
    INA219_REG_CURRENT = 0x04,
    // Sets full-scale range and LSB of current and power measurements. Overall system calibration.
    // Default: 0x0000
    INA219_REG_CALIBRATION = 0x05,
} ina219_reg_t;

// mask for writeable registers. all registers are readable. 
#define INA219_REG_WRITE_MASK (INA219_REG_CONFIG | INA219_REG_CALIBRATION)

// Sets PGA gain and range. Note that the PGA defaults to ÷8 (320mV range). Table 4 shows the gain and range for
// the various product gain settings
// PG1 PG0 GAIN Range
// 0   0   1    ±40 mV
// 0   1   /2   ±80 mV
// 1   0   /4   ±160 mV
// 1   1   /8   ±320 mV (default)
typedef enum {
    INA219_PGA_DIV1_40MV = 0x00, // 40mV range, gain = 1, 15-bit resolution
    INA219_PGA_DIV2_80MV = 0x0f, // 80mV range, gain /= 2, 15-bit resolution
    INA219_PGA_DIV4_160MV = 0xf0, // 160mV range, gain /= 4, 15-bit resolution
    INA219_PGA_DIV8_320MV = 0xff, // 320mV range, gain /= 8, 15-bit resolution (default)
} ina219_pga_t;

typedef enum {
    INA219_BRNG_16V_FSR = 0x00, //
    INA219_BRNG_32V_FSR = 0x01, // (default)
} ina219_brng_t;

// These bits adjust the Bus ADC resolution (9-, 10-, 11-, or 12-bit) 
// or set the number of samples used when averaging results for the Bus Voltage Register (02h).
//
// ADC4 ADC3 ADC2 ADC1 Mode        Conversion Time
// 0    X    0    0    9 bit       84 μs
// 0    X    0    1    10 bit      148 μs
// 0    X    1    0    11 bit      276 μs
// 0    X    1    1    12 bit      532 μs
// 1    0    0    0    12 bit      532 μs
// 1    0    0    1    2 samples   1.06 ms
// 1    0    1    0    4 samples   2.13 ms
// 1    0    1    1    8 samples   4.26 ms
// 1    1    0    0    16 samples  8.51 ms
// 1    1    0    1    32 samples  17.02 ms
// 1    1    1    0    64 samples  34.05 ms
// 1    1    1    1    128 samples 68.10 ms
typedef enum {
    INA219_ADC_RES_9BIT =    0b0000,
    INA219_ADC_RES_10BIT =   0b0001,
    INA219_ADC_RES_11BIT =   0b0010,
    INA219_ADC_RES_12BIT =   0b0011,
    INA219_ADC_RES_2SAMP =   0b1001,
    INA219_ADC_RES_4SAMP =   0b1010,
    INA219_ADC_RES_8SAMP =   0b1011,
    INA219_ADC_RES_16SAMP =  0b1100,
    INA219_ADC_RES_32SAMP =  0b1101,
    INA219_ADC_RES_64SAMP =  0b1110,
    INA219_ADC_RES_128SAMP = 0b1111,
} ina219_adc_res_t;

// MODE: Operating Mode
// Bits 0–2 Selects continuous, triggered, or power-down mode of operation. These bits default to continuous shunt and bus
// measurement mode. The mode settings are shown in Table 6.
// MODE3    MODE2   MODE1   MODE
// 0        0       0       Power-down
// 0        0       1       Shunt voltage, triggered
// 0        1       0       Bus voltage, triggered
// 0        1       1       Shunt and bus, triggered
// 1        0       0       ADC off (disabled)
// 1        0       1       Shunt voltage, continuous
// 1        1       0       Bus voltage, continuous
// 1        1       1       Shunt and bus, continuous
typedef enum {
    INA219_MODE_POWER_DOWN = 0b000,
    INA219_MODE_SHUNT_TRIGGERED = 0b001,
    INA219_MODE_BUS_TRIGGERED = 0b010,
    INA219_MODE_SHUNT_BUS_TRIGGERED = 0b011,
    INA219_MODE_ADC_OFF = 0b100,
    INA219_MODE_SHUNT_CONTINUOUS = 0b101,
    INA219_MODE_BUS_CONTINUOUS = 0b110,
    INA219_MODE_SHUNT_BUS_CONTINUOUS = 0b111,
} ina219_mode_t;

typedef struct {
    ina219_config_reg_t config_reg;
    // TODO: these settings are redundant and can be removed eventually
    // (they are bits in the config_reg)
    float rshunt_ohms;
    float max_expected_current_amps;
    ina219_pga_t pga;
    ina219_brng_t brng;
    ina219_adc_res_t badc;
    ina219_adc_res_t sadc;
    ina219_mode_t mode;
    // float max_vshunt;
    // float max_expected_current;
    // float max_pow;
    // float current_lsb;
    // float rshunt;
    // float pow_lsb;
    // uint16_t cal;
    // float current_div_ma;
    // float power_mult_mw;
} ina219_config_t;
#define INA219_CONFIG_DEFAULT \
    .rshunt_ohms = 1.0, \
    .max_expected_current_amps = 2.0, \
    .config_reg = INA219_CONFIG_EMPTY_MASK, \
    .pga = INA219_PGA_DIV8_320MV, \
    .brng = INA219_BRNG_32V_FSR, \
    .sadc = INA219_ADC_RES_12BIT, \
    .mode = INA219_MODE_SHUNT_BUS_CONTINUOUS
    // .max_vshunt = 0, \
    // .max_expected_current = 0, \
    // .max_pow = 0, \
    // .current_lsb = 0, \
    // .rshunt = 0, \
    // .pow_lsb = 0, \
    // .cal = 0, \
    // .current_div_ma = 0, \
    // .power_mult_mw = 0,
#define INA219_CONFIG(...) CONFIG(ina219_config_t, INA219_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


typedef struct {
    // the chip as a device on its I2C bus
    i2c_slave_t dev;
    i2c_device_t device;
    // ina219_config_t config;
    float max_current;
    ina219_config_reg_t config_reg;
    ina219_reg_t last_reg;
    float max_vshunt;
    float max_expected_current;
    float max_pow;
    float current_lsb;
    float rshunt;
    float pow_lsb;
    uint16_t cal;
    float current_div_ma;
    float power_mult_mw;
} ina219_t;


// i2c has to be a bus that is already active as a master (i2c_bus_activate_master).
// the chip is added to it as a slave at addr.
code_t ina219_init(ina219_t *self, i2c_bus_t *i2c, i2c_addr_t addr, ina219_config_t *config);
code_t ina219_reset(ina219_t *self);

code_t ina219_calibrate(ina219_t *self);
code_t ina219_write_reg(ina219_t *self, ina219_reg_t reg, uint16_t value);
code_t ina219_read_reg(ina219_t *self, ina219_reg_t reg, uint16_t *out_val);

ina219_brng_t ina219_brng_get(ina219_t *self);
code_t ina219_set_brng(ina219_t *self, ina219_brng_t brng);
// Sets PGA gain and range. Note that the PGA defaults to ÷8 (320mV range). Table 4 shows the gain and range for
// the various product gain settings
// PG1 PG0 GAIN Range
// 0   0   1    ±40 mV
// 0   1   /2   ±80 mV
// 1   0   /4   ±160 mV
// 1   1   /8   ±320 mV (default)
ina219_pga_t ina219_pga_get(ina219_t *self);
code_t ina219_set_pga(ina219_t *self, ina219_pga_t pga);
// These bits adjust the Bus ADC resolution (9-, 10-, 11-, or 12-bit) 
// or set the number of samples used when averaging results for the Bus Voltage Register (02h).
// BADC (Bus) and SADC (Shunt) ADC resolution/averaging and conversion time settings are shown below.
//
// ADC4 ADC3 ADC2 ADC1 Mode        Conversion Time
// 0    X    0    0    9 bit       84 μs
// 0    X    0    1    10 bit      148 μs
// 0    X    1    0    11 bit      276 μs
// 0    X    1    1    12 bit      532 μs
// 1    0    0    0    12 bit      532 μs
// 1    0    0    1    2 samples   1.06 ms
// 1    0    1    0    4 samples   2.13 ms
// 1    0    1    1    8 samples   4.26 ms
// 1    1    0    0    16 samples  8.51 ms
// 1    1    0    1    32 samples  17.02 ms
// 1    1    1    0    64 samples  34.05 ms
// 1    1    1    1    128 samples 68.10 ms
ina219_adc_res_t ina219_get_bus_adc(ina219_t *self);
code_t ina219_set_bus_adc(ina219_t *self, ina219_adc_res_t badc);
// These bits adjust the Shunt ADC resolution (9-, 10-, 11-, or 12-bit) or set the number of samples used when
// averaging results for the Shunt Voltage Register (01h).
// BADC (Bus) and SADC (Shunt) ADC resolution/averaging and conversion time settings are shown below.
//
// ADC4 ADC3 ADC2 ADC1 Mode        Conversion Time
// 0    X    0    0    9 bit       84 μs
// 0    X    0    1    10 bit      148 μs
// 0    X    1    0    11 bit      276 μs
// 0    X    1    1    12 bit      532 μs
// 1    0    0    0    12 bit      532 μs
// 1    0    0    1    2 samples   1.06 ms
// 1    0    1    0    4 samples   2.13 ms
// 1    0    1    1    8 samples   4.26 ms
// 1    1    0    0    16 samples  8.51 ms
// 1    1    0    1    32 samples  17.02 ms
// 1    1    1    0    64 samples  34.05 ms
// 1    1    1    1    128 samples 68.10 ms
ina219_adc_res_t ina219_get_shunt_adc(ina219_t *self);
code_t ina219_set_shunt_adc(ina219_t *self, ina219_adc_res_t sadc);
// MODE: Operating Mode
// Bits 0–2 Selects continuous, triggered, or power-down mode of operation. These bits default to continuous shunt and bus
// measurement mode. The mode settings are shown in Table 6.
// MODE3    MODE2   MODE1   MODE
// 0        0       0       Power-down
// 0        0       1       Shunt voltage, triggered
// 0        1       0       Bus voltage, triggered
// 0        1       1       Shunt and bus, triggered
// 1        0       0       ADC off (disabled)
// 1        0       1       Shunt voltage, continuous
// 1        1       0       Bus voltage, continuous
// 1        1       1       Shunt and bus, continuous
ina219_mode_t ina219_get_mode(ina219_t *self);
code_t ina219_set_mode(ina219_t *self, ina219_mode_t mode);
// 8.6.3.1 Shunt Voltage Register (address = 01h)
// The Shunt Voltage register stores the current shunt voltage reading, VSHUNT. Shunt Voltage register bits are
// shifted according to the PGA setting selected in the Configuration register (00h). When multiple sign bits are
// present, they will all be the same value. Negative numbers are represented in 2's complement format. Generate
// the 2's complement of a negative number by complementing the absolute value binary number and adding 1.
// Extend the sign, denoting a negative number by setting the MSB = 1. Extend the sign to any additional sign bits
// to form the 16-bit word.
// Example: For a value of VSHUNT = –320 mV:
//   1. Take the absolute value (include accuracy to 0.01 mV) → 320.00
//   2. Translate this number to a whole decimal number → 32000
//   3. Convert it to binary → 111 1101 0000 0000
//   4. Complement the binary result : 000 0010 1111 1111
//   5. Add 1 to the Complement to create the Two’s Complement formatted result → 000 0011 0000 0000
//   6. Extend the sign and create the 16-bit word: 1000 0011 0000 0000 = 8300h (Remember to extend the sign to
//      all sign-bits, as necessary based on the PGA setting.)
//
// At PGA = /8, full-scale range = ±320 mV (decimal = 32000). For VSHUNT = +320 mV, Value = 7D00h; For VSHUNT
// = –320 mV, Value = 8300h; and LSB = 10µV.
// 15    14    13    12    11    10   9     8     7     6     5     4     3     2     1     0
// SD14_ SD13_ SD12_ SD11_ SD10_ SIGN SD9_8 SD8_8 SD7_8 SD6_8 SD5_8 SD4_8 SD3_8 SD2_8 SD1_8 SD0_8
//
// At PGA = /4, full-scale range = ±160 mV (decimal = 16000). For VSHUNT = +160 mV, Value = 3E80h; For VSHUNT
// = –160 mV, Value = C180h; and LSB = 10µV.
// Figure 21. Shunt Voltage Register at PGA = /4
// 15    14    13    12    11   10   9     8     7     6     5     4     3     2     1     0
// SD13_ SD12_ SD11_ SD10_ SIGN SIGN SD9_4 SD8_4 SD7_4 SD6_4 SD5_4 SD4_4 SD3_4 SD2_4 SD1_4 SD0_4 
//
// At PGA = /2, full-scale range = ±80 mV (decimal = 8000). For VSHUNT = +80 mV, Value = 1F40h; For VSHUNT =
// –80 mV; Value = E0C0h; and LSB = 10µV.
// Figure 22. Shunt Voltage Register at PGA = /2
// 15    14    13    12   11   10   9     8     7     6     5     4     3     2     1     0
// SD12_ SD11_ SD10_ SIGN SIGN SIGN SD9_2 SD8_2 SD7_2 SD6_2 SD5_2 SD4_2 SD3_2 SD2_2 SD1_2 SD0_2 
//
// At PGA = /1, full-scale range = ±40 mV (decimal = 4000). For VSHUNT = +40 mV, Value = 0FA0h; For VSHUNT =
// –40 mV, Value = F060h; and LSB = 10µV.
// Figure 23. Shunt Voltage Register at PGA = /1
// 15    14    13   12   11   10   9     8     7     6     5     4     3     2     1     0
// SD11_ SD10_ SIGN SIGN SIGN SIGN SD9_1 SD8_1 SD7_1 SD6_1 SD5_1 SD4_1 SD3_1 SD2_1 SD1_1 SD0_1
float ina219_get_shunt_voltage(ina219_t *self, si_factor_t volt_factor);
float ina219_get_bus_voltage(ina219_t *self, si_factor_t volt_factor);
float ina219_get_load_voltage(ina219_t *self, si_factor_t volt_factor);
// After programming the Calibration Register, the value expected in the Current Register (04h) can be calculated
// by multiplying the Shunt Voltage register contents by the Calibration Register and then dividing by 4096 as
// shown in Equation 4. To obtain a value in amperes the Current register value is multiplied by the programmed
// Current_LSB.
// CurrentRegister = (ShuntVoltageRegister × CalibrationRegister) / 4096
float ina219_get_current(ina219_t *self, si_factor_t afactor);
// The value expected in the Power register (03h) can be calculated by multiplying the Current register value by the
// Bus Voltage register value and then dividing by 5000 as shown in Equation 5. Power Register content is
// multiplied by Power LSB which is 20 times the Current_LSB for a power value in watts.
// PowerRegister = (CurrentRegister * BusVoltageRegister) / 5000
float ina219_get_power(ina219_t *self, si_factor_t watt_factor);
bool ina219_config_reg_is_empty(ina219_config_reg_t config_reg);
ina219_config_reg_t ina219_config_to_reg(ina219_config_t *config);
ina219_config_t ina219_reg_to_config(ina219_config_reg_t reg);



// 8.5.6 Writing to and Reading from the INA219
// Accessing a particular register on the INA219 is accomplished by writing the appropriate value to the register
// pointer. Refer to Table 2 for a complete list of registers and corresponding addresses. The value for the register
// pointer as shown in Figure 18 is the first byte transferred after the slave address byte with the R/W bit LOW.
// Every write operation to the INA219 requires a value for the register pointer.
//
// Writing to a register begins with the first byte transmitted by the master. This byte is the slave address, with the
// R/W bit LOW. The INA219 then acknowledges receipt of a valid address. The next byte transmitted by the
// master is the address of the register to which data will be written. This register address value updates the
// register pointer to the desired register. The next two bytes are written to the register addressed by the register
// pointer. The INA219 acknowledges receipt of each data byte. The master may terminate data transfer by
// generating a START or STOP condition.
//
// When reading from the INA219, the last value stored in the register pointer by a write operation determines
// which register is read during a read operation. To change the register pointer for a read operation, a new value
// must be written to the register pointer. This write is accomplished by issuing a slave address byte with the R/W
// bit LOW, followed by the register pointer byte. No additional data are required. The master then generates a
// START condition and sends the slave address byte with the R/W bit HIGH to initiate the read command. The
// next byte is transmitted by the slave and is the most significant byte of the register indicated by the register
// pointer. This byte is followed by an Acknowledge from the master; then the slave transmits the least significant
// byte. The master acknowledges receipt of the data byte. The master may terminate data transfer by generating a
// Not-Acknowledge after receiving any data byte, or generating a START or STOP condition. If repeated reads
// from the same register are desired, it is not necessary to continually send the register pointer bytes; the INA219
// retains the register pointer value until it is changed by the next write operation.
//
// Figure 15 and Figure 16 show write and read operation timing diagrams, respectively. Note that register bytes
// are sent most-significant byte first, followed by the least significant byte. Figure 17 shows the timing diagram for
// the SMBus Alert response operation. Figure 18 shows a typical register pointer configuration.

#endif