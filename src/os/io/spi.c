#ifdef T3_MOD_IO_SPI

#include "t3/io/spi.h"
#include "t3/hal/spi.h"

#ifdef HAL_CAPS_SPI

#define IO_SPI_NO_INSTANCE 0xff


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
    spi_init_inst(self, sck, mosi, miso, cs);
    return self;
}

void spi_init_inst_num(spi_t *self, inst_num_t inst_num_t) {
    hal_spi_init_inst(self, inst_num_t);
}

void spi_init_inst(spi_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
    self->cs = cs;

    hal_spi_init(self);
    
    spi_configure(self);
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
    hal_spi_write(self, buf, len);
}

void spi_dispose(spi_t *self) {
    hal_spi_deinit(self);
}

#endif

#endif