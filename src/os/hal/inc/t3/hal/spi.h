
#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"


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


#ifdef HAL_CAPS_SPI

extern void *hal_spi_init(pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, unsigned int baud);
extern int hal_spi_read_write(void *impl, uint8_t *read_buf, uint8_t *write_buf, size_t len);
extern int hal_spi_write(void *impl, uint8_t *buf, size_t len);
extern void hal_spi_configure(void *impl, unsigned int data_bits, spi_polarity_t cpol, spi_phase_t cpha, bit_order_t order); // necessary?
extern void hal_spi_deinit(void *impl);

#endif