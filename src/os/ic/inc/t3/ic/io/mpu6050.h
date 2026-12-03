// https://github.com/libdriver/mpu6050/blob/main/src/driver_mpu6050.h

/**
 * Copyright (c) 2015 - present LibDriver All rights reserved
 * 
 * The MIT License (MIT)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE. 
 *
 * @file      driver_mpu6050.h
 * @brief     driver mpu6050 header file
 * @version   1.0.0
 * @author    Shifeng Li
 * @date      2022-06-30
 *
 * <h3>history</h3>
 * <table>
 * <tr><th>Date        <th>Version  <th>Author      <th>Description
 * <tr><td>2022/06/30  <td>1.0      <td>Shifeng Li  <td>first upload
 * </table>
 */

#ifndef DRIVER_MPU6050_H
#define DRIVER_MPU6050_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/io/i2c.h"


#if OS_CAPS(IC_IO_MPU6050)

#ifdef __cplusplus
extern "C"{
#endif

/**
 * @defgroup mpu6050_driver mpu6050 driver function
 * @brief    mpu6050 driver modules
 * @{
 */

/**
 * @addtogroup mpu6050_basic_driver
 * @{
 */

/**
 * @brief mpu6050 address enumeration definition
 */
typedef enum  
{
    MPU6050_ADDRESS_AD0_LOW  = 0xD0,        /**< AD0 pin set LOW */
    MPU6050_ADDRESS_AD0_HIGH = 0xD2,        /**< AD0 pin set HIGH */
} mpu6050_address_t;

/**
 * @brief mpu6050 wake up frequency enumeration definition
 */
typedef enum  
{
    MPU6050_WAKE_UP_FREQUENCY_1P25_HZ = 0x00,        /**< 1.25Hz */
    MPU6050_WAKE_UP_FREQUENCY_5_HZ    = 0x01,        /**< 5Hz */
    MPU6050_WAKE_UP_FREQUENCY_20_HZ   = 0x02,        /**< 20Hz */
    MPU6050_WAKE_UP_FREQUENCY_40_HZ   = 0x03,        /**< 40Hz */
} mpu6050_wake_up_frequency_t;

/**
 * @brief mpu6050 bool enumeration definition
 */
typedef enum  
{
    MPU6050_BOOL_FALSE = 0x00,        /**< disable function */
    MPU6050_BOOL_TRUE  = 0x01,        /**< enable function */
} mpu6050_bool_t;

/**
 * @brief mpu6050 source enumeration definition
 */
typedef enum  
{
    MPU6050_SOURCE_ACC_X  = 0x05,        /**< accelerometer x */
    MPU6050_SOURCE_ACC_Y  = 0x04,        /**< accelerometer y */
    MPU6050_SOURCE_ACC_Z  = 0x03,        /**< accelerometer z */
    MPU6050_SOURCE_GYRO_X = 0x02,        /**< gyroscope x */
    MPU6050_SOURCE_GYRO_Y = 0x01,        /**< gyroscope y */
    MPU6050_SOURCE_GYRO_Z = 0x00,        /**< gyroscope z */
} mpu6050_source_t;

/**
 * @brief mpu6050 clock source enumeration definition
 */
typedef enum  
{
    MPU6050_CLOCK_SOURCE_INTERNAL_8MHZ      = 0x00,        /**< internal 8MHz */
    MPU6050_CLOCK_SOURCE_PLL_X_GYRO         = 0x01,        /**< pll with x axis gyroscope reference */
    MPU6050_CLOCK_SOURCE_PLL_Y_GYRO         = 0x02,        /**< pll with y axis gyroscope reference */
    MPU6050_CLOCK_SOURCE_PLL_Z_GYRO         = 0x03,        /**< pll with z axis gyroscope reference */
    MPU6050_CLOCK_SOURCE_PLL_EXT_32P768_KHZ = 0x04,        /**< pll extern 32.768 KHz */
    MPU6050_CLOCK_SOURCE_PLL_EXT_19P2_MHZ   = 0x05,        /**< pll extern 19.2 MHz */
    MPU6050_CLOCK_SOURCE_STOP_CLOCK         = 0x07,        /**< stop the clock */
} mpu6050_clock_source_t;

/**
 * @brief mpu6050 signal path reset enumeration definition
 */
typedef enum  
{
    MPU6050_SIGNAL_PATH_RESET_TEMP  = 0x00,        /**< temperature sensor analog and digital signal paths */
    MPU6050_SIGNAL_PATH_RESET_ACCEL = 0x01,        /**< accelerometer analog and digital signal paths */
    MPU6050_SIGNAL_PATH_RESET_GYRO  = 0x02,        /**< gyroscope analog and digital signal paths */
} mpu6050_signal_path_reset_t;

/**
 * @brief mpu6050 extern sync enumeration definition
 */
typedef enum  
{
    MPU6050_EXTERN_SYNC_INPUT_DISABLED = 0x00,        /**< input disabled */
    MPU6050_EXTERN_SYNC_TEMP_OUT_L     = 0x01,        /**< temp out low */
    MPU6050_EXTERN_SYNC_GYRO_XOUT_L    = 0x02,        /**< gyro xout low */
    MPU6050_EXTERN_SYNC_GYRO_YOUT_L    = 0x03,        /**< gyro yout low */
    MPU6050_EXTERN_SYNC_GYRO_ZOUT_L    = 0x04,        /**< gyro zout low */
    MPU6050_EXTERN_SYNC_ACCEL_XOUT_L   = 0x05,        /**< accel xout low */
    MPU6050_EXTERN_SYNC_ACCEL_YOUT_L   = 0x06,        /**< accel yout low */
    MPU6050_EXTERN_SYNC_ACCEL_ZOUT_L   = 0x07,        /**< accel zout low */
} mpu6050_extern_sync_t;

/**
 * @brief mpu6050 low pass filter enumeration definition
 */
typedef enum                                 /**<           accelerometer                     gyroscope             */
{                                            /**< bandwidth(Hz) fs(KHz) delay(ms)   bandwidth(Hz) fs(KHz) delay(ms) */
    MPU6050_LOW_PASS_FILTER_0 = 0x00,        /**<      260         1         0          256          8      0.98    */
    MPU6050_LOW_PASS_FILTER_1 = 0x01,        /**<      184         1       2.0          188          1       1.9    */
    MPU6050_LOW_PASS_FILTER_2 = 0x02,        /**<       94         1       3.0           98          1       2.8    */
    MPU6050_LOW_PASS_FILTER_3 = 0x03,        /**<       44         1       4.9           42          1       4.8    */
    MPU6050_LOW_PASS_FILTER_4 = 0x04,        /**<       21         1       8.5           20          1       8.3    */
    MPU6050_LOW_PASS_FILTER_5 = 0x05,        /**<       10         1      13.8           10          1      13.4    */
    MPU6050_LOW_PASS_FILTER_6 = 0x06,        /**<        5         1      19.0            5          1      18.6    */
} mpu6050_low_pass_filter_t;

/**
 * @brief mpu6050 axis enumeration definition
 */
typedef enum  
{
    MPU6050_AXIS_Z = 0x05,        /**< z */
    MPU6050_AXIS_Y = 0x06,        /**< y */
    MPU6050_AXIS_X = 0x07,        /**< x */
} mpu6050_axis_t;

/**
 * @brief mpu6050 gyroscope range enumeration definition
 */
typedef enum  
{
    MPU6050_GYROSCOPE_RANGE_250DPS  = 0x00,        /**< ±250 dps */
    MPU6050_GYROSCOPE_RANGE_500DPS  = 0x01,        /**< ±500 dps */
    MPU6050_GYROSCOPE_RANGE_1000DPS = 0x02,        /**< ±1000 dps */
    MPU6050_GYROSCOPE_RANGE_2000DPS = 0x03,        /**< ±2000 dps */
} mpu6050_gyroscope_range_t;

/**
 * @brief mpu6050 accelerometer range enumeration definition
 */
typedef enum  
{
    MPU6050_ACCELEROMETER_RANGE_2G  = 0x00,        /**< ±2 g */
    MPU6050_ACCELEROMETER_RANGE_4G  = 0x01,        /**< ±4 g */
    MPU6050_ACCELEROMETER_RANGE_8G  = 0x02,        /**< ±8 g */
    MPU6050_ACCELEROMETER_RANGE_16G = 0x03,        /**< ±16 g */
} mpu6050_accelerometer_range_t;

/**
 * @brief mpu6050 fifo enumeration definition
 */
typedef enum  
{
    MPU6050_FIFO_TEMP   = 0x07,        /**< temperature */
    MPU6050_FIFO_XG     = 0x06,        /**< gyroscope x */
    MPU6050_FIFO_YG     = 0x05,        /**< gyroscope y */
    MPU6050_FIFO_ZG     = 0x04,        /**< gyroscope z */
    MPU6050_FIFO_ACCEL  = 0x03,        /**< accelerometer */
} mpu6050_fifo_t;

/**
 * @brief mpu6050 pin level enumeration definition
 */
typedef enum  
{
    MPU6050_PIN_LEVEL_HIGH = 0x00,        /**< active low */
    MPU6050_PIN_LEVEL_LOW  = 0x01,        /**< active high */
} mpu6050_pin_level_t;

/**
 * @brief mpu6050 pin type enumeration definition
 */
typedef enum  
{
    MPU6050_PIN_TYPE_PUSH_PULL  = 0x00,        /**< push pull */
    MPU6050_PIN_TYPE_OPEN_DRAIN = 0x01,        /**< open drain */
} mpu6050_pin_type_t;

/**
 * @brief mpu6050 interrupt enumeration definition
 */
typedef enum  
{
    MPU6050_INTERRUPT_MOTION        = 6,        /**< motion */
    MPU6050_INTERRUPT_FIFO_OVERFLOW = 4,        /**< fifo overflow */
    MPU6050_INTERRUPT_I2C_MAST      = 3,        /**< i2c master */
    MPU6050_INTERRUPT_DMP           = 1,        /**< dmp */
    MPU6050_INTERRUPT_DATA_READY    = 0,        /**< data ready */
} mpu6050_interrupt_t;

/**
 * @brief mpu6050 iic slave enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_SLAVE_0 = 0x00,        /**< slave0 */
    MPU6050_IIC_SLAVE_1 = 0x01,        /**< slave1 */
    MPU6050_IIC_SLAVE_2 = 0x02,        /**< slave2 */
    MPU6050_IIC_SLAVE_3 = 0x03,        /**< slave3 */
    MPU6050_IIC_SLAVE_4 = 0x04,        /**< slave4 */
} mpu6050_iic_slave_t;

