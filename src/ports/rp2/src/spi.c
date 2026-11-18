#include "t3/rp2/spi.h"
#include "t3/rp2/time.h"
#include "t3/rp2/irq.h"
#include "t3/io/spi.h"
#include "t3/io/board.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/core/stream.h"
#include "t3/io/irq.h"

#if HAL_CAPS(SPI)

#include "hardware/sync.h"

#define RP2_SPI_FIFO_WIDTH 16
#define RP2_SPI_FIFO_DEPTH 8
#define RP2_SPI_FIFO_SIZE (RP2_SPI_FIFO_WIDTH * RP2_SPI_FIFO_DEPTH)

#define IO_SPI_NO_INSTANCE 0xff
#define SPI_STREAM_BUF_SIZE RP2_SPI_FIFO_SIZE
#ifndef SPI_DEF_BAUDRATE
#endif

#define SPI_DEF_TIMEOUT_MS 2000
#define PIN_SCHEME PIN_NUM_SCHEME_GPIO

void __spi0_irq_rx_handler();
void __spi1_irq_rx_handler();

spi_bus_t *spi0_inst = NULL;
spi_bus_t *spi1_inst = NULL;

// TODO: use ring buffer instead?
byte_t __spi0_rx_buf[SPI_STREAM_BUF_SIZE];
byte_t __spi0_tx_buf[SPI_STREAM_BUF_SIZE];
byte_t __spi1_rx_buf[SPI_STREAM_BUF_SIZE];
byte_t __spi1_tx_buf[SPI_STREAM_BUF_SIZE];
bytes_t __spi0_rx_bytes;
bytes_t __spi1_rx_bytes;

// receive state per instance. the IRQ handler moves bytes from the 8-entry hardware
// FIFO into the rx buffer above, and __spi_read_to_end hands them to the reader.
// rx_count: bytes waiting in the rx buffer
// rx_lost: bytes dropped because the hardware FIFO or the rx buffer was full
static volatile len_t __spi_rx_count[2] = {0, 0};
static volatile len_t __spi_rx_lost[2] = {0, 0};

#define SPI_GET_IMPL(n) \
(n == 0 ? spi0 : \
(n == 1 ? spi1 : NULL))

#define SPI_INIT_BUFFERS(n) \
    if (n == 0) { \
        bytes_init(&__spi0_rx_bytes, __spi0_rx_buf, SPI_STREAM_BUF_SIZE, true); \
    } else if (n == 1) { \
        bytes_init(&__spi1_rx_bytes, __spi1_rx_buf, SPI_STREAM_BUF_SIZE, true); \
    } 

#define SPI_GET_RX_BUF(n) \
(n == 0 ? (&__spi0_rx_bytes) : \
(n == 1 ? (&__spi1_rx_bytes) : NULL))

#define SPI_GET_TX_BUF(n) \
(n == 0 ? __spi0_tx_buf : \
(n == 1 ? __spi1_tx_buf : NULL))

#define SPI_GET_IRQ(n) \
(n == 0 ? SPI0_IRQ : \
(n == 1 ? SPI1_IRQ : 0))

#define SPI_GET_IRQ_HANDLER(n) \
(n == 0 ? &__spi0_irq_rx_handler : \
(n == 1 ? &__spi1_irq_rx_handler : NULL))

#define SPI_SET_INST(n, inst) \
if (n == 0) spi0_inst = inst; \
else if (n == 1) spi1_inst = inst

#define SPI_GET_INST(n) \
(n == 0 ? spi0_inst : \
(n == 1 ? spi1_inst : NULL))

// TODO: these seem consistent between rp2040 and rp2350, but if that ever
// changes these should move into the controller specific implementation files
#define SPI_GET_DEF_INST_NUM() PICO_DEFAULT_SPI

#define SPI_GET_DEF_SCK(n) \
(n == 0 ? PICO_DEFAULT_SPI_SCK_PIN : \
(n == 1 ? 10 : -1))

