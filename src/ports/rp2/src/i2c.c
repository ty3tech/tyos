#include "t3/rp2/core.h"
#include "t3/rp2/i2c.h"
#include "t3/io/board.h"
#include "t3/io/i2c.h"
#include "t3/hal/i2c.h"
#include "t3/core/time.h"


#if HAL_CAPS(I2C)

#include "hardware/i2c.h"

// The generic I2C layer (src/os/io/i2c.c) owns everything around a transfer: which
// device it is for, the bus stream, the timeout. This file only sets the hardware up
// and runs one transaction on it (hal_i2c_transfer). See the "extern" comments in
// t3/hal/i2c.h.
//
// Only master mode is implemented. Slave mode needs an interrupt handler that collects
// what the remote master sends (TODO.md). It must be our own: the SDK's pico_i2c_slave
// library exports a function called i2c_slave_init, which is also the name of ours.

// the block is a Synopsys DW_apb_i2c. the SDK always runs it in its "fast" speed
// setting, which covers standard mode, fast mode and fast mode plus.
#define RP2_I2C_MAX_BAUDRATE 1000000

#define I2C_GET_IMPL(n) \
(n == 0 ? i2c0 : \
(n == 1 ? i2c1 : NULL))

#define I2C_GET_DEF_INST_NUM() PICO_DEFAULT_I2C
#define I2C_GET_DEF_INST() PICO_DEFAULT_I2C_INSTANCE

// the SDK's board file only names default pins for one instance (PICO_DEFAULT_I2C).
// the other instance gets the first pair of pins that can reach it.
#define I2C_GET_DEF_SCL(n) \
(n == PICO_DEFAULT_I2C ? PICO_DEFAULT_I2C_SCL_PIN : \
(n == 0 ? 1 : \
(n == 1 ? 3 : -1)))

#define I2C_GET_DEF_SDA(n) \
(n == PICO_DEFAULT_I2C ? PICO_DEFAULT_I2C_SDA_PIN : \
(n == 0 ? 0 : \
(n == 1 ? 2 : -1)))

// every GPIO can reach exactly one I2C signal, in a pattern that repeats every 4 pins:
//     GPIO % 4 == 0: I2C0 SDA      GPIO % 4 == 1: I2C0 SCL
//     GPIO % 4 == 2: I2C1 SDA      GPIO % 4 == 3: I2C1 SCL
#define I2C_PIN_INST(gpio) (((gpio) / 2) % 2)
#define I2C_PIN_IS_SCL(gpio) (((gpio) % 2) == 1)


code_t hal_i2c_bus_get_default_pins(i2c_bus_t *self, io_pin_t **scl, io_pin_t **sda) {
    validate_not_null(self);

    if (self->board == NULL) {
        return error(CODE_NULL_REF, "i2c%u has no valid board assigned", self->inst_num);
    }

    if (scl != NULL) {
        *scl = board_get_pin(self->board, I2C_GET_DEF_SCL(self->inst_num), PIN_NUM_SCHEME_GPIO);
    }
    if (sda != NULL) {
        *sda = board_get_pin(self->board, I2C_GET_DEF_SDA(self->inst_num), PIN_NUM_SCHEME_GPIO);
    }

    return CODE_SUCCESS;
}

code_t hal_i2c_default_pins(i2c_bus_t *self) {
    io_pin_t *scl;
    io_pin_t *sda;

    try_fail(hal_i2c_bus_get_default_pins(self, &scl, &sda));

    if (self->scl == NULL) {
        self->scl = scl;
    }
    if (self->sda == NULL) {
        self->sda = sda;
    }

    validate_not_null(self->scl);
    validate_not_null(self->sda);

    return CODE_SUCCESS;
}

// initializes the i2c instance and resources, but does not activate it for use
code_t hal_i2c_init(i2c_bus_t *self) {
    self->impl = I2C_GET_IMPL(self->inst_num);

    if (self->impl == NULL) {
        return error(CODE_INVALID_INST, "rp2 has no i2c%u", self->inst_num);
    }

    // the bus stream is set up by i2c_bus_init before this is called. anything assigned
    // to self->stream here would replace the generic version for this port; nothing
    // needs replacing on rp2.

    return CODE_SUCCESS;
}