/**
 * @brief mpu6050 iic clock enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_CLOCK_348_KHZ = 0x00,        /**< 348 kHz */
    MPU6050_IIC_CLOCK_333_KHZ = 0x01,        /**< 333 kHz */
    MPU6050_IIC_CLOCK_320_KHZ = 0x02,        /**< 320 kHz */
    MPU6050_IIC_CLOCK_308_KHZ = 0x03,        /**< 308 kHz */
    MPU6050_IIC_CLOCK_296_KHZ = 0x04,        /**< 296 kHz */
    MPU6050_IIC_CLOCK_286_KHZ = 0x05,        /**< 286 kHz */
    MPU6050_IIC_CLOCK_276_KHZ = 0x06,        /**< 276 kHz */
    MPU6050_IIC_CLOCK_267_KHZ = 0x07,        /**< 267 kHz */
    MPU6050_IIC_CLOCK_258_KHZ = 0x08,        /**< 258 kHz */
    MPU6050_IIC_CLOCK_500_KHZ = 0x09,        /**< 500 kHz */
    MPU6050_IIC_CLOCK_471_KHZ = 0x0A,        /**< 471 kHz */
    MPU6050_IIC_CLOCK_444_KHZ = 0x0B,        /**< 444 kHz */
    MPU6050_IIC_CLOCK_421_KHZ = 0x0C,        /**< 421 kHz */
    MPU6050_IIC_CLOCK_400_KHZ = 0x0D,        /**< 400 kHz */
    MPU6050_IIC_CLOCK_381_KHZ = 0x0E,        /**< 381 kHz */
    MPU6050_IIC_CLOCK_364_KHZ = 0x0F,        /**< 364 kHz */
} mpu6050_iic_clock_t;

/**
 * @brief mpu6050 iic read mode enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_READ_MODE_RESTART        = 0x00,        /**< restart */
    MPU6050_IIC_READ_MODE_STOP_AND_START = 0x01,        /**< stop and start */
} mpu6050_iic_read_mode_t;

/**
 * @brief mpu6050 iic mode enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_MODE_WRITE = 0x00,        /**< write */
    MPU6050_IIC_MODE_READ  = 0x01,        /**< read */
} mpu6050_iic_mode_t;

/**
 * @brief mpu6050 iic transaction mode enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_TRANSACTION_MODE_DATA     = 0x00,        /**< data only */
    MPU6050_IIC_TRANSACTION_MODE_REG_DATA = 0x01,        /**< write a register address prior to reading or writing data */
} mpu6050_iic_transaction_mode_t;

/**
 * @brief mpu6050 iic4 transaction mode enumeration definition
 */
typedef enum  
{
    MPU6050_IIC4_TRANSACTION_MODE_DATA = 0x00,        /**< data only */
    MPU6050_IIC4_TRANSACTION_MODE_REG  = 0x01,        /**< register only */
} mpu6050_iic4_transaction_mode_t;

/**
 * @brief mpu6050 iic group order enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_GROUP_ORDER_EVEN = 0x00,        /**< when cleared to 0, bytes from register addresses 0 and 1, 2 and 3, 
                                                     etc (even, then odd register addresses) are paired to form a word. */
    MPU6050_IIC_GROUP_ORDER_ODD  = 0x01,        /**< when set to 1, bytes from register addresses are paired 1 and 2, 3 and 4, 
                                                     etc. (odd, then even register addresses) are paired to form a word. */
} mpu6050_iic_group_order_t;

/**
 * @brief mpu6050 iic status enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_STATUS_PASS_THROUGH  = 0x80,        /**< pass through */
    MPU6050_IIC_STATUS_IIC_SLV4_DONE = 0x40,        /**< slave4 done */
    MPU6050_IIC_STATUS_IIC_LOST_ARB  = 0x20,        /**< lost arbitration */
    MPU6050_IIC_STATUS_IIC_SLV4_NACK = 0x10,        /**< slave4 nack */
    MPU6050_IIC_STATUS_IIC_SLV3_NACK = 0x08,        /**< slave3 nack */
    MPU6050_IIC_STATUS_IIC_SLV2_NACK = 0x04,        /**< slave2 nack */
    MPU6050_IIC_STATUS_IIC_SLV1_NACK = 0x02,        /**< slave1 nack */
    MPU6050_IIC_STATUS_IIC_SLV0_NACK = 0x01,        /**< slave0 nack */
} mpu6050_iic_status_t;

