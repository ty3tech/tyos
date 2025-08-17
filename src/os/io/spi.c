
#include "t3/io/spi.h"
#include "t3/hal/spi.h"
#include "t3/hal/serial.h"


#if OS_CAPS(IO_SPI)

#define IO_SPI_NO_INSTANCE 0xff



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
    self->irq = NULL;
    self->inst_num = IO_SPI_NO_INSTANCE;
    self->actual_baudrate = 0;
    stream_init(&self->stream, NULL);
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_WRITE | STREAM_CAPS_READ;
}

// initializes the SPI bus but does not activate it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;
    self->target = NULL;

    spi_device_init(&self->local_device, self);
    self->master.bus = self;
    self->master.device = NULL;
    debug_name_setf(&self->master, "spi%i_master", inst_num);

    arraylist_config_t cfg = ARRAYLIST_CONFIG();
    debug_name_setf(&cfg, "spi%i_slaves", inst_num);
    cfg.item_type.size_hint = sizeof(spi_slave_t);
    cfg.item_type.datatype = DATATYPE_OBJECT;
    arraylist_init(&self->slaves, &cfg);
    
    return hal_spi_init(self);
}

code_t __spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
    return CODE_SUCCESS;
}

// activates the SPI bus using the default pins as defined by the HAL
code_t spi_bus_activate_default(spi_bus_t *self) {
    try_fail(hal_spi_default_pins(self));
    try_fail(hal_spi_activate(self));
    return CODE_SUCCESS;
}

code_t spi_bus_clear_target(spi_bus_t *self) {
    if (self->target == NULL) {
        return error(CODE_INVALID_STATE, "spi_bus%d has no target", self->inst_num);
    }

    if (self->target->mode == SPI_MODE_SLAVE) {
        spi_slave_select(self->target->slave, false);
    }

    self->target = NULL;

    return CODE_SUCCESS;
}

code_t spi_bus_set_target(spi_bus_t *self, spi_device_t *target) {
    if (self->target == target) {
        return CODE_NO_CHANGE;
    } else if (self->target != NULL) {
        if (target == NULL) {
            warn("to clear the spi_bus target, call spi_bus_clear_target instead of spi_bus_set_target");
            return spi_bus_clear_target(self);
        } else {
            // warn("spi bus already has a target, to change targets first call spi_bus_clear_target");
            try_fail(spi_bus_clear_target(self));
        }
    }

    // TODO: any additional validation? can an spi_bus target itself? etc.?

    if (self->target->mode == SPI_MODE_SLAVE) {
        try_fail(spi_bus_configure(self, &self->target->slave->config));
        try_fail(spi_slave_select(self->target->slave, true));
    }

    self->target = target;

    return CODE_SUCCESS;
}

code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config) {
    // TODO: maybe this should take in parameters so that the spi_bus_t.config can always represent current,
    // and be compared agains the changes to skip unnecessary reconfigurations. maybe add an "UNKNOWN" value to the config enums?
    return hal_spi_configure(self, config);
}

int spi_bus_read_write(spi_bus_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    return hal_spi_read_write(self, read_buf, write_buf, len);
}

int spi_bus_write(spi_bus_t *self, uint8_t *buf, size_t len) {
    return hal_spi_write(self, buf, len);
}

void spi_bus_dispose(spi_bus_t *self) {
    hal_spi_deinit(self);
}




/********* SPI_MASTER *********/
code_t spi_bus_set_master(spi_bus_t *self, spi_device_t *master_device, char *name) {
    if (self->master.device != NULL) {
        return error(CODE_INVALID_STATE, "spi bus already has a master, must first call spi_bus_deactivate_master");
    }

    self->master.device = master_device;
    master_device->mode = SPI_MODE_MASTER;
    master_device->master = &self->master;

    if (name == NULL) {
        debug_name_setf(self, "spi%i_master", self->inst_num);
    } else {
        debug_name_set(self, name);
    }

    return CODE_SUCCESS;
}

code_t spi_bus_remove_master(spi_bus_t *self) {
    if (self->master.device == NULL) {
        return error(CODE_INVALID_STATE, "spi bus has no master");
    }

    if (self->master.device != &self->local_device) {
        // TODO: should we dispose the master device if it's not the local device?
    }
    
    self->master.device = NULL;
    return CODE_SUCCESS;
}

// activates the SPI bus in master mode
code_t spi_bus_activate_master_mode(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    if (self->master.device != NULL) {
        return error(CODE_INVALID_STATE, "spi bus already has a master, must first call spi_bus_deactivate_master");
    }
    
    __spi_bus_activate(self, sck, mosi, miso);
    spi_bus_set_master(self, &self->local_device, NULL);

    return hal_spi_activate(self);
}



