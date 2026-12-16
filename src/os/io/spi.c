
#include "t3/io/spi.h"
#include "t3/hal/spi.h"
#include "t3/hal/serial.h"
#include "t3/core/log.h"
#include "t3/core/time.h"
#include "t3/io/board.h"


#if OS_CAPS(IO_SPI)

#define IO_SPI_NO_INSTANCE 0xff
#define __MASTER_CS_PIN_MODE CFG_IO_SPI_CS_USE_GPIO ? IO_PIN_FUNC_GPIO : IO_PIN_FUNC_SPI


 static code_t __spi_slave_select(spi_slave_t *self, bool selected);

// the bus stream's functions. defined in the "SPI_BUS: stream" section, assigned in spi_bus_init.
static code_t __spi_stream_read_byte(stream_t *stream, void *out);
static code_t __spi_stream_write_byte(stream_t *stream, void *byte);
static vlen_t __spi_stream_read(stream_t *stream, void *pdata, len_t size);
static vlen_t __spi_stream_read_to_end(stream_t *stream, ibuf_t *dest);
static code_t __spi_stream_write(stream_t *stream, void *pdata, len_t size);

// A spi_slave_t describes one of two things:
//  - a remote peripheral that the local master talks to. It has its own spi_device_t,
//    and its CS pin is an output that we drive.
//  - the local SPI instance running in slave mode. Its device is the bus's own
//    local_device, and its CS pin is an input that the remote master drives.
static bool __spi_slave_is_local(spi_slave_t *self) {
    return self->bus != NULL && self->device == &self->bus->local_device;
}


/********* SPI_CONFIG *********/
WEAK void hal_spi_default_config(serial_config_t *config) {
    *config = SERIAL_CONFIG(
        .baudrate = SPI_DEF_BAUDRATE,
        .bitorder = BIT_ORDER_MSB,
        .data_bits = SERIAL_DATABITS_8,
        .phase = SERIAL_PHASE_0,
        .polarity = SERIAL_POLARITY_0
    );
}

void spi_default_config(serial_config_t *config) {
    hal_spi_default_config(config);
}

void spi_validate_config(serial_config_t *config) {
    if (config->baudrate < SPI_MIN_BAUDRATE || 
        config->bitorder > BIT_ORDER_MSB || 
        config->data_bits < 5 || config->data_bits > 9 ||
        config->polarity > SERIAL_POLARITY_1 || 
        config->phase > SERIAL_PHASE_1) {
            spi_default_config(config);
    }
}


spi_device_t *spi_device_create(spi_bus_t *spi) {
    spi_device_t *device = MALLOC(sizeof(spi_device_t));
    spi_device_init(device, spi);
    return device;
}

code_t spi_device_init(spi_device_t *device, spi_bus_t *spi) {
    debug_name_setf(device, "spi_device%i", spi->inst_num);
    device->mode = SPI_MODE_UNKNOWN;
    device->master = NULL;
    device->slave = NULL;
    return CODE_SUCCESS;
}

code_t spi_device_master_init(spi_device_t *device, spi_bus_t *spi, spi_master_t *master) {
    // debug_name_setf(device, "spi_device%i", spi->inst_num);
    device->mode = SPI_MODE_MASTER;
    device->slave = NULL;
    device->master = master;
    master->device = device;
    debug_name_ref_set(device, master);
    return CODE_SUCCESS;
}

code_t spi_device_slave_init(spi_device_t *device, spi_bus_t *spi, spi_slave_t *slave) {
    // debug_name_setf(device, "spi_device%i", spi->inst_num);
    device->mode = SPI_MODE_SLAVE;
    device->master = NULL;
    device->slave = slave;
    slave->device = device;
    debug_name_ref_set(device, slave);
    return CODE_SUCCESS;
}


/********* SPI_BUS *********/
static void __spi_reset(spi_bus_t *self) {
    self->sck = NULL;
    self->mosi = NULL;
    self->miso = NULL;
    self->impl = NULL;
    self->inst_num = IO_SPI_NO_INSTANCE;
    self->actual_baudrate = 0;
    stream_init(&self->stream, NULL);
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_WRITE | STREAM_CAPS_READ;

    self->local_device.master = NULL;
    self->local_device.mode = SPI_MODE_UNKNOWN;
}

static code_t __spi_bus_begin_op(spi_bus_t *self, spi_device_t *device) {
#if OS_CAPS(CORE_ATOMIC)
#if CFG_IO_SPI_ATOMIC_OPS
    return lock_acquire(&self->lock, self);
#endif
#endif
    return CODE_SUCCESS;
}

static code_t __spi_bus_end_op(spi_bus_t *self, spi_device_t *device) {
#if OS_CAPS(CORE_ATOMIC)
#if CFG_IO_SPI_ATOMIC_OPS
    return lock_release(&self->lock, self);
#endif
#endif
    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_ATOMIC)
#if CFG_IO_SPI_ATOMIC_OPS
// if streams don't inherently use atomic ops, but SPI does, then we can use the stream's begin_op 
// and end_op to wrap stream operations in atomic ops to prevent race conditions when multiple threads are using the same SPI bus
static code_t __spi_stream_begin_op(stream_t *stream, stream_channel_t channel) {
    spi_bus_t *self = stream->impl;
    return __spi_bus_begin_op(self, &self->local_device);
}
static code_t __spi_stream_end_op(stream_t *stream, stream_channel_t channel) {
    spi_bus_t *self = stream->impl;
    return __spi_bus_end_op(self, &self->local_device);
}
#endif
#endif

