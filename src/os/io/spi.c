
#include "t3/io/spi.h"
#include "t3/hal/spi.h"

#if OS_CAPS(IO_SPI)

#define IO_SPI_NO_INSTANCE 0xff



/********* SPI_CONFIG *********/
WEAK void hal_spi_default_config(spi_config_t *config) {
    config->baudrate = SPI_DEF_BAUDRATE;
    config->bitorder = BIT_ORDER_MSB;
    config->data_bits = SERIAL_DATABITS_8;
    config->phase = SPI_PHASE_0;
    config->polarity = SPI_POLARITY_0;
}

void spi_default_config(spi_config_t *config) {
    hal_spi_default_config(config);
}

void spi_validate_config(spi_config_t *config) {
    if (config->baudrate < SPI_MIN_BAUDRATE || 
        config->bitorder > BIT_ORDER_MSB || 
        config->data_bits < 5 || config->data_bits > 9 ||
        config->polarity > SPI_POLARITY_1 || 
        config->phase > SPI_PHASE_1) {
            spi_default_config(config);
    }
}


spi_device_t *spi_device_create(spi_bus_t *spi) {
    spi_device_t *device = mem->alloc(sizeof(spi_device_t));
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
    stream_init(&self->stream);
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_WRITE | STREAM_CAPS_READ;
}

// initializes the SPI bus but does not activate it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;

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

code_t spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
}

// activates the SPI bus using the default pins as defined by the HAL
code_t spi_bus_activate_default(spi_bus_t *self) {
    try_fail(hal_spi_default_pins(self));
    try_fail(hal_spi_activate(self));
    return CODE_SUCCESS;
}

code_t spi_bus_configure(spi_bus_t *self, spi_config_t *config) {
    // TODO: maybe this should take in parameters so that the spi_bus_t.config can always represent current,
    // and be compared agains the changes to skip unnecessary reconfigurations. maybe add an "UNKNOWN" value to the config enums?
    return hal_spi_configure(self, config);
}

int spi_bus_read_write(spi_bus_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    return hal_spi_read_write(self->impl, read_buf, write_buf, len);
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
    
    spi_bus_activate(self, sck, mosi, miso);
    spi_bus_set_master(self, &self->local_device, NULL);

    return hal_spi_activate(self);
}



/********* SPI_SLAVE *********/
spi_slave_t *spi_slave_create(spi_bus_t *bus, io_pin_t *cs, spi_device_t *device, char *name, spi_config_t *config) {
    spi_slave_t *slave = mem->alloc(sizeof(spi_slave_t));
    spi_slave_init(slave, bus, cs, device, name, config);
    return slave;
}

code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, io_pin_t *cs, spi_device_t *device, char *name, spi_config_t *config) {
    self->bus = spi;
    self->cs = io_pin_config_out(cs, IO_PIN_FUNC_SPI, IO_DRIVE_DEFAULT, false, true);
    
    if (config != NULL) {
        self->config = *config;
    } else {
        spi_default_config(&self->config);
    }

    self->inst_num = spi->slaves.count;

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
code_t spi_bus_activate_slave_mode(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, spi_config_t *slave_config, spi_slave_t *slave, char *name) {
    if (self->master.device == NULL) {
        warn("spi_bus_activate_slave_mode: spi_bus%i has no master", self->inst_num);
    }

    spi_bus_activate(self, sck, mosi, miso);
    
    if (slave_config == NULL) {
        spi_config_t config;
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
    int result = hal_spi_read_write(self->bus->impl, read_buf, write_buf, len);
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
    self->inst_num = INST_NUM_INVALID;
    // mem->try_free(self);
}

#endif