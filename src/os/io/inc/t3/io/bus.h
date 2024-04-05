#ifdef T3_MOD_IO_SPI

#pragma once

#include "t3/core.h"
#include "t3/hal/bus.h"
#include "t3/io/pins.h"


typedef struct {
    io_pin_t *sck;
    io_pin_t *mosi;
    io_pin_t *miso;
    io_pin_t *cs;
    uint32_t baud;
    void *impl;
} spi_t;

#ifdef HAL_CAPS_SPI
//**** SPI FUNCTIONS ****//
spi_t *spi_create(io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, uint32_t baud);
spi_t *spi_bus_init(spi_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, uint32_t baud);
int spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len);
int spi_write(spi_t *self, uint8_t *buf, size_t len);
void spi_configure(spi_t *self, uint32_t data_bits, spi_polarity_t cpol, spi_phase_t cpha, bit_order_t order);
void spi_dispose(spi_t *self);
#endif

#endif