// initializes the SPI bus but does not activate it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;

    spi_device_init(&self->local_device, self);

    // the bus stream is served by the generic transfer code in this file. it is set up
    // before hal_spi_init so that a port can replace any of it there.
    //
    // read_behavior, write_behavior and timeout also apply to the direct calls
    // (spi_bus_read and so on), and only matter on a bus in slave mode. the default
    // is to wait for the whole request, but never for ever.
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.stream_type = STREAM_TYPE_SPI;
    self->stream.cfg.read_behavior = STREAM_BEHAVIOR_BLOCK_TIMEOUT;
    self->stream.cfg.write_behavior = STREAM_BEHAVIOR_BLOCK_TIMEOUT;
    self->stream.cfg.timeout = time_convert(SPI_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
    self->stream.read_byte = __spi_stream_read_byte;
    self->stream.write_byte = __spi_stream_write_byte;
    self->stream.read = __spi_stream_read;
    self->stream.read_to_end = __spi_stream_read_to_end;
    self->stream.write = __spi_stream_write;

    try_fail(hal_spi_init(self));

#if OS_CAPS(CORE_ATOMIC)
#if CFG_IO_SPI_ATOMIC_OPS
    try(lock_initialize(&self->lock, self));
#elif CFG_CORE_STREAM_ATOMIC_OPS
    self->stream.begin_op = __spi_stream_begin_op;
    self->stream.end_op = __spi_stream_end_op;
#endif
#endif

    return CODE_SUCCESS;
}

bool spi_bus_is_master(spi_bus_t *self) {
    return self->local_device.mode == SPI_MODE_MASTER && self->local_device.master != NULL;
}

bool spi_bus_is_slave(spi_bus_t *self) {
    return self->local_device.mode == SPI_MODE_SLAVE && self->local_device.slave != NULL;
}

code_t __spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    validate_not_null(self);
    validatecs(self->local_device.mode != SPI_MODE_UNKNOWN, CODE_INVALID_STATE, "spi bus mode is unknown");
    validate_not_null(self->local_device.master); // master/slave is a union, so if either is not null it is set.
    
    if (self->sck == NULL) self->sck = sck;
    if (self->mosi == NULL) self->mosi = mosi;
    if (self->miso == NULL) self->miso = miso;
    
    validate_not_null(self->sck);
    validate_one_not_null(self->mosi, self->miso);

    io_pin_t *pins[3] = { self->mosi, self->miso, self->sck };
    for (int i = 0; i < 3; i++) {
        if (pins[i] == NULL) {
            warn("spi%u does not have a valid pin (%s)", self->inst_num, (i == 0 ? "MOSI" : (i == 1 ? "MISO" : "SCK")));
        } else {
            if (!board_try_claim_pin(self->board, pins[i]->pin_nums.gpio, PIN_NUM_SCHEME_GPIO, NULL)) {
                // TODO: should this fail the activation?
                warn("spi%u failed to claim pin%u (%s)", self->inst_num, pins[i]->pin_nums.gpio, (i == 0 ? "MOSI" : (i == 1 ? "MISO" : "SCK")));
            }
        }
    }

    if (self->local_device.mode == SPI_MODE_MASTER) {
        if (self->sck != NULL) {
            io_pin_config_out(self->sck, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true, false);
        }
        if (self->mosi != NULL) {
            io_pin_config_out(self->mosi, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true, false);
        } 
        if (self->miso != NULL) {
            io_pin_config_in(self->miso, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true );
        }
    } else if (self->local_device.mode == SPI_MODE_SLAVE) {
        if (self->sck != NULL) {
            // TODO: set in/out?
            io_pin_config_in(self->sck, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true);
        }
        if (self->mosi != NULL) {
            io_pin_config_in(self->mosi, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true);
        } 
        if (self->miso != NULL) {
            io_pin_config_out(self->miso, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, true, false);
        }
        if (self->local_device.slave->cs != NULL) {
            if (!board_try_claim_pin(self->board, self->local_device.slave->cs->pin_nums.gpio, PIN_NUM_SCHEME_GPIO, NULL)) {
                // TODO: should this fail the activation?
                warn("spi%u failed to claim pin%u (%s)", self->inst_num, self->local_device.slave->cs->pin_nums.gpio, "CS");
            }
            // if configured as a local slave, allow SPI hardware to control the CS pin
            // GPIO for CS is only applicable to the SPI master
            io_pin_config_in(self->local_device.slave->cs, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, false);
        } 
    } else {
        return error(CODE_INVALID_PARAM, "invalid SPI mode");
    }

    try_fail(hal_spi_activate(self));
    
    return CODE_SUCCESS;
}

// activates the SPI bus using the default pins as defined by the HAL
code_t spi_bus_activate_default(spi_bus_t *self) {
    validate_not_null(self);

    if (self->local_device.master == NULL) {
        return error(CODE_INVALID_STATE, "spi_bus%d does not have a local device set. first initialize a master or slave, or use a different activation method.", self->inst_num);
    }

    try_fail(hal_spi_default_pins(self));
    try_fail(__spi_bus_activate(self, NULL, NULL, NULL));
    return CODE_SUCCESS;
}

code_t spi_bus_get_default_pins(spi_bus_t *self, io_pin_t **sck, io_pin_t **mosi, io_pin_t **miso, io_pin_t **cs) {
    validate_not_null(self);
    return hal_spi_bus_get_default_pins(self, sck, mosi, miso, cs);
}

// activates the SPI bus in MASTER mode
code_t spi_bus_activate_master(spi_bus_t *self, spi_master_t *master, io_pin_t *sck, io_pin_t *mosi, 
    io_pin_t *miso, spi_master_flag_t flags) {
    validate_not_null(self, master);
    if (self->local_device.master != NULL && self->local_device.master != master) {
        return error(CODE_INVALID_STATE, "spi bus already has a local_device, must first call spi_bus_deactivate");
    }

    try_fail(spi_master_init(master, self, flags, self->debug_name));
    try_fail(__spi_bus_activate(self, sck, mosi, miso));

    return CODE_SUCCESS;
}

// activates the SPI bus in SLAVE mode
code_t spi_bus_activate_slave(spi_bus_t *self, spi_slave_t *slave, io_pin_t *sck, io_pin_t *mosi, 
    io_pin_t *miso, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, 
    serial_config_t * config) {
    validate_not_null(self, slave);
    if (self->local_device.slave != NULL) {
        return error(CODE_INVALID_STATE, "spi bus already has a local_device, must first call spi_bus_deactivate");
    }

    try_fail(spi_slave_init(slave, self, &self->local_device, cs, cs_active_mode, flags, self->debug_name, config));
    try_fail(__spi_bus_activate(self, sck, mosi, miso));
    return CODE_SUCCESS;
}