/**
 * @brief mpu6050 iic delay enumeration definition
 */
typedef enum  
{
    MPU6050_IIC_DELAY_ES_SHADOW = 7,        /**< delays shadowing of external sensor data until 
                                                 all data has been received */
    MPU6050_IIC_DELAY_SLAVE_4   = 4,        /**< slave 4 */
    MPU6050_IIC_DELAY_SLAVE_3   = 3,        /**< slave 3 */
    MPU6050_IIC_DELAY_SLAVE_2   = 2,        /**< slave 2 */
    MPU6050_IIC_DELAY_SLAVE_1   = 1,        /**< slave 1 */
    MPU6050_IIC_DELAY_SLAVE_0   = 0,        /**< slave 0 */
} mpu6050_iic_delay_t;

/**
 * @}
 */

/**
 * @addtogroup mpu6050_dmp_driver
 * @{
 */

/**
 * @brief mpu6050 dmp interrupt mode enumeration definition
 */
typedef enum  
{
    MPU6050_DMP_INTERRUPT_MODE_CONTINUOUS = 0x00,        /**< continuous mode */
    MPU6050_DMP_INTERRUPT_MODE_GESTURE    = 0x01,        /**< gesture mode */
} mpu6050_dmp_interrupt_mode_t;

/**
 * @brief mpu6050 dmp feature enumeration definition
 */
typedef enum  
{
    MPU6050_DMP_FEATURE_TAP            = 0x001,        /**< feature tap */
    MPU6050_DMP_FEATURE_ORIENT         = 0x002,        /**< feature orient */
    MPU6050_DMP_FEATURE_3X_QUAT        = 0x004,        /**< feature 3x quat */
    MPU6050_DMP_FEATURE_PEDOMETER      = 0x008,        /**< feature pedometer */
    MPU6050_DMP_FEATURE_6X_QUAT        = 0x010,        /**< feature 6x quat */
    MPU6050_DMP_FEATURE_GYRO_CAL       = 0x020,        /**< feature gyro cal */
    MPU6050_DMP_FEATURE_SEND_RAW_ACCEL = 0x040,        /**< feature send raw accel */
    MPU6050_DMP_FEATURE_SEND_RAW_GYRO  = 0x080,        /**< feature send raw gyro */
    MPU6050_DMP_FEATURE_SEND_CAL_GYRO  = 0x100,        /**< feature send cal gyro */
} mpu6050_dmp_feature_t;

/**
 * @brief mpu6050 dmp tap enumeration definition
 */
typedef enum  
{
    MPU6050_DMP_TAP_X_UP   = 0x01,        /**< tap x up */
    MPU6050_DMP_TAP_X_DOWN = 0x02,        /**< tap x down */
    MPU6050_DMP_TAP_Y_UP   = 0x03,        /**< tap y up */
    MPU6050_DMP_TAP_Y_DOWN = 0x04,        /**< tap y down */
    MPU6050_DMP_TAP_Z_UP   = 0x05,        /**< tap z up */
    MPU6050_DMP_TAP_Z_DOWN = 0x06,        /**< tap z down */
} mpu6050_dmp_tap_t;

/**
 * @brief mpu6050 dmp orient enumeration definition
 */
typedef enum  
{
    MPU6050_DMP_ORIENT_PORTRAIT          = 0x00,        /**< portrait */
    MPU6050_DMP_ORIENT_LANDSCAPE         = 0x01,        /**< landscape */
    MPU6050_DMP_ORIENT_REVERSE_PORTRAIT  = 0x02,        /**< reverse portrait */
    MPU6050_DMP_ORIENT_REVERSE_LANDSCAPE = 0x03,        /**< reverse landscape */
} mpu6050_dmp_orient_t;

typedef struct {
    uint8_t direction;
    uint8_t count;
} mpu6050_dmp_tap_event_args_t;

/**
 * @}
 */

/**
 * @addtogroup mpu6050_basic_driver
 * @{
 */

/**
 * @brief mpu6050 self structure definition
 */
typedef struct mpu6050_handle_s
{
    uint8_t iic_addr;                                                                   /**< iic device address */
#if OS_CAPS(CORE_EVENTS)
    event_t on_receive;
    event_t on_dmp_tap;
    event_t on_dmp_orient;
#else
    void (*receive_callback)(uint8_t type);                                             /**< point to a receive_callback function address */
    void (*dmp_tap_callback)(uint8_t count, uint8_t direction);                         /**< point to a dmp_tap_callback function address */
    void (*dmp_orient_callback)(uint8_t orientation);   
#endif
    bool inited;                                                                     /**< inited flag */
    bool dmp_inited;                                                                 /**< dmp inited flag */
    uint16_t orient;                                                                    /**< orient */
    uint16_t mask;                                                                      /**< mask */
    uint8_t buf[1024];                                                                  /**< inner buffer */
    // the chip as a device on its I2C bus
    i2c_slave_t *i2c_slave;
} mpu6050_t;

typedef struct {
    // the bus the chip is on. it has to be active as a master already. only needed
    // when i2c_slave is NULL or not initialized yet.
    i2c_bus_t *i2c_bus;
    // optional: storage for the chip as a device on the bus, or one that is set up already
    i2c_slave_t *i2c_slave;
    mpu6050_address_t addr_pin;
    mpu6050_clock_source_t clock_source; /**< clock source */
    uint8_t sample_rate_divider;
    mpu6050_wake_up_frequency_t wake_up_frequency; /**< wake up frequency */
    mpu6050_low_pass_filter_t lpf;
    mpu6050_accelerometer_range_t accel_range;
    mpu6050_gyroscope_range_t gyro_range;
    mpu6050_dmp_interrupt_mode_t dmp_interrupt_mode; /**< dmp interrupt mode */
    mpu6050_dmp_feature_t dmp_features_enabled;
    bool dmp_enabled; /**< dmp enabled */
    bool temp_enabled; /**< temperature enabled */
    bool standby_enabled;
    bool cycle_wake_up_enabled;
    bool fifo_enabled;
#if OS_CAPS(CORE_EVENTS)
    event_handler_t on_receive;
    event_handler_t on_dmp_tap;
    event_handler_t on_dmp_orient;
#else
    void (*on_receive)(uint8_t type);                                             /**< point to a receive_callback function address */
    void (*on_dmp_tap)(uint8_t count, uint8_t direction);                         /**< point to a dmp_tap_callback function address */
    void (*on_dmp_orient)(uint8_t orientation);   
#endif
} mpu6050_config_t;
#define MPU6050_CONFIG_DEFAULT \
    .i2c_bus = NULL, \
    .i2c_slave = NULL, \
    .addr_pin = MPU6050_ADDRESS_AD0_LOW, \
    .clock_source = MPU6050_CLOCK_SOURCE_PLL_X_GYRO, \
    .sample_rate_divider = 0, \
    .wake_up_frequency = MPU6050_WAKE_UP_FREQUENCY_1P25_HZ, \
    .lpf = MPU6050_LOW_PASS_FILTER_0, \
    .accel_range = MPU6050_ACCELEROMETER_RANGE_2G, \
    .gyro_range = MPU6050_GYROSCOPE_RANGE_250DPS, \
    .dmp_interrupt_mode = MPU6050_DMP_INTERRUPT_MODE_CONTINUOUS, \
    .dmp_features_enabled = 0, \
    .dmp_enabled = false, \
    .temp_enabled = false, \
    .standby_enabled = false, \
    .cycle_wake_up_enabled = false, \
    .fifo_enabled = false, \
    .on_receive = NULL, \
    .on_dmp_tap = NULL, \
    .on_dmp_orient = NULL
