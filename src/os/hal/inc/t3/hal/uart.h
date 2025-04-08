#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/hal/irq.h"


#if HAL_CAPS(UART)

// TODO: probably more user-definable than this?
#ifndef UART_BAUD_DEFAULT
#define UART_BAUD_DEFAULT 115200
#endif

// RP2040 Raw Interrupt Status Register, UARTRIS
// 0x00000400 [10]    OERIS        (0) Overrun error interrupt status
// 0x00000200 [9]     BERIS        (0) Break error interrupt status
// 0x00000100 [8]     PERIS        (0) Parity error interrupt status
// 0x00000080 [7]     FERIS        (0) Framing error interrupt status
// 0x00000040 [6]     RTRIS        (0) Receive timeout interrupt status
// 0x00000020 [5]     TXRIS        (0) Transmit interrupt status
// 0x00000010 [4]     RXRIS        (0) Receive interrupt status
// 0x00000008 [3]     DSRRMIS      (-) nUARTDSR modem interrupt status
// 0x00000004 [2]     DCDRMIS      (-) nUARTDCD modem interrupt status
// 0x00000002 [1]     CTSRMIS      (-) nUARTCTS modem interrupt status
// 0x00000001 [0]     RIRMIS       (-) nUARTRI modem interrupt status
// io_ro_32 ris;
typedef enum {
    UART_ERROR_RX_NONE = 0,
    UART_ERROR_RX_TIMEOUT = 1,
    UART_ERROR_FRAMING = 2,
    UART_ERROR_PARITY = 4,
    UART_ERROR_BREAK = 8,
    UART_ERROR_OVERRUN = 16,
} uart_error_mask_t;

typedef enum {
    UART_EVENT_NONE = 0,
    UART_EVENT_RX = 1,
    UART_EVENT_TX = 2,
    UART_EVENT_ERROR = 3,
} uart_event_t;

typedef enum {
    UART_STATE_UNINITIALIZED,
    UART_STATE_INITIALIZED,
    UART_STATE_ACTIVE,
    UART_STATE_ERROR,
    UART_STATE_UNKNOWN,
} uart_state_t;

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
#define UART_CONFIG_DEFAULTS \
    .baud = UART_BAUD_DEFAULT, \
    .bit_size = SERIAL_DATABITS_8, \
    .parity = SERIAL_PARITY_NONE, \
    .stop_bits = SERIAL_STOP_BITS_1, \
    .use_rbufs = true, \
    .use_fifo = true, \
    .translate_crlf = true, \
    .cts = NULL, \
    .rts = NULL
#define UART_CONFIG(...) CONFIG(uart_config_t, UART_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))

typedef struct __uart {
    impl_t impl;
    stream_t stream;
    inst_num_t inst_num;
    uart_config_t config;
    baudrate_t baud_actual;
    uart_state_t state;
    io_pin_t *tx;
    io_pin_t *rx;
    struct __board *board;
#if HAL_CAPS(IRQ)
    irq_t *irq;
#endif
} uart_t;

typedef struct {
    code_t (*trigger_event)(uart_t *self, uart_event_t event, len_t total_bytes, code_t result);
    code_t (*init_stream)(uart_t *self, bool alloc_buffers);
} uart_activate_config_t;


extern code_t hal_uart_init(uart_t *self);
extern code_t hal_uart_activate(uart_t *self, uart_activate_config_t *config);
extern void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num);
extern void hal_uart_reconfigure(uart_t *self);
extern bool hal_uart_can_read(uart_t *self);
extern bool hal_uart_can_write(uart_t *self);

#endif
