
#include "t3/io/i2c.h"
#include "t3/hal/i2c.h"
#include "t3/hal/serial.h"
#include "t3/core/log.h"
#include "t3/core/time.h"
#include "t3/io/board.h"


#if OS_CAPS(IO_I2C)

#define IO_I2C_NO_INSTANCE 0xff


// the bus stream's functions. defined in the "I2C_BUS: stream" section, assigned in i2c_bus_init.
static code_t __i2c_stream_read_byte(stream_t *stream, void *out);
static code_t __i2c_stream_write_byte(stream_t *stream, void *byte);
static vlen_t __i2c_stream_read(stream_t *stream, void *pdata, len_t size);
static vlen_t __i2c_stream_read_to_end(stream_t *stream, ibuf_t *dest);
static code_t __i2c_stream_write(stream_t *stream, void *pdata, len_t size);

// An i2c_slave_t describes one of two things:
//  - a remote peripheral that the local master talks to. It has its own i2c_device_t,
//    and addr is the address we send to reach it.
//  - the local I2C instance running in slave mode. Its device is the bus's own
//    local_device, and addr is the address we answer to.
static bool __i2c_slave_is_local(i2c_slave_t *self) {
    return self->bus != NULL && self->device == &self->bus->local_device;
}


/********* I2C_CONFIG *********/
WEAK void hal_i2c_default_config(serial_config_t *config) {
    *config = SERIAL_CONFIG(
        .baudrate = I2C_DEF_BAUDRATE
    );
}

void i2c_default_config(serial_config_t *config) {
    hal_i2c_default_config(config);
}

// only the baudrate of a serial_config_t means anything to I2C
void i2c_validate_config(serial_config_t *config) {
    if (config->baudrate < I2C_MIN_BAUDRATE || config->baudrate > I2C_MAX_BAUDRATE) {
        i2c_default_config(config);
    }
}

bool i2c_addr_is_valid(i2c_addr_t addr) {
    return addr >= I2C_ADDR_MIN && addr <= I2C_ADDR_MAX;
}


/********* I2C_DEVICE *********/
i2c_device_t *i2c_device_create(i2c_bus_t *bus) {
    // zeroed, so the debug name it refers to starts out empty
    i2c_device_t *device = MALLOC0(sizeof(i2c_device_t));

    if (device != NULL) {
        i2c_device_init(device, bus);
    }

    return device;
}

code_t i2c_device_init(i2c_device_t *device, i2c_bus_t *bus) {
    device->mode = I2C_MODE_UNKNOWN;
    device->master = NULL;
    device->slave = NULL;
    return CODE_SUCCESS;
}

code_t i2c_device_master_init(i2c_device_t *device, i2c_bus_t *bus, i2c_master_t *master) {
    device->mode = I2C_MODE_MASTER;
    device->slave = NULL;
    device->master = master;
    master->device = device;
    debug_name_ref_set(device, master);
    return CODE_SUCCESS;
}

code_t i2c_device_slave_init(i2c_device_t *device, i2c_bus_t *bus, i2c_slave_t *slave) {
    device->mode = I2C_MODE_SLAVE;
    device->master = NULL;
    device->slave = slave;
    slave->device = device;
    debug_name_ref_set(device, slave);
    return CODE_SUCCESS;
}


/********* I2C_BUS *********/
static void __i2c_reset(i2c_bus_t *self) {
    self->scl = NULL;
    self->sda = NULL;
    self->impl = NULL;
    self->inst_num = IO_I2C_NO_INSTANCE;
    self->actual_baudrate = 0;
    self->is_active = false;
    i2c_default_config(&self->config);
    stream_init(&self->stream, NULL);
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_WRITE | STREAM_CAPS_READ;

    i2c_device_init(&self->local_device, self);
}

