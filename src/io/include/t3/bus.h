#pragma once

#include "t3/core.h"
#include "t3/io.h"
#include "hardware/spi.h"
// TODO: HAL



//**** BUS FUNCTIONS ****//
spi_inst_t *spi_inst_create(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);
spi_inst_t *spi_inst_init(spi_inst_t *self, pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);