// The default data pins are named by what the hardware does with them. A TX pin is
// always an output and an RX pin is always an input, whether the instance is a master
// or a slave. MOSI and MISO name the signals instead, so which pin carries which
// depends on the mode: see hal_spi_bus_get_default_pins.
#define SPI_GET_DEF_TX(n) \
(n == 0 ? PICO_DEFAULT_SPI_TX_PIN : \
(n == 1 ? 11 : -1))

#define SPI_GET_DEF_RX(n) \
(n == 0 ? PICO_DEFAULT_SPI_RX_PIN : \
(n == 1 ? 8 : -1))

#define SPI_GET_DEF_CS(n) \
(n == 0 ? PICO_DEFAULT_SPI_CSN_PIN : \
(n == 1 ? 9 : -1))

serial_config_t __spi_default_config = SERIAL_CONFIG(
    .baudrate = SPI_DEF_BAUDRATE,
    .bitorder = BIT_ORDER_MSB,
    .data_bits = SERIAL_DATABITS_8,
    .phase = SPI_PHASE_0,
    .polarity = SPI_POLARITY_0,
);


static bool __wait_for_tx(spi_bus_t *self, stream_t *stream) {
    if (stream->cfg.timeout == 0) {
        return true;
    }
    spi_inst_t *inst = self->impl;
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "spi_tx", stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!spi_is_writable(inst)) {
        if (stopwatch_timer_has_elapsed(&timer)) {
            return false;
        }
        tight_loop_contents();
    }

    return true;
}

static bool __wait_for_rx(spi_bus_t *self, stream_t *stream) {
    if (stream->cfg.timeout == 0) {
        return true;
    }
    spi_inst_t *inst = self->impl;
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "spi_rx", stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!spi_is_readable(inst)) {
        if (stopwatch_timer_has_elapsed(&timer)) {
            return false;
        }
        tight_loop_contents();
    }

    return true;
}


// The device a stream operation on this bus talks to: the master's current target, or
// the local instance itself when the bus is a slave.
//
// Every stream operation below runs between spi_slave_begin_transfer and
// spi_slave_end_transfer on that device. On a master that asserts the target's CS for
// the length of the operation, unless the caller selected the target beforehand to
// keep CS asserted over several operations. On a slave bus it does nothing to CS.
static code_t __spi_stream_device(spi_bus_t *self, spi_slave_t **device) {
    if (spi_bus_is_master(self)) {
        *device = self->local_device.master->target;

        if (*device == NULL) {
            return error(CODE_INVALID_STATE, "spi%u master has no target. call spi_master_set_target or spi_slave_select first", self->inst_num);
        }
    } else if (spi_bus_is_slave(self)) {
        *device = self->local_device.slave;
    } else {
        *device = NULL;
        return error(CODE_INVALID_STATE, "spi%u is neither master nor slave", self->inst_num);
    }

    return CODE_SUCCESS;
}

code_t __spi_stream_read_byte(stream_t *stream, void *out) {
    spi_bus_t *self = (spi_bus_t*)stream->impl;
    spi_slave_t *device = NULL;
    bool release_cs = false;

    try_fail(__spi_stream_device(self, &device));
    try_fail(spi_slave_begin_transfer(device, &release_cs));

    int count = hal_spi_read_write(self, out, stream->output, 1);

    try_fail(spi_slave_end_transfer(device, release_cs));

    return count > 0 ? CODE_SUCCESS : CODE_NO_DATA;
}

code_t __spi_stream_write_byte(stream_t *stream, void *byte) {
    spi_bus_t *self = (spi_bus_t*)stream->impl;
    spi_slave_t *device = NULL;
    bool release_cs = false;

    try_fail(__spi_stream_device(self, &device));
    try_fail(spi_slave_begin_transfer(device, &release_cs));

    // write only. this used to pass stream->input as the read buffer, but that is the
    // bytes_t that describes the rx buffer, not the buffer itself, so the byte clocked
    // in was written over the start of that struct (its buf pointer).
    int count = hal_spi_read_write(self, NULL, byte, 1);

    try_fail(spi_slave_end_transfer(device, release_cs));

    return count > 0 ? CODE_SUCCESS : CODE_ERROR;
}

