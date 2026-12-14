#include "t3/rp2/uart.h"
#include "t3/hal/uart.h"
#include "t3/rp2/irq.h"
#include "t3/io/board.h"
#include "t3/sys/kernel.h"
#include "t3/core/log.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "t3/core/stream.h"
#include "t3/core/bin.h"
#include "t3/core/time.h"



#if OS_CAPS(IO_UART)

#define UART_LOG_RX_TX 0

static void __uart0_irq_rx_handler();
static void __uart1_irq_rx_handler();


#define UART_STREAM_BUF_SIZE 256

// TODO: pre-alloc these? or use a ring buffer?
// byte_t __uart0_read_buf[UART_STREAM_BUF_SIZE] = {0};
// byte_t __uart1_read_buf[UART_STREAM_BUF_SIZE] = {0};
ring_buffer_t __uart0_rx_rbuf = {0};
ring_buffer_t __uart0_tx_rbuf = {0};
ring_buffer_t __uart1_rx_rbuf = {0};
ring_buffer_t __uart1_tx_rbuf = {0};

#define PIN_SCHEME PIN_NUM_SCHEME_GPIO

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
// all instances can share this config since they pass in the instance number
static uart_activate_config_t __activate_config;



// static code_t __uart_stream_seek(stream_t *stream, stream_channel_t channel, len_t pos, void **pout) {
//     if_try(__uart_stream_set_pos(stream, channel, pos)) {
//         ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
//         if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
//             (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
//             *pout = rbuf->writer.data->buf + rbuf->writer.pos;
//         } else {
//             *pout = rbuf->reader.data->buf + rbuf->reader.pos;
//         }

//         return CODE_SUCCESS;
//     } else {
//         return CODE_INVALID_ARGS;
//     }
// }

// len_t __uart_stream_get_len(struct __stream *stream, stream_channel_t channel) {
//     uart_t *self = stream->impl;
    
//     if (self->config.use_rbufs) {
//         ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
//         if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
//             (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
//             return rbuf->writer.len;
//         } else {
//             return rbuf->reader.len;
//         }
//     } else {
//         return CODE_UNSUPPORTED;
//     }

//     return CODE_SUCCESS;
// }

// index_t __uart_stream_get_pos(struct __stream *stream, stream_channel_t channel) {
//     uart_t *self = stream->impl;
    
//     if (self->config.use_rbufs) {
//         ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
//         if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
//             (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
//             return rbuf->writer.pos;
//         } else {
//             return rbuf->reader.pos;
//         }
//     } else {
//         return CODE_UNSUPPORTED;
//     }

//     return CODE_SUCCESS;
// }

// len_t __uart_stream_get_size(struct __stream *stream, stream_channel_t channel) {
//     uart_t *self = stream->impl;
    
//     if (self->config.use_rbufs) {
//         ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
//         if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
//             (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
//             return rbuf->writer.data->size;
//         } else {
//             return rbuf->reader.data->size;
//         }
//     } else {
//         return CODE_UNSUPPORTED;
//     }

//     return CODE_SUCCESS;
// }

// code_t __uart_stream_set_pos(struct __stream *stream, stream_channel_t channel, len_t pos) {
//     uart_t *self = stream->impl;
    
//     if (self->config.use_rbufs) {
//         ring_buffer_t *rbuf = (channel == STREAM_CHANNEL_INPUT) ? self->stream.input : self->stream.output;
//         if ((stream->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE && channel == STREAM_CHANNEL_INPUT) ||
//             (stream->cfg.polarity == STREAM_POLARITY_TX_READ_RX_WRITE && channel == STREAM_CHANNEL_OUTPUT)) {
//             rbuf->writer.pos = pos;

//             while (rbuf->writer.pos > rbuf->writer.data->size) {
//                 rbuf->writer.pos -= rbuf->writer.data->size;
//             }
//         } else {
//             rbuf->reader.pos = pos;

//             while (rbuf->reader.pos > rbuf->reader.data->size) {
//                 rbuf->reader.pos -= rbuf->reader.data->size;
//             }
//         }
//     } else {
//         return CODE_UNSUPPORTED;
//     }

//     return CODE_SUCCESS;
// }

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

