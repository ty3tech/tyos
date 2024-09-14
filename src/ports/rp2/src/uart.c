#include "t3/rp2/uart.h"
#include "t3/hal/uart.h"
#include "t3/rp2/irq.h"
#include "t3/io/board.h"
#include "t3/sys/os.h"
#include "hardware/uart.h"
#include "t3/stream.h"
#include "t3/bin.h"
#include "t3/time.h"

#define UART_LOG_RX_TX 0

static void __uart0_irq_rx_handler();
static void __uart1_irq_rx_handler();


#define UART_STREAM_BUF_SIZE 256
#define UART_DEF_TIMEOUT_MS 2000

// TODO: pre-alloc these? or use a ring buffer?
// byte_t __uart0_read_buf[UART_STREAM_BUF_SIZE] = {0};
// byte_t __uart1_read_buf[UART_STREAM_BUF_SIZE] = {0};
ring_buffer_t __uart0_rx_rbuf = {0};
ring_buffer_t __uart0_tx_rbuf = {0};
ring_buffer_t __uart1_rx_rbuf = {0};
ring_buffer_t __uart1_tx_rbuf = {0};

#define UART_IMPL(n) \
(n == 0 ? uart0 : \
(n == 1 ? uart1 : NULL))

#define UART_IRQ(n) \
(n == 0 ? UART0_IRQ : \
(n == 1 ? UART1_IRQ : 0))

#define UART_IRQ_HANDLER(n) \
(n == 0 ? &__uart0_irq_handler : \
(n == 1 ? &__uart1_irq_handler : NULL))

#define UART_SET_INST(n, inst) \
if (n == 0) uart0_inst = inst; \
else if (n == 1) uart1_inst = inst

#define UART_GET_INST(n) \
(n == 0 ? uart0_inst : \
(n == 1 ? uart1_inst : NULL))

#define UART_GET_RX_RBUF(n) \
(n == 0 ? &__uart0_rx_rbuf : \
(n == 1 ? &__uart1_rx_rbuf : NULL))

#define UART_GET_TX_RBUF(n) \
(n == 0 ? &__uart0_tx_rbuf : \
(n == 1 ? &__uart1_tx_rbuf : NULL))

#define UART_GET_DEF_TX(n) \
(n == 0 ? 0 : \
(n == 1 ? 4 : -1))

#define UART_GET_DEF_RX(n) \
(n == 0 ? 1 : \
(n == 1 ? 5 : -1))

uart_t *uart0_inst = NULL;
uart_t *uart1_inst = NULL;
stopwatch_timer_t tx_timer = {0};
stopwatch_timer_t rx_timer = {0};


/*** WRITE/TX FUNCTIONS ****/
static bool __wait_for_tx(uart_t *self, stream_t *stream) {
    uart_inst_t *inst = self->impl;

    if (stream->cfg.timeout == 0) {
        return uart_is_writable(inst);
    }
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "uart_tx", stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!uart_is_writable(inst)) {
        // TODO: add system callbacks and timers that don't block
        if (stopwatch_timer_has_elapsed(&timer)) {
            return uart_is_writable(inst);
        }
        tight_loop_contents();
    }

    return uart_is_writable(inst);
}

// writes first to the hw to trigger irq callbacks when the rbuf is empty, 
// then to the ring buffer once the hw is not writable or if there is already data in the rbuf
// without first writing to the hw, the irq will never trigger to look in the rbuf for more data
static code_t __uart_stream_write_byte(stream_t *stream, byte_t *value) {
    code_t result = CODE_RESOURCE_UNAVAILABLE;
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;

    if (uart->config.use_rbufs) {
        ring_buffer_t *rbuf = uart->stream.output;
        // only write to the hw if the ring buffer is empty to trigger the irq, 
        // otherwise the sequence may get out of order and the irq will handle it automatically
        if (!ring_buffer_can_read(rbuf) && uart_is_writable(inst)) {
            uart_putc(inst, *value);
#if UART_LOG_RX_TX
            debug("    uart_stream_write_byte: put 0x%x", *value);
#endif
        } else {
            result = ring_buffer_write_byte(rbuf, *value);
#if UART_LOG_RX_TX
            debug("    uart_stream_write_byte: rbuf 0x%x", *value);
#endif
        }
    } else if (stream->cfg.timeout > 0) {
        if (uart_is_writable(inst) || __wait_for_tx(uart, stream)) {
            uart_putc(inst, *value);
            result = CODE_SUCCESS;
        }
    }
    return result;
}