code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config) {
    return hal_spi_configure(self, config);
}

bool spi_bus_can_read(spi_bus_t *self) {
    return hal_spi_can_read(self);
}

bool spi_bus_can_write(spi_bus_t *self) {
    return hal_spi_can_write(self);
}

/********* SPI_BUS: moving data *********/
//
// Everything that moves data on a bus goes through __spi_transfer below: the direct
// calls (spi_bus_*, spi_slave_*), the bus stream, and the serial interface. It is the
// only place that wraps the HAL in spi_slave_begin_transfer / spi_slave_end_transfer,
// so the bus lock and chip select are handled once, and the same way for every port.
//
// The HAL calls it uses never wait for the device at the other end of the wire:
//  - a master owns the clock, so hal_spi_transfer always finishes, in a known time.
//  - a slave only moves what is possible right now (hal_spi_slave_take_rx,
//    hal_spi_slave_load_tx).
// Waiting for a slave's data to arrive, or for room to send, is done here, as the bus
// stream's config says (stream.cfg.read_behavior, write_behavior and timeout). That
// config applies to the direct calls as well as to the stream. A master ignores it.

// The device a bus-level call talks to: the master's current target, or the local
// instance itself when the bus is a slave.
static code_t __spi_bus_device(spi_bus_t *self, spi_slave_t **device) {
    *device = NULL;

    if (spi_bus_is_master(self)) {
        spi_master_t *master = self->local_device.master;

        if (master->target == NULL && has_flag(master->flags, SPI_MASTER_FLAG_AUTO_SET_TARGET)) {
            // only when there is no doubt which slave is meant (see the flag's description)
            if (master->slaves.count == 1) {
                verbose("spi%u master has no target, using its only slave", self->inst_num);
                try_fail(spi_master_set_target(master, (spi_slave_t *)arraylist_get(&master->slaves, 0), false));
            } else {
                return error(CODE_INVALID_STATE, "spi%u master has no target and %u slaves, so one can't be chosen for it. call spi_master_set_target first", self->inst_num, (unsigned)master->slaves.count);
            }
        }

        if (master->target == NULL) {
            return error(CODE_INVALID_STATE, "spi%u master has no target. call spi_master_set_target or spi_slave_select first", self->inst_num);
        }

        *device = master->target;
    } else if (spi_bus_is_slave(self)) {
        *device = self->local_device.slave;
    } else {
        return error(CODE_INVALID_STATE, "spi%u is neither master nor slave", self->inst_num);
    }

    return CODE_SUCCESS;
}

static bool __spi_is_blocking(stream_behavior_t behavior) {
    return behavior == STREAM_BEHAVIOR_BLOCK_WAIT || behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT;
}

// True once a blocking call has to give up. STREAM_BEHAVIOR_BLOCK_WAIT never gives up.
static bool __spi_wait_expired(stream_behavior_t behavior, ticks_t start, ticks_t timeout) {
    return behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT && (get_ticks() - start) >= timeout;
}

// A read on a bus in slave mode: collects what the remote master has sent.
// Returns the number of bytes read, which is less than len if the behaviour says not
// to wait, or if the wait timed out.
static int __spi_local_read(spi_bus_t *self, byte_t *buf, len_t len, stream_behavior_t behavior, ticks_t timeout) {
    if (behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING && hal_spi_slave_rx_count(self) < len) {
        return 0;
    }

    len_t count = hal_spi_slave_take_rx(self, buf, len);

    if (__spi_is_blocking(behavior)) {
        ticks_t start = get_ticks();

        // TODO: this spins. yield() here once that is safe from every context this runs in.
        while (count < len && !__spi_wait_expired(behavior, start, timeout)) {
            count += hal_spi_slave_take_rx(self, buf != NULL ? buf + count : NULL, len - count);
        }
    }

    return (int)count;
}

// A write on a bus in slave mode: queues bytes for the remote master to clock out.
// Returns the number of bytes queued. Nothing is sent until the master clocks.
static int __spi_local_write(spi_bus_t *self, byte_t *buf, len_t len, stream_behavior_t behavior, ticks_t timeout) {
    if (behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
        // the HAL can't say how much room is left before it tries, so it can't promise "all"
        return error(CODE_UNSUPPORTED, "spi%u: STREAM_BEHAVIOR_ALL_OR_NOTHING is not supported for writes on a bus in slave mode", self->inst_num);
    }

    len_t count = hal_spi_slave_load_tx(self, buf, len);

    if (__spi_is_blocking(behavior)) {
        ticks_t start = get_ticks();

        // TODO: this spins. yield() here once that is safe from every context this runs in.
        while (count < len && !__spi_wait_expired(behavior, start, timeout)) {
            count += hal_spi_slave_load_tx(self, buf + count, len - count);
        }
    }

    return (int)count;
}

// A master's transfer, in chunks if the device's config asks for that.
static int __spi_master_transfer(spi_bus_t *self, spi_slave_t *device, byte_t *rx, byte_t *tx, len_t len) {
    len_t chunk = tx != NULL ? device->config.write_chunk_size : device->config.read_chunk_size;
    len_t done = 0;

    if (chunk == 0 || chunk > len) {
        chunk = len;
    }

    while (done < len) {
        len_t size = (len - done) < chunk ? (len - done) : chunk;
        int moved = hal_spi_transfer(self, rx != NULL ? rx + done : NULL, tx != NULL ? tx + done : NULL, size);

        if (moved < 0) {
            return moved;
        } else if (moved == 0) {
            break;
        }

        done += (len_t)moved;
    }

    return (int)done;
}