// Moves bytes from the tx ring buffer to the hardware for as long as its fifo takes them.
// This is what the tx interrupt does. The caller must have the uart interrupt masked.
static void __uart_tx_pump(uart_inst_t *inst, ring_buffer_t *rbuf) {
    byte_t b = 0;
    while (uart_is_writable(inst) && ring_buffer_can_read(rbuf)) {
        if (ring_buffer_read_byte(rbuf, &b) < CODE_SUCCESS) {
            break;
        }
        uart_putc(inst, b);
    }
}

// Queues bytes for sending. Bytes go straight to the hardware while the ring buffer is
// empty and the fifo has room, which is also what starts the tx interrupts: the hardware
// only raises one when its fifo drains, so the ring buffer is never looked at unless
// something was written to the fifo first. The rest goes into the ring buffer.
//
// When the ring buffer is full this waits for room, and moves bytes to the hardware
// itself while it waits. So it also works when the tx interrupt can't run: inside another
// interrupt handler, or with interrupts off. With a stream timeout of 0 it does not wait.
// Returns CODE_OVERFLOW if bytes had to be left out. Nothing queued earlier is overwritten.
//
// The uart interrupt is masked (on this core) while the ring buffer is used here, since
// its handler reads the same ring buffer.
static code_t __uart_tx_queue(uart_t *uart, stream_t *stream, byte_t *data, len_t size) {
    uart_inst_t *inst = uart->impl;
    ring_buffer_t *rbuf = uart->stream.output;
    len_t capacity = rbuf->reader.data->size;
    uint irq_num = UART_IRQ_NUM(inst);
    code_t result = CODE_SUCCESS;
    stopwatch_timer_t timer = {0};
    bool waiting = false;
    len_t i = 0;

    bool irq_was_enabled = irq_is_enabled(irq_num);
    irq_set_enabled(irq_num, false);

    if (!ring_buffer_can_read(rbuf)) {
        while (i < size && uart_is_writable(inst)) {
            uart_putc(inst, data[i++]);
        }
    }

    while (i < size) {
        if (ring_buffer_get_len(rbuf, RING_BUFFER_DIR_READ) < capacity) {
            result = ring_buffer_write_byte(rbuf, data + i);
            if (FAILURE) {
                break;
            }
            i++;
            waiting = false;
            continue;
        }

        // full: make room
        __uart_tx_pump(inst, rbuf);
        if (ring_buffer_get_len(rbuf, RING_BUFFER_DIR_READ) < capacity) {
            continue;
        }
        if (stream->cfg.timeout == 0) {
            result = CODE_OVERFLOW;
            break;
        }
        if (!waiting) {
            // the timeout is for one byte's worth of room, not for the whole write
            stopwatch_timer_init(&timer, &sys.clk, "uart_tx", stream->cfg.timeout, TIME_PREC_TICKS, true);
            waiting = true;
        } else if (stopwatch_timer_has_elapsed(&timer)) {
            result = CODE_OVERFLOW;
            break;
        }
        tight_loop_contents();
    }

    irq_set_enabled(irq_num, irq_was_enabled);
    return result;
}

static code_t __uart_stream_write_byte(stream_t *stream, void *value) {
    code_t result = CODE_RESOURCE_UNAVAILABLE;
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;

    if (uart->config.use_rbufs) {
        result = __uart_tx_queue(uart, stream, value, 1);
    } else if (stream->cfg.timeout > 0) {
        if (uart_is_writable(inst) || __wait_for_tx(uart, stream)) {
            uart_putc(inst, *(byte_t*)value);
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
        result = __uart_tx_queue(uart, stream, pvalue, size);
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
    } 
    // else {
    //     stream_event_args_t args = {
    //         .stream = &uart->stream,
    //         .event_id = STREAM_EVENT_TX,
    //         .code = result,
    //         .len = total,
    //         .src = uart,
    //         .result = NULL,
    //         .is_irq = true
    //     };

    //     if (uart->irq != NULL) {
    //         // TODO: need a more elegant way for harware to inform IRQ that an event has occured
    //         // shouldn't be reaching through it and triggering it's event_manager
    //         event_manager_emit(&uart->irq->events, &IRQ_EVENT_TX, uart->irq, uart);
    //     }
        
    //     event_manager_emit(&uart->stream.events, &STREAM_EVENT_TX, &uart->stream, &args);
    // }

    try(__activate_config.trigger_event(uart, UART_EVENT_TX, total, result));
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
        // can always write to the rbuf, it will be written to the hw when it is ready.
        // a write waits for room when the rbuf is full (see __uart_tx_queue)
        return true;
    } else {
        uart_inst_t *inst = uart->impl;
        return uart_is_writable(inst);
    }
}

    // code_t(*read_byte)(struct __stream *stream, void *b); 