static baudrate_t __i2c_clamp_baudrate(i2c_bus_t *self, baudrate_t baudrate) {
    if (baudrate > RP2_I2C_MAX_BAUDRATE) {
        warn("i2c%u: %u Hz is above what the rp2 block is set up for, using %u Hz", self->inst_num, (unsigned)baudrate, (unsigned)RP2_I2C_MAX_BAUDRATE);
        return RP2_I2C_MAX_BAUDRATE;
    } else if (baudrate == 0) {
        return I2C_DEF_BAUDRATE;
    }
    return baudrate;
}

// sets the block up as a master. the generic layer routes the pins to it afterwards.
code_t hal_i2c_activate(i2c_bus_t *self) {
    validate_not_null(self, self->impl, self->scl, self->sda);

    if (self->local_device.mode == I2C_MODE_SLAVE) {
        return error(CODE_UNIMPLEMENTED, "i2c%u: slave mode is not implemented on rp2", self->inst_num);
    }

    pin_number_t scl = self->scl->pin_nums.gpio;
    pin_number_t sda = self->sda->pin_nums.gpio;

    if (!I2C_PIN_IS_SCL(scl) || I2C_PIN_INST(scl) != self->inst_num) {
        return error(CODE_INVALID_PARAM, "GPIO%u can't be the SCL of i2c%u", (unsigned)scl, self->inst_num);
    }
    if (I2C_PIN_IS_SCL(sda) || I2C_PIN_INST(sda) != self->inst_num) {
        return error(CODE_INVALID_PARAM, "GPIO%u can't be the SDA of i2c%u", (unsigned)sda, self->inst_num);
    }

    // resets the block, and leaves it an enabled master
    self->actual_baudrate = i2c_init(self->impl, __i2c_clamp_baudrate(self, self->config.baudrate));

    return CODE_SUCCESS;
}

code_t hal_i2c_configure(i2c_bus_t *self, serial_config_t *config) {
    validate_not_null(self, self->impl, config);

    // this disables the block while it changes the clock dividers. that is safe between
    // transactions, which is the only time the generic layer calls it: hal_i2c_transfer
    // does not return before the STOP.
    self->actual_baudrate = i2c_set_baudrate(self->impl, __i2c_clamp_baudrate(self, config->baudrate));

    return CODE_SUCCESS;
}

// ---- the state of the block between transactions ----
//
// A blocking transfer (hal_i2c_transfer) returns after its STOP. A DMA transfer does
// not: the channel is finished when the last word is in the block's FIFO, with up to 16
// bytes still to go out. And both start by disabling the block to set the address,
// which would cut off whatever is still being sent. So everything that starts a
// transaction first waits here for the previous one to be over.

typedef struct {
    // a DMA channel is writing to the block's FIFO
    volatile bool dma_active;
    // the last DMA transfer was not acknowledged. kept for the log only.
    volatile bool dma_nack;
} rp2_i2c_state_t;

static rp2_i2c_state_t __i2c_state[NUM_I2CS];

// the block gave up on a transaction: nothing answered at the address, or the device
// stopped acknowledging data. it empties its FIFO and throws away everything written
// to it until the flag is read, which is what clears it.
static bool __i2c_take_abort(i2c_bus_t *self) {
    i2c_hw_t *hw = i2c_get_hw((i2c_inst_t *)self->impl);

    if (hw->raw_intr_stat & I2C_IC_RAW_INTR_STAT_TX_ABRT_BITS) {
        (void)hw->clr_tx_abrt;
        return true;
    }
    return false;
}

// waits until no DMA channel is feeding the block and it has sent everything it was
// given, STOP included. until is an absolute time.
static code_t __i2c_wait_idle(i2c_bus_t *self, absolute_time_t until) {
    rp2_i2c_state_t *state = &__i2c_state[self->inst_num];
    i2c_hw_t *hw = i2c_get_hw((i2c_inst_t *)self->impl);

    while (state->dma_active
        || !(hw->status & I2C_IC_STATUS_TFE_BITS)
        || (hw->status & I2C_IC_STATUS_MST_ACTIVITY_BITS)) {
        if (!state->dma_active && (hw->raw_intr_stat & I2C_IC_RAW_INTR_STAT_TX_ABRT_BITS)) {
            // an aborted transaction leaves nothing to wait for
            break;
        }
        if (time_reached(until)) {
            return CODE_TIMEOUT;
        }
        tight_loop_contents();
    }

    if (__i2c_take_abort(self)) {
        state->dma_nack = true;
    }
    if (state->dma_nack) {
        state->dma_nack = false;
        warn("i2c%u: the last DMA transfer was not acknowledged by the device", self->inst_num);
    }

    return CODE_SUCCESS;
}