// initializes the I2C bus but does not activate it for use
code_t i2c_bus_init(i2c_bus_t *self, inst_num_t inst_num) {
    __i2c_reset(self);
    self->inst_num = inst_num;
    debug_name_setf(self, "i2c%i", inst_num);

    // the bus stream is served by the generic transfer code in this file. it is set up
    // before hal_i2c_init so that a port can replace any of it there.
    //
    // the timeout also applies to the direct calls (i2c_bus_write and so on).
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.stream_type = STREAM_TYPE_I2C;
    self->stream.cfg.read_behavior = STREAM_BEHAVIOR_BLOCK_TIMEOUT;
    self->stream.cfg.write_behavior = STREAM_BEHAVIOR_BLOCK_TIMEOUT;
    self->stream.cfg.timeout = time_convert(I2C_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
    self->stream.read_byte = __i2c_stream_read_byte;
    self->stream.write_byte = __i2c_stream_write_byte;
    self->stream.read = __i2c_stream_read;
    self->stream.read_to_end = __i2c_stream_read_to_end;
    self->stream.write = __i2c_stream_write;

    try_fail(hal_i2c_init(self));

    return CODE_SUCCESS;
}

bool i2c_bus_is_master(i2c_bus_t *self) {
    return self->local_device.mode == I2C_MODE_MASTER && self->local_device.master != NULL;
}

bool i2c_bus_is_slave(i2c_bus_t *self) {
    return self->local_device.mode == I2C_MODE_SLAVE && self->local_device.slave != NULL;
}

bool i2c_bus_is_active(i2c_bus_t *self) {
    return self != NULL && self->is_active;
}

static code_t __i2c_bus_activate(i2c_bus_t *self, io_pin_t *scl, io_pin_t *sda) {
    validate_not_null(self);
    validatecs(self->local_device.mode != I2C_MODE_UNKNOWN, CODE_INVALID_STATE, "i2c bus mode is unknown");
    validate_not_null(self->local_device.master); // master/slave is a union, so if either is not null it is set.

    if (scl != NULL) self->scl = scl;
    if (sda != NULL) self->sda = sda;

    if (self->scl == NULL || self->sda == NULL) {
        debug("i2c%u activating with default pins", self->inst_num);
        try_fail(hal_i2c_default_pins(self));
    }

    validate_not_null(self->scl, self->sda);

    io_pin_t *pins[2] = { self->scl, self->sda };
    for (int i = 0; i < 2; i++) {
        if (!board_try_claim_pin(self->board, pins[i]->pin_nums.gpio, PIN_NUM_SCHEME_GPIO, NULL)) {
            // TODO: should this fail the activation? (the SPI bus has the same question)
            warn("i2c%u failed to claim pin%u (%s)", self->inst_num, pins[i]->pin_nums.gpio, (i == 0 ? "SCL" : "SDA"));
        }
    }

    // the block is set up before the pins are routed to it, so the lines never see a
    // half configured block.
    try_fail(hal_i2c_activate(self));

    // both lines are open drain: a device only ever pulls them low, and a resistor
    // pulls them back up. the internal pull-ups are switched on as a fallback. they
    // are weak (tens of kOhm), so a bus without external pull-ups only works at low
    // speed and with short wires. with external ones they make no difference.
    io_pin_config_in(self->scl, IO_PIN_FUNC_I2C, IO_PULL_UP, true);
    io_pin_config_in(self->sda, IO_PIN_FUNC_I2C, IO_PULL_UP, true);

    self->is_active = true;

    return CODE_SUCCESS;
}

// activates the I2C bus using the default pins as defined by the HAL
code_t i2c_bus_activate_default(i2c_bus_t *self) {
    validate_not_null(self);

    if (self->local_device.master == NULL) {
        return error(CODE_INVALID_STATE, "i2c_bus%d does not have a local device set. first initialize a master or slave, or use a different activation method.", self->inst_num);
    }
    if (self->is_active) {
        return CODE_NO_CHANGE;
    }

    try_fail(hal_i2c_default_pins(self));
    try_fail(__i2c_bus_activate(self, NULL, NULL));
    return CODE_SUCCESS;
}

code_t i2c_bus_get_default_pins(i2c_bus_t *self, io_pin_t **scl, io_pin_t **sda) {
    validate_not_null(self);
    return hal_i2c_bus_get_default_pins(self, scl, sda);
}

// activates the I2C bus in MASTER mode
code_t i2c_bus_activate_master(i2c_bus_t *self, i2c_master_t *master, io_pin_t *scl, io_pin_t *sda,
    i2c_master_flag_t flags) {
    validate_not_null(self, master);

    if (self->is_active) {
        if (i2c_bus_is_master(self) && self->local_device.master == master) {
            // an I2C bus is usually shared, so the second driver to ask finds it running
            if ((scl != NULL && scl != self->scl) || (sda != NULL && sda != self->sda)) {
                warn("i2c%u is already active on other pins than the ones asked for, the pins are not changed", self->inst_num);
            }
            return CODE_NO_CHANGE;
        }
        return error(CODE_INVALID_STATE, "i2c%u is already active with another local device, call i2c_bus_dispose first", self->inst_num);
    }

    try_fail(i2c_master_init(master, self, flags, NULL));

    if_not_try(__i2c_bus_activate(self, scl, sda)) {
        code_t result = _os_code;
        i2c_device_init(&self->local_device, self);
        return result;
    }

    return CODE_SUCCESS;
}

// activates the I2C bus in SLAVE mode
code_t i2c_bus_activate_slave(i2c_bus_t *self, i2c_slave_t *slave, io_pin_t *scl, io_pin_t *sda,
    i2c_addr_t addr, i2c_slave_flag_t flags, serial_config_t *config) {
    validate_not_null(self, slave);

    if (self->is_active) {
        return error(CODE_INVALID_STATE, "i2c%u is already active, call i2c_bus_dispose first", self->inst_num);
    }

    try_fail(i2c_slave_init(slave, self, &self->local_device, addr, flags, NULL, config));

    if_not_try(__i2c_bus_activate(self, scl, sda)) {
        code_t result = _os_code;
        i2c_device_init(&self->local_device, self);
        return result;
    }

    return CODE_SUCCESS;
}

code_t i2c_bus_configure(i2c_bus_t *self, serial_config_t *config) {
    validate_not_null(self, config);

    serial_config_t new_config = *config;
    i2c_validate_config(&new_config);
    self->config = new_config;

    if (self->is_active) {
        // until then the config is only stored. hal_i2c_activate applies it.
        return hal_i2c_configure(self, &self->config);
    }

    return CODE_SUCCESS;
}


/********* I2C_BUS: moving data *********/
//
// Every read and write on a bus goes through __i2c_transfer, whether it comes from
// i2c_bus_write, i2c_slave_write_read, or the bus stream. The port only supplies
// hal_i2c_transfer, which does one transaction and is described in t3/hal/i2c.h.

// How long a transfer may take. A master can't choose not to wait, so the only thing
// taken from the stream's behaviour is "for ever" (STREAM_BEHAVIOR_BLOCK_WAIT).
static ticks_t __i2c_timeout(i2c_bus_t *self, stream_behavior_t behavior) {
    if (behavior == STREAM_BEHAVIOR_BLOCK_WAIT) {
        return 0;
    }
    if (self->stream.cfg.timeout > 0) {
        return self->stream.cfg.timeout;
    }
    return time_convert(I2C_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
}

// The device a bus-level call talks to: the master's current target.
static code_t __i2c_bus_device(i2c_bus_t *self, i2c_slave_t **device) {
    *device = NULL;

    i2c_master_t *master = self->local_device.master;

    if (master->target == NULL) {
        // only when there is no doubt which slave is meant (see the flag's description)
        if (has_flag(master->flags, I2C_MASTER_FLAG_AUTO_SET_TARGET) && master->slaves.count == 1) {
            verbose("i2c%u master has no target, using its only slave", self->inst_num);
            try_fail(i2c_master_set_target(master, (i2c_slave_t *)arraylist_get(&master->slaves, 0)));
        } else {
            return error(CODE_INVALID_STATE, "i2c%u master has no target and %u slaves. call i2c_master_set_target first, or use the i2c_slave_ calls", self->inst_num, (unsigned)master->slaves.count);
        }
    }

    *device = master->target;

    return CODE_SUCCESS;
}

// The one path that moves data on a bus: one I2C transaction that writes tx_len bytes
// from tx and then reads rx_len bytes into rx. Either part may be left out.
// Returns the number of bytes written when there is nothing to read, and otherwise the
// number of bytes read. Returns a negative code on failure.
//
// device says who the transfer is with. NULL means "whoever the bus talks to": the
// master's current target. A given device is made the master's target first if it
// isn't, when the master allows that.
static int __i2c_transfer(i2c_bus_t *self, i2c_slave_t *device, void *tx, len_t tx_len, void *rx, len_t rx_len) {
    if (self == NULL) {
        return error(CODE_NULL_REF, "i2c transfer: a bus is required");
    }
    if ((tx == NULL && tx_len > 0) || (rx == NULL && rx_len > 0)) {
        return error(CODE_NULL_REF, "i2c%u transfer: a length was given without a buffer", self->inst_num);
    }
    if (tx_len == 0 && rx_len == 0) {
        return 0;
    }
    if (!self->is_active) {
        return error(CODE_INVALID_STATE, "i2c%u is not active. call i2c_bus_activate_master first", self->inst_num);
    }

    if (i2c_bus_is_slave(self)) {
        // the remote master decides when data moves, so this needs a receive buffer
        // that an interrupt fills. see TODO.md.
        return error(CODE_UNIMPLEMENTED, "i2c%u is in slave mode, and transfers as a slave are not implemented", self->inst_num);
    } else if (!i2c_bus_is_master(self)) {
        return error(CODE_INVALID_STATE, "i2c%u is neither master nor slave", self->inst_num);
    }

    i2c_master_t *master = self->local_device.master;

    if (device == NULL) {
        try_fail(__i2c_bus_device(self, &device));
    } else if (master->target != device) {
        if (has_flag(master->flags, I2C_MASTER_FLAG_AUTO_SET_TARGET)) {
            try_fail(i2c_master_set_target(master, device));
        } else {
            return error(CODE_INVALID_STATE, "i2c%u: the slave is not the master's target and I2C_MASTER_FLAG_AUTO_SET_TARGET is not set. call i2c_master_set_target first", self->inst_num);
        }
    }

    stream_behavior_t behavior = rx_len > 0 ? self->stream.cfg.read_behavior : self->stream.cfg.write_behavior;
    int moved = hal_i2c_transfer(self, device->addr, tx, tx_len, rx, rx_len, __i2c_timeout(self, behavior));

    if (moved == CODE_NACK) {
        return error(CODE_NACK, "i2c%u: no device answered at address 0x%02x", self->inst_num, device->addr);
    } else if (moved == CODE_TIMEOUT) {
        return error(CODE_TIMEOUT, "i2c%u: transfer with 0x%02x timed out. is a line stuck low, or are the pull-ups missing?", self->inst_num, device->addr);
    } else if (moved < 0) {
        return error(moved, "i2c%u: transfer with 0x%02x failed", self->inst_num, device->addr);
    }

    if (rx_len == 0) {
        return moved;
    }

    if ((len_t)moved < tx_len) {
        // the read never started, so there is no count of bytes read to report
        return error(CODE_NACK, "i2c%u: 0x%02x stopped acknowledging after %i of %u bytes written, nothing was read", self->inst_num, device->addr, moved, (unsigned)tx_len);
    }

    return moved - (int)tx_len;
}

int i2c_bus_write(i2c_bus_t *self, void *buf, len_t len) {
    return __i2c_transfer(self, NULL, buf, len, NULL, 0);
}

int i2c_bus_write_byte(i2c_bus_t *self, uint8_t byte) {
    return i2c_bus_write(self, &byte, 1);
}

int i2c_bus_read(i2c_bus_t *self, void *buf, len_t len) {
    return __i2c_transfer(self, NULL, NULL, 0, buf, len);
}

int i2c_bus_write_read(i2c_bus_t *self, void *write_buf, len_t write_len, void *read_buf, len_t read_len) {
    return __i2c_transfer(self, NULL, write_buf, write_len, read_buf, read_len);
}

// There is no "are you there" message in I2C. The usual way to ask is to address the
// device and see whether it acknowledges. The hardware can't send an address without
// any data after it, so this reads one byte, which a device ignores more safely than
// a byte written to it.
code_t i2c_bus_probe(i2c_bus_t *self, i2c_addr_t addr) {
    validate_not_null(self);

    if (!self->is_active || !i2c_bus_is_master(self)) {
        return error(CODE_INVALID_STATE, "i2c%u has to be an active master to probe an address", self->inst_num);
    }
    if (!i2c_addr_is_valid(addr)) {
        return error(CODE_INVALID_PARAM, "i2c%u: 0x%02x is not a valid device address", self->inst_num, addr);
    }

    byte_t unused;
    int moved = hal_i2c_transfer(self, addr, NULL, 0, &unused, 1, __i2c_timeout(self, STREAM_BEHAVIOR_BLOCK_TIMEOUT));

    // an address that doesn't answer is a normal result here, so it is not logged
    return moved < 0 ? (code_t)moved : CODE_SUCCESS;
}

int i2c_bus_scan(i2c_bus_t *self, i2c_addr_t *found, len_t max) {
    validate_not_null(self);

    int count = 0;

    for (i2c_addr_t addr = I2C_ADDR_MIN; addr <= I2C_ADDR_MAX; addr++) {
        code_t result = i2c_bus_probe(self, addr);

        if (result == CODE_SUCCESS) {
            if (found != NULL && (len_t)count < max) {
                found[count] = addr;
            }
            count++;
        } else if (result != CODE_NACK) {
            // a timeout or a bus that isn't ready will not get better at the next address
            return result;
        }
    }

    return count;
}


/********* I2C_BUS: stream *********/
//
// bus->stream is a thin wrapper over __i2c_transfer, so stream calls and direct calls
// behave the same. i2c_bus_init assigns these before it calls hal_i2c_init, so a port
// that needs its own version of one can replace it there.

static code_t __i2c_stream_write(stream_t *stream, void *pdata, len_t size) {
    validate_not_null(stream, stream->impl, pdata);

    if (size < 1) {
        return error(CODE_INVALID_VALUE, "i2c write size must be greater than 0");
    }

    i2c_bus_t *self = (i2c_bus_t *)stream->impl;
    int written = __i2c_transfer(self, NULL, pdata, size, NULL, 0);

    if (written < 0) {
        return written;
    } else if ((len_t)written < size) {
        // a stream write reports a code, not a count, so a short write is an error here.
        // (to get the count back, use i2c_bus_write.)
        return error(CODE_TRUNCATED, "i2c%u stream write: wrote %i of %u bytes", self->inst_num, written, (unsigned)size);
    }

    return CODE_SUCCESS;
}

static vlen_t __i2c_stream_read(stream_t *stream, void *pdata, len_t size) {
    // this returns a length, so a problem is reported as "nothing read", not as a code
    if (stream == NULL || stream->impl == NULL || pdata == NULL) {
        return error(CODE_NULL_REF, "i2c stream read: a stream and a destination buffer are required");
    }

    i2c_bus_t *self = (i2c_bus_t *)stream->impl;
    int read = __i2c_transfer(self, NULL, NULL, 0, pdata, size);

    if (read <= 0) {
        return 0;
    }

#if OS_CAPS(CORE_EVENTS)
    bytes_t rxdata;
    try_fail(bytes_init(&rxdata, pdata, (len_t)read, false));
    event_manager_emit(&self->stream.events, &STREAM_EVENT_READ, self, &rxdata);
#endif

    return (len_t)read;
}

static code_t __i2c_stream_read_byte(stream_t *stream, void *out) {
    validate_not_null(stream, stream->impl, out);

    int read = __i2c_transfer((i2c_bus_t *)stream->impl, NULL, NULL, 0, out, 1);

    if (read < 0) {
        return read;
    }

    return read > 0 ? CODE_SUCCESS : CODE_NO_DATA;
}

static code_t __i2c_stream_write_byte(stream_t *stream, void *byte) {
    validate_not_null(stream, stream->impl, byte);

    int written = __i2c_transfer((i2c_bus_t *)stream->impl, NULL, byte, 1, NULL, 0);

    if (written < 0) {
        return written;
    }

    return written > 0 ? CODE_SUCCESS : CODE_ERROR;
}

// Reads whatever has arrived, and never waits.
//
// Only a bus in slave mode has data that arrives by itself, and that is not implemented.
// A master receives nothing until it asks, so for a master there is never anything
// waiting and this returns 0.
static vlen_t __i2c_stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    return 0;
}

WEAK len_t hal_i2c_dma_buf_size(i2c_bus_t *self, len_t len) {
    // a port whose I2C hardware takes plain bytes from DMA needs no working memory
    return 0;
}

len_t i2c_bus_dma_buf_size(i2c_bus_t *self, len_t len) {
    if (self == NULL) {
        return 0;
    }
    return hal_i2c_dma_buf_size(self, len);
}

code_t i2c_bus_set_dma_buf(i2c_bus_t *self, void *buf, len_t size) {
    validate_not_null(self);

    if (buf != NULL && (size == 0 || ((uintptr_t)buf % 4) != 0)) {
        return error(CODE_INVALID_PARAM, "i2c%u: a dma buffer needs a size and 32-bit alignment", self->inst_num);
    }

    if (self->dma_buf_owned && self->dma_buf != NULL) {
        FREE(self->dma_buf);
    }

    self->dma_buf = buf;
    self->dma_buf_size = buf != NULL ? size : 0;
    self->dma_buf_owned = false;

    return CODE_SUCCESS;
}

void i2c_bus_dispose(i2c_bus_t *self) {
    if (self == NULL) {
        return;
    }

    hal_i2c_deinit(self);

    if (self->is_active && self->board != NULL) {
        if (self->scl != NULL) {
            board_release_pin(self->board, self->scl->pin_nums.gpio, PIN_NUM_SCHEME_GPIO);
        }
        if (self->sda != NULL) {
            board_release_pin(self->board, self->sda->pin_nums.gpio, PIN_NUM_SCHEME_GPIO);
        }
    }

    self->is_active = false;
    self->actual_baudrate = 0;
    i2c_device_init(&self->local_device, self);
}






/********* I2C_MASTER *********/
code_t i2c_master_init(i2c_master_t *self, i2c_bus_t *bus, i2c_master_flag_t flags, char *name) {
    validatec(self != NULL && bus != NULL, CODE_NULL_REF);
    i2c_device_t *device = &bus->local_device;

    self->bus = bus;
    self->target = NULL;
    self->flags = flags;
    self->device = device;

    if (name == NULL) {
        debug_name_setf(self, "i2c%i_master", bus->inst_num);
    } else {
        debug_name_set(self, name);
    }

    try_fail(i2c_device_master_init(device, bus, self));

#if OS_CAPS(CORE_EVENTS)
    try_fail(event_init(&self->on_target_change));
#endif

    arraylist_config_t cfg = ARRAYLIST_CONFIG();
    debug_name_setf(&cfg, "i2c%i_slaves", bus->inst_num);
    cfg.item_type.size_hint = sizeof(i2c_slave_t);
    cfg.item_type.datatype = DATATYPE_OBJECT;
    try_fail(arraylist_init(&self->slaves, &cfg));

    return CODE_SUCCESS;
}

code_t i2c_master_get_slave(i2c_master_t *self, inst_num_t slave_inst, i2c_slave_t **slave) {
    validate_not_null(self, slave);

    if (slave_inst >= self->slaves.count) {
        return error(CODE_INDEX_OUT_OF_RANGE, "invalid slave_inst: %i", slave_inst);
    }

    *slave = arraylist_get(&self->slaves, slave_inst);

    if (*slave == NULL) {
        return error(CODE_NOT_FOUND, "i2c_master_get_slave: slave not found");
    }

    return CODE_SUCCESS;
}

code_t i2c_master_clear_target(i2c_master_t *self) {
    validate_not_null(self);

    if (self->target == NULL) {
        return CODE_NO_CHANGE;
    }

#if OS_CAPS(CORE_EVENTS)
    i2c_slave_t *old_target = self->target;
#endif

    self->target = NULL;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_target_change, self, old_target);
#endif

    return CODE_SUCCESS;
}

