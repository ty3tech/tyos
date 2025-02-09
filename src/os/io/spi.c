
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
}

code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;

    arraylist_create_args_t cfg = ARRAYLIST_CREATE_ARGS_DEF();
    debug_name_setf(&cfg, "spi%i_slaves", inst_num);
    cfg.item_type.size_hint = sizeof(spi_slave_t);
    cfg.item_type.datatype = DATATYPE_OBJECT;
    arraylist_init(&self->slaves, &cfg);
    
    return hal_spi_init(self);
}

code_t spi_bus_activate_default(spi_bus_t *self) {
    try_fail(hal_spi_default_pins(self));
    try_fail(hal_spi_activate(self));
    return CODE_SUCCESS;
}

code_t spi_bus_activate_master(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    self->
}

code_t spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;

    return hal_spi_activate(self);
}

code_t spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave) {
    return arraylist_add(&self->slaves, slave);
}

code_t spi_bus_configure(spi_bus_t *self) {
    // TODO: maybe this should take in parameters so that the spi_bus_t.config can always represent current,
    // and be compared agains the changes to skip unnecessary reconfigurations. maybe add an "UNKNOWN" value to the config enums?
    return hal_spi_configure(self);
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
void spi_master_init(spi_master_t *self, spi_bus_t *bus) {
    self->bus = bus;
    self->device.mode = SPI_MODE_MASTER;
    self->device.master = self;
    debug_name_ref_set(&self->device, self);
    bus->master = self;
}




/********* SPI_SLAVE *********/
void spi_slave_init(spi_slave_t *self, spi_bus_t *bus, io_pin_t *cs, spi_config_t *cfg) {
    self->bus = bus;
    self->cs = cs;
    if (cfg != NULL) {
        self->config = *cfg;
    } else {
        spi_default_config(&self->config);
    }
    self->device.mode = SPI_MODE_SLAVE;
    self->device.slave = self;
    debug_name_ref_set(&self->device, self); 
    spi_default_config(&self->config);
}


#endif