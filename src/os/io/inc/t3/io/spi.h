
#pragma once

#include "t3/core.h"
#include "t3/hal/spi.h"
#include "t3/io/pins.h"


#if OS_CAPS(IO_SPI)



#if HAL_CAPS(SPI)
//**** SPI FUNCTIONS ****//
void spi_default_config(spi_config_t *config);
void spi_validate_config(spi_config_t *config);
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num_t);
// activate the spi instance using the system default pins if they are not already set
code_t spi_bus_activate_default(spi_bus_t *self);
// activate the spi instance using the provided pins
code_t spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso);
int spi_bus_read_write(spi_bus_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len);
int spi_bus_write(spi_bus_t *self, uint8_t *buf, size_t len);
code_t spi_bus_configure(spi_bus_t *self);
void spi_bus_dispose(spi_bus_t *self);
#endif

#endif