// The one path that moves data on a bus. Sends tx and/or receives into rx, len bytes.
// Returns the number of bytes moved, or a negative code.
//
// device says who the transfer is with. NULL means "whoever the bus talks to": the
// master's current target, or the remote master when the bus is a slave. A given
// device is made the master's target first if it isn't, when the master allows that.
static int __spi_transfer(spi_bus_t *self, spi_slave_t *device, void *rx, void *tx, len_t len) {
    if (self == NULL || (rx == NULL && tx == NULL)) {
        return error(CODE_NULL_REF, "spi transfer: a bus and at least one buffer are required");
    }

    if (len == 0) {
        return 0;
    }

    if (device == NULL) {
        try_fail(__spi_bus_device(self, &device));
    } else if (spi_bus_is_master(self)) {
        spi_master_t *master = self->local_device.master;

        if (master->target != device) {
            if (has_flag(master->flags, SPI_MASTER_FLAG_AUTO_SET_TARGET)) {
                try_fail(spi_master_set_target(master, device, true));
            } else {
                return error(CODE_INVALID_STATE, "spi%u: the slave is not the master's target and SPI_MASTER_FLAG_AUTO_SET_TARGET is not set. call spi_master_set_target first", self->inst_num);
            }
        }
    } else if (device != self->local_device.slave) {
        return error(CODE_INVALID_TARGET, "spi%u is in slave mode, so it can only transfer as its own local slave", self->inst_num);
    }

    // from here on, every way out has to go through spi_slave_end_transfer
    try_fail(spi_slave_begin_transfer(device));

    int result = 0;

    if (spi_bus_is_master(self)) {
        result = __spi_master_transfer(self, device, rx, tx, len);
    } else {
        stream_config_t *cfg = &self->stream.cfg;

        if (tx != NULL) {
            result = __spi_local_write(self, tx, len, cfg->write_behavior, cfg->timeout);
        }
        if (rx != NULL && result >= 0) {
            result = __spi_local_read(self, rx, len, cfg->read_behavior, cfg->timeout);
        }
    }

    code_t end_result = spi_slave_end_transfer(device);

    if (end_result < CODE_SUCCESS && result >= 0) {
        result = end_result;
    }

    return result;
}

int spi_bus_read_write(spi_bus_t *self, void *read_buf, void *write_buf, len_t len) {
    return __spi_transfer(self, NULL, read_buf, write_buf, len);
}

int spi_bus_write(spi_bus_t *self, void *buf, len_t len) {
    return __spi_transfer(self, NULL, NULL, buf, len);
}

int spi_bus_write_byte(spi_bus_t *self, uint8_t byte) {
    return spi_bus_write(self, &byte, 1);
}

int spi_bus_read(spi_bus_t *self, void *buf, len_t len) {
    return __spi_transfer(self, NULL, buf, NULL, len);
}


/********* SPI_BUS: stream *********/
//
// bus->stream is a thin wrapper over __spi_transfer, so stream calls and direct calls
// behave the same. spi_bus_init assigns these before it calls hal_spi_init, so a port
// that needs its own version of one can replace it there.

static code_t __spi_stream_write(stream_t *stream, void *pdata, len_t size) {
    validate_not_null(stream, stream->impl, pdata);

    if (size < 1) {
        return error(CODE_INVALID_VALUE, "spi write size must be greater than 0");
    }

    spi_bus_t *self = (spi_bus_t *)stream->impl;
    int written = __spi_transfer(self, NULL, NULL, pdata, size);

    // TODO: honor stream_behavior...
    if (written < 0) {
        return written;
    } else if ((len_t)written < size) {
        // a stream write reports a code, not a count, so a short write is an error here.
        // (to write "what fits" and get the count back, use spi_bus_write.)
        return error(CODE_TRUNCATED, "spi%u stream write: wrote %i of %u bytes", self->inst_num, written, (unsigned)size);
    }

    return CODE_SUCCESS;
}

static vlen_t __spi_stream_read(stream_t *stream, void *pdata, len_t size) {
    // this returns a length, so a problem is reported as "nothing read", not as a code
    if (stream == NULL || stream->impl == NULL || pdata == NULL) {
        return error(CODE_NULL_REF, "spi stream read: a stream and a destination buffer are required");
    }

    spi_bus_t *self = (spi_bus_t *)stream->impl;
    int read = __spi_transfer(self, NULL, pdata, NULL, size);

    // TODO: honor stream_behavior...
    if (read <= 0) {
        return 0;
    }

#if OS_CAPS(CORE_EVENTS)
    bytes_t rxdata;
    bytes_init(&rxdata, pdata, (len_t)read, false);
    event_manager_emit(&self->stream.events, &STREAM_EVENT_READ, self, &rxdata);
#endif

    return (len_t)read;
}

static code_t __spi_stream_read_byte(stream_t *stream, void *out) {
    validate_not_null(stream, stream->impl, out);

    int read = __spi_transfer((spi_bus_t *)stream->impl, NULL, out, NULL, 1);

    if (read < 0) {
        return read;
    }

    return read > 0 ? CODE_SUCCESS : CODE_NO_DATA;
}

static code_t __spi_stream_write_byte(stream_t *stream, void *byte) {
    validate_not_null(stream, stream->impl, byte);

    int written = __spi_transfer((spi_bus_t *)stream->impl, NULL, NULL, byte, 1);

    if (written < 0) {
        return written;
    }

    return written > 0 ? CODE_SUCCESS : CODE_ERROR;
}

// Reads whatever has arrived, up to the size of dest, and never waits, whatever
// read_behavior says.
//
// Only a bus in slave mode has data that arrives by itself. A master receives nothing
// until it clocks, so for a master there is never anything waiting and this returns 0.
static vlen_t __spi_stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    // this returns a length, so a problem is reported as "nothing read", not as a code
    if (stream == NULL || stream->impl == NULL || dest == NULL || dest->buf == NULL) {
        return error(CODE_NULL_REF, "spi stream read_to_end: a stream and a destination buffer are required");
    }

    spi_bus_t *self = (spi_bus_t *)stream->impl;

    if (!spi_bus_is_slave(self)) {
        return 0;
    }

    spi_slave_t *device = self->local_device.slave;

    if (spi_slave_begin_transfer(device) < CODE_SUCCESS) {
        return 0;
    }

    int read = __spi_local_read(self, dest->buf, dest->size, STREAM_BEHAVIOR_AVAILABLE, 0);

    spi_slave_end_transfer(device);

    return read > 0 ? (len_t)read : 0;
}