static code_t __uart_stream_read_byte(stream_t *stream, void *out) {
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
            char b = uart_getc(inst);
            memcpy(out, &b, 1);
#if UART_LOG_RX_TX
            debug("    uart_stream_read_byte: getc 0x%x", *out);
#endif
            return CODE_SUCCESS;
        } else {
            return CODE_NO_DATA;
        }
    }
}

static len_t __uart_stream_read(stream_t *stream, void *pdata, len_t size) {
    // TODO: ring_buffer_read_bytes
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    len_t max_size = 0;

    if (uart->config.use_rbufs) {
        ring_buffer_t *rbuf = stream->input; // UART_GET_RX_RBUF(uart->inst_num);
        max_size = ring_buffer_get_len(rbuf, RING_BUFFER_DIR_READ);
        len_t read = 0;
        while (ring_buffer_can_read(rbuf)) {
            if_try(ring_buffer_read_byte(rbuf, pdata++)) {
                if (++read >= size || read >= max_size) {
                    break;
                }
            } else {
                error(_os_code, "error while reading byte from uart%i", uart->inst_num);
                break;
            }
        }
        return read;
    } else {
        if (pdata == NULL) {
            if (stream->input != NULL) {
                pdata = ((bytes_t *)stream->input)->buf;
                max_size = ((bytes_t *)stream->input)->size;
            } else {
                error(CODE_NULL_REF, "uart%i stream input buffer is null and no buf ptr provided", uart->inst_num);
                return 0;
            }
        }

        int read = 0;
        
        // while (read < size && (uart_is_readable(inst) || __wait_for_rx(uart, stream))) {
        while (read < size && uart_is_readable_within_us(inst, stream->cfg.timeout)) {
            if (max_size > 0 && read >= max_size) {
                error(CODE_OVERFLOW, "uart%i overflow error: max_size=%i, read=%i", uart->inst_num, max_size, read);
                return read;
            }
            if (uart_get_hw(inst)->dr & 0xf00) {
                // overrun bit error
                error(CODE_OVERFLOW, "uart%i overflow error: dr=0x%x", uart->inst_num, uart_get_hw(inst)->dr);
                return read;
            }
            byte_t b = uart_getc(inst);
            // debug("  uart: read byte %i/%i: 0x%x", read, size, b);
            memcpy(pdata + read++, &b, 1);
        }

        if (read < size) {
            if (stream->cfg.timeout > 0) {
                error(CODE_TIMEOUT, "__uart_stream_read: timeout waiting for data");
            } else {
                error(CODE_NO_DATA, "__uart_stream_read: failed to read requested data");
            }
        }

        return read;
    }
}

// TODO: not in use?
static byte_t *__uart_read_to_end(uart_t *self, unsigned int *len) {
    uart_inst_t *inst = self->impl;
    unsigned int total = 0;

    byte_t *result = NULL;
    ring_buffer_t *rbuf = self->stream.input;
    code_t code;
    char b;

    while (__uart_stream_can_read(&self->stream)) {
        b = uart_getc(inst);
        code = ring_buffer_write_byte(rbuf, &b);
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
            result = ring_buffer_write_byte(rbuf, &b);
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
    } 
    // else {
    //     stream_event_args_t args = {
    //         .stream = &self->stream,
    //         .event_id = STREAM_EVENT_RX,
    //         .len = total,
    //         .src = self,
    //         .code = result,
    //         .result = NULL,
    //         .is_irq = true
    //     };

    //     if (self->irq != NULL) {
    //         // TODO: need a more elegant way for harware to inform IRQ that an event has occured
    //         // shouldn't be reaching through it and triggering it's event_manager
    //         event_manager_emit(&self->irq->events, &IRQ_EVENT_RX, self->irq, self);
    //     }
    //     event_manager_emit(&self->stream.events, &STREAM_EVENT_RX, &self->stream, &args);
    // }

    try(__activate_config.trigger_event(self, UART_EVENT_RX, total, result));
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
    if (self->irq != NULL) {
        irq_begin_active(self->irq);
    }
    uart_inst_t *inst = self->impl;
    uart_hw_t *hw = uart_get_hw(inst);

    if (hw->ris & UART_UARTRIS_TXRIS_BITS) {
        // tx irq triggered   
        hw_set_bits(&hw->icr, UART_UARTICR_TXIC_BITS);
        __uart_irq_tx_handler(self);
    }

    // there are 2 rx interrupts, one for the rx fifo and one for the rx timeout
    // the rx fifo interrupt is triggered when the fifo is over a certain threshold
    // the rx timeout interrupt is triggered when the fifo not is empty for a certain amount of time (trailing characters)
    if (has_flags(hw->ris, UART_UARTRIS_RXRIS_BITS)) {
        // rx irq triggered   
        hw_set_bits(&hw->icr, UART_UARTICR_RXIC_BITS);
        __uart_irq_rx_handler(self);
    }
    if (has_flags(hw->ris, UART_UARTRIS_RTRIS_BITS)) {
        // rx fifo timeout irq triggered   
        hw_set_bits(&hw->icr, UART_UARTICR_RTIC_BITS);
        __uart_irq_rx_handler(self);
    }

    if (__uart_has_error(hw)) {
        // rx timeout irq triggered
        uart_error_mask_t err_mask = __uart_get_error_mask(hw);
        __uart_clear_error_mask(hw);
        event_manager_emit(&self->irq->events, &IRQ_EVENT_ERROR, self->irq, &err_mask);
    }

    if (self->irq != NULL) {
        irq_end_active(self->irq);
    }
}