/********* SPI_SLAVE *********/
spi_slave_t *spi_slave_create(spi_bus_t *bus, io_pin_t *cs, spi_device_t *device, char *name, serial_config_t *config) {
    spi_slave_t *slave = mem->alloc(sizeof(spi_slave_t));
    spi_slave_init(slave, bus, cs, device, name, config);
    return slave;
}

code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, io_pin_t *cs, spi_device_t *device, char *name, serial_config_t *config) {
    validatec(self != NULL && spi != NULL, CODE_NULL_REF);
    
    self->bus = spi;
    self->cs = io_pin_config_out(cs, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
    
    if (config != NULL) {
        self->config = *config;
    } else {
        spi_default_config(&self->config);
    }

    self->inst_num.slave_inst_num = spi->slaves.count;
    self->inst_num.bus_inst_num = spi->inst_num;

    if (name == NULL) {
        debug_name_setf(self, "spi%i_slave%i", spi->inst_num, self->inst_num);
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

    spi_bus_add_slave(spi, self);

    return CODE_SUCCESS;
}

// activates the SPI bus in slave mode
code_t spi_bus_activate_slave_mode(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, serial_config_t *slave_config, spi_slave_t *slave, char *name) {
    if (self->master.device == NULL) {
        warn("spi_bus_activate_slave_mode: spi_bus%i has no master", self->inst_num);
    }

    __spi_bus_activate(self, sck, mosi, miso);
    
    if (slave_config == NULL) {
        serial_config_t config;
        spi_default_config(&config);
        slave_config = &config;
    }

    if (slave == NULL) {
        warn("spi_bus_activate_slave_mode: slave is NULL, creating new slave");
        slave = spi_slave_create(self, cs, &self->local_device, name, slave_config);
    } else {
        spi_slave_init(slave, self, cs, &self->local_device, name, slave_config);
    }

    slave->config = *slave_config;
    slave->cs = cs;
}

WEAK code_t hal_spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave) {
    return CODE_SUCCESS;
}

code_t spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave) {
    try_fail(arraylist_add(&self->slaves, slave));
    return hal_spi_bus_add_slave(self, slave);
}

code_t spi_bus_remove_slave(spi_bus_t *self, spi_slave_t *slave) {
    return arraylist_remove(&self->slaves, slave);
}

code_t spi_bus_get_slave(spi_bus_t *self, inst_num_t slave_inst, spi_slave_t **slave) {
    if (slave_inst >= self->slaves.count) {
        return error(CODE_INDEX_OUT_OF_RANGE, "invalid slave_inst: %i", slave_inst);
    }

    *slave = arraylist_get(&self->slaves, slave_inst);
    return CODE_SUCCESS;
}

bool spi_slave_is_selected(spi_slave_t *self) {
    if (self->cs != NULL) {
        return self->cs->is_active.get(self->cs);
    } else {
        error(CODE_INVALID_STATE, "spi_slave_is_selected: spi_slave%d cs pin is NULL", self->inst_num);
        return false;
    }
}

code_t spi_slave_select(spi_slave_t *self, bool selected) {
    if (self->cs != NULL) {
        bool is_selected = spi_slave_is_selected(self);
        if (is_selected == selected) {
            return CODE_NO_CHANGE;
        }
        io_pin_set_active(self->cs, selected);
    } else {
        return error(CODE_INVALID_STATE, "spi_slave_select: spi_slave%d cs pin is NULL", self->inst_num);
    }
    return CODE_SUCCESS;
}

int spi_slave_write(spi_slave_t *self, uint8_t *buf, size_t len) {
    if (self->cs != NULL) {
        io_pin_set_active(self->cs, true);
    }
    int result = hal_spi_write(self->bus, buf, len);
    if (self->cs != NULL) {
        io_pin_set_active(self->cs, false);
    }
    return result;
}

int spi_slave_read_write(spi_slave_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    if (self->cs != NULL) {
        io_pin_set_active(self->cs, true);
    }
    spi_bus_configure(self->bus, &self->config);
    int result = hal_spi_read_write(self->bus, read_buf, write_buf, len);
    if (self->cs != NULL) {
        io_pin_set_active(self->cs, false);
    }
    return result;
}

void spi_slave_dispose(spi_slave_t *self) {
    if (self->cs != NULL) {
        hw_claims_release(&self->cs->gpio->claims, self->cs->pin_num);
    }
    spi_bus_remove_slave(self->bus, self);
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
        iface->slave->cs->is_active.set(iface->slave->cs, state);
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
    self->base.impl = self;
    self->mode = mode;
    if (mode == SPI_MODE_MASTER) {
        self->master = (spi_master_t *)master_or_slave;
    } else {
        self->slave = (spi_slave_t *)master_or_slave;
    }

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