#define MPU6050_CONFIG(...) CONFIG(mpu6050_config_t, MPU6050_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


/**
 * @brief mpu6050 information structure definition
 */
typedef struct mpu6050_info_s
{
    char chip_name[32];                /**< chip name */
    char manufacturer_name[32];        /**< manufacturer name */
    char interface[8];                 /**< chip interface name */
    float supply_voltage_min_v;        /**< chip min supply voltage */
    float supply_voltage_max_v;        /**< chip max supply voltage */
    float max_current_ma;              /**< chip max current */
    float temperature_min;             /**< chip min operating temperature */
    float temperature_max;             /**< chip max operating temperature */
    uint32_t driver_version;           /**< driver version */
} mpu6050_info_t;

/**
 * @}
 */

/**
 * @defgroup mpu6050_link_driver mpu6050 link driver function
 * @brief    mpu6050 link driver modules
 * @ingroup  mpu6050_driver
 * @{
 */

/**
 * @brief     initialize mpu6050_t structure
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] STRUCTURE mpu6050_t
 * @note      none
 */
#define DRIVER_MPU6050_LINK_INIT(self, STRUCTURE)         memset(self, 0, sizeof(STRUCTURE))

/**
 * @brief     link iic_init function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to an iic_init function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_IIC_INIT(self, FUC)           (self)->iic_init = FUC

/**
 * @brief     link iic_deinit function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to an iic_deinit function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_IIC_DEINIT(self, FUC)         (self)->iic_deinit = FUC

/**
 * @brief     link iic_read function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to an iic_read function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_IIC_READ(self, FUC)           (self)->iic_read = FUC

/**
 * @brief     link iic_write function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to an iic_write function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_IIC_WRITE(self, FUC)          (self)->iic_write = FUC

/**
 * @brief     link delay_ms function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to a delay_ms function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_DELAY_MS(self, FUC)           (self)->delay_ms = FUC

/**
 * @brief     link debug_print function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to a debug_print function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_DEBUG_PRINT(self, FUC)        (self)->debug_print = FUC

/**
 * @brief     link receive_callback function
 * @param[in] self pointer to an mpu6050 self structure
 * @param[in] FUC pointer to a receive_callback function address
 * @note      none
 */
#define DRIVER_MPU6050_LINK_RECEIVE_CALLBACK(self, FUC)   (self)->receive_callback = FUC

/**
 * @}
 */

/**
 * @defgroup mpu6050_basic_driver mpu6050 basic driver function
 * @brief    mpu6050 basic driver modules
 * @ingroup  mpu6050_driver
 * @{
 */

/**
 * @brief      get the chip's information
 * @param[out] *info pointer to an mpu6050 info structure
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 * @note       none
 */
uint8_t mpu6050_info(mpu6050_info_t *info);

/**
 * @brief     set the chip address pin
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] addr_pin chip address pin
 * @return    status code
 *            - 0 success
 *            - 2 self is NULL
 * @note      none
 */
uint8_t mpu6050_set_addr_pin(mpu6050_t *self, mpu6050_address_t addr_pin);

/**
 * @brief      get the chip address pin
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *addr_pin pointer to a chip address pin buffer
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 * @note       none
 */
uint8_t mpu6050_get_addr_pin(mpu6050_t *self, mpu6050_address_t *addr_pin);

/**
 * @brief     irq handler
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 run failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_irq_handler(mpu6050_t *self);

/**
 * @brief     initialize the chip
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 iic initialization failed
 *            - 2 self is NULL
 *            - 3 linked functions is NULL
 *            - 4 reset failed
 *            - 5 id is invalid
 * @note      none
 */
code_t mpu6050_init(mpu6050_t *self, mpu6050_config_t *config);

/**
 * @brief     close the chip
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 iic deinit failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 enter sleep mode failed
 * @note      none
 */
code_t mpu6050_dispose(mpu6050_t *self);

/**
 * @brief         read the data
 * @param[in]     *self pointer to an mpu6050 self structure
 * @param[out]    **accel_raw pointer to an accel raw data buffer
 * @param[out]    **accel_g pointer to a converted accel data buffer
 * @param[out]    **gyro_raw pointer to a gyro raw data buffer
 * @param[out]    **gyro_dps pointer to a converted gyro data buffer
 * @param[in,out] *len pointer to a length buffer
 * @return        status code
 *                - 0 success
 *                - 1 read failed
 *                - 2 self is NULL
 *                - 3 self is not initialized
 *                - 4 length is zero
 *                - 5 dmp is running
 *                - 6 fifo conf is error
 * @note          none
 */
uint8_t mpu6050_read(mpu6050_t *self, int16_t (*accel_raw)[3], float (*accel_g)[3],
                     int16_t (*gyro_raw)[3], float (*gyro_dps)[3], uint16_t *len);