// __attribute__((interrupt("IRQ"))) 
static void __uart0_irq_handler() {
    __uart_irq_handler(UART_GET_INST(0));
}

// __attribute__((interrupt("IRQ"))) 
static void __uart1_irq_handler() {
    __uart_irq_handler(UART_GET_INST(1));
}



static void __uart_stream_init(uart_t *self, code_t (*base_init)(uart_t *self, bool alloc_buffers)) {
    if (base_init != NULL) {
    base_init(self, false);
    }

    if (self->config.use_rbufs) {
        bin_init_t init = {
            .type = BIN_INIT_ALLOC_SIZE,
            .alloc_size = UART_STREAM_BUF_SIZE,
        };
        ring_buffer_init(UART_GET_RX_RBUF(self->inst_num), &init);
        ring_buffer_init(UART_GET_TX_RBUF(self->inst_num), &init);
        self->stream.input = UART_GET_RX_RBUF(self->inst_num);
        self->stream.output = UART_GET_TX_RBUF(self->inst_num);
    } else {
        // TODO: verify non-rbuf actually works or get rid of the option
        self->stream.input = bin_writer_create(bytes_alloc(UART_STREAM_BUF_SIZE)->ibuf, 0, DATABOUNDS_EXPAND);
        self->stream.output = bin_reader_create(bytes_alloc(UART_STREAM_BUF_SIZE)->ibuf, 0, DATABOUNDS_EXPAND);
    }

    self->stream.read_byte = __uart_stream_read_byte;
    self->stream.write_byte = __uart_stream_write_byte;
    self->stream.read = __uart_stream_read;
    self->stream.write = __uart_stream_write;

    // set these temporariily to detect the permissions in stream_auto_detect_caps
    self->stream.can_read = stream_caps_true;
    self->stream.can_write = stream_caps_true; 

    stream_auto_detect_caps(&self->stream, false, true);

    // then change them back
    self->stream.can_write = __uart_stream_can_write;
    self->stream.can_read = __uart_stream_can_read;
}