// Makes target the device this master talks to.
//
// On SPI this reconfigures the bus for the target and has to mind the target's CS. On
// I2C there is neither: a target is only the address that the next transfers start
// with, and the bus speed is shared by all slaves (see i2c_master_update_config). So
// this is cheap, and it is safe to switch targets between any two transfers.
code_t i2c_master_set_target(i2c_master_t *self, i2c_slave_t *target) {
    validate_not_null(self, self->bus);

    if (target == NULL) {
        warn("i2c_master_set_target: i2c_bus%d target is NULL, use i2c_master_clear_target to clear the current target", self->bus->inst_num);
        return CODE_INVALID_ARGS;
    }

    if (self->target == target) {
        return CODE_NO_CHANGE;
    }

    if (target->device == NULL || target->device->mode != I2C_MODE_SLAVE) {
        return error(CODE_INVALID_TARGET, "cannot set i2c target to a master device");
    }

    if (!arraylist_contains(&self->slaves, target)) {
        return error(CODE_INVALID_STATE, "i2c_master_set_target: target slave has not been added to the master");
    }

#if OS_CAPS(CORE_EVENTS)
    i2c_slave_t *old_target = self->target;
#endif

    self->target = target;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_target_change, self, old_target);
#endif

    return CODE_SUCCESS;
}