// Moves everything in the hardware RX FIFO into the instance's rx buffer and returns the
// number of bytes moved. Bytes that don't fit are dropped and counted in __spi_rx_lost.
//
// This reads the data register directly. The SDK's spi_read_blocking also queues a TX
// byte for every byte it reads and waits for room to do so. A slave can't use that: its
// TX FIFO only empties when the master clocks, so the call can wait forever.
//
// Call from the SPI interrupt handler, or with interrupts disabled.
static len_t __spi_rx_drain(spi_bus_t *self) {
    spi_hw_t *hw = spi_get_hw((spi_inst_t *)self->impl);
    bytes_t *rx = SPI_GET_RX_BUF(self->inst_num);
    len_t moved = 0;

    while (hw->sr & SPI_SSPSR_RNE_BITS) {
        byte_t value = (byte_t)hw->dr;

        if (__spi_rx_count[self->inst_num] < rx->size) {
            rx->buf[__spi_rx_count[self->inst_num]++] = value;
            moved++;
        } else {
            __spi_rx_lost[self->inst_num]++;
        }
    }

    return moved;
}

// Copies the bytes received so far into dest and removes them from the rx buffer.
// With dest == NULL the received bytes are discarded. If dest is too small, it is
// filled, the rest stays buffered for the next call, and CODE_OVERFLOW is returned.
code_t __spi_read_to_end(spi_bus_t *self, ibuf_t *dest, len_t *read_len) {
    bytes_t *rx = SPI_GET_RX_BUF(self->inst_num);
    code_t result = CODE_SUCCESS;

    // the interrupt handler fills the same buffer, so keep it out while we copy.
    // this also makes the function safe to call from the handler's own subscribers.
    uint32_t irq_state = save_and_disable_interrupts();

    // pick up anything still in the hardware FIFO (a master has no rx interrupt)
    __spi_rx_drain(self);

    len_t available = __spi_rx_count[self->inst_num];
    len_t count = available;

    if (dest != NULL) {
        if (count > dest->size) {
            count = dest->size;
            result = CODE_OVERFLOW;
        }
        memcpy(dest->buf, rx->buf, count);
    }

    if (count < available) {
        memmove(rx->buf, rx->buf + count, available - count);
    }
    __spi_rx_count[self->inst_num] = available - count;

    restore_interrupts(irq_state);

    if (read_len != NULL) {
        *read_len = count;
    }

    return result;
}

len_t __spi_stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    // this returns a length, so a problem is reported as "nothing read", not as a code
    if (stream == NULL || stream->impl == NULL || dest == NULL || dest->buf == NULL) {
        error(CODE_NULL_REF, "__spi_stream_read_to_end: a stream and a destination buffer are required");
        return 0;
    }

    spi_bus_t *self = (spi_bus_t*)stream->impl;

    if (self->impl == NULL) {
        error(CODE_NULL_REF, "__spi_stream_read_to_end: spi%u has no hardware instance", self->inst_num);
        return 0;
    }

    len_t read_len = 0;
    __spi_read_to_end(self, dest, &read_len);

    return read_len;
}


len_t __spi_stream_read(stream_t *stream, void *pdata, len_t size) {
    spi_bus_t *self = (spi_bus_t*)stream->impl;
    spi_inst_t *inst = self->impl;
    len_t max_size = 0;
    spi_slave_t *device = NULL;
    bool release_cs = false;

    // this returns a length, so a problem is reported as "nothing read", not as a code.
    // both calls log their own error.
    if (__spi_stream_device(self, &device) < CODE_SUCCESS ||
        spi_slave_begin_transfer(device, &release_cs) < CODE_SUCCESS) {
        return 0;
    }

    len_t chunk_size = device->config.write_chunk_size;

    if (chunk_size == 0) {
        chunk_size = size;
    }

    if (pdata == NULL) {
        pdata = ((bytes_t*)stream->input)->buf;
        max_size = ((bytes_t*)stream->input)->size;
    }

    len_t read = 0;
    len_t remain = size;

    while (read < size && (spi_is_readable(inst) || __wait_for_rx(self, stream))) {
        if (max_size > 0 && read >= max_size) {
            error(CODE_OVERFLOW, "spi read overflow");
        }

        if (remain < chunk_size) {
            chunk_size = remain;
        }

        len_t n = spi_read_blocking(inst, 0, pdata + read, chunk_size);

        if (n == 0) {
            break;
        }

        read += n;
        remain -= n;
    }

    spi_slave_end_transfer(device, release_cs);

    if (read < size) {
        error(CODE_TIMEOUT, "spi read timeout");
    }

    // bytes_t rxdata = { buf, size };
    bytes_t rxdata;
    bytes_init(&rxdata, pdata , size, false);
    event_manager_emit(&self->stream.events, &STREAM_EVENT_READ, self, &rxdata);

    return read;
}

