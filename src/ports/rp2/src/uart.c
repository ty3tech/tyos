#include "t3/rp2/core.h"
#include "t3/hal/uart.h"
#include "t3/io/irq.h"
#include "t3/io/board.h"
#include "t3/sys/os.h"
#include "hardware/uart.h"
#include "t3/stream.h"
#include "t3/bin.h"
#include "t3/time.h"


static void __uart0_irq_handler();
static void __uart1_irq_handler();


#define UART_STREAM_BUF_SIZE 256
#define UART_DEF_TIMEOUT_MS 2000

// TODO: pre-alloc these? or use a ring buffer?
byte_t __uart0_read_buf[UART_STREAM_BUF_SIZE] = {0};
byte_t __uart1_read_buf[UART_STREAM_BUF_SIZE] = {0};
ring_buffer_t __uart0_rbuf = {0};
ring_buffer_t __uart1_rbuf = {0};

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

#define UART_GET_RBUF(n) \
(n == 0 ? &__uart0_rbuf : \
(n == 1 ? &__uart1_rbuf : NULL))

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

static bool __uart_stream_can_read(stream_t *stream) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;

    if (uart->config.use_rx_rbuf) {
        ring_buffer_t *rbuf = UART_GET_RBUF(uart->inst_num);
        return ring_buffer_can_read(rbuf);
    } else {    
        return uart_is_readable(inst);
    }
}

static bool __uart_stream_can_write(stream_t *stream) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    return uart_is_writable(inst);
}

static code_t __uart_stream_read_byte(stream_t *stream, byte_t *out) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    ring_buffer_t *rbuf = UART_GET_RBUF(uart->inst_num);
    return bin_read_byte_into(&rbuf->reader, out);
    
    if (uart_is_readable_within_us(inst, stream->cfg.timeout)) {
        bin_reader_t *reader = (bin_reader_t *)stream->input;
        *out = uart_getc(inst);
        return CODE_SUCCESS;
    } else {
        return CODE_NO_DATA;
    }
}

static code_t __uart_stream_write_byte(stream_t *stream, byte_t *value) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;

    if (uart_is_writable(inst) || __wait_for_tx(uart, stream)) {
        uart_putc(inst, *value);
        return CODE_SUCCESS;
    } else {
        return CODE_INVALID_ACTION;
    }
}