// turns an SDK error into one of ours, and makes sure the next transaction can run
static int __i2c_transfer_failed(i2c_bus_t *self, int sdk_result) {
    i2c_inst_t *impl = self->impl;

    // the SDK remembers a transaction that was left open (no STOP) to start the next
    // one with a repeated START. after a failure there is nothing left open.
    impl->restart_on_next = false;

    if (sdk_result == PICO_ERROR_TIMEOUT) {
        // the SDK gives up in the middle of the transaction and leaves the block as it
        // was: possibly still holding the bus, with bytes in its FIFO. start it over.
        self->actual_baudrate = i2c_init(impl, __i2c_clamp_baudrate(self, self->config.baudrate));
        return CODE_TIMEOUT;
    }

    // PICO_ERROR_GENERIC: the address was not acknowledged. the SDK reports the same
    // when nothing at all is connected.
    return CODE_NACK;
}

int hal_i2c_transfer(i2c_bus_t *self, i2c_addr_t addr, byte_t *tx, len_t tx_len, byte_t *rx, len_t rx_len, ticks_t timeout) {
    i2c_inst_t *impl = self->impl;
    absolute_time_t until = at_the_end_of_time;
    int moved = 0;

    if (timeout > 0) {
        until = make_timeout_time_us((uint64_t)time_convert(timeout, TIME_PREC_TICKS, TIME_PREC_US));
    }

    // a DMA transfer may still be running, or its last bytes may still be going out
    if (__i2c_wait_idle(self, until) != CODE_SUCCESS) {
        return CODE_TIMEOUT;
    }

    if (tx_len > 0) {
        // with a read to follow, the write ends without a STOP and the read starts
        // with a repeated START
        int written = i2c_write_blocking_until(impl, addr, tx, tx_len, rx_len > 0, until);

        if (written < 0) {
            return __i2c_transfer_failed(self, written);
        }

        moved = written;

        if ((len_t)written < tx_len) {
            // the device stopped acknowledging data. the block has sent a STOP by
            // itself, so the transaction is over and there is no read.
            impl->restart_on_next = false;
            return moved;
        }
    }

    if (rx_len > 0) {
        int read = i2c_read_blocking_until(impl, addr, rx, rx_len, false, until);

        if (read < 0) {
            return __i2c_transfer_failed(self, read);
        }

        moved += read;
    }

    return moved;
}

code_t hal_i2c_deinit(i2c_bus_t *self) {
    if (self != NULL && self->impl != NULL) {
        i2c_deinit((i2c_inst_t *)self->impl);
    }
    if (self != NULL && self->dma_buf_owned && self->dma_buf != NULL) {
        FREE(self->dma_buf);
        self->dma_buf = NULL;
        self->dma_buf_size = 0;
        self->dma_buf_owned = false;
    }
    return CODE_SUCCESS;
}


// ---- DMA ----
//
// The block has no "send N bytes" setting. Every entry of its transmit FIFO is a
// command word, written to the data_cmd register:
//
//     bits 0-7   the data byte
//     bit  8     0 = write that byte, 1 = read a byte instead
//     bit  9     send a STOP after this byte
//     bit  10    send a repeated START before this byte
//
// START and the address (the tar register) go out by themselves with the first word.
// A STOP only happens when bit 9 is set on the last one: if the FIFO runs empty without
// it, the block holds SCL low and waits for more.
//
// So a DMA channel can't be pointed at the caller's bytes:
//  - nothing would set bit 9, and the transaction would never end.
//  - the chip treats every register write as 32 bits wide, and a byte-wide DMA write
//    repeats the byte in all four byte lanes. the byte 0x03 would arrive as 0x0303:
//    "read a byte, then STOP".
//
// Instead the bytes are expanded into 16-bit words in a buffer of our own (the bus's
// dma_buf: 2 bytes per byte sent), the last word gets the STOP bit, and the channel
// moves 16-bit words from there. The caller's buffer is not used after
// rp2_i2c_dma_begin returns.

len_t hal_i2c_dma_buf_size(i2c_bus_t *self, len_t len) {
    return len * sizeof(uint16_t);
}

