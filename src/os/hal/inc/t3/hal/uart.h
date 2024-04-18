#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"

typedef enum {
    STREAM_CAPS_READ = 1,
    STREAM_CAPS_WRITE = 2,
} stream_caps_t;

typedef enum {
    SERIAL_BIT_SIZE_5 = 5,
    SERIAL_BIT_SIZE_6 = 6,
    SERIAL_BIT_SIZE_7 = 7,
    SERIAL_BIT_SIZE_8 = 8,
    SERIAL_BIT_SIZE_9 = 9,
} serial_bit_size_t;

typedef enum {
    SERIAL_PARITY_NONE = 0,
    SERIAL_PARITY_ODD = 1,
    SERIAL_PARITY_EVEN = 2,
} serial_parity_t;

typedef enum {
    SERIAL_STOP_BITS_0 = 0,
    SERIAL_STOP_BITS_1 = 1,
    SERIAL_STOP_BITS_2 = 2,
} serial_stop_bits_t;

typedef unsigned int baud_rate_t;


struct __stream;

typedef int(*stream_read_byte)(struct __stream *stream);
typedef int(*stream_write_byte)(struct __stream *stream, uint8_t b);

typedef struct __stream {
    void *input;
    void *output;
    stream_read_byte read;
    stream_write_byte write;
    void *impl;
} stream_t;

typedef struct {
    baud_rate_t baud;
    stream_caps_t stream_caps;
    serial_bit_size_t bit_size;
    serial_parity_t parity;
    serial_stop_bits_t stop_bits;
} serial_config_t;

typedef struct __uart {
    void *impl;
    stream_t stream;
    inst_num_t inst_num;
    serial_config_t *config;
    baud_rate_t baud_actual;
} uart_t;


extern int hal_uart_init(uart_t *self, inst_num_t inst_num, serial_config_t *config);