// TODO: can most these spi_stream functions be moved out of hal into the io lib?
// only hal call should be the actual write, not the stream specifics
// that way this logic can be shared with other ports
// i.e.determine the chunk size, target selection, and handle the stream logic outside of the HAL layer
code_t __spi_stream_write(stream_t *stream, void *pdata, len_t size) {
    validate_not_null(stream, pdata);
    if (size < 1) {
        return error(CODE_INVALID_VALUE, "spi write size must be greater than 0");
    }
    
    spi_bus_t *self = (spi_bus_t*)stream->impl;
    validate_not_null(self, self->impl);
    spi_inst_t *inst = self->impl;
    len_t max_size = 0;
    spi_slave_t *device = NULL;
    bool release_cs = false;

    try_fail(__spi_stream_device(self, &device));
    len_t chunk_size = device->config.write_chunk_size;

    // on a master this asserts the target's CS. from here on, every way out of this
    // function has to go through spi_slave_end_transfer at the bottom.
    try_fail(spi_slave_begin_transfer(device, &release_cs));

    if (pdata == NULL) {
        pdata = ((bytes_t*)stream->input)->buf;
        max_size = ((bytes_t*)stream->input)->size;
    }

    len_t written = 0;
    len_t remain = size;

    if (chunk_size == 0) {
        chunk_size = remain;
    }

    code_t result = CODE_SUCCESS;
    len_t n = 0;

    // TODO: write available data in chunks instead of one by one?
    while (written < size && (spi_is_writable(inst) || __wait_for_tx(self, stream))) {
        if (max_size > 0 && written >= max_size) {
            result = CODE_OVERFLOW;
            break;
        }

        if (remain < chunk_size) {
            chunk_size = remain;
        }

        n = spi_bus_read_write(self, NULL, pdata + written, chunk_size);

        if (n == 0) {
            result = error(CODE_TIMEOUT, "spi write timed out");
            break;
        }
        
        written += n;
        remain -= n;
    }

    if (written < size) {
        result = error(CODE_TRUNCATED, "spi write truncated");
    }

    // releases CS if this write asserted it. spi_write_blocking only returns once the
    // last bit has left the shift register, so CS can't rise in the middle of a byte.
    code_t end_result = spi_slave_end_transfer(device, release_cs);

    if (end_result < CODE_SUCCESS && result >= CODE_SUCCESS) {
        result = end_result;
    }

    return result;
}

#if OS_CAPS(IO_IRQ)

void __spi_irq_rx_handler(spi_bus_t *self) {
    // TODO: implement ring buffer like uart?
    if (self != NULL) {
        spi_hw_t *hw = spi_get_hw((spi_inst_t *)self->impl);

        if (self->irq != NULL) {
            irq_begin_active(self->irq);
        }

        if (hw->mis & SPI_SSPMIS_RORMIS_BITS) {
            // a byte arrived while the hardware FIFO was full, and was dropped
            __spi_rx_lost[self->inst_num]++;
            hw->icr = SPI_SSPICR_RORIC_BITS;
        }

        // empty the hardware FIFO into the rx buffer. this is what clears the receive
        // and timeout interrupts, so it happens here whether or not anyone is subscribed.
        len_t moved = __spi_rx_drain(self);
        hw->icr = SPI_SSPICR_RTIC_BITS;

        if (moved > 0 && self->irq != NULL) {
            // tell subscribers that data is waiting. they collect it with
            // stream.read_to_end. a long message raises this event more than once.
            // unread data stays in the rx buffer until it is read or the buffer fills.
            event_args_t eargs = {
                .sender = self,
                .args = NULL,
                .state = NULL,
                .return_code = CODE_UNHANDLED
            };

            event_manager_emit_args(&self->irq->events, &IRQ_EVENT_RX, &eargs);
        }

        if (self->irq != NULL) {
            irq_end_active(self->irq);
        }
    } else {
        error(CODE_NULL_REF, "__spi_irq_rx_handler called with NULL spi_bus_t");
    }
}