static code_t __uart_stream_read(stream_t *stream, void *pdata, len_t size) {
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
        debug("  uart: read byte %i/%i: 0x%x", read, size, b);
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

static code_t __uart_stream_write(stream_t *stream, void *pdata, len_t size) {
    uart_t *uart = stream->impl;
    uart_inst_t *inst = uart->impl;
    len_t max_size = 0;

    if (pdata == NULL) {
        pdata = ((bytes_t *)stream->output)->buf;
        max_size = ((bytes_t *)stream->input)->size;
    }

    len_t written = 0;

    uart_write_blocking(inst, pdata, size);

    uart_tx_wait_blocking(inst);

    // while (written < size && (uart_is_writable(inst) || __wait_for_tx(uart, stream))) {
    //     if (max_size > 0 && written >= max_size) {
    //         return CODE_OVERFLOW;
    //     }
    //     char b = *((byte_t *)pdata + written++);
    //     uart_putc(inst, b);
    //     uart_tx_wait_blocking(inst);
    //     debug("  uart: wrote byte %i/%i: 0x%x", written - 1, size, b);
    // }
    // if (written < size) {
    //     return CODE_TIMEOUT;
    // }

    return CODE_SUCCESS;
}


static byte_t *__uart_read_to_end(uart_t *self, unsigned int *len) {
    uart_inst_t *inst = self->impl;
    unsigned int i = 0;
    unsigned int total = 0;

    byte_t *result = NULL;
    bin_writer_t *writer = self->stream.input;
    ring_buffer_t *rbuf = UART_GET_RBUF(self->inst_num);
    // byte_t *buf = (byte_t*)self->stream.input;

    while (__uart_stream_can_read(&self->stream)) {
        ring_buffer_write_byte(rbuf, uart_getc(inst));
        // buf[i] = uart_getc(inst);
        // i++;

        // if (i >= UART_STREAM_BUF_SIZE) {
        //     result = trealloc(result, total);
        //     memcpy(result + total, buf, i);
        //     total += i;
        //     i = 0;
        // }
    }

    // if (i > 0) {
    //     result = trealloc(result, total);
    //     memcpy(result + total, buf, i);
    //     total += i;
    // }

    // *len = total;
    return result;
}

static void __uart_irq_handler(uart_t *self) {
    // int len = 0;
    uart_inst_t *inst = self->impl;
    bin_writer_t *writer = self->stream.input;
    ring_buffer_t *rbuf = UART_GET_RBUF(self->inst_num);
    len_t cnt = 0;
    byte_t b = 0;

    while (uart_is_readable(inst)) {
        b = uart_getc(inst);
        ring_buffer_write_byte(rbuf, b);
        // debug("  << byte: 0x%x", b);
        cnt++;
    }

    // debug("uart received %i bytes", cnt);
    // byte_t *data = __uart_read_to_end(self, &len);
    // bytes_t rxdata = { data, len };
    event_emit(&self->irq_rx.on_trigger, self, &self->irq_rx);
    // tfree(data, sizeof(byte_t) * len);
}

__attribute__((interrupt("IRQ"))) static void __uart0_irq_handler() {
    __uart_irq_handler(UART_GET_INST(0));
}

__attribute__((interrupt("IRQ"))) static void __uart1_irq_handler() {
    __uart_irq_handler(UART_GET_INST(1));
}

void __uart_irq_init(uart_t *self) {
    uart_inst_t *inst = self->impl;
    self->irq_rx.type = IRQ_TYPE_UART_RX;
    self->irq_rx.id = UART_IRQ(self->inst_num);
    self->irq_rx.impl = self;
    self->irq_rx.priority = 0;
    self->irq_rx.enabled = false;
    self->irq_rx.handler = UART_IRQ_HANDLER(self->inst_num);

    event_init(&self->irq_rx.on_trigger);
}

void hal_uart_def_config(uart_config_t *config) {
    config->baud = 56000;
    // config->baud = 115200;
    config->bit_size = SERIAL_DATABITS_8;
    config->parity = SERIAL_PARITY_NONE;
    config->stop_bits = SERIAL_STOP_BITS_1;
    config->use_fifo = false;
    config->cts = NULL;
    config->rts = NULL;
    config->use_rx_rbuf = true;
}

code_t hal_uart_init(uart_t *self, inst_num_t inst_num) {
    uart_inst_t *inst = UART_IMPL(inst_num);
    
    if (uart_is_enabled(inst)) {
        warn("uart%i is already enabled", inst_num);
    }

    if (self->config.use_rx_rbuf) {
        ring_buffer_init(UART_GET_RBUF(inst_num), UART_STREAM_BUF_SIZE, bytes_wrap(__uart0_read_buf, UART_STREAM_BUF_SIZE));
    }

    self->stream.impl = self;

    // bin_stream_init_from_rbuf(&self->stream, UART_GET_RBUF(inst_num));

    stream_init(&self->stream);
    self->stream.impl = self;
    self->stream.input = bin_writer_create(bytes_alloc(UART_STREAM_BUF_SIZE), 0, true);
    self->stream.output = bytes_alloc(UART_STREAM_BUF_SIZE);
    self->stream.can_read = &__uart_stream_can_read;
    self->stream.can_write = &__uart_stream_can_write;
    self->stream.read_byte = &__uart_stream_read_byte;
    self->stream.write_byte = &__uart_stream_write_byte;
    self->stream.read = &__uart_stream_read;
    self->stream.write = &__uart_stream_write;

    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.timeout = time_convert(UART_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);

    self->impl = inst;
    self->baud_actual = uart_init(inst, self->config.baud);

    if (self->baud_actual == 0) {
        error(CODE_ERROR, "uart%i failed to initialize", inst_num);
        return CODE_ERROR;
    } else if (self->baud_actual != self->config.baud) {
        warn("uart%i baud rate set to %i, requested %i", inst_num, self->baud_actual, self->config.baud);
    }

    self->inst_num = inst_num;

    if (self->board != NULL) {
        if (self->tx == NULL) {
            self->tx = board_claim_pin(self->board, UART_GET_DEF_TX(inst_num));
        }
        if (self->rx == NULL) {
            self->rx = board_claim_pin(self->board, UART_GET_DEF_RX(inst_num));
        }
    }

    if (self->tx != NULL) {
        io_pin_set_function(self->tx->pin_num, IO_PIN_FUNC_UART);
    } else if (!io_pin_is_locked(UART_GET_DEF_TX(inst_num))) {
        io_pin_set_function(UART_GET_DEF_TX(inst_num), IO_PIN_FUNC_UART);
    }
    if (self->rx != NULL) {
        io_pin_set_function(self->rx->pin_num, IO_PIN_FUNC_UART);
    } else if (!io_pin_is_locked(UART_GET_DEF_RX(inst_num))) {
        io_pin_set_function(UART_GET_DEF_RX(inst_num), IO_PIN_FUNC_UART);
    }

    uart_set_translate_crlf(inst, false);

    UART_SET_INST(inst_num, self);
    bool use_cts = false;
    bool use_rts = false;
    if (self->config.cts != NULL) {
        if (io_pin_set_function(self->config.cts->pin_num, IO_PIN_FUNC_UART)) {
            debug("enabling CTS pin %i for uart%i", self->config.cts->pin_num, inst_num);
            use_cts = true;
        } else {
            error(CODE_ERROR, "failed to set CTS pin %i for uart%i", self->config.cts->pin_num, inst_num);
        }
    }
    if (self->config.rts != NULL) {
        if (io_pin_set_function(self->config.rts->pin_num, IO_PIN_FUNC_UART)) {
            debug("enabling RTS pin %i for uart%i", self->config.rts->pin_num, inst_num);
            use_rts = true;
        } else {
            error(CODE_ERROR, "failed to set RTS pin %i for uart%i", self->config.rts->pin_num, inst_num);
        }
    }
    uart_set_hw_flow(inst, use_cts, use_rts);
    uart_set_fifo_enabled(inst, self->config.use_fifo);

    // these are the rp2 defaults, if config is different then update
    if (self->config.bit_size != SERIAL_DATABITS_8 || 
        self->config.parity != SERIAL_PARITY_NONE || 
        self->config.stop_bits != SERIAL_STOP_BITS_1) {
        uart_set_format(inst, self->config.bit_size, self->config.stop_bits, (uart_parity_t)self->config.parity);
    }

    __uart_irq_init(self);

    self->stream.irq_rx = &self->irq_rx;

    return CODE_SUCCESS;
}

void hal_uart_configure(uart_t *self) {
    uart_inst_t *inst = self->impl;
    self->baud_actual = uart_set_baudrate(inst, self->config.baud);
    uart_set_format(inst, self->config.bit_size, self->config.stop_bits, (uart_parity_t)self->config.parity);
}

code_t uart_irq_rx_enable(irq_t *irq, bool enable) {
    uart_t *self = irq->impl;
    uart_inst_t *inst = self->impl;
    self->irq_rx.enabled = true;
    irq_set_exclusive_handler(UART_IRQ(self->inst_num), UART_IRQ_HANDLER(self->inst_num));
    irq_set_priority(UART_IRQ(self->inst_num), self->irq_rx.priority);
    irq_set_enabled(UART_IRQ(self->inst_num), true);
    uart_set_irq_enables(inst, enable, false);
    return CODE_SUCCESS;
}


code_t uart_irq_rx_disable(irq_t *irq) {
    uart_t *self = irq->impl;
    uart_inst_t *inst = self->impl;
    self->irq_rx.enabled = false;
    irq_set_enabled(UART_IRQ(self->inst_num), false);
    irq_remove_handler(UART_IRQ(self->inst_num), UART_IRQ_HANDLER(self->inst_num));
    uart_set_irq_enables(inst, false, false);
    return CODE_SUCCESS;
}