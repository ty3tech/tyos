#ifdef T3_MOD_IO_SPI

#include "t3/io/bus.h"
#include "t3/hal/bus.h"

#ifdef HAL_CAPS_SPI

#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000

//**** BUS FUNCTIONS ****//
spi_t *spi_create(io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, uint32_t baud) {
    spi_t *self = talloc(sizeof(spi_t));
    return spi_bus_init(self, sck, mosi, miso, cs, baud);
}

spi_t *spi_bus_init(spi_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, uint32_t baud) {
    self->sck = sck;
    self->mosi = mosi;
    self->miso = miso;
    self->cs = cs;
    self->baud = baud;

    self->impl = hal_spi_init(sck->pin_num, mosi->pin_num, miso->pin_num, cs->pin_num, baud);

    return self;
}

void spi_configure(spi_t *self, uint32_t data_bits, spi_polarity_t cpol, spi_phase_t cpha, bit_order_t order) {
    hal_spi_configure(self->impl, data_bits, cpol, cpha, order);
}

int spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    return hal_spi_read_write(self->impl, read_buf, write_buf, len);
}

int spi_write(spi_t *self, uint8_t *buf, size_t len) {
    hal_spi_write(self->impl, buf, len);
}

void spi_dispose(spi_t *self) {
    hal_spi_deinit(self->impl);
}

#endif

#endif