void spi_bus_dispose(spi_bus_t *self) {
    hal_spi_deinit(self);
}






/********* SPI_MASTER *********/
code_t spi_master_init(spi_master_t *self, spi_bus_t *bus, spi_master_flag_t flags, char *name) {
    validatec(self != NULL && bus != NULL, CODE_NULL_REF);
    spi_device_t *device = &bus->local_device;
    
    self->bus = bus;
    self->target = NULL;
    self->flags = flags;
    self->device = device;

    if (name == NULL) {
        debug_name_setf(self, "spi%i_master", bus->inst_num);
    } else {
        debug_name_set(self, name);
    }
    
    try_fail(spi_device_master_init(device, bus, self)); 

    try_fail(event_init(&self->on_target_change));

    arraylist_config_t cfg = ARRAYLIST_CONFIG();
    debug_name_setf(&cfg, "spi%i_slaves", bus->inst_num);
    cfg.item_type.size_hint = sizeof(spi_slave_t);
    cfg.item_type.datatype = DATATYPE_OBJECT;
    try_fail(arraylist_init(&self->slaves, &cfg));

    return CODE_SUCCESS;
}

code_t spi_master_get_slave(spi_master_t *self, inst_num_t slave_inst, spi_slave_t **slave) {
    validate_not_null(self, slave);

    if (slave_inst >= self->slaves.count) {
        return error(CODE_INDEX_OUT_OF_RANGE, "invalid slave_inst: %i", slave_inst);
    }

    *slave = arraylist_get(&self->slaves, slave_inst);

    if (*slave == NULL) {
        return error(CODE_NOT_FOUND, "spi_master_get_slave: slave not found");
    }
    
    return CODE_SUCCESS;
}

static code_t __spi_master_clear_target(spi_master_t *self, spi_slave_t *target, bool force, bool suppress_events) {
    validate_not_null(self);
    
    if (self->target != target) {
        if (force) {
            warn("spi_master_clear_target: provided target does not match current target, but force flag is set so clearing current target anyway. to change targets without using the force flag, first call spi_master_clear_target with the current target, then call spi_master_set_target with the new target", self->bus->inst_num);

            if (target != NULL) {
                try_fail(__spi_slave_select(target, false));
            }
        } else {
            return error(CODE_INVALID_TARGET, "spi_master_clear_target: provided target does not match current target. to change targets, call spi_master_set_target with the new target instead of calling spi_master_clear_target directly");
        }
    }

    if (self->target != NULL) {
        try_fail(__spi_slave_select(self->target, false));

#if OS_CAPS(CORE_EVENTS)
        spi_slave_t *old_target = self->target;
#endif

        self->target = NULL;

#if OS_CAPS(CORE_EVENTS)
        if (!suppress_events) {
            event_emit(&self->on_target_change, self, old_target);
        }
#endif
    } else {
        return CODE_NO_CHANGE;
    }

    return CODE_SUCCESS;
}

// clears the currently selected target on the SPI master. 
code_t spi_master_clear_target(spi_master_t *self) {
    return __spi_master_clear_target(self, self->target, true, false);
}

// Makes target the device this master talks to, and configures the bus for it (SPI mode,
// baud rate and so on).
//
// This does not assert the target's CS. CS belongs to a transfer: see
// spi_slave_begin_transfer and spi_slave_select.
//
// The bus is reconfigured while every CS is inactive, so no device sees the clock line
// change level. If the current target is still selected, this fails unless force is set.
// With force, the current target is deselected first.
code_t spi_master_set_target(spi_master_t *self, spi_slave_t *target, bool force) {
    validate_not_null(self, self->bus);

    if (target == NULL) {
        warn("spi_master_set_target: spi_bus%d target is NULL, use spi_master_clear_target to clear the current target", self->bus->inst_num);
        return CODE_INVALID_ARGS;
    }

    if (self->target == target) {
        return CODE_NO_CHANGE;
    }

    // TODO: any additional validation? can an spi_bus target itself? etc.?
    if (target->device == NULL || target->device->mode != SPI_MODE_SLAVE) {
        return error(CODE_INVALID_TARGET, "cannot set spi target to a master device");
    }

    // TODO: auto-add to the list here with a warning?
    // is the list of slaves even necessary or should that be up to the user to manage?
    if (!arraylist_contains(&self->slaves, target)) {
        return error(CODE_INVALID_STATE, "spi_master_set_target: target slave has not been added to the master");
    }

    spi_slave_t *old_target = self->target;

    if (old_target != NULL && spi_slave_is_selected(old_target)) {
        if (!force) {
            return error(CODE_INVALID_STATE, "spi_bus%d: the current target is still selected. deselect it before changing targets, or use the force flag", self->bus->inst_num);
        }

        warn("spi_master_set_target: spi_bus%d's current target is still selected, but the force flag is set so it is being deselected", self->bus->inst_num);
        try_fail(__spi_slave_select(old_target, false));
    }

    try_fail(spi_bus_configure(self->bus, &target->config));
    self->target = target;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_target_change, self, old_target);
#endif

    return CODE_SUCCESS;
}

WEAK code_t hal_spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave) {
    return CODE_SUCCESS;
}

code_t spi_master_add_slave(spi_master_t *self, spi_slave_t *slave) {
    validate_not_null(self, slave, slave->cs);
    
    for (size_t i = 0; i < self->slaves.count; i++) {
        if (arraylist_get(&self->slaves, i) == slave) {
            return error(CODE_INVALID_STATE, "spi_bus_add_slave: slave already exists in the list");
        }
    }
    try_fail(arraylist_add(&self->slaves, slave));

    if (slave->bus != self->bus) {
        info("spi_master_add_slave: setting slave's bus to spi_bus%d", self->bus->inst_num);
        slave->bus = self->bus;
    }

    // make sure the CS pin is an output at its inactive level.
    // it has to be a plain GPIO: we select a target by writing this pin. on the SPI
    // function the SPI hardware would drive the pin instead and ignore our writes.
    io_pin_config_out(slave->cs, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, slave->cs->active_high, !slave->cs->active_high);

    return hal_spi_bus_add_slave(self->bus, slave);
}