void __spi0_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(0));
}

void __spi1_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(1));
}

void __spi_irq_init(spi_bus_t *self) {
    spi_inst_t *inst = self->impl;
    self->irq = board_get_irq(sys.board, SPI_GET_IRQ(self->inst_num));
    self->irq->impl = self;
    self->irq->inst_num = SPI_GET_IRQ(self->inst_num);
    self->irq->priority = PICO_DEFAULT_IRQ_PRIORITY;
    self->irq->handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    self->irq->type = IRQ_TYPE_SPI;
}

code_t rp2_spi_irq_enable(irq_t *irq, bool enable) {
    // all of this happens automatically in hal_irq_enable
    spi_bus_t *self = irq->impl;
    spi_inst_t *inst = self->impl;

    if (enable) {
        // SPI_SSPIMSC_RXIM: the RX FIFO is at least half full (4 of its 8 entries)
        // SPI_SSPIMSC_RTIM: the RX FIFO is not empty and nothing has arrived for 32 bit periods
        // SPI_SSPIMSC_RORIM: a byte arrived while the RX FIFO was full, and was dropped
        //
        // RXIM keeps the FIFO from overflowing during a long message. RTIM delivers the
        // last few bytes of a message, which never reach the half-full mark.
        spi_get_hw(inst)->imsc = SPI_SSPIMSC_RXIM_BITS | SPI_SSPIMSC_RTIM_BITS | SPI_SSPIMSC_RORIM_BITS;
    } else {
        spi_get_hw(inst)->imsc = 0;
    }

    return CODE_SUCCESS;
}

#endif

void hal_spi_default_config(serial_config_t *config) {
    *config = __spi_default_config;

    // config->baudrate = SPI_DEF_BAUDRATE;
    // config->bitorder = BIT_ORDER_MSB;
    // config->data_bits = SERIAL_DATABITS_8;
    // config->phase = SPI_PHASE_0;
    // config->polarity = SPI_POLARITY_0;
}