/**
 * @brief      read the temperature
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *raw pointer to raw data buffer
 * @param[out] *degrees pointer to a converted degrees data buffer
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_read_temperature(mpu6050_t *self, int16_t (*raw), float *degrees);

/**
 * @brief     enable or disable fifo
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set fifo failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_fifo(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the fifo status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fifo failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fifo(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     force reset the fifo
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 force fifo reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_force_fifo_reset(mpu6050_t *self);

/**
 * @brief     enable or disable the iic master mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic master failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_master(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic master status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic master failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_master(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     reset the fifo
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 fifo reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_fifo_reset(mpu6050_t *self);

/**
 * @brief      get the fifo reset status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fifo reset failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fifo_reset(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     reset the iic master controller
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 iic master reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_iic_master_reset(mpu6050_t *self);

/**
 * @brief      get the iic master reset status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic master reset failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_master_reset(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     reset all sensors
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 sensor reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_sensor_reset(mpu6050_t *self);

/**
 * @brief      get the sensor reset status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get sensor reset failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_sensor_reset(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     reset the chip
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 device reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_device_reset(mpu6050_t *self);

/**
 * @brief      get the device reset status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get device reset failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_device_reset(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     set the chip clock source
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] clock_source chip main clock source
 * @return    status code
 *            - 0 success
 *            - 1 set clock source failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_clock_source(mpu6050_t *self, mpu6050_clock_source_t clock_source);

/**
 * @brief      get the chip clock source
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *clock_source pointer to a clock source buffer
 * @return     status code
 *             - 0 success
 *             - 1 get clock source failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_clock_source(mpu6050_t *self, mpu6050_clock_source_t *clock_source);

/**
 * @brief     enable or disable the temperature sensor 
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set temperature sensor failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_temperature_sensor(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the temperature sensor status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get temperature sensor failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_temperature_sensor(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the cycle wake up mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set cycle wake up failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_cycle_wake_up(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the cycle wake up mode status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get cycle wake up failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_cycle_wake_up(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the sleep mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set sleep failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_sleep(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the sleep status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get sleep failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_sleep(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     set source into standby mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] source input source
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set standby mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_standby_mode(mpu6050_t *self, mpu6050_source_t source, mpu6050_bool_t enable);

/**
 * @brief      get the source mode
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  source input source
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get standby mode failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_standby_mode(mpu6050_t *self, mpu6050_source_t source, mpu6050_bool_t *enable);

/**
 * @brief     set the wake up frequency
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] frequency wake up frequency
 * @return    status code
 *            - 0 success
 *            - 1 set wake up frequency failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_wake_up_frequency(mpu6050_t *self, mpu6050_wake_up_frequency_t frequency);

/**
 * @brief      get the wake up frequency
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *frequency pointer to a wake up frequency buffer
 * @return     status code
 *             - 0 success
 *             - 1 get wake up frequency failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_wake_up_frequency(mpu6050_t *self, mpu6050_wake_up_frequency_t *frequency);

/**
 * @brief      get the fifo counter value
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *count pointer to a fifo count buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fifo count failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fifo_count(mpu6050_t *self, uint16_t* count);

/**
 * @brief      fifo read bytes
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *buf pointer to a data buffer
 * @param[in]  len buffer length
 * @return     status code
 *             - 0 success
 *             - 1 fifo read failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_fifo_get(mpu6050_t *self, uint8_t *buf, uint16_t len);

/**
 * @brief     fifo write bytes
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *buf pointer to a data buffer
 * @param[in] len buffer length
 * @return    status code
 *            - 0 success
 *            - 1 fifo write failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_fifo_set(mpu6050_t *self, uint8_t *buf, uint16_t len);

/**
 * @brief     set the signal path reset
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] path signal path
 * @return    status code
 *            - 0 success
 *            - 1 set signal path reset failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_signal_path_reset(mpu6050_t *self, mpu6050_signal_path_reset_t path);

/**
 * @brief     set the sample rate divider
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] d sample rate divider
 * @return    status code
 *            - 0 success
 *            - 1 set sample rate divider failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_sample_rate_divider(mpu6050_t *self, uint8_t d);

/**
 * @brief      get the sample rate divider
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *d pointer to a sample rate divider buffer
 * @return     status code
 *             - 0 success
 *             - 1 get sample rate divider failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_sample_rate_divider(mpu6050_t *self, uint8_t *d);

/**
 * @brief     set the extern sync type
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] sync extern sync type
 * @return    status code
 *            - 0 success
 *            - 1 set extern sync failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_extern_sync(mpu6050_t *self, mpu6050_extern_sync_t sync);

/**
 * @brief      get the extern sync type
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *sync pointer to an extern sync type buffer
 * @return     status code
 *             - 0 success
 *             - 1 get extern sync failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_extern_sync(mpu6050_t *self, mpu6050_extern_sync_t *sync);

/**
 * @brief     set the low pass filter
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] filter low pass filter
 * @return    status code
 *            - 0 success
 *            - 1 set low pass filter failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_low_pass_filter(mpu6050_t *self, mpu6050_low_pass_filter_t filter);

/**
 * @brief      get the low pass filter
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *filter pointer to a low pass filter buffer
 * @return     status code
 *             - 0 success
 *             - 1 get low pass filter failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_low_pass_filter(mpu6050_t *self, mpu6050_low_pass_filter_t *filter);

/**
 * @brief     set the gyroscope test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] axis tested axis
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set gyroscope test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_gyroscope_test(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t enable);

/**
 * @brief      get the gyroscope test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  axis tested axis
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get gyroscope test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_gyroscope_test(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t *enable);

/**
 * @brief     set the gyroscope range
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] range gyroscope range
 * @return    status code
 *            - 0 success
 *            - 1 set gyroscope range failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_gyroscope_range(mpu6050_t *self, mpu6050_gyroscope_range_t range);

/**
 * @brief      get the gyroscope range
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *range pointer to a gyroscope range buffer
 * @return     status code
 *             - 0 success
 *             - 1 get gyroscope range failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_gyroscope_range(mpu6050_t *self, mpu6050_gyroscope_range_t *range);

/**
 * @brief     set the accelerometer test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] axis tested axis
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set accelerometer test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_accelerometer_test(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t enable);

/**
 * @brief      get the accelerometer test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  axis tested axis
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get accelerometer test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_accelerometer_test(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t *enable);

/**
 * @brief     set the accelerometer range
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] range accelerometer range
 * @return    status code
 *            - 0 success
 *            - 1 set accelerometer range failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_accelerometer_range(mpu6050_t *self, mpu6050_accelerometer_range_t range);

/**
 * @brief      get the accelerometer range
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *range pointer to an accelerometer range buffer
 * @return     status code
 *             - 0 success
 *             - 1 get accelerometer range failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_accelerometer_range(mpu6050_t *self, mpu6050_accelerometer_range_t *range);

/**
 * @brief     enable or disable the fifo function
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] fifo fifo type
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set fifo enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_fifo_enable(mpu6050_t *self, mpu6050_fifo_t fifo, mpu6050_bool_t enable);

/**
 * @brief      get the fifo function status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  fifo fifo type
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fifo enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fifo_enable(mpu6050_t *self, mpu6050_fifo_t fifo, mpu6050_bool_t *enable);

/**
 * @brief     set the interrupt level
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] level interrupt level
 * @return    status code
 *            - 0 success
 *            - 1 set interrupt level failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_interrupt_level(mpu6050_t *self, mpu6050_pin_level_t level);

/**
 * @brief      get the interrupt level
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *level pointer to an interrupt level buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt level failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt_level(mpu6050_t *self, mpu6050_pin_level_t *level);

/**
 * @brief     set the interrupt pin type
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] type interrupt pin type
 * @return    status code
 *            - 0 success
 *            - 1 set interrupt pin type failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_interrupt_pin_type(mpu6050_t *self, mpu6050_pin_type_t type);

/**
 * @brief      get the interrupt pin type
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *type pointer to a pin type buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt pin type failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt_pin_type(mpu6050_t *self, mpu6050_pin_type_t *type);

/**
 * @brief     enable or disable the interrupt latch
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set interrupt latch failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_interrupt_latch(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the interrupt latch status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt latch failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt_latch(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the interrupt reading clear
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set interrupt read clear failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_interrupt_read_clear(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the interrupt reading clear status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt read clear failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt_read_clear(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     set the fsync interrupt level
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] level set level
 * @return    status code
 *            - 0 success
 *            - 1 set fsync interrupt level failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_fsync_interrupt_level(mpu6050_t *self, mpu6050_pin_level_t level);

/**
 * @brief      get the fsync interrupt level
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *level pointer to a set level buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fsync interrupt level failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fsync_interrupt_level(mpu6050_t *self, mpu6050_pin_level_t *level);

/**
 * @brief     enable or disable the fsync interrupt
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set fsync interrupt failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_fsync_interrupt(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the fsync interrupt status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get fsync interrupt failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_fsync_interrupt(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the iic bypass
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic bypass failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_bypass(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic bypass status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic bypass failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_bypass(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the interrupt
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] type set interrupt type
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set interrupt failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_interrupt(mpu6050_t *self, mpu6050_interrupt_t type, mpu6050_bool_t enable);

/**
 * @brief      get the interrupt status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  type set interrupt type
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt(mpu6050_t *self, mpu6050_interrupt_t type, mpu6050_bool_t *enable);

/**
 * @brief      get the interrupt status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *status pointer to a status buffer
 * @return     status code
 *             - 0 success
 *             - 1 get interrupt status failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_interrupt_status(mpu6050_t *self, uint8_t *status);

/**
 * @brief     set the gyroscope x test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set gyroscope x test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_gyroscope_x_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the gyroscope x test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get gyroscope x test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_gyroscope_x_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the gyroscope y test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set gyroscope y test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_gyroscope_y_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the gyroscope y test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get gyroscope y test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_gyroscope_y_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the gyroscope z test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set gyroscope z test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_gyroscope_z_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the gyroscope z test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get gyroscope z test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_gyroscope_z_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the accelerometer x test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set accelerometer x test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_accelerometer_x_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the accelerometer x test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get accelerometer x test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_accelerometer_x_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the accelerometer y test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set accelerometer y test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_accelerometer_y_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the accelerometer y test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get accelerometer y test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_accelerometer_y_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the accelerometer z test
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set accelerometer z test failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 data is over 0x1F
 * @note      none
 */
