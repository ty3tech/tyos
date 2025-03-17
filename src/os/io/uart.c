#include "t3/io/uart.h"
#include "t3/io/irq.h"
#include "t3/io/board.h"


#if OS_CAPS(IO_UART)


code_t uart_init_inst(uart_t *self, inst_num_t inst_num) {
    // TODO: is inst_num necessary here?
    self->board = NULL;
    self->inst_num = inst_num;
    self->state = UART_STATE_UNINITIALIZED;
    self->tx = NULL;
    self->rx = NULL;
    self->impl = NULL;
    self->irq = NULL;
    uart_def_config(&self->config, self->inst_num);

    if_try(hal_uart_init(self)) {
        self->state = UART_STATE_INITIALIZED;
    }
}

code_t uart_activate(uart_t *self, io_pin_t *tx, io_pin_t *rx, uart_config_t *cfg) {
    validate(self != NULL);
    validate(rx != NULL || tx != NULL);

    self->tx = tx;
    self->rx = rx;
    
    if (cfg != NULL) {
        self->config = *cfg;
    }

    if (self->rx != NULL && !hw_claims_is_claimed(&BOARD_LOCAL->gpio.claims, self->rx->pin_num)) {
        warn("uart_activate: rx pin %d has not been claimed, attempting now...", self->rx->pin_num);
        try(hw_claims_request(&BOARD_LOCAL->gpio.claims, self->rx->pin_num));
    }

    if (self->tx != NULL && !hw_claims_is_claimed(&BOARD_LOCAL->gpio.claims, self->tx->pin_num)) {
        warn("uart_activate: tx pin %d has not been claimed, attempting now...", self->tx->pin_num);
        try(hw_claims_request(&BOARD_LOCAL->gpio.claims, self->tx->pin_num));
    }

    if_try(hal_uart_activate(self)) {
        self->state = UART_STATE_ACTIVE;
    }
}

code_t uart_trigger_event(uart_t *self, uart_event_t event, len_t total_bytes, code_t result) {
    stream_event_args_t args = {
        .stream = &self->stream,
        .event_id = STREAM_EVENT_RX,
        .len = total_bytes,
        .src = self,
        .code = result,
        .result = NULL,
        .is_irq = true
    };

    if (event == UART_EVENT_RX) {
        if (self->irq != NULL) {
            // TODO: need a more elegant way for harware to inform IRQ that an event has occured
            // shouldn't be reaching through it and triggering it's event_manager
            event_manager_emit(&self->irq->events, &IRQ_EVENT_RX, self->irq, self);
        }
        event_manager_emit(&self->stream.events, &STREAM_EVENT_RX, &self->stream, &args);
        if (self->stream.cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE) {
            event_manager_emit(&self->stream.events, &STREAM_EVENT_READ, &self->stream, &args);
        } else {
            event_manager_emit(&self->stream.events, &STREAM_EVENT_WRITE, &self->stream, &args);
        }
    } else if (event == UART_EVENT_TX) {
        if (self->irq != NULL) {
            // TODO: need a more elegant way for harware to inform IRQ that an event has occured
            // shouldn't be reaching through it and triggering it's event_manager
            event_manager_emit(&self->irq->events, &IRQ_EVENT_TX, self->irq, self);
        }
        event_manager_emit(&self->stream.events, &STREAM_EVENT_TX, &self->stream, &args);
        if (self->stream.cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE) {
            event_manager_emit(&self->stream.events, &STREAM_EVENT_READ, &self->stream, &args);
        } else {
            event_manager_emit(&self->stream.events, &STREAM_EVENT_WRITE, &self->stream, &args);
        }
    } else if (event == UART_EVENT_ERROR) {
        error(result, "uart%i event %d trigger error", event, self->inst_num);
        event_manager_emit(&self->stream.events, &STREAM_EVENT_ERROR, &self->stream, &args);
    } else {
        return error(CODE_INVALID_PARAM, "uart%i event %d is invalid", event, self->inst_num);
    }

    return CODE_SUCCESS;
}

// usually overridden by hal layer
__attribute__((weak)) void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num) {
    config->baud = UART_BAUD_DEFAULT;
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

code_t uart_irq_enable(uart_t *self, bool enable_tx, bool enable_rx) {
    set_flags(self->irq->flags, IRQ_FLAG_TX, enable_tx);
    set_flags(self->irq->flags, IRQ_FLAG_RX, enable_rx);

    if (enable_tx || enable_rx) {
        return irq_enable(self->irq);
    } else {
        return irq_disable(self->irq);
    }
}

#endif

#endif