static code_t __uart_stream_write(stream_t *stream, void *pvalue, len_t size) {
    code_t result = CODE_SUCCESS;
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    
    if (uart->config.use_rbufs) {
        ring_buffer_t *rbuf = uart->stream.output;
        int i = 0;

        if (!ring_buffer_can_read(rbuf)) {
            // only write to the hw if the ring buffer is empty, 
            // otherwise the sequence may get out of order and the irq will handle it automatically
            while (i < size && uart_is_writable(inst)) {
                uart_putc(inst, *(byte_t*)(pvalue + i));
#if UART_LOG_RX_TX
                debug("    uart_stream_write: put 0x%x", *(byte_t*)(pvalue + i));
#endif
                i++;
            }
        }

        // once uart is no longer writable, write the rest to the ring buffer
        for (i; i < size; i++) {
            result = ring_buffer_write_byte(rbuf, *(byte_t*)(pvalue + i));
#if UART_LOG_RX_TX
            debug("    uart_stream_write: rbuf 0x%x", *(byte_t*)(pvalue + i));
#endif
            if (FAILURE) {
                break;
            }
        }
    } else {
        // write each byte manually and wait for timeout?
        uart_write_blocking(inst, pvalue, size);
        // uart_tx_wait_blocking(inst);
    }

    return result;
}

// called by irq when the uart tx buffer is empty and more data can be written
static void __uart_irq_tx_handler(uart_t *uart) {
    code_t result = CODE_UNHANDLED;
    len_t total = 0;

    if (uart->config.use_rbufs) {
        uart_inst_t *inst = uart->impl;
        ring_buffer_t *rbuf = uart->stream.output;
        byte_t b = 0;
        
        while (uart_is_writable(inst) && ring_buffer_can_read(rbuf)) {
            result = ring_buffer_read_byte(rbuf, &b);

            if (FAILURE) {
                // debug("    uart_irq_tx_handler: put byte 0x%x", b);
                error(result, "error while writing byte %u to uart%i", total, uart->inst_num);
                break;
            }

            uart_putc(inst, b);
            total++;
#if UART_LOG_RX_TX
            debug("    uart_irq_tx: 0x%x", b);
#endif
        }
    } else {
        stream_event_args_t args = {
            .stream = &uart->stream,
            .event_id = STREAM_EVENT_TX,
            .code = result,
            .len = total,
            .src = uart,
            .result = NULL,
            .is_irq = true
        };

        event_manager_emit(&uart->stream.events, &STREAM_EVENT_TX, &uart->stream, &args);
    }
}


/*** READ/RX FUNCTIONS ****/
static bool __uart_stream_can_read(stream_t *stream) {
    uart_t *uart = stream->impl;

    if (uart->config.use_rbufs) {
        ring_buffer_t *rbuf = uart->stream.input;
        return ring_buffer_can_read(rbuf);
    } else {    
        uart_inst_t *inst = uart->impl;
        return uart_is_readable(inst);
    }
}

static bool __uart_stream_can_write(stream_t *stream) {
    uart_t *uart = stream->impl;

    if (uart->config.use_rbufs) {
        // can always write to the rbuf, it will be written to the hw when it is ready
        // and it will overwrite previous data if it is written to faster than it is read
        return true;
    } else {
        uart_inst_t *inst = uart->impl;
        return uart_is_writable(inst);
    }
}

static code_t __uart_stream_read_byte(stream_t *stream, byte_t *out) {
    uart_t *uart = stream->impl;

    if (uart->config.use_rbufs) {
        // read from ring buffer fed by irq
        ring_buffer_t *rbuf = stream->input; // UART_GET_RX_RBUF(uart->inst_num);
        code_t result = ring_buffer_read_byte(rbuf, out);
#if UART_LOG_RX_TX
        debug("    uart_stream_read_byte: rbuf 0x%x", *out);
#endif
        return result;
    } else {
        // read directly from uart hw
        uart_inst_t *inst = uart->impl;

        if (uart_is_readable_within_us(inst, stream->cfg.timeout)) {
            bin_reader_t *reader = (bin_reader_t *)stream->input;
            *out = uart_getc(inst);
#if UART_LOG_RX_TX
            debug("    uart_stream_read_byte: getc 0x%x", *out);
#endif
            return CODE_SUCCESS;
        } else {
            return CODE_NO_DATA;
        }
    }
}