void hal_uart_def_config(uart_config_t *config, inst_num_t inst_num) {
    // config->baud = 28800;
    // config->baud = 56000;
    config->baud = 115200;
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

code_t hal_uart_init(uart_t *self) {
    validate(self->inst_num < 2);
    return CODE_SUCCESS;
}


code_t hal_uart_activate(uart_t *self, uart_activate_config_t *config) {
    uart_inst_t *inst = UART_IMPL(self->inst_num);
    
    if (uart_is_enabled(inst)) {
        warn("uart%i is already enabled", self->inst_num);
    }

    self->impl = inst;

    __activate_config = *config;

    __uart_stream_init(self, config->init_stream);

    self->baud_actual = uart_init(inst, self->config.baud);

    if (self->baud_actual == 0) {
        error(CODE_ERROR, "uart%i failed to initialize", self->inst_num);
        return CODE_ERROR;
    } else if (self->baud_actual != self->config.baud) {
        warn("uart%i baud rate set to %i, requested %i", self->inst_num, self->baud_actual, self->config.baud);
    }

    code_t result = CODE_SUCCESS;
    if (self->board != NULL) {
        if (self->tx == NULL) {
            result = board_try_claim_pin(self->board, UART_GET_DEF_TX(self->inst_num), PIN_SCHEME, self->tx);
        }
        if (self->rx == NULL) {
            result = board_try_claim_pin(self->board, UART_GET_DEF_RX(self->inst_num), PIN_SCHEME, self->rx);
        }
    }

    if (self->tx == NULL) {
        if (!board_try_claim_pin(sys.board, UART_GET_DEF_TX(self->inst_num), PIN_SCHEME, self->tx)) {
            return error(CODE_ERROR, "failed to set uart%i tx pin", self->inst_num);
        }
    }
    self->tx->func.set(self->tx, IO_PIN_FUNC_UART);


    if (self->rx == NULL) {
        if (!board_try_claim_pin(sys.board, UART_GET_DEF_RX(self->inst_num), PIN_SCHEME, self->rx)) {
            return error(CODE_ERROR, "failed to set uart%i rx pin", self->inst_num);
        }
    }
    self->rx->func.set(self->rx, IO_PIN_FUNC_UART);

    uart_set_translate_crlf(inst, self->config.translate_crlf);

    UART_SET_INST(self->inst_num, self);
    bool use_cts = false;
    bool use_rts = false;
    if (self->config.cts != NULL) {
        debug("enabling CTS pin %i for uart%i", self->config.cts->pin_num, self->inst_num);
        io_pin_config_in(self->config.cts, IO_PIN_FUNC_GPIO, IO_PULL_UP, false);
        use_cts = true;
    }
    if (self->config.rts != NULL) {
        debug("enabling RTS pin %i for uart%i", self->config.rts->pin_num, self->inst_num);
        io_pin_config_out(self->config.rts, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
        use_rts = true;
    }
    uart_set_hw_flow(inst, use_cts, use_rts);

    uart_set_fifo_enabled(inst, self->config.use_fifo);
    // if (self->config.use_fifo) {
    //     /* The UART is paused for around two character periods whilst the settings are
    //     * changed. Data received during this time may be dropped by the UART.
    //     *
    //     * Any characters still in the transmit FIFO will be lost if the FIFO is
    //     * disabled. uart_tx_wait_blocking() can be called before this
    //     * function to avoid this.
    //     *
    //     * This function should not be called from an interrupt context, and the UART
    //     * interrupt should be disabled when calling this function. */
    //     uart_set_fifo_enabled(inst, self->config.use_fifo);
    //     // enabling this without any delay is causing a ghost 0 char in the rbuf on first receive?
    // }

    // these are the rp2 defaults, if config is different then update
    if (self->config.bit_size != SERIAL_DATABITS_8 || 
        self->config.parity != SERIAL_PARITY_NONE || 
        self->config.stop_bits != SERIAL_STOP_BITS_1) {
        uart_set_format(inst, self->config.bit_size, self->config.stop_bits, (uart_parity_t)self->config.parity);
    }

#if OS_CAPS(IO_IRQ)
    self->irq = board_get_irq_type(sys.board, IRQ_TYPE_UART, self->inst_num);
    self->irq->impl = self;
#endif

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

    if (self->irq == NULL) {
        // TODO: don't fail here but need to notify and find out why...
        // should we attempt to set it from the board again here?
        warn("uart%i irq is not initialized, attempting to get it from the board", self->inst_num);
        self->irq = board_get_irq_type(sys.board, IRQ_TYPE_UART, self->inst_num);

        if (self->irq == NULL) {
            return error(CODE_ERROR, "uart%i irq is not initialized", self->inst_num);
        }
    }
    
    irq_set_handler(self->irq, UART_IRQ_HANDLER(self->inst_num));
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

static code_t __rp2_uart_irq_post_enable(irq_t *irq, bool enable) {
    uart_t *self = irq->impl;
    uart_inst_t *inst = self->impl;
    uart_set_irq_enables(inst, enable && has_flags(irq->flags, IRQ_FLAG_RX), enable && has_flags(irq->flags, IRQ_FLAG_TX));
    return CODE_SUCCESS;
}


INITIALIZER void __rp2_uart_init() {
    // any necessary initialization for rp2 uart port
    rp2_irq_register_irq_init(IRQ_TYPE_UART, rp2_uart_irq_enable, __rp2_uart_irq_post_enable);
}


#endif