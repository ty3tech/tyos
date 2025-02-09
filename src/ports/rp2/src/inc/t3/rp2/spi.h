#pragma once

#include "t3/rp2/core.h"
#include "t3/hal/spi.h"
#include "t3/io/irq.h"

#if HAL_CAPS(SPI)

#include "hardware/spi.h"

code_t spi_irq_rx_enable(irq_t *irq);

#endif