static code_t __i2c_dma_buf_ensure(i2c_bus_t *self, len_t size) {
    if (self->dma_buf != NULL && self->dma_buf_size >= size) {
        return CODE_SUCCESS;
    }

    if (self->dma_buf != NULL && !self->dma_buf_owned) {
        // it was set with i2c_bus_set_dma_buf. whoever did that decides where this
        // memory comes from, so don't allocate behind their back.
        return error(CODE_INVALID_SIZE, "i2c%u: the dma buffer is %u bytes, this transfer needs %u",
            self->inst_num, (unsigned)self->dma_buf_size, (unsigned)size);
    }

    // ours: allocated once and kept, since a display sends the same length every frame.
    // it only grows if a longer transfer comes along.
    if (self->dma_buf != NULL) {
        FREE(self->dma_buf);
        self->dma_buf = NULL;
        self->dma_buf_size = 0;
    }

    self->dma_buf = MALLOC(size);
    if (self->dma_buf == NULL) {
        self->dma_buf_owned = false;
        return error(CODE_ALLOC_FAIL, "i2c%u: no memory for a dma buffer of %u bytes", self->inst_num, (unsigned)size);
    }
    self->dma_buf_size = size;
    self->dma_buf_owned = true;

    return CODE_SUCCESS;
}

code_t rp2_i2c_dma_begin(i2c_slave_t *slave, const byte_t *src, len_t len,
    const volatile void **words, volatile void **data_cmd, uint *dreq) {
    validate_not_null(slave, slave->bus, src, words, data_cmd, dreq);

    i2c_bus_t *self = slave->bus;
    validate_not_null(self->impl);

    if (!self->is_active || self->local_device.mode != I2C_MODE_MASTER) {
        return error(CODE_INVALID_STATE, "i2c%u is not an active master", self->inst_num);
    }
    if (len == 0) {
        return error(CODE_INVALID_SIZE, "i2c%u: nothing to send", self->inst_num);
    }

    i2c_inst_t *impl = self->impl;
    i2c_hw_t *hw = i2c_get_hw(impl);
    rp2_i2c_state_t *state = &__i2c_state[self->inst_num];

    try_fail(__i2c_dma_buf_ensure(self, hal_i2c_dma_buf_size(self, len)));

    // the previous transaction has to be over before the block is disabled below
    ticks_t timeout = self->stream.cfg.timeout;
    absolute_time_t until = timeout > 0
        ? make_timeout_time_us((uint64_t)time_convert(timeout, TIME_PREC_TICKS, TIME_PREC_US))
        : at_the_end_of_time;
    if (__i2c_wait_idle(self, until) != CODE_SUCCESS) {
        return error(CODE_TIMEOUT, "i2c%u is still busy, the dma transfer was not started", self->inst_num);
    }

    uint16_t *cmd = self->dma_buf;
    for (len_t i = 0; i < len; i++) {
        cmd[i] = src[i];
    }
    cmd[len - 1] |= I2C_IC_DATA_CMD_STOP_BITS;

    // the address can only be changed while the block is disabled (same as the SDK's
    // blocking calls). no transaction is open: every one we start ends with a STOP.
    impl->restart_on_next = false;
    hw->enable = 0;
    hw->tar = slave->addr;
    hw->enable = 1;

    state->dma_nack = false;
    state->dma_active = true;

    *words = cmd;
    *data_cmd = &hw->data_cmd;
    *dreq = i2c_get_dreq(impl, true);

    return CODE_SUCCESS;
}

void rp2_i2c_dma_end(i2c_slave_t *slave, bool aborted) {
    if (slave == NULL || slave->bus == NULL || slave->bus->impl == NULL) {
        return;
    }

    i2c_bus_t *self = slave->bus;
    i2c_hw_t *hw = i2c_get_hw((i2c_inst_t *)self->impl);
    rp2_i2c_state_t *state = &__i2c_state[self->inst_num];

    if (!state->dma_active) {
        return;
    }

    if (aborted) {
        // the channel was stopped before the word with the STOP bit: the block is
        // waiting, with SCL held low, for words that are not coming. its abort request
        // sends a STOP, empties the FIFO and raises TX_ABRT. the bit clears itself.
        hw->enable |= I2C_IC_ENABLE_ABORT_BITS;
        for (uint i = 0; i < 100000 && (hw->enable & I2C_IC_ENABLE_ABORT_BITS); i++) {
            tight_loop_contents();
        }
        (void)hw->clr_tx_abrt;
    } else if (__i2c_take_abort(self)) {
        // the device did not answer, or stopped acknowledging. the block threw the
        // rest of the words away, which is why the channel got here so quickly.
        // reported by __i2c_wait_idle, outside of the interrupt.
        state->dma_nack = true;
    }

    // the last bytes may still be going out. whoever uses the bus next waits for
    // them (__i2c_wait_idle), so that this doesn't have to, in an interrupt.
    state->dma_active = false;
}

#endif