static code_t __uart_stream_read(stream_t *stream, void *pdata, len_t size) {
    // TODO: ring_buffer_read_bytes
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    len_t max_size = 0;

    if (pdata == NULL) {
        pdata = ((bytes_t *)stream->input)->buf;
        max_size = ((bytes_t *)stream->input)->size;
    }

    int read = 0;
    
    // while (read < size && (uart_is_readable(inst) || __wait_for_rx(uart, stream))) {
    while (read < size && uart_is_readable_within_us(inst, stream->cfg.timeout)) {
        if (max_size > 0 && read >= max_size) {
            return CODE_OVERFLOW;
        }
        if (uart_get_hw(inst)->dr & 0xf00) {
            // overrun bit error
            return error(CODE_OVERFLOW, "uart%i overrun error: dr=0x%x", uart->inst_num, uart_get_hw(inst)->dr);
        }
        byte_t b = uart_getc(inst);
        // debug("  uart: read byte %i/%i: 0x%x", read, size, b);
        memcpy(pdata + read++, &b, 1);
    }

    if (read < size) {
        if (stream->cfg.timeout > 0) {
            return CODE_TIMEOUT;
        } else {
            return CODE_NO_DATA;
        }
    }

    return CODE_SUCCESS;
}

// TODO: not in use?
static byte_t *__uart_read_to_end(uart_t *self, unsigned int *len) {
    uart_inst_t *inst = self->impl;
    unsigned int total = 0;

    byte_t *result = NULL;
    ring_buffer_t *rbuf = self->stream.input;
    code_t code;

    while (__uart_stream_can_read(&self->stream)) {
        code = ring_buffer_write_byte(rbuf, uart_getc(inst));
        if (code < CODE_SUCCESS) {
            error(code, "error while reading byte from uart%i", self->inst_num);
            break;
        }
        total++;
    }

    if (event_manager_event_count(&self->stream.events) > 0) {
        stream_event_args_t args = {
            .stream = &self->stream,
            .event_id = STREAM_EVENT_RX,
            .len = total,
            .src = self,
            .code = code,
            .result = result,
            .is_irq = true
        };

        event_manager_emit(&self->stream.events, &STREAM_EVENT_RX, &self->stream, &args);
    }

    return result;
}

static void __uart_irq_rx_handler(uart_t *self) {
    len_t total = 0;
    code_t result = CODE_UNHANDLED;

    if (self->config.use_rbufs) {
        uart_inst_t *inst = self->impl;
        ring_buffer_t *rbuf = self->stream.input;
        byte_t b = 0;
        // indent(1);
        while (uart_is_readable(inst)) {
            b = uart_getc(inst);
            result = ring_buffer_write_byte(rbuf, b);
#if UART_LOG_RX_TX
            debug("    uart_irq_rx: 0x%x", b);
#endif
            if (FAILURE) {
                error(result, "error while reading byte %u from uart%i", total, self->inst_num);
                break;
            }

            total++;
        }
        // indent(-1);
    } else {
        stream_event_args_t args = {
            .stream = &self->stream,
            .event_id = STREAM_EVENT_RX,
            .len = total,
            .src = self,
            .code = result,
            .result = NULL,
            .is_irq = true
        };

        event_manager_emit(&self->stream.events, &STREAM_EVENT_RX, &self->stream, &args);
    }
}

static void __uart_clear_error_mask(uart_hw_t *hw) {
    // errors are held in the top 5 bits of the 11-bit ris register
    uint32_t clr_mask = hw->ris & (0x7c0);
    hw_set_bits(&hw->icr, clr_mask);
}

static uart_error_mask_t __uart_get_error_mask(uart_hw_t *hw) {
    uart_error_mask_t mask = UART_ERROR_RX_NONE;
    if (hw->ris & UART_UARTRIS_RTRIS_BITS) {
        mask |= UART_ERROR_RX_TIMEOUT;
    }
    if (hw->ris & UART_UARTRIS_FERIS_BITS) {
        mask |= UART_ERROR_FRAMING;
    }
    if (hw->ris & UART_UARTRIS_BERIS_BITS) {
        mask |= UART_ERROR_BREAK;
    }
    if (hw->ris & UART_UARTRIS_PERIS_BITS) {
        mask |= UART_ERROR_PARITY;
    }
    if (hw->ris & UART_UARTRSR_OE_BITS) {
        mask |= UART_ERROR_OVERRUN;
    }
    return mask;
}

static bool __uart_has_error(uart_hw_t *hw) {
    return hw->ris >= 0x40;
}