// Every device on an I2C bus listens to every transfer, to see whether it is being
// addressed. So the clock may never be faster than the slowest device can follow, and
// the speed is a property of the bus, not of the target (unlike SPI, where a device
// that isn't selected ignores the clock).
//
// With no slaves the bus runs at the default (standard mode), which every device supports.
code_t i2c_master_update_config(i2c_master_t *self) {
    validate_not_null(self, self->bus);

    baudrate_t baudrate = 0;

    for (size_t i = 0; i < self->slaves.count; i++) {
        i2c_slave_t *slave = arraylist_get(&self->slaves, i);

        if (slave != NULL && slave->config.baudrate != 0 && (baudrate == 0 || slave->config.baudrate < baudrate)) {
            baudrate = slave->config.baudrate;
        }
    }

    serial_config_t config = self->bus->config;

    if (baudrate == 0) {
        i2c_default_config(&config);
    } else {
        config.baudrate = baudrate;
    }

    if (config.baudrate == self->bus->config.baudrate) {
        return CODE_NO_CHANGE;
    }

    debug("i2c%u: bus speed set to %u Hz for its %u slaves", self->bus->inst_num, (unsigned)config.baudrate, (unsigned)self->slaves.count);

    return i2c_bus_configure(self->bus, &config);
}

code_t i2c_master_add_slave(i2c_master_t *self, i2c_slave_t *slave) {
    validate_not_null(self, slave);

    for (size_t i = 0; i < self->slaves.count; i++) {
        i2c_slave_t *other = arraylist_get(&self->slaves, i);

        if (other == slave) {
            return error(CODE_INVALID_STATE, "i2c_master_add_slave: slave already exists in the list");
        } else if (other != NULL && other->addr == slave->addr) {
            // two devices that answer to one address would both drive the data line
            return error(CODE_DUPLICATE, "i2c_master_add_slave: i2c%u already has a slave at address 0x%02x", self->bus->inst_num, slave->addr);
        }
    }

    slave->inst_num.slave_inst_num = self->slaves.count;
    try_fail(arraylist_add(&self->slaves, slave));

    if (slave->bus != self->bus) {
        info("i2c_master_add_slave: setting slave's bus to i2c_bus%d", self->bus->inst_num);
        slave->bus = self->bus;
        slave->inst_num.bus_inst_num = self->bus->inst_num;
    }

    try_fail(i2c_master_update_config(self));

    return CODE_SUCCESS;
}

