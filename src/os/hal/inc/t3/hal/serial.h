#pragma once

#include "t3/hal/io.h"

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

typedef struct __serial_interface {
    code_t (*select)(struct __serial_interface *self, bool state);
    code_t (*read)(struct __serial_interface *self, uint8_t *buf, uint32_t len);
    code_t (*write)(struct __serial_interface *self, uint8_t *buf, uint32_t len);
    code_t (*read_write)(struct __serial_interface *self, uint8_t *read_buf, uint8_t *write_buf, uint32_t len);
    code_t (*dispose)(struct __serial_interface *self);
    bool (*is_ready)(struct __serial_interface *self, io_dir_t dir);
    bool (*is_busy)(struct __serial_interface *self, io_dir_t dir);
    bool (*can_read)(struct __serial_interface *self);
    bool (*can_write)(struct __serial_interface *self);
    void *impl;
} serial_interface_t;

typedef unsigned int baudrate_t;