
#include "t3/io/spi.h"
#include "t3/hal/spi.h"

#if HAL_CAPS(SPI)
#if SYS_CAPS(IO_SPI)

#define IO_SPI_NO_INSTANCE 0xff


WEAK void hal_spi_default_config(spi_config_t *config) {
    config->mode = SPI_MODE_MASTER;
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
    if (config->mode > SPI_MODE_SLAVE || 
        config->baudrate < SPI_MIN_BAUDRATE || 
        config->bitorder > BIT_ORDER_MSB || 
        config->data_bits < 5 || config->data_bits > 9 ||
        config->polarity > SPI_POLARITY_1 || 
        config->phase > SPI_PHASE_1) {
            spi_default_config(config);
        }
}

//**** BUS FUNCTIONS ****//
spi_t *spi_create(io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs) {
    spi_t *self = talloc(sizeof(spi_t)); 
    spi_default_config(&self->config);
    spi_activate(self, sck, mosi, miso, cs);
    return self;
}

static void __spi_reset(spi_t *self) {
    self->sck = NULL;
    self->mosi = NULL;
    self->miso = NULL;
    self->cs = NULL;
    self->impl = NULL;
    self->irq = NULL;
    self->inst_num = IO_SPI_NO_INSTANCE;
    self->actual_baudrate = 0;
    spi_default_config(&self->config);
    stream_init(&self->stream);
}

void spi_init_inst(spi_t *self, inst_num_t inst_num) {
    __spi_reset(self);
    self->inst_num = inst_num;
    hal_spi_init(self);
}

void spi_activate_default(spi_t *self) {
    hal_spi_default_pins(self);
    hal_spi_activate(self);
}

code_t spi_activate(spi_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
    self->cs = cs;

    return hal_spi_activate(self);
}

void spi_configure(spi_t *self) {
    // TODO: maybe this should take in parameters so that the spi_t.config can always represent current,
    // and be compared agains the changes to skip unnecessary reconfigurations. maybe add an "UNKNOWN" value to the config enums?
    hal_spi_configure(self);
}

int spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    return hal_spi_read_write(self->impl, read_buf, write_buf, len);
}

int spi_write(spi_t *self, uint8_t *buf, size_t len) {
    return hal_spi_write(self, buf, len);

}

void spi_dispose(spi_t *self) {
    hal_spi_deinit(self);
}

#endif
#endif