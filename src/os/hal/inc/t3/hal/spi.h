
#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"


/** \brief Enumeration of SPI CPHA (clock phase) values.
 *  \ingroup hardware_spi
 */
typedef enum {
    SPI_PHASE_0 = 0,
    SPI_PHASE_1 = 1
} spi_phase_t;

/** \brief Enumeration of SPI CPOL (clock polarity) values.
 *  \ingroup hardware_spi
 */
typedef enum {
    SPI_POLARITY_0 = 0,
    SPI_POLARITY_1 = 1
} spi_polarity_t;


typedef struct {
    baudrate_t baudrate;
    serial_databits_t data_bits;
    spi_phase_t phase;
    spi_polarity_t polarity;
    bit_order_t bitorder;
} spi_config_t;


typedef struct {
    spi_config_t config;
    io_pin_t *sck;
    io_pin_t *mosi;
    io_pin_t *miso;
    io_pin_t *cs;
    stream_t stream;
    baudrate_t actual_baudrate;
    void *impl;
} spi_t;


#ifdef HAL_CAPS_SPI

extern void hal_spi_init(spi_t *self, baudrate_t baud);
extern int hal_spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len);
extern int hal_spi_write(spi_t *self, uint8_t *buf, size_t len);
extern void hal_spi_configure(spi_t *self, spi_config_t *config); // necessary?
extern void hal_spi_deinit(spi_t *self);

#endif