code_t hal_spi_activate(spi_bus_t *self) {
    if (self->impl == NULL || self->inst_num == IO_SPI_NO_INSTANCE) {
        // try to determine spi inst from selected pins
        inst_num_t instance_index = IO_SPI_NO_INSTANCE;

        if (self->sck != NULL && self->sck->pin_num % 4 == 2) {
            instance_index = (self->sck->pin_num / 8) % 2;
        }
        if (self->mosi != NULL) {
            // Make sure the set MOSI matches the clock settings.
            if (self->mosi->pin_num % 4 != 3 ||
                (self->mosi->pin_num / 8) % 2 != instance_index) {
                instance_index = IO_SPI_NO_INSTANCE;
            }
        }
        if (self->miso != NULL) {
            // Make sure the set MOSI matches the clock settings.
            if (self->miso->pin_num % 4 != 0 ||
                (self->miso->pin_num / 8) % 2 != instance_index) {
                instance_index = IO_SPI_NO_INSTANCE;
            }
        }

        // TODO: Check to see if we're sharing the SPI with a native APA102.

        if (instance_index == IO_SPI_NO_INSTANCE) {
            raise_error_msg("invalid spi pins specified");
            return CODE_INVALID_PARAM;
        }

        self->impl = SPI_GET_IMPL(instance_index);
        self->inst_num = instance_index;
    }
    
    if (self->impl == NULL || (self->inst_num != 0 && self->inst_num != 1)) {
        raise_error_msg("invalid SPI instance");
        return CODE_INVALID_INST;
    } else if ((spi_get_hw(self->impl)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
        return CODE_INVALID_STATE;
    } else {
        // spi_validate_config(&self->config);

        // self->config.baudrate = self->actual_baudrate;
        // self->config.data_bits = SERIAL_DATABITS_8;
        // self->config.polarity = SPI_POLARITY_0;
        // self->config.phase = SPI_PHASE_0;
        // self->config.bitorder = BIT_ORDER_MSB;

        code_t result = CODE_SUCCESS;

#if CFG_USR_SPI_FALLBACK_DEFAULT_PINS
        if (self->mosi == NULL && self->miso == NULL && self->sck == NULL) {
            debug("spi%u activating with default pins", self->inst_num);
            hal_spi_default_pins(self);
        }
#endif

        __spi_rx_count[self->inst_num] = 0;
        __spi_rx_lost[self->inst_num] = 0;

        self->actual_baudrate = spi_init(self->impl, SPI_DEF_BAUDRATE);

        // this has to come after spi_init. spi_init resets the whole SPI block, and a
        // block that has just been reset is a master. if the mode is set first it is
        // lost, and a "slave" that is really a master never clocks anything in, and
        // drives SCK and CS against the real master.
        spi_set_slave(self->impl, self->local_device.mode == SPI_MODE_SLAVE);

        // if (self->actual_baudrate != self->config.baudrate) {
        //     warn("spi%u requested baudrate=%u, actual baudrate=%u", self->inst_num, self->actual_baudrate, self->config.baudrate);
        // }

        // a slave has to use the format its master sends, so it gets its own config here.
        // a master is configured for its target by spi_master_set_target. if a target
        // was set before this activation, its config is applied again here, because
        // spi_init has just put the block back on its defaults. with no target yet, a
        // master starts on the port default.
        serial_config_t *config = &__spi_default_config;

        if (self->local_device.mode == SPI_MODE_SLAVE && self->local_device.slave != NULL) {
            config = &self->local_device.slave->config;
        } else if (spi_bus_is_master(self) && self->local_device.master->target != NULL) {
            config = &self->local_device.master->target->config;
        }

        result = spi_bus_configure(self, config);

        // // if any config values are not set to the rp2040 spi defaule, re-configure the spi instance now
        // if (self->config.bitorder != __spi_default_config.bitorder || 
        //     self->config.data_bits != __spi_default_config.data_bits || 
        //     self->config.phase != __spi_default_config.phase || 
        //     self->config.polarity != __spi_default_config.polarity ||
        //     self->config.mode != __spi_default_config.mode) {
        //     spi_bus_configure(self, &__spi_default_config);
        // }

        sleep_us(100);

        return result;
    }
}

code_t hal_spi_bus_get_default_pins(spi_bus_t *self, io_pin_t **sck, io_pin_t **mosi, io_pin_t **miso, io_pin_t **cs) {
    if (self->board == NULL) {
        return error(CODE_NULL_REF, "spi%u has no valid board assigned", self->inst_num);
    }

    // MOSI is the master's output and the slave's input. so it is the TX pin when this
    // instance is a master and the RX pin when it is a slave. MISO is the reverse.
    // (before a master or slave has been set up, this returns the master mapping.)
    bool slave = self->local_device.mode == SPI_MODE_SLAVE;

    if (mosi != NULL) {
        *mosi = board_get_pin(self->board, slave ? SPI_GET_DEF_RX(self->inst_num) : SPI_GET_DEF_TX(self->inst_num), PIN_SCHEME);
    }
    if (miso != NULL) {
        *miso = board_get_pin(self->board, slave ? SPI_GET_DEF_TX(self->inst_num) : SPI_GET_DEF_RX(self->inst_num), PIN_SCHEME);
    }
    if (cs != NULL) {
        *cs = board_get_pin(self->board, SPI_GET_DEF_CS(self->inst_num), PIN_SCHEME);
    }
    if (sck != NULL) {
        *sck = board_get_pin(self->board, SPI_GET_DEF_SCK(self->inst_num), PIN_SCHEME);
    }

    return CODE_SUCCESS;
}

code_t hal_spi_default_pins(spi_bus_t *self) {
    io_pin_t *sck;
    io_pin_t *mosi;
    io_pin_t *miso;

    try_fail(hal_spi_bus_get_default_pins(self, &sck, &mosi, &miso, NULL));

    if (self->mosi == NULL) {
        self->mosi = mosi;
    }
    if (self->miso == NULL) {
        self->miso = miso;
    }
    if (self->sck == NULL) {
        self->sck = sck;
    }

    validate_not_null(self->mosi);
    validate_not_null(self->miso);
    validate_not_null(self->sck);

    return CODE_SUCCESS;
}

code_t hal_spi_init(spi_bus_t *self) {
    self->impl = SPI_GET_IMPL(self->inst_num);

    SPI_INIT_BUFFERS(self->inst_num);
    
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.timeout = time_convert(SPI_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
    self->stream.impl = self;
    self->stream.input = SPI_GET_RX_BUF(self->inst_num);
    self->stream.output = SPI_GET_TX_BUF(self->inst_num);
    self->stream.read_byte = &__spi_stream_read_byte;
    self->stream.write_byte = &__spi_stream_write_byte;
    self->stream.read = &__spi_stream_read;
    self->stream.write = &__spi_stream_write;
    self->stream.read_to_end = &__spi_stream_read_to_end;

    SPI_SET_INST(self->inst_num, self);

#if OS_CAPS(IO_IRQ)
    __spi_irq_init(self);
#endif

    return CODE_SUCCESS;
}

bool hal_spi_can_read(spi_bus_t *self) {
    return spi_is_readable((spi_inst_t*)self->impl);
}

bool hal_spi_can_write(spi_bus_t *self) {
    return spi_is_writable((spi_inst_t*)self->impl);
}

int hal_spi_read_write(spi_bus_t *self, byte_t *read_buf, byte_t *write_buf, size_t size) {
    spi_inst_t *inst = self->impl;
    validate_one_not_null(read_buf, write_buf);

    if (read_buf == NULL) {
        return spi_write_blocking(inst, write_buf, size);
    } else if (write_buf == NULL) {
        return spi_read_blocking(inst, 0, read_buf, size);
    } else {
        return spi_write_read_blocking(inst, write_buf, read_buf, size);
    }
}

code_t hal_spi_configure(spi_bus_t *self, serial_config_t *config) {
    if (config != NULL) {
        spi_validate_config(config);

        if (config->baudrate != self->actual_baudrate) {
            self->actual_baudrate = spi_set_baudrate((spi_inst_t*)self->impl, config->baudrate);
            // self->config.baudrate = self->actual_baudrate;
        }

        spi_set_format((spi_inst_t*)self->impl, 
            config->data_bits, 
            config->polarity, 
            config->phase, 
            config->bitorder);
    }

#if OS_CAPS(IO_IRQ)
    if (self->local_device.mode == SPI_MODE_SLAVE) {
        // a slave receives through its interrupt. only enable it once: enabling an
        // irq that is already on fails, and a failed enable clears the handler.
        if (!self->irq->enabled) {
            try_fail(irq_enable_handler(self->irq, SPI_GET_IRQ_HANDLER(self->inst_num)));
        }
    } else if (self->irq->enabled) {
        irq_disable(self->irq);
    } else if (irq_is_enabled(self->irq->inst_num)) {
        irq_set_enabled(self->irq->inst_num, false);
    }
#endif

    return CODE_SUCCESS;
}

code_t hal_spi_deinit(spi_bus_t *self) {
    spi_deinit((spi_inst_t*)self->impl);
    return CODE_SUCCESS;
}

int hal_spi_write(spi_bus_t *self, byte_t *buf, size_t size) {
    return spi_write_blocking((spi_inst_t*)self->impl, buf, size);
}

int hal_spi_read(spi_bus_t *self, byte_t *buf, size_t size) {
    return spi_read_blocking((spi_inst_t*)self->impl, 0, buf, size);
}


#endif