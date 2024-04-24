#include "t3/rp2/core.h"
#include "t3/hal/uart.h"
#include "hardware/uart.h"


#define UART_INST(n) \
(n == 0 ? uart0 : \
(n == 1 ? uart1 : NULL))

int __uart_stream_read_byte(stream_t *stream) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    byte_t *buf = stream->input;

    uart_read_blocking(inst, buf, 1);

    return buf[0];
}

int __uart_stream_write_byte(stream_t *stream, byte_t value) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    byte_t *buf = stream->output;

    buf[0] = value;
    uart_write_blocking(inst, buf, 1);

    return 1;
}

int hal_uart_init(uart_t *self, inst_num_t inst_num, uart_config_t *config) {
    uart_inst_t *inst = UART_INST(inst_num);

    if (!uart_is_enabled(inst)) {
        raise_error_msgf("uart%i is not enabled", inst_num);
        return -1;
    } else {
        self->stream.impl = self;
        self->stream.input = talloc(sizeof(byte_t) * 32);
        self->stream.output = talloc(sizeof(byte_t) * 32);
        self->stream.read = &__uart_stream_read_byte;
        self->stream.write = &__uart_stream_write_byte;
        self->stream.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;

        self->impl = inst;
        self->config = config;
        self->baud_actual = uart_init(inst, config->baud);
        self->inst_num = inst_num;
        
        // TODO: 
        if (config->bit_size != SERIAL_DATABITS_8 || 
            config->parity != SERIAL_PARITY_NONE || 
            config->stop_bits != SERIAL_STOP_BITS_1) {
            uart_set_format(inst, config->bit_size, config->stop_bits, (uart_parity_t)config->parity);
        }

        return 0;
    }
}