
#include "t3/io/spi.h"
#include "t3/hal/spi.h"
#include "t3/hal/serial.h"
#include "t3/core/log.h"
#include "t3/io/board.h"


#if OS_CAPS(IO_SPI)

#define IO_SPI_NO_INSTANCE 0xff

 static code_t __spi_slave_select(spi_slave_t *self, bool selected);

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
        .phase = SPI_PHASE_0,
        .polarity = SPI_POLARITY_0
    );
}

void spi_default_config(serial_config_t *config) {
    hal_spi_default_config(config);
}

void spi_validate_config(serial_config_t *config) {
    if (config->baudrate < SPI_MIN_BAUDRATE || 
        config->bitorder > BIT_ORDER_MSB || 
        config->data_bits < 5 || config->data_bits > 9 ||
        config->polarity > SPI_POLARITY_1 || 
        config->phase > SPI_PHASE_1) {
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
    return __spi_bus_begin_op(self, self->target);
}
static code_t __spi_stream_end_op(stream_t *stream, stream_channel_t channel) {
    spi_bus_t *self = stream->impl;
    return __spi_bus_end_op(self, self->target);
}
#endif
#endif

// initializes the SPI bus but does not activate it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;

    spi_device_init(&self->local_device, self);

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
code_t spi_bus_activate_master(spi_bus_t *self, spi_master_t *master, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    validate_not_null(self, master);
    if (self->local_device.master != NULL) {
        return error(CODE_INVALID_STATE, "spi bus already has a local_device, must first call spi_bus_deactivate");
    }

    try_fail(spi_master_init(master, self, &self->local_device, self->debug_name));
    try_fail(__spi_bus_activate(self, sck, mosi, miso));

    return CODE_SUCCESS;
}

// activates the SPI bus in SLAVE mode
code_t spi_bus_activate_slave(spi_bus_t *self, spi_slave_t *slave, io_pin_t *sck, io_pin_t *mosi, 
    io_pin_t *miso, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, serial_config_t * config) {
    validate_not_null(self, slave);
    if (self->local_device.slave != NULL) {
        return error(CODE_INVALID_STATE, "spi bus already has a local_device, must first call spi_bus_deactivate");
    }

    try_fail(spi_slave_init(slave, self, &self->local_device, cs, cs_active_mode, self->debug_name, config));
    try_fail(__spi_bus_activate(self, sck, mosi, miso));
    return CODE_SUCCESS;
}

code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config) {
    return hal_spi_configure(self, config);
}

int spi_bus_read_write(spi_bus_t *self, void *read_buf, void *write_buf, len_t len) {
    validate_one_not_null(read_buf, write_buf);

    if (read_buf == NULL) {
        return spi_bus_write(self, write_buf, len);
    } else if (write_buf == NULL) {
        return spi_bus_read(self, read_buf, len);
    } else {
        verbose("spi_bus_read_write: SPI[%i] reading and writing %i bytes", self->inst_num, len);
        return hal_spi_read_write(self, read_buf, write_buf, len);
    }
}

int spi_bus_write(spi_bus_t *self, void *buf, len_t len) {
    verbose("spi_bus_write: SPI[%i] writing %i bytes", self->inst_num, len);
    return hal_spi_write(self, buf, len);
}

int spi_bus_write_byte(spi_bus_t *self, uint8_t byte) {
    return spi_bus_write(self, &byte, 1);
}

int spi_bus_read(spi_bus_t *self, void *buf, len_t len) {
    verbose("spi_bus_read: SPI[%i] reading %i bytes", self->inst_num, len);
    return hal_spi_read(self, buf, len);
}

void spi_bus_dispose(spi_bus_t *self) {
    hal_spi_deinit(self);
}