code_t spi_master_remove_slave(spi_master_t *self, spi_slave_t *slave) {
    validate_not_null(self, slave);

    try_fail(arraylist_remove(&self->slaves, slave));

    if (self->target == slave) {
        try_fail(__spi_master_clear_target(self, self->target, true, false));
    }
    return CODE_SUCCESS;
}






/********* SPI_SLAVE *********/
spi_slave_t *spi_slave_create(spi_bus_t *bus, spi_device_t *device, io_pin_t *cs, 
    io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, char *name, serial_config_t *config) {
    spi_slave_t *slave = mem->alloc(sizeof(spi_slave_t));
    spi_slave_init(slave, bus, device, cs, cs_active_mode, flags, name, config);
    return slave;
}

code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, spi_device_t *device, io_pin_t *cs, 
    io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, char *name, serial_config_t *config) {
    validate_not_null(self, spi, cs, device);
    
    self->bus = spi;
    self->flags = flags;

    if (device == &spi->local_device) {
        // the local instance in slave mode: CS is an input driven by the remote master.
        // stop driving the pin here; the HAL routes it to the SPI hardware when the bus
        // is activated. the pull keeps us deselected while nothing drives the line.
        // TODO: should this be IO_PIN_FUNC_GPIO or IO_PIN_FUNC_SPI? or honor the CFG_IO_SPI_CS_USE_GPIO config?
        self->cs = io_pin_config_in(cs, IO_PIN_FUNC_SPI,
            cs_active_mode == IO_PIN_ACTIVE_LOW ? IO_PULL_UP : IO_PULL_DOWN, cs_active_mode);
    } else {
        // a remote peripheral: CS is our output, and starts at its inactive level

        self->cs = io_pin_config_out(cs, __MASTER_CS_PIN_MODE, IO_DRIVE_DEFAULT, cs_active_mode,
            cs_active_mode == IO_PIN_ACTIVE_LOW);
    }
    validate_not_null(self->cs);

    if (config != NULL) {
        self->config = *config;
    } else {
        spi_default_config(&self->config);
    }

    self->inst_num.bus_inst_num = spi->inst_num;
    
    if (spi_bus_is_master(spi)) {
        self->inst_num.slave_inst_num = spi->local_device.master->slaves.count;
    } else {
        // local device in slave mode, so it is the first and only slave, at least that we are aware of locally
        self->inst_num.slave_inst_num = 0;
    }

    if (name == NULL) {
        debug_name_setf(self, "spi%i_slave%i", spi->inst_num, self->inst_num.slave_inst_num);
    } else {
        debug_name_set(self, name);
    }

    if (device == NULL) {
        warn("spi_slave_init: device is NULL, creating new device");
        device = spi_device_create(spi);
        validate_alloc(device);
    }

    try_fail(spi_device_slave_init(device, spi, self));

    return CODE_SUCCESS;
}

bool spi_slave_is_selected(spi_slave_t *self) {
    if (self->cs != NULL) {
        bool cs_active;

        if (__spi_slave_is_local(self)) {
            // CS is an input here, so read the line
            cs_active = self->cs->is_active.get(self->cs);
        } else {
            // CS is our output, so use the level we last wrote. reading the pin through
            // is_active/value would switch it to an input and stop driving the line.
            cs_active = self->cs->last_write_value == self->cs->active_high;
        }

        if (cs_active) {
            // TODO: should we try to fix any discrepencies between the CS pin state and the SPI bus target state, or just warn about it? for now just warning since trying to fix it could potentially cause unintended side effects if the discrepancy is caused by external factors
            if (spi_bus_is_master(self->bus)) { 
                if (self->bus->local_device.master->target != self) {
                    warn("spi_slave_is_selected: spi_slave%d CS pin is active but slave is not set as target on SPI bus, this could indicate an external issue with the CS pin or that the SPI bus target was changed externally without using spi_bus_set_target", self->inst_num);
                }
            }
            return true;
        } else {
            // leaving a target set on the master but delecting it's CS pin seems like a valid state
            // if an application simply has one SPI target, they shouldn't need to continue targetting
            // it each time they write to the SPI bus.
            // if (spi_bus_is_master(self->bus)) { 
            //     if (self->bus->local_device.master->target == self) {
            //         warn("spi_slave_is_selected: spi_slave%d CS pin is not active but slave is set as target on SPI bus, this could indicate an external issue with the CS pin or that the SPI bus target was changed externally without using spi_bus_set_target", self->inst_num);
            //     }
            // }
            return false;
        }
    } else {
        error(CODE_INVALID_STATE, "spi_slave_is_selected: spi_slave%d cs pin is NULL", self->inst_num);
        return false;
    }
}

static code_t __spi_slave_select(spi_slave_t *self, bool selected) {
    // TODO: should this be set on write only? or leave the CS pin active for as long as the
    // slave is the active target?
    if (__spi_slave_is_local(self)) {
        return error(CODE_INVALID_ACTION, "spi_slave_select: spi%d is the local slave, its CS is driven by the remote master", self->bus->inst_num);
    }
    if (self->cs != NULL) {
        bool is_selected = spi_slave_is_selected(self);
        if (is_selected == selected) {
            return CODE_NO_CHANGE;
        }

        // if (selected) {
        //     verbose("selecting CS pin[%u] for SPI slave%d", self->cs->pin_nums.gpio, self->inst_num);
        // } else {
        //     verbose("deselecting CS pin[%u] for SPI slave%d", self->cs->pin_nums.gpio, self->inst_num);
        // }

        io_pin_set_active(self->cs, selected);
#if CFG_IO_SPI_CS_SETTLE_TIME_TICKS > 0
        wait_ticks(CFG_IO_SPI_CS_SETTLE_TIME_TICKS);
#endif
    } else {
        return error(CODE_INVALID_STATE, "spi_slave_select: spi_slave%d cs pin is NULL", self->inst_num);
    }
    return CODE_SUCCESS;
}