/**** IRQ FUNCTIONS ****/
static void __uart_irq_handler(uart_t *self) {
    uart_inst_t *inst = self->impl;
    uart_hw_t *hw = uart_get_hw(inst);

    if (hw->ris & UART_UARTRIS_TXRIS_BITS) {
        // tx irq triggered   
        hw_set_bits(&hw->icr, UART_UARTICR_TXIC_BITS);
        __uart_irq_tx_handler(self);
        // hw->icr = UART_UARTICR_TXIC_BITS;
        event_manager_emit(&self->irq->events, &IRQ_EVENT_TX, self->irq, self);
    }

    if (hw->ris & UART_UARTRIS_RXRIS_BITS) {
        // rx irq triggered   
        hw_set_bits(&hw->icr, UART_UARTICR_RXIC_BITS);
        __uart_irq_rx_handler(self);
        // hw->icr = UART_UARTICR_RXIC_BITS;
        event_manager_emit(&self->irq->events, &IRQ_EVENT_RX, self->irq, self);
    }

    if (__uart_has_error(hw)) {
        // rx timeout irq triggered
        uart_error_mask_t err_mask = __uart_get_error_mask(hw);
        __uart_clear_error_mask(hw);
        event_manager_emit(&self->irq->events, &IRQ_EVENT_ERROR, self->irq, &err_mask);
    }
}

__attribute__((interrupt("IRQ"))) static void __uart0_irq_handler() {
    __uart_irq_handler(UART_GET_INST(0));
}

__attribute__((interrupt("IRQ"))) static void __uart1_irq_handler() {
    __uart_irq_handler(UART_GET_INST(1));
}

static void __uart_stream_init(uart_t *self) {
    stream_init(&self->stream);
    self->stream.impl = self;

    if (self->config.use_rbufs) {
        ring_buffer_init(UART_GET_RX_RBUF(self->inst_num), UART_STREAM_BUF_SIZE, NULL);
        ring_buffer_init(UART_GET_TX_RBUF(self->inst_num), UART_STREAM_BUF_SIZE, NULL);
        self->stream.input = UART_GET_RX_RBUF(self->inst_num);
        self->stream.output = UART_GET_TX_RBUF(self->inst_num);
    } else {
        // TODO: verify non-rbuf actually works or get rid of the option
        self->stream.input = bin_writer_create(bytes_alloc(UART_STREAM_BUF_SIZE), 0, DATABOUNDS_EXPAND);
        self->stream.output = bin_reader_create(bytes_alloc(UART_STREAM_BUF_SIZE), 0, DATABOUNDS_EXPAND);
    }
    self->stream.can_read = &__uart_stream_can_read;
    self->stream.can_write = &__uart_stream_can_write;
    self->stream.read_byte = &__uart_stream_read_byte;
    self->stream.write_byte = &__uart_stream_write_byte;
    self->stream.read = &__uart_stream_read;
    self->stream.write = &__uart_stream_write;

    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.timeout = time_convert(UART_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
}

void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num) {
    config->baud = 28800;
    // config->baud = 56000;
    // config->baud = 115200;
    config->bit_size = SERIAL_DATABITS_8;
    config->parity = SERIAL_PARITY_NONE;
    config->stop_bits = SERIAL_STOP_BITS_1;
    config->use_fifo = false;
    config->use_rbufs = true;
    // default uart0 to translate clrf (usually used for debug console) 
    // and default uart1 to not translate
    config->translate_crlf = inst_num == 0; 
    config->cts = NULL;
    config->rts = NULL;
}



