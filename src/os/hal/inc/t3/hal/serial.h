#pragma once

#include "t3/hal/io.h"


#define SERIAL_DEF_CHUNK_SIZE 0
#define SERIAL_DEF_TIMEOUT_MS 2000
#define SERIAL_DEF_BAUDRATE 115200

typedef uint32_t baudrate_t;

typedef enum {
    SERIAL_DATABITS_5 = 5,
    SERIAL_DATABITS_6 = 6,
    SERIAL_DATABITS_7 = 7,
    SERIAL_DATABITS_8 = 8,
    SERIAL_DATABITS_9 = 9,
} serial_databits_t;

typedef enum {
    SERIAL_PARITY_NONE = 0,
    SERIAL_PARITY_EVEN = 1,
    SERIAL_PARITY_ODD = 2,
} serial_parity_t;

typedef enum {
    SERIAL_STOP_BITS_0 = 0,
    SERIAL_STOP_BITS_1 = 1,
    SERIAL_STOP_BITS_2 = 2,
} serial_stop_bits_t;

/** \brief Enumeration of SPI CPHA (clock phase) values.
 *  \ingroup hardware_spi
 */
typedef enum {
    SPI_PHASE_0 = 0,
    SPI_PHASE_1 = 1
} serial_phase_t;

/** \brief Enumeration of SPI CPOL (clock polarity) values.
 *  \ingroup hardware_spi
 */
typedef enum {
    SPI_POLARITY_0 = 0,
    SPI_POLARITY_1 = 1
} serial_polarity_t;

typedef struct {
    baudrate_t baudrate;
    serial_databits_t data_bits;
    serial_phase_t phase;
    serial_polarity_t polarity;
    serial_parity_t parity;
    bit_order_t bitorder;
    byte_order_t byteorder;
    serial_stop_bits_t stop_bits;
    // 0 = no limit
    len_t write_chunk_size;
    // 0 = no limit
    len_t read_chunk_size;

} serial_config_t;

#define SERIAL_CONFIG_DEFAULT \
    .baudrate = SERIAL_DEF_BAUDRATE, \
    .data_bits = SERIAL_DATABITS_8, \
    .phase = SPI_PHASE_0, \
    .polarity = SPI_POLARITY_0, \
    .parity = SERIAL_PARITY_NONE, \
    .bitorder = BIT_ORDER_MSB, \
    .byteorder = BYTE_ORDER_MSB, \
    .write_chunk_size = SERIAL_DEF_CHUNK_SIZE, \
    .read_chunk_size = SERIAL_DEF_CHUNK_SIZE
#define SERIAL_CONFIG(...) CONFIG(serial_config_t, SERIAL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

// TODO: add blocking flag to read/write functions or to the serial interface itself
typedef struct __serial_interface {
    impl_t impl;
    code_t (*select)(struct __serial_interface *self, bool state);
    code_t (*read)(struct __serial_interface *self, void *buf, len_t len);
    code_t (*write)(struct __serial_interface *self, void *buf, len_t len);
    code_t (*read_write)(struct __serial_interface *self, void *read_buf, void *write_buf, len_t len);
    void (*dispose)(struct __serial_interface *self);
    bool (*is_ready)(struct __serial_interface *self, io_dir_t dir);
    bool (*is_busy)(struct __serial_interface *self, io_dir_t dir);
    bool (*can_read)(struct __serial_interface *self);
    bool (*can_write)(struct __serial_interface *self);
} serial_interface_t;
