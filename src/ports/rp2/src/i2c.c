#include "t3/rp2/core.h"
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
    return CODE_SUCCESS;
}

#endif
