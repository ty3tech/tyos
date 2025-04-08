#include "t3/io/uart.h"
#include "t3/io/irq.h"
#include "t3/io/board.h"
#include "t3/core/bin.h"


#if OS_CAPS(IO_UART)



static len_t __uart_stream_get_len(stream_t *stream, stream_channel_t channel) {
    uart_t *self = stream->impl;
    
    if (self->config.use_rbufs) {
        ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
        if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
            (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
            return rbuf->writer.len;
        } else {
            return rbuf->reader.len;
        }
    } else {
        return CODE_UNSUPPORTED;
    }

    return CODE_SUCCESS;
}

static index_t __uart_stream_get_pos(stream_t *stream, stream_channel_t channel) {
    uart_t *self = stream->impl;
    
    if (self->config.use_rbufs) {
        ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
        if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
            (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
            return rbuf->writer.pos;
        } else {
            return rbuf->reader.pos;
        }
    } else {
        return CODE_UNSUPPORTED;
    }

    return CODE_SUCCESS;
}

static len_t __uart_stream_get_size(stream_t *stream, stream_channel_t channel) {
    uart_t *self = stream->impl;
    
    if (self->config.use_rbufs) {
        ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
        if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
            (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
            return rbuf->writer.data->size;
        } else {
            return rbuf->reader.data->size;
        }
    } else {
        return CODE_UNSUPPORTED;
    }

    return CODE_SUCCESS;
}

static code_t __uart_stream_set_pos(stream_t *stream, stream_channel_t channel, len_t pos) {
    uart_t *self = stream->impl;
    
    if (self->config.use_rbufs) {
        ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
        if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
            (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
            rbuf->writer.pos = pos;

            while (rbuf->writer.pos > rbuf->writer.data->size) {
                rbuf->writer.pos -= rbuf->writer.data->size;
            }
        } else {
            rbuf->reader.pos = pos;

            while (rbuf->reader.pos > rbuf->reader.data->size) {
                rbuf->reader.pos -= rbuf->reader.data->size;
            }
        }
    } else {
        return CODE_UNSUPPORTED;
    }

    return CODE_SUCCESS;
}

static code_t __uart_stream_seek(stream_t *stream, stream_channel_t channel, len_t pos, void **pout) {
    if_try(__uart_stream_set_pos(stream, channel, pos)) {
        uart_t *self = stream->impl;
        ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
        if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
            (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
            *pout = rbuf->writer.data->buf + rbuf->writer.pos;
        } else {
            *pout = rbuf->reader.data->buf + rbuf->reader.pos;
        }

        return CODE_SUCCESS;
    } else {
        return CODE_INVALID_ARGS;
    }
}

static code_t __uart_init_stream(uart_t *self, bool alloc_buffers) {
    stream_init(&self->stream, NULL);
    self->stream.impl = self;
    self->stream.cfg.stream_type = STREAM_TYPE_UART;
    self->stream.cfg.timeout = time_convert(UART_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);

    if (self->config.use_rbufs) {
        if (alloc_buffers) {
            bin_init_t init = {
                .type = BIN_INIT_ALLOC_SIZE,
                .alloc_size = UART_STREAM_BUF_SIZE,
            };
            self->stream.input = ring_buffer_create(&init);
            self->stream.output = ring_buffer_create(&init);
        }
        self->stream.seek = __uart_stream_seek;
        self->stream.get_len = __uart_stream_get_len;
        self->stream.get_pos = __uart_stream_get_pos;
        self->stream.set_pos = __uart_stream_set_pos;
        self->stream.get_size = __uart_stream_get_size;
        self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE | STREAM_CAPS_SEEK;
    } else {
        if (alloc_buffers) {
            self->stream.input = bin_writer_create(bytes_alloc(UART_STREAM_BUF_SIZE)->ibuf, 0, DATABOUNDS_EXPAND);
            self->stream.output = bin_reader_create(bytes_alloc(UART_STREAM_BUF_SIZE)->ibuf, 0, DATABOUNDS_EXPAND);
        }
        // TODO: verify non-rbuf actually works or get rid of the option
        self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    }
    self->stream.can_read = stream_caps_true;
    self->stream.can_write = stream_caps_true; // set these temporariily to detect the permissions in stream_auto_detect_caps

    return CODE_SUCCESS;
}


static code_t __uart_trigger_event(uart_t *self, uart_event_t event, len_t total_bytes, code_t result) {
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

    if (cfg == NULL) {
        cfg = &UART_CONFIG();
    }

    self->tx = tx;
    self->rx = rx;
    
    self->config = *cfg;

    if (self->rx != NULL && !hw_claims_is_claimed(&BOARD_LOCAL.gpio.claims, self->rx->pin_num)) {
        warn("uart_activate: rx pin %d has not been claimed, attempting now...", self->rx->pin_num);
        try(hw_claims_request(&BOARD_LOCAL.gpio.claims, self->rx->pin_num));
    }

    if (self->tx != NULL && !hw_claims_is_claimed(&BOARD_LOCAL.gpio.claims, self->tx->pin_num)) {
        warn("uart_activate: tx pin %d has not been claimed, attempting now...", self->tx->pin_num);
        try(hw_claims_request(&BOARD_LOCAL.gpio.claims, self->tx->pin_num));
    }

    uart_activate_config_t config = {
        .trigger_event = __uart_trigger_event,
        .init_stream = __uart_init_stream,
    };

    if_try(hal_uart_activate(self, &config)) {
        self->state = UART_STATE_ACTIVE;
    }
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