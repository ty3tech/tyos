#include "t3/hal/spi.h"



__attribute__((weak)) void hal_spi_default_config(spi_config_t *config) {
    config->mode = SPI_MODE_MASTER;
    config->baudrate = SPI_DEF_BAUDRATE;
    config->bitorder = BIT_ORDER_MSB;
    config->data_bits = SERIAL_DATABITS_8;
    config->phase = SPI_PHASE_0;
    config->polarity = SPI_POLARITY_0;
}