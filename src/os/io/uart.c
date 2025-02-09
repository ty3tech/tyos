#include "t3/io/uart.h"
#include "t3/io/irq.h"


#if OS_CAPS(IO_UART)


void uart_reset(uart_t *self, inst_num_t inst_num) {
    self->board = NULL;
    self->inst_num = inst_num;
    self->tx = NULL;
    self->rx = NULL;
    self->impl = NULL;
    uart_def_config(&self->config, self->inst_num);
}

code_t uart_init_inst(uart_t *self, inst_num_t inst_num) {
    // TODO: is inst_num necessary here?
    return hal_uart_init(self, inst_num);
}

// usually overridden by hal layer
__attribute__((weak)) void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num) {
    config->baud = 9600;
    config->bit_size = SERIAL_DATABITS_8;
    config->parity = SERIAL_PARITY_NONE;
    config->stop_bits = SERIAL_STOP_BITS_1;
    config->use_fifo = true;
    config->use_rbufs = true;
    config->cts = NULL;
    config->rts = NULL;
}

void uart_def_config(uart_config_t *config, inst_num_t inst_num) {
    hal_uart_def_config(config, inst_num);
}

void uart_configure(uart_t *self) {
    hal_uart_reconfigure(self);
}

bool uart_can_read(uart_t *self) {
    return hal_uart_can_read(self);
}

bool uart_can_write(uart_t *self) {
    return hal_uart_can_write(self);
}

#if OS_CAPS(IO_IRQ)

bool uart_irq_enable(uart_t *self, bool enable_tx, bool enable_rx) {
    set_flags(self->irq->flags, IRQ_FLAG_TX, enable_tx);
    set_flags(self->irq->flags, IRQ_FLAG_RX, enable_rx);

    if (enable_tx || enable_rx) {
        return irq_enable(self->irq, NULL);
    } else {
        return irq_disable(self->irq);
    }
}

#endif

#endif