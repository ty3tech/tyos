#include "t3/esp32/core.h"
#include "t3/io/spi.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"


void hal_spi_default_config(spi_config_t *config) {
    config->mode = SPI_MODE_MASTER;
    config->baudrate = SPI_DEF_BAUDRATE;
    config->bitorder = BIT_ORDER_MSB;
    config->data_bits = SERIAL_DATABITS_8;
    config->phase = SPI_PHASE_0;
    config->polarity = SPI_POLARITY_0;
}

code_t hal_spi_init(spi_t *self) {
    spi_bus_config_t cfg = {
        .miso_io_num = self->miso == NULL ? -1 : self->miso->pin_num,
        .mosi_io_num = self->mosi == NULL ? -1 : self->mosi->pin_num,
        .sclk_io_num = self->sck == NULL ? -1 : self->sck->pin_num,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0,
        .flags = 0,
        .isr_cpu_id = esp_cpu_get_core_id()
    };

    esp_err_t err = spi_bus_initialize(SPI2_HOST, &cfg, SPI_DMA_DISABLED);
}

code_t hal_spi_default_pins(spi_t *self) {
    
}

code_t hal_spi_activate(spi_t *self);
// TODO: update these (and UART/I2C/etc) to use byte_t instead of buf/len, or eliminate and only use stream? maybe move these to non-hal io layer?
int hal_spi_read_write(spi_t *self, byte_t *read_buf, byte_t *write_buf, size_t len);
int hal_spi_write(spi_t *self, byte_t *buf, size_t len);
code_t hal_spi_configure(spi_t *self); // necessary?
code_t hal_spi_deinit(spi_t *self);