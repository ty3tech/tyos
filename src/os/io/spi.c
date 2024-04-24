#ifdef T3_MOD_IO_SPI

#include "t3/io/spi.h"
#include "t3/hal/spi.h"

#ifdef HAL_CAPS_SPI

#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000

//**** BUS FUNCTIONS ****//
spi_t *spi_create(io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, spi_config_t *config) {
    spi_t *self = talloc(sizeof(spi_t)); 
    spi_bus_init(self, sck, mosi, miso, cs, config);
    return self;
}

void spi_bus_init(spi_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, spi_config_t *config) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
    self->cs = cs;

    baudrate_t baudrate = IO_SPI_DEF_BAUDRATE;
    if (config != NULL && config->baudrate != 0) {
        baudrate = config->baudrate;
    }

    hal_spi_init(self, baudrate);
    
    if (config != NULL) {
        spi_configure(self, config->data_bits, config->polarity, config->phase, config->bitorder);
    }
}

void spi_configure(spi_t *self, serial_databits_t data_bits, spi_polarity_t cpol, spi_phase_t cpha, bit_order_t order) {
    self->config.data_bits = data_bits;
    self->config.polarity = cpol;
    self->config.phase = cpha;
    self->config.bitorder = order;
    hal_spi_configure(self, &self->config);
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