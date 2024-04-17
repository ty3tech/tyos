#pragma once

#include "t3/hal/core.h"

typedef enum {
    STREAM_CAPS_READ = 1,
    STREAM_CAPS_WRITE = 2,
} stream_caps_t;

typedef enum {
    STREAM_BIT_SIZE_5 = 5,
    STREAM_BIT_SIZE_6 = 6,
    STREAM_BIT_SIZE_7 = 7,
    STREAM_BIT_SIZE_8 = 8,
    STREAM_BIT_SIZE_9 = 9,
} serial_bit_size_t;

typedef enum {
    SERIAL_PARITY_ODD = 1,
    SERIAL_PARITY_EVEN = 2,
} serial_parity_t;

typedef enum {
    SERIAL_STOP_BITS_0 = 0,
    SERIAL_STOP_BITS_1 = 1,
    SERIAL_STOP_BITS_2 = 2,
} serial_stop_bits_t;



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

typedef struct __uart {
    void *impl;
    stream_t stream;
    uint8_t port;
    stream_caps_t caps;
} uart_t;


extern void t3_hal_uart_init(uart_t *self, uint8_t inst, stream_caps_t caps);