code_t hal_uart_init(uart_t *self, inst_num_t inst_num) {
    uart_inst_t *inst = UART_IMPL(inst_num);
    
    if (uart_is_enabled(inst)) {
        warn("uart%i is already enabled", inst_num);
    }

    self->impl = inst;
    self->inst_num = inst_num;

    __uart_stream_init(self);

    self->baud_actual = uart_init(inst, self->config.baud);

    if (self->baud_actual == 0) {
        error(CODE_ERROR, "uart%i failed to initialize", inst_num);
        return CODE_ERROR;
    } else if (self->baud_actual != self->config.baud) {
        warn("uart%i baud rate set to %i, requested %i", inst_num, self->baud_actual, self->config.baud);
    }

    code_t result = CODE_SUCCESS;
    if (self->board != NULL) {
        if (self->tx == NULL) {
            result = board_try_claim_pin(self->board, UART_GET_DEF_TX(inst_num), self->tx);
        }
        if (self->rx == NULL) {
            result = board_try_claim_pin(self->board, UART_GET_DEF_RX(inst_num), self->rx);
        }
    }

    if (self->tx != NULL) {
        io_pin_set_function(self->tx, IO_PIN_FUNC_UART);
    } else if (!io_pin_is_locked(UART_GET_DEF_TX(inst_num))) {
        io_pin_set_function(board_get_pin(sys.board, UART_GET_DEF_TX(inst_num)), IO_PIN_FUNC_UART);
    } else {
        return error(CODE_ERROR, "failed to set uart%i tx pin", inst_num);
    }
    if (self->rx != NULL) {
        io_pin_set_function(self->rx, IO_PIN_FUNC_UART);
    } else if (!io_pin_is_locked(UART_GET_DEF_RX(inst_num))) {
        io_pin_set_function(board_get_pin(sys.board, UART_GET_DEF_RX(inst_num)), IO_PIN_FUNC_UART);
    } else {
        return error(CODE_ERROR, "failed to set uart%i rx pin", inst_num);
    }

    uart_set_translate_crlf(inst, self->config.translate_crlf);

    UART_SET_INST(inst_num, self);
    bool use_cts = false;
    bool use_rts = false;
    if (self->config.cts != NULL) {
        if (io_pin_set_function(self->config.cts, IO_PIN_FUNC_UART)) {
            debug("enabling CTS pin %i for uart%i", self->config.cts->pin_num, inst_num);
            self->config.cts->input_mode(self->config.cts, false, IO_PULL_UP);
            use_cts = true;
        } else {
            error(CODE_ERROR, "failed to set CTS pin %i for uart%i", self->config.cts->pin_num, inst_num);
        }
    }
    if (self->config.rts != NULL) {
        if (io_pin_set_function(self->config.rts, IO_PIN_FUNC_UART)) {
            debug("enabling RTS pin %i for uart%i", self->config.rts->pin_num, inst_num);
            self->config.rts->output_mode(self->config.rts, false, true);
            io_pin_set_pull(self->config.rts, IO_PULL_UP);
            use_rts = true;
        } else {
            error(CODE_ERROR, "failed to set RTS pin %i for uart%i", self->config.rts->pin_num, inst_num);
        }
    }
    uart_set_hw_flow(inst, use_cts, use_rts);

    if (self->config.use_fifo) {
        /* The UART is paused for around two character periods whilst the settings are
        * changed. Data received during this time may be dropped by the UART.
        *
        * Any characters still in the transmit FIFO will be lost if the FIFO is
        * disabled. uart_tx_wait_blocking() can be called before this
        * function to avoid this.
        *
        * This function should not be called from an interrupt context, and the UART
        * interrupt should be disabled when calling this function. */
        uart_set_fifo_enabled(inst, self->config.use_fifo);
        // enabling this without any delay is causing a ghost 0 char in the rbuf on first receive?
    }

    // these are the rp2 defaults, if config is different then update
    if (self->config.bit_size != SERIAL_DATABITS_8 || 
        self->config.parity != SERIAL_PARITY_NONE || 
        self->config.stop_bits != SERIAL_STOP_BITS_1) {
        uart_set_format(inst, self->config.bit_size, self->config.stop_bits, (uart_parity_t)self->config.parity);
    }

    self->irq = board_get_irq_type(sys.board, IRQ_TYPE_UART, self->inst_num);
    self->irq->impl = self;

    uart_tx_wait_blocking(inst);

    while (uart_is_readable(inst)) {
        // clear the buffer of any existing noise
        uart_getc(inst);
    }

    return CODE_SUCCESS;
}

void hal_uart_reconfigure(uart_t *self) {
    uart_inst_t *inst = self->impl;
    self->baud_actual = uart_set_baudrate(inst, self->config.baud);
    uart_set_format(inst, self->config.bit_size, self->config.stop_bits, (uart_parity_t)self->config.parity);
}

static code_t __setup_irq(uart_t *self) {
    uart_inst_t *inst = self->impl;
    irq_set_exclusive_handler(UART_IRQ(self->inst_num), UART_IRQ_HANDLER(self->inst_num));
    irq_set_priority(UART_IRQ(self->inst_num), self->irq->priority);
    irq_set_enabled(UART_IRQ(self->inst_num), self->irq->enabled);

    uart_set_irq_enables(inst, has_flags(self->irq->flags, IRQ_FLAG_RX), has_flags(self->irq->flags, IRQ_FLAG_TX));
    return CODE_SUCCESS;
}

code_t rp2_uart_irq_enable(irq_t *irq, bool enable) {
    if (enable) {
        if (!has_flags(irq->flags, IRQ_FLAG_RX) && !has_flags(irq->flags, IRQ_FLAG_TX)) {
            return error(CODE_ERROR, "uart irq must have RX and/or TX flags set to enable");
        }
    } else {
        if (has_flags(irq->flags, IRQ_FLAG_RX) || has_flags(irq->flags, IRQ_FLAG_TX)) {
            return error(CODE_ERROR, "uart irq must not have RX and/or TX flags set to disable");
        }
    }

    return __setup_irq(irq->impl);
}