code_t i2c_master_remove_slave(i2c_master_t *self, i2c_slave_t *slave) {
    validate_not_null(self, slave);

    try_fail(arraylist_remove(&self->slaves, slave));

    if (self->target == slave) {
        try_fail(i2c_master_clear_target(self));
    }

    // the bus may be able to run faster without it
    try_fail(i2c_master_update_config(self));

    return CODE_SUCCESS;
}






/********* I2C_SLAVE *********/
i2c_slave_t *i2c_slave_create(i2c_bus_t *bus, i2c_device_t *device, i2c_addr_t addr,
    i2c_slave_flag_t flags, char *name, serial_config_t *config) {
    i2c_slave_t *slave = MALLOC0(sizeof(i2c_slave_t));

    if (slave != NULL && i2c_slave_init(slave, bus, device, addr, flags, name, config) < CODE_SUCCESS) {
        FREE(slave);
        return NULL;
    }

    return slave;
}

code_t i2c_slave_init(i2c_slave_t *self, i2c_bus_t *bus, i2c_device_t *device, i2c_addr_t addr,
    i2c_slave_flag_t flags, char *name, serial_config_t *config) {
    validate_not_null(self, bus);

    if (!i2c_addr_is_valid(addr)) {
        return error(CODE_INVALID_PARAM, "i2c_slave_init: 0x%02x is not a valid device address (0x%02x to 0x%02x)", addr, I2C_ADDR_MIN, I2C_ADDR_MAX);
    }

    self->bus = bus;
    self->flags = flags;
    self->addr = addr;

    if (config != NULL) {
        self->config = *config;
        i2c_validate_config(&self->config);
    } else {
        i2c_default_config(&self->config);
    }

    self->inst_num.bus_inst_num = bus->inst_num;

    if (i2c_bus_is_master(bus)) {
        // i2c_master_add_slave sets this again, to the place it really gets in the list
        self->inst_num.slave_inst_num = bus->local_device.master->slaves.count;
    } else {
        // local device in slave mode, so it is the first and only slave, at least that we are aware of locally
        self->inst_num.slave_inst_num = 0;
    }

    if (name == NULL) {
        debug_name_setf(self, "i2c%i_slave_%02x", bus->inst_num, addr);
    } else {
        debug_name_set(self, name);
    }

    if (device == NULL) {
        device = i2c_device_create(bus);
        validate_alloc(device);
    }

    try_fail(i2c_device_slave_init(device, bus, self));

    return CODE_SUCCESS;
}

