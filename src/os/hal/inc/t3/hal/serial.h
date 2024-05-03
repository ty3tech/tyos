#pragma once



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

typedef unsigned int baudrate_t;