uint8_t mpu6050_set_accelerometer_z_test(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the accelerometer z test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get accelerometer z test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_accelerometer_z_test(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the motion_threshold
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] threshold set threshold
 * @return    status code
 *            - 0 success
 *            - 1 set motion threshold failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_motion_threshold(mpu6050_t *self, uint8_t threshold);

/**
 * @brief      get the motion_threshold
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *threshold pointer to a threshold buffer
 * @return     status code
 *             - 0 success
 *             - 1 get motion threshold failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_motion_threshold(mpu6050_t *self, uint8_t *threshold);

/**
 * @brief      convert the motion threshold to the register raw data
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  mg motion threshold
 * @param[out] *reg pointer to a register raw buffer
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_motion_threshold_convert_to_register(mpu6050_t *self, float mg, uint8_t *reg);

/**
 * @brief      convert the register raw data to the motion threshold
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  reg register raw data
 * @param[out] *mg pointer to a motion threshold buffer
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_motion_threshold_convert_to_data(mpu6050_t *self, uint8_t reg, float *mg);

/**
 * @brief     set the motion duration
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] duration set duration
 * @return    status code
 *            - 0 success
 *            - 1 set motion duration failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_motion_duration(mpu6050_t *self, uint8_t duration);

/**
 * @brief      get the motion duration
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *duration pointer to a duration buffer
 * @return     status code
 *             - 0 success
 *             - 1 get motion duration failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_motion_duration(mpu6050_t *self, uint8_t *duration);

/**
 * @brief      convert the motion duration to the register raw data
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  ms motion duration
 * @param[out] *reg pointer to a register raw buffer
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_motion_duration_convert_to_register(mpu6050_t *self, uint8_t ms, uint8_t *reg);

/**
 * @brief      convert the register raw data to the motion duration
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  reg register raw data
 * @param[out] *ms pointer to a motion duration buffer
 * @return     status code
 *             - 0 success
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_motion_duration_convert_to_data(mpu6050_t *self, uint8_t reg, uint8_t *ms);

/**
 * @brief     enable or disable force accel sample
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set force accel sample failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_force_accel_sample(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      run the self test
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *gyro_offset_raw pointer to a gyro offset raw buffer
 * @param[out] *accel_offset_raw pointer to an accel offset raw buffer
 * @return     status code
 *             - 0 success
 *             - 1 self test failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_self_test(mpu6050_t *self, int32_t gyro_offset_raw[3], int32_t accel_offset_raw[3]);

/**
 * @brief     set the iic clock
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] clk iic clock
 * @return    status code
 *            - 0 success
 *            - 1 set iic clock failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_clock(mpu6050_t *self, mpu6050_iic_clock_t clk);

/**
 * @brief      get the iic clock
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *clk pointer to an iic clock buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic clock failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_clock(mpu6050_t *self, mpu6050_iic_clock_t *clk);

/**
 * @brief     enable or disable iic multi master
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic multi master failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_multi_master(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic multi master status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic multi master failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_multi_master(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable iic wait for external sensor
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic wait for external sensor failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_wait_for_external_sensor(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic wait for external sensor status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic wait for external sensor failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_wait_for_external_sensor(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     set the iic read mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] mode read mode
 * @return    status code
 *            - 0 success
 *            - 1 set iic read mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_read_mode(mpu6050_t *self, mpu6050_iic_read_mode_t mode);

/**
 * @brief      get the iic read mode
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *mode pointer to a read mode buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic read mode failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_read_mode(mpu6050_t *self, mpu6050_iic_read_mode_t *mode);

/**
 * @brief     enable or disable the iic fifo
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic fifo enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_fifo_enable(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t enable);

/**
 * @brief      get the iic fifo status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic fifo enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_fifo_enable(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t *enable);

/**
 * @brief     set the iic mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] mode iic mode
 * @return    status code
 *            - 0 success
 *            - 1 set iic mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_mode(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_mode_t mode);

/**
 * @brief      get the iic mode
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *mode pointer to an iic mode buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic mode failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_mode(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_mode_t *mode);

/**
 * @brief     set the iic address
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] addr_7bit iic address
 * @return    status code
 *            - 0 success
 *            - 1 set iic address failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_address(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t addr_7bit);

/**
 * @brief      get the iic address
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *addr_7bit pointer to an iic address buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic address failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_address(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t *addr_7bit);

/**
 * @brief     set the iic register
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] reg iic register
 * @return    status code
 *            - 0 success
 *            - 1 set iic register failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_register(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t reg);

/**
 * @brief      get the iic register
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *reg pointer to an iic register buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic register failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_register(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t *reg);

/**
 * @brief     set the iic data out
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set iic data out failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_data_out(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t data);

/**
 * @brief      get the iic data out
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic data out failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_data_out(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t *data);

/**
 * @brief     enable or disable the iic
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_enable(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t enable);

/**
 * @brief      get the iic status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_enable(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the iic byte swap
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic byte swap failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_byte_swap(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t enable);

/**
 * @brief      get the iic byte swap status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic byte swap failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_byte_swap(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_bool_t *enable);

/**
 * @brief     set the iic transaction mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] mode iic transaction mode
 * @return    status code
 *            - 0 success
 *            - 1 set iic transaction mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_transaction_mode(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_transaction_mode_t mode);

/**
 * @brief      get the iic transaction mode
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *mode pointer to an iic transaction mode buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic transaction mode failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_transaction_mode(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_transaction_mode_t *mode);

/**
 * @brief     set the iic group order
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] order group order
 * @return    status code
 *            - 0 success
 *            - 1 set iic group order failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 * @note      none
 */
uint8_t mpu6050_set_iic_group_order(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_group_order_t order);

/**
 * @brief      get the iic group order
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *order pointer to a group order buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic group order failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_group_order(mpu6050_t *self, mpu6050_iic_slave_t slave, mpu6050_iic_group_order_t *order);

/**
 * @brief     set the iic transferred length
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] slave iic slave number
 * @param[in] len iic transferred length
 * @return    status code
 *            - 0 success
 *            - 1 set iic transferred len failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 invalid slave
 *            - 5 len > 0xF
 * @note      none
 */
uint8_t mpu6050_set_iic_transferred_len(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t len);

/**
 * @brief      get the iic transferred length
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  slave iic slave number
 * @param[out] *len pointer to an iic transferred length buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic transferred len failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 invalid slave
 * @note       none
 */
uint8_t mpu6050_get_iic_transferred_len(mpu6050_t *self, mpu6050_iic_slave_t slave, uint8_t *len);

/**
 * @brief      get the iic status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *status pointer to a status buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic status failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_status(mpu6050_t *self, uint8_t *status);

/**
 * @brief     enable or disable the iic delay
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] delay iic delay
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic delay enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic_delay_enable(mpu6050_t *self, mpu6050_iic_delay_t delay, mpu6050_bool_t enable);

/**
 * @brief      get the iic delay status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  delay iic delay
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic delay enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_delay_enable(mpu6050_t *self, mpu6050_iic_delay_t delay, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the iic4
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic4 enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic4_enable(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic4 status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic4 enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic4_enable(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     enable or disable the iic4 interrupt
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 set iic4 interrupt failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic4_interrupt(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      get the iic4 interrupt status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic4 interrupt failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic4_interrupt(mpu6050_t *self, mpu6050_bool_t *enable);

/**
 * @brief     set the iic4 transaction mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] mode transaction mode
 * @return    status code
 *            - 0 success
 *            - 1 set iic4 transaction mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic4_transaction_mode(mpu6050_t *self, mpu6050_iic4_transaction_mode_t mode);

/**
 * @brief      get the iic4 transaction mode
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *mode pointer to a transaction mode buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic4 transaction mode failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic4_transaction_mode(mpu6050_t *self, mpu6050_iic4_transaction_mode_t *mode);

/**
 * @brief     set the iic delay
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] delay iic delay
 * @return    status code
 *            - 0 success
 *            - 1 set iic delay failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 delay > 0x1F
 * @note      none
 */
uint8_t mpu6050_set_iic_delay(mpu6050_t *self, uint8_t delay);

/**
 * @brief      get the iic delay
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *delay pointer to an iic delay buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic delay failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic_delay(mpu6050_t *self, uint8_t *delay);

/**
 * @brief     set the iic4 data out
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set iic4 data out failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic4_data_out(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the iic4 data out
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic4 data out failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic4_data_out(mpu6050_t *self, uint8_t *data);

/**
 * @brief     set the iic4 data in
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] data set data
 * @return    status code
 *            - 0 success
 *            - 1 set iic4 data in failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_iic4_data_in(mpu6050_t *self, uint8_t data);

/**
 * @brief      get the iic4 data in
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a set data buffer
 * @return     status code
 *             - 0 success
 *             - 1 get iic4 data in failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_iic4_data_in(mpu6050_t *self, uint8_t *data);

/**
 * @brief      read the extern sensor data
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *data pointer to a data buffer
 * @param[in]  len data length
 * @return     status code
 *             - 0 success
 *             - 1 read extern sensor data failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 len > 24
 * @note       none
 */
uint8_t mpu6050_read_extern_sensor_data(mpu6050_t *self, uint8_t *data, uint8_t len);

/**
 * @}
 */

/**
 * @defgroup mpu6050_dmp_driver mpu6050 dmp driver function
 * @brief    mpu6050 dmp driver modules
 * @ingroup  mpu6050_driver
 * @{
 */

/**
 * @brief     load the dmp firmware
 * @param[in] *self pointer to an mpu6050 self structure
 * @return    status code
 *            - 0 success
 *            - 1 load firmware failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is running
 *            - 5 code compare error
 *            - 6 set program start failed
 * @note      none
 */
uint8_t mpu6050_dmp_load_firmware(mpu6050_t *self);

/**
 * @brief     dmp set the pedometer walk time
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] ms walk time
 * @return    status code
 *            - 0 success
 *            - 1 dmp set pedometer walk time failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_pedometer_walk_time(mpu6050_t *self, uint32_t ms);

/**
 * @brief      dmp get the pedometer walk time
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *ms pointer to a walk time buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get pedometer walk time failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_pedometer_walk_time(mpu6050_t *self, uint32_t *ms);

/**
 * @brief     dmp set the pedometer step count
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] count step count
 * @return    status code
 *            - 0 success
 *            - 1 dmp set pedometer step count failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_pedometer_step_count(mpu6050_t *self, uint32_t count);

/**
 * @brief      dmp get the pedometer step count
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *count pointer to a step count buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get pedometer step count failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_pedometer_step_count(mpu6050_t *self, uint32_t *count);

/**
 * @brief     dmp set the shake reject timeout
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] ms reject timeout
 * @return    status code
 *            - 0 success
 *            - 1 dmp set shake reject timeout failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_shake_reject_timeout(mpu6050_t *self, uint16_t ms);

/**
 * @brief      dmp get the shake reject timeout
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *ms pointer to a reject timeout buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get shake reject timeout failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_shake_reject_timeout(mpu6050_t *self, uint16_t *ms);

/**
 * @brief     dmp set the shake reject time
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] ms shake reject time
 * @return    status code
 *            - 0 success
 *            - 1 dmp set shake reject time failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_shake_reject_time(mpu6050_t *self, uint16_t ms);

/**
 * @brief      dmp get the shake reject time
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *ms pointer to a shake reject time buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get shake reject time failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_shake_reject_time(mpu6050_t *self, uint16_t *ms);

/**
 * @brief     dmp set the shake reject thresh
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] dps shake reject thresh
 * @return    status code
 *            - 0 success
 *            - 1 dmp set shake reject thresh failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_shake_reject_thresh(mpu6050_t *self, uint16_t dps);

/**
 * @brief      dmp get the shake reject thresh
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *dps pointer to a shake reject thresh dps buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get shake reject thresh failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_shake_reject_thresh(mpu6050_t *self, uint16_t *dps);

/**
 * @brief     dmp set max time between taps to register as a multi tap
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] ms delay time
 * @return    status code
 *            - 0 success
 *            - 1 dmp set tap time multi failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_tap_time_multi(mpu6050_t *self, uint16_t ms);

/**
 * @brief      dmp get max time between taps to register as a multi tap
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *ms pointer to a delay time buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get tap time multi failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_tap_time_multi(mpu6050_t *self, uint16_t *ms);

/**
 * @brief     dmp set the tap time
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] ms tap time
 * @return    status code
 *            - 0 success
 *            - 1 dmp set tap time failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_tap_time(mpu6050_t *self, uint16_t ms);

/**
 * @brief      dmp get the tap time
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *ms pointer to a tap time buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get tap time failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_tap_time(mpu6050_t *self, uint16_t *ms);

/**
 * @brief     dmp set the min tap count
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] cnt tap counter
 * @return    status code
 *            - 0 success
 *            - 1 dmp set min tap count failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 *            - 5 cnt must be between 1 and 4
 * @note      1 <= cnt <= 4
 */
uint8_t mpu6050_dmp_set_min_tap_count(mpu6050_t *self, uint8_t cnt);

/**
 * @brief      dmp get the min tap count
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *cnt pointer to a tap counter buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get min tap count failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_min_tap_count(mpu6050_t *self, uint8_t *cnt);

/**
 * @brief     dmp enable or disable the tap axes
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] axis set axis
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 dmp set tap axes failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_tap_axes(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t enable);

/**
 * @brief      dmp get the tap axes status
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  axis set axis
 * @param[out] *enable pointer to a bool value buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get tap axes failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_tap_axes(mpu6050_t *self, mpu6050_axis_t axis, mpu6050_bool_t *enable);

/**
 * @brief     dmp set the tap thresh
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] axis set axis
 * @param[in] mg_ms set thresh
 * @return    status code
 *            - 0 success
 *            - 1 dmp set tap thresh failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 *            - 5 mg/ms > 1600
 *            - 6 invalid axis
 * @note      none
 */
uint8_t mpu6050_dmp_set_tap_thresh(mpu6050_t *self, mpu6050_axis_t axis, uint16_t mg_ms);

/**
 * @brief      dmp get the tap thresh
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  axis set axis
 * @param[out] *mg_ms pointer to an mg/ms thresh buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get tap thresh failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 *             - 5 invalid axis
 * @note       none
 */
uint8_t mpu6050_dmp_get_tap_thresh(mpu6050_t *self, mpu6050_axis_t axis, uint16_t *mg_ms);

/**
 * @brief     dmp set the fifo rate
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] rate set rate
 * @return    status code
 *            - 0 success
 *            - 1 dmp set fifo rate failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 *            - 5 rate > 200
 * @note      none
 */
uint8_t mpu6050_dmp_set_fifo_rate(mpu6050_t *self, uint16_t rate);

/**
 * @brief      dmp get the fifo rate
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[out] *rate pointer to a rate buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp get fifo rate failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_get_fifo_rate(mpu6050_t *self, uint16_t *rate);

/**
 * @brief     dmp enable or disable gyro calibrate
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 dmp set gyro calibrate failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_gyro_calibrate(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief     dmp enable or disable generate 3 axis quaternions from dmp
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 dmp set 3x quaternion failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_3x_quaternion(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief     dmp enable or disable generate 6 axis quaternions from dmp
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 dmp set 6x quaternion failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_6x_quaternion(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief     dmp set the interrupt mode
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] mode dmp interrupt mode
 * @return    status code
 *            - 0 success
 *            - 1 dmp set interrupt mode failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_interrupt_mode(mpu6050_t *self, mpu6050_dmp_interrupt_mode_t mode);

/**
 * @brief     dmp set the gyro bias
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *bias pointer to a bias buffer
 * @return    status code
 *            - 0 success
 *            - 1 dmp set gyro bias failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_gyro_bias(mpu6050_t *self, int32_t bias[3]);

/**
 * @brief     dmp set the accel bias
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *bias pointer to a bias buffer
 * @return    status code
 *            - 0 success
 *            - 1 dmp set accel bias failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_accel_bias(mpu6050_t *self, int32_t bias[3]);

/**
 * @brief     dmp set the orientation
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *mat pointer to an orientation matrix buffer
 * @return    status code
 *            - 0 success
 *            - 1 dmp set orientation failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_orientation(mpu6050_t *self, int8_t mat[9]);

/**
 * @brief     dmp enable or disable the dmp feature
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] mask set mask
 * @return    status code
 *            - 0 success
 *            - 1 dmp set feature failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      mask can be MPU6050_DMP_FEATURE_TAP, MPU6050_DMP_FEATURE_ORIENT
 *            MPU6050_DMP_FEATURE_3X_QUAT, MPU6050_DMP_FEATURE_PEDOMETER
 *            MPU6050_DMP_FEATURE_6X_QUAT, MPU6050_DMP_FEATURE_GYRO_CAL
 *            MPU6050_DMP_FEATURE_SEND_RAW_ACCEL, MPU6050_DMP_FEATURE_SEND_RAW_GYRO
 *            MPU6050_DMP_FEATURE_SEND_CAL_GYRO or combination
 */
uint8_t mpu6050_dmp_set_feature(mpu6050_t *self, uint16_t mask);

/**
 * @brief         dmp read the data
 * @param[in]     *self pointer to an mpu6050 self structure
 * @param[out]    *accel_raw pointer to an accel raw buffer
 * @param[out]    *accel_g pointer to an accel g buffer
 * @param[out]    *gyro_raw pointer to a gyro raw buffer
 * @param[out]    *gyro_dps pointer to a gyro dps buffer
 * @param[out]    *quat pointer to a quat buffer
 * @param[out]    *pitch pointer to a pitch buffer
 * @param[out]    *roll pointer to a roll buffer
 * @param[out]    *yaw pointer to a yaw buffer
 * @param[in,out] *l pointer to a length buffer
 * @return        status code
 *                - 0 success
 *                - 1 dmp get fifo rate failed
 *                - 2 self is NULL
 *                - 3 self is not initialized
 *                - 4 dmp is not inited
 *                - 5 quat check error
 *                - 6 fifo overflow
 *                - 7 fifo data is too little
 *                - 8 no data
 * @note          none
 */
uint8_t mpu6050_dmp_read(mpu6050_t *self,
                         int16_t (*accel_raw)[3], float (*accel_g)[3],
                         int16_t (*gyro_raw)[3], float (*gyro_dps)[3],
                         int32_t (*quat)[4],
                         float *pitch, float *roll, float *yaw,
                         uint16_t *l
                        );

/**
 * @brief     dmp set the tap callback
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *callback pointer to a callback function address
 * @return    status code
 *            - 0 success
 *            - 1 dmp set tap callback failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_tap_callback(mpu6050_t *self, void (*callback)(uint8_t count, uint8_t direction));

/**
 * @brief     dmp set the orient callback
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] *callback pointer to a callback function address
 * @return    status code
 *            - 0 success
 *            - 1 dmp set orient callback failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_orient_callback(mpu6050_t *self, void (*callback)(uint8_t orientation));

/**
 * @brief     enable or disable the dmp
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] enable bool value
 * @return    status code
 *            - 0 success
 *            - 1 dmp set enable failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 *            - 4 dmp is not inited
 * @note      none
 */
uint8_t mpu6050_dmp_set_enable(mpu6050_t *self, mpu6050_bool_t enable);

/**
 * @brief      dmp gyro accel raw offset convert
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  *gyro_offset_raw pointer to a gyro offset raw buffer
 * @param[in]  *accel_offset_raw pointer to an accel offset raw buffer
 * @param[out] *gyro_offset pointer to a gyro offset buffer
 * @param[out] *accel_offset pointer to an accel offset buffer
 * @return     status code
 *             - 0 success
 *             - 1 dmp set enable failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 *             - 4 dmp is not inited
 * @note       none
 */
uint8_t mpu6050_dmp_gyro_accel_raw_offset_convert(mpu6050_t *self,
                                                  int32_t gyro_offset_raw[3], int32_t accel_offset_raw[3], 
                                                  int32_t gyro_offset[3], int32_t accel_offset[3]);

/**
 * @}
 */

/**
 * @defgroup mpu6050_extern_driver mpu6050 extern driver function
 * @brief    mpu6050 extern driver modules
 * @ingroup  mpu6050_driver
 * @{
 */

/**
 * @brief     set the chip register
 * @param[in] *self pointer to an mpu6050 self structure
 * @param[in] reg register address
 * @param[in] *buf pointer to a data buffer
 * @param[in] len data buffer length
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 *            - 2 self is NULL
 *            - 3 self is not initialized
 * @note      none
 */
uint8_t mpu6050_set_reg(mpu6050_t *self, uint8_t reg, uint8_t *buf, uint16_t len);

/**
 * @brief      get the chip register
 * @param[in]  *self pointer to an mpu6050 self structure
 * @param[in]  reg register address
 * @param[out] *buf pointer to a data buffer
 * @param[in]  len data buffer length
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 *             - 2 self is NULL
 *             - 3 self is not initialized
 * @note       none
 */
uint8_t mpu6050_get_reg(mpu6050_t *self, uint8_t reg, uint8_t *buf, uint16_t len);

/**
 * @}
 */

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif

#endif