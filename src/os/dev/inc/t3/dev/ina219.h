#pragma once


#include "t3/core.h"
#include "t3/io/i2c.h"


typedef uint16_t ina219_config_t;

#define INA219_CONFIG_DEFAULT     0b0011100110011111

#define INA219_CONFIG_RST_MASK    0b1000000000000000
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

typedef enum {
    INA219_PGA_40MV = 0x00, // 40mV range, gain = 1, 15-bit resolution
    INA219_PGA_80MV = 0x0f, // 80mV range, gain /= 2, 15-bit resolution
    INA219_PGA_160MV = 0xf0, // 160mV range, gain /= 4, 15-bit resolution
    INA219_PGA_320MV = 0xff, // 320mV range, gain /= 8, 15-bit resolution (default)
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
    i2c_dev_t dev;
    float max_current;
    ina219_config_t config_reg;
    ina219_reg_t last_reg;
} ina219_t;


void ina219_init(ina219_t *self, i2c_t *i2c, i2c_addr_t addr, float max_current);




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