// Asserts or releases a slave's CS.
//
// Selecting a slave of the local master first makes it the master's target, which
// configures the bus for it (see spi_master_set_target), and then asserts its CS.
//
// A single read or write asserts and releases CS by itself. Call this around several of
// them when they have to share one CS assertion (write a command, then read the reply):
// a transfer that finds CS already asserted leaves it asserted.
code_t spi_slave_select(spi_slave_t *self, bool selected, bool force) {
    validate_not_null(self, self->bus, self->cs);

    if (selected) {
        if(spi_bus_is_master(self->bus)) {
            if (self->bus->local_device.master->target != self && has_flag(self->bus->local_device.master->flags, SPI_MASTER_FLAG_AUTO_SET_TARGET)) {
                // configure the bus for this slave before its CS is asserted
                try_fail(spi_master_set_target(self->bus->local_device.master, self, force));
            }

            // without SPI_MASTER_FLAG_AUTO_SET_TARGET this asserts CS even when the slave
            // is not the master's target, and spi_slave_is_selected warns about it.
            // should we fail here instead, or allow the user code to bypass the target setting?
            return __spi_slave_select(self, true);
        } else {
            // if this is not a master bus (i.e., the local device is a slave), we 
            // shouldn't be setting any CS pins as it is controlled by the remote master...
            return error(CODE_ACCESS_DENIED, "spi_slave_select: cannot select CS pin on a slave bus");
        }
    } else {
        if(spi_bus_is_master(self->bus)) {
            if (self->bus->local_device.master->target == self || (force && self->bus->local_device.master->target != NULL)) {
                if (force) {
                    warn("spi_slave_select: force clearing existing target on SPI bus");
                }

                if (has_flag(self->bus->local_device.master->flags, SPI_MASTER_FLAG_AUTO_CLEAR_TARGET)) {
                    return __spi_master_clear_target(self->bus->local_device.master, self, force, false);
                } else {
                    return __spi_slave_select(self, false);
                }
            } else if (self->bus->local_device.master->target == NULL) {
                return CODE_NO_CHANGE; // nothing to clear
            } else {
                return error(CODE_ACCESS_DENIED, "spi_slave_select: cannot deselect SPI slave as it is not the current target and force is not set");
            }
        } else {
            return __spi_slave_select(self, false);
        }
    }
}

// Starts a transfer: one read and/or write to a slave under one CS assertion. Every
// code path that moves data to or from a slave goes through this pair, so they all
// treat the bus and CS the same way.
//
// It takes the bus (when CFG_IO_SPI_ATOMIC_OPS is on), then deals with the slave's CS:
//  - already asserted: nothing to do. the caller selected the slave beforehand.
//  - not asserted, and the slave has SPI_SLAVE_FLAG_AUTO_SELECT: asserts it (see
//    spi_slave_select).
//  - not asserted, without that flag: fails. the caller has to select the slave first.
//
// The local instance in slave mode has no CS to drive (the remote master drives it), so
// for it only the bus is taken.
//
// Only __spi_transfer and the stream's read_to_end call this, once per transfer. Don't
// call it around a function that goes through __spi_transfer itself: the transfers
// would nest, and the inner one's end would release CS in the middle of the outer one.
code_t spi_slave_begin_transfer(spi_slave_t *self) {
    validate_not_null(self, self->bus);

    try_fail(__spi_bus_begin_op(self->bus, self->device));

    if (!__spi_slave_is_local(self) && !spi_slave_is_selected(self)) {
        if (has_flag(self->flags, SPI_SLAVE_FLAG_AUTO_SELECT)) {
            if_not_try(spi_slave_select(self, true, false)) {
                code_t result = _os_code;
                __spi_bus_end_op(self->bus, self->device);
                return result;
            }
        } else {
            __spi_bus_end_op(self->bus, self->device);
            return error(CODE_INVALID_STATE, "SPI slave auto-select not enabled and slave not selected");
        }
    }

    return CODE_SUCCESS;
}

// Ends a transfer started with spi_slave_begin_transfer: releases CS if the slave has
// SPI_SLAVE_FLAG_AUTO_DESELECT, then releases the bus. Call it on every path out of
// the transfer, including the ones where the transfer failed.
code_t spi_slave_end_transfer(spi_slave_t *self) {
    validate_not_null(self, self->bus);
    code_t result = CODE_SUCCESS;

    // the local instance in slave mode has no CS of its own to release
    if (!__spi_slave_is_local(self) && has_flag(self->flags, SPI_SLAVE_FLAG_AUTO_DESELECT)) {
        result = spi_slave_select(self, false, false);
    }

    code_t bus_result = __spi_bus_end_op(self->bus, self->device);

    return result < CODE_SUCCESS ? result : bus_result;
}

int spi_slave_write(spi_slave_t *self, void *buf, len_t len) {
    return spi_slave_read_write(self, NULL, buf, len);
}

int spi_slave_read_write(spi_slave_t *self, void *read_buf, void *write_buf, len_t len) {
    if (self == NULL || self->bus == NULL) {
        return error(CODE_NULL_REF, "spi_slave_read_write: a slave that belongs to a bus is required");
    }

    // the transfer makes this slave the master's target first if it isn't (when the
    // master allows that), and runs between spi_slave_begin_transfer and
    // spi_slave_end_transfer.
    return __spi_transfer(self->bus, self, read_buf, write_buf, len);
}

void spi_slave_dispose(spi_slave_t *self) {
    if (self->cs != NULL) {
        hw_claims_release(&self->cs->gpio->claims, self->cs->pin_num);
    }
    if (spi_bus_is_master(self->bus)) {
        spi_master_remove_slave(self->bus->local_device.master, self);
    } else {
        // if the bus is in slave mode, should we dispose of the entire bus here?
    }
    self->bus = NULL;
    self->cs = NULL;
    self->device = NULL;
    self->inst_num.slave_inst_num = INST_NUM_INVALID;
    self->inst_num.bus_inst_num = INST_NUM_INVALID;
    // mem->try_free(self);
}



