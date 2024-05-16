#include "t3/io/uart.h"


void uart_reset(uart_t *self) {
    self->board = NULL;
    self->inst_num = INVALID_INST_NUM;
    self->tx = NULL;
    self->rx = NULL;
    self->impl = NULL;
    uart_def_config(&self->config);
}

code_t uart_init_inst(uart_t *self, inst_num_t inst_num) {
    // TODO: is inst_num necessary here?
    return hal_uart_init(self, inst_num);
}

__attribute__((weak)) void hal_uart_def_config(uart_config_t *config) {
    config->baud = 9600;
    config->bit_size = SERIAL_DATABITS_8;
    config->parity = SERIAL_PARITY_NONE;
    config->stop_bits = SERIAL_STOP_BITS_1;
    config->use_fifo = false;
    config->cts = NULL;
    config->rts = NULL;
}

void uart_def_config(uart_config_t *config) {
    hal_uart_def_config(config);    
}

void uart_configure(uart_t *self) {
    hal_uart_configure(self);
}

bool uart_can_read(uart_t *self) {
    return hal_uart_can_read(self);
}

bool uart_can_write(uart_t *self) {
    return hal_uart_can_write(self);
}