/********* SPI_MASTER *********/
code_t spi_master_init(spi_master_t *self, spi_bus_t *bus, spi_device_t *device, char *name) {
    validatec(self != NULL && bus != NULL && device != NULL, CODE_NULL_REF);

    self->bus = bus;
    self->device = device;
    self->target = NULL;
    self->auto_clear_target = false;
    device->mode = SPI_MODE_MASTER;
    device->master = self;

    event_init(&self->on_target_change);

    arraylist_config_t cfg = ARRAYLIST_CONFIG();
    debug_name_setf(&cfg, "spi%i_slaves", bus->inst_num);
    cfg.item_type.size_hint = sizeof(spi_slave_t);
    cfg.item_type.datatype = DATATYPE_OBJECT;
    arraylist_init(&self->slaves, &cfg);

    if (name == NULL) {
        debug_name_setf(self, "spi%i_master", bus->inst_num);
    } else {
        debug_name_set(self, name);
    }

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
spi_slave_t *spi_slave_create(spi_bus_t *bus, spi_device_t *device, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, char *name, serial_config_t *config) {
    spi_slave_t *slave = mem->alloc(sizeof(spi_slave_t));
    spi_slave_init(slave, bus, device, cs, cs_active_mode, name, config);
    return slave;
}

code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, spi_device_t *device, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, char *name, serial_config_t *config) {
    validate_not_null(self, spi, cs, device);
    
    self->bus = spi;

    if (device == &spi->local_device) {
        // the local instance in slave mode: CS is an input driven by the remote master.
        // stop driving the pin here; the HAL routes it to the SPI hardware when the bus
        // is activated. the pull keeps us deselected while nothing drives the line.
        self->cs = io_pin_config_in(cs, IO_PIN_FUNC_GPIO,
            cs_active_mode == IO_PIN_ACTIVE_LOW ? IO_PULL_UP : IO_PULL_DOWN, cs_active_mode);
    } else {
        // a remote peripheral: CS is our output, and starts at its inactive level
        self->cs = io_pin_config_out(cs, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, cs_active_mode,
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
    }

    self->device = device;
    if (self->device == NULL) {
        warn("spi_slave_init: device is NULL, creating new device");
        self->device = spi_device_create(spi);
    }
    device->slave = self;
    device->mode = SPI_MODE_SLAVE;
    debug_name_ref_set(self->device, self);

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

        if (selected) {
            verbose("selecting CS pin[%u] for SPI slave%d", self->cs->pin_nums.gpio, self->inst_num);
        } else {
            verbose("deselecting CS pin[%u] for SPI slave%d", self->cs->pin_nums.gpio, self->inst_num);
        }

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
            if (self->bus->local_device.master->target != self) {
                try_fail(spi_master_set_target(self->bus->local_device.master, self, force));
            }
            return __spi_slave_select(self, true);
        } else {
            return __spi_slave_select(self, true);
        }
    } else {
        if(spi_bus_is_master(self->bus)) {
            if (self->bus->local_device.master->target == self || (force && self->bus->local_device.master->target != NULL)) {
                if (force) {
                    warn("spi_slave_select: force clearing existing target on SPI bus");
                }

                if (self->bus->local_device.master->auto_clear_target) {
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
// It takes the bus (when CFG_IO_SPI_ATOMIC_OPS is on), then asserts the slave's CS,
// which also makes it the master's target (see spi_slave_select).
//
// If CS was already asserted, the caller is inside a longer transaction that it opened
// with spi_slave_select, and CS has to stay asserted afterwards. *release_cs reports
// which case this is. Pass it to spi_slave_end_transfer.
//
// The local instance in slave mode has no CS to drive (the remote master drives it), so
// for it only the bus is taken.
code_t spi_slave_begin_transfer(spi_slave_t *self, bool *release_cs) {
    validate_not_null(self, self->bus, release_cs);
    *release_cs = false;

    try_fail(__spi_bus_begin_op(self->bus, self->device));

    if (!__spi_slave_is_local(self) && !spi_slave_is_selected(self)) {
        if_not_try(spi_slave_select(self, true, false)) {
            code_t result = _os_code;
            __spi_bus_end_op(self->bus, self->device);
            return result;
        }
        *release_cs = true;
    }

    return CODE_SUCCESS;
}

// Ends a transfer started with spi_slave_begin_transfer: releases CS if the transfer
// asserted it, then releases the bus. Call it on every path out of the transfer,
// including the ones where the transfer failed.
code_t spi_slave_end_transfer(spi_slave_t *self, bool release_cs) {
    validate_not_null(self, self->bus);
    code_t result = CODE_SUCCESS;

    if (release_cs) {
        result = spi_slave_select(self, false, false);
    }

    code_t bus_result = __spi_bus_end_op(self->bus, self->device);

    return result < CODE_SUCCESS ? result : bus_result;
}

int spi_slave_write(spi_slave_t *self, void *buf, len_t len) {
    bool release_cs = false;
    try_fail(spi_slave_begin_transfer(self, &release_cs));

    int result = hal_spi_write(self->bus, buf, len);

    try_fail(spi_slave_end_transfer(self, release_cs));
    return result;
}

int spi_slave_read_write(spi_slave_t *self, void *read_buf, void *write_buf, len_t len) {
    bool release_cs = false;
    try_fail(spi_slave_begin_transfer(self, &release_cs));

    int result = hal_spi_read_write(self->bus, read_buf, write_buf, len);

    try_fail(spi_slave_end_transfer(self, release_cs));
    return result;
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