/********** SPI_SERIAL_INTERFACE *********/
static code_t __spi_serial_select(serial_interface_t *self, bool state) {
    spi_serial_interface_t *iface = (spi_serial_interface_t *)self->impl;
    if (iface->mode == SPI_MODE_SLAVE) {
        // go through spi_slave_select and not the pin, so the bus is also configured
        // for this slave before its CS is asserted
        return spi_slave_select(iface->slave, state, false);
    }
    return CODE_SUCCESS;
}

// reads and writes here wait, or don't, as the bus stream's config says (see __spi_transfer)

static code_t __spi_serial_read(serial_interface_t *self, void *buf, len_t len) {
    spi_serial_interface_t *iface = (spi_serial_interface_t *)self->impl;
    len_t read = 0;
    if (iface->mode == SPI_MODE_MASTER) {
        read = spi_bus_read_write(iface->master->bus, buf, buf, len);
    } else {
        read = spi_slave_read_write(iface->slave, buf, buf, len);
    }

    if (read < len) {
        return error(CODE_TRUNCATED, "spi_serial_read: read %i bytes instead of %i", read, len);
    }
    return CODE_SUCCESS;
}

static code_t __spi_serial_write(serial_interface_t *self, void *buf, len_t len) {
    spi_serial_interface_t *iface = (spi_serial_interface_t *)self->impl;
    len_t written = 0;
    if (iface->mode == SPI_MODE_MASTER) {
        written = spi_bus_read_write(iface->master->bus, buf, buf, len);
    } else {
        written = spi_slave_read_write(iface->slave, buf, buf, len);
    }

    if (written < len) {
        return error(CODE_TRUNCATED, "spi_serial_write: wrote %i bytes instead of %i", written, len);
    }
    return CODE_SUCCESS;
}

static code_t __spi_serial_read_write(serial_interface_t *self, void *read_buf, void *write_buf, len_t len) {
    spi_serial_interface_t *iface = (spi_serial_interface_t *)self->impl;
    len_t rw = 0;
    if (iface->mode == SPI_MODE_MASTER) {
        rw = spi_bus_read_write(iface->master->bus, read_buf, write_buf, len);
    } else {
        rw = spi_slave_read_write(iface->slave, read_buf, write_buf, len);
    }

    if (rw < len) {
        return error(CODE_TRUNCATED, "spi_serial_read_write: read/write %i bytes instead of %i", rw, len);
    }
    return CODE_SUCCESS;
}

static void __spi_serial_dispose(serial_interface_t *self) {
    spi_serial_interface_t *iface = (spi_serial_interface_t *)self->impl;
    if (iface->mode == SPI_MODE_SLAVE) {
        spi_slave_dispose(iface->slave);
    }
    iface->slave = NULL;
    iface->master = NULL;   
    iface->mode = SPI_MODE_UNKNOWN;
    iface->base.impl = NULL;
    mem->try_free(iface);
}

static bool __spi_serial_is_busy(serial_interface_t *self, io_dir_t dir) {
    bool busy = false;
    if (dir == IO_DIR_IN || dir == IO_DIR_ANY) {
        busy = !hal_spi_can_read((spi_bus_t *)self->impl);
    }
    if (dir == IO_DIR_OUT || dir == IO_DIR_ANY) {
        busy = busy || !hal_spi_can_write((spi_bus_t *)self->impl);
    }
    return busy;
}

static bool __spi_serial_is_ready(serial_interface_t *self, io_dir_t dir) {
    return !__spi_serial_is_busy(self, dir);
}

static bool __spi_serial_can_true(serial_interface_t *self) {
    return true;
}

static bool __spi_serial_can_false(serial_interface_t *self) {
    return false;
}

static code_t __spi_serial_interface_init(spi_serial_interface_t *self, spi_mode_t mode, 
    void *master_or_slave, bool can_read, bool can_write) {
    if (mode == SPI_MODE_MASTER) {
        self->master = (spi_master_t *)master_or_slave;
    } else if (mode == SPI_MODE_SLAVE) {
        self->slave = (spi_slave_t *)master_or_slave;
    } else {
        return error(CODE_INVALID_OPTION, "Invalid SPI mode: UNKNOWN");
    }

    self->base.impl = self;
    self->mode = mode;

    self->base.can_read = can_read ? __spi_serial_can_true : __spi_serial_can_false;
    self->base.can_write = can_write ? __spi_serial_can_true : __spi_serial_can_false;
    self->base.select = __spi_serial_select;
    self->base.read = can_read ? __spi_serial_read : NULL;
    self->base.write = can_write ? __spi_serial_write : NULL;
    self->base.read_write = (can_read && can_write) ? __spi_serial_read_write : NULL;
    self->base.is_busy = __spi_serial_is_busy;
    self->base.is_ready = __spi_serial_is_ready;
    self->base.dispose = __spi_serial_dispose;

    return CODE_SUCCESS;
}

code_t spi_master_serial_interface_init(spi_serial_interface_t *self, spi_master_t *master, bool can_read, bool can_write) {
    return __spi_serial_interface_init(self, SPI_MODE_MASTER, master, can_read, can_write);
}

serial_interface_t *spi_master_serial_interface_create(spi_master_t *master, bool can_read, bool can_write) {
    spi_serial_interface_t *self = mem->alloc(sizeof(spi_serial_interface_t));
    if (spi_master_serial_interface_init(self, master, can_read, can_write) < CODE_SUCCESS) {
        error(_os_code, "spi_serial_interface_init failed");
        mem->try_free(self);
        return NULL;
    }
    return &self->base;
}

code_t spi_slave_serial_interface_init(spi_serial_interface_t *self, spi_slave_t *slave, bool can_read, bool can_write) {
    return __spi_serial_interface_init(self, SPI_MODE_SLAVE, slave, can_read, can_write);
}

serial_interface_t *spi_slave_serial_interface_create(spi_slave_t *slave, bool can_read, bool can_write) {
    spi_serial_interface_t *self = mem->alloc(sizeof(spi_serial_interface_t));
    if (spi_slave_serial_interface_init(self, slave, can_read, can_write) < CODE_SUCCESS) {
        error(_os_code, "spi_serial_interface_init failed");
        mem->try_free(self);
        return NULL;
    }
    return &self->base;
}

#endif