code_t i2c_slave_set_addr(i2c_slave_t *self, i2c_addr_t addr) {
    validate_not_null(self);

    if (!i2c_addr_is_valid(addr)) {
        return error(CODE_INVALID_PARAM, "i2c_slave_set_addr: 0x%02x is not a valid device address", addr);
    }
    if (__i2c_slave_is_local(self) && self->bus->is_active) {
        return error(CODE_UNIMPLEMENTED, "i2c_slave_set_addr: changing the address of an active local slave is not implemented");
    }

    self->addr = addr;
    return CODE_SUCCESS;
}

code_t i2c_slave_configure(i2c_slave_t *self, serial_config_t *config) {
    validate_not_null(self, config);

    self->config = *config;
    i2c_validate_config(&self->config);

    if (self->bus != NULL && i2c_bus_is_master(self->bus) && arraylist_contains(&self->bus->local_device.master->slaves, self)) {
        try_fail(i2c_master_update_config(self->bus->local_device.master));
    }

    return CODE_SUCCESS;
}

int i2c_slave_write(i2c_slave_t *self, void *buf, len_t len) {
    return i2c_slave_write_read(self, buf, len, NULL, 0);
}

int i2c_slave_read(i2c_slave_t *self, void *buf, len_t len) {
    return i2c_slave_write_read(self, NULL, 0, buf, len);
}

int i2c_slave_write_read(i2c_slave_t *self, void *write_buf, len_t write_len, void *read_buf, len_t read_len) {
    if (self == NULL || self->bus == NULL) {
        return error(CODE_NULL_REF, "i2c_slave_write_read: a slave that belongs to a bus is required");
    }

    // the transfer makes this slave the master's target first if it isn't (when the
    // master allows that).
    return __i2c_transfer(self->bus, self, write_buf, write_len, read_buf, read_len);
}

code_t i2c_slave_probe(i2c_slave_t *self) {
    validate_not_null(self, self->bus);
    return i2c_bus_probe(self->bus, self->addr);
}

void i2c_slave_dispose(i2c_slave_t *self) {
    if (self == NULL) {
        return;
    }

    if (self->bus != NULL && i2c_bus_is_master(self->bus) && arraylist_contains(&self->bus->local_device.master->slaves, self)) {
        i2c_master_remove_slave(self->bus->local_device.master, self);
    }

    self->bus = NULL;
    self->device = NULL;
    self->addr = I2C_ADDR_INVALID;
    self->inst_num.slave_inst_num = INST_NUM_INVALID;
    self->inst_num.bus_inst_num = INST_NUM_INVALID;
}

#endif
