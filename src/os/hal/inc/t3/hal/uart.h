#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"
#include "t3/hal/irq.h"


typedef struct {
    baudrate_t baud;
    serial_databits_t bit_size;
    serial_parity_t parity;
    serial_stop_bits_t stop_bits;
    bool use_rbufs;
    bool use_fifo;
    bool translate_crlf;
    io_pin_t *cts;
    io_pin_t *rts;
} uart_config_t;

typedef struct __uart {
    impl_t impl;
    stream_t stream;
    inst_num_t inst_num;
    uart_config_t config;
    baudrate_t baud_actual;
    io_pin_t *tx;
    io_pin_t *rx;
    struct __board *board;
    irq_t *irq;
} uart_t;


extern code_t hal_uart_init(uart_t *self, inst_num_t inst_num);
extern void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num);
extern void hal_uart_reconfigure(uart_t *self);
extern bool hal_uart_can_read(uart_t *self);
extern bool hal_uart_can_write(uart_t *self);
