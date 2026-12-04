#include "t3/esp32/core.h"
#include "t3/io/spi.h"
#include "t3/core/bin.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"


#define SPI_STREAM_BUF_SIZE 64
#define SPI_DEF_TIMEOUT_MS 2000


void hal_spi_default_config(serial_config_t *config) {
    config->mode = SPI_MODE_MASTER;
    config->baudrate = SPI_DEF_BAUDRATE;
    config->bitorder = BIT_ORDER_MSB;
    config->data_bits = SERIAL_DATABITS_8;
    config->phase = SERIAL_PHASE_0;
    config->polarity = SERIAL_POLARITY_0;
}

code_t hal_spi_init(spi_bus_t *self) {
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

    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.timeout = time_convert(SPI_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
    self->stream.impl = self;
    
    self->stream.input = bytes_alloc(SPI_STREAM_BUF_SIZE);
    self->stream.output = bytes_alloc(SPI_STREAM_BUF_SIZE);
    self->stream.read_byte = &__spi_stream_read_byte;
    self->stream.write_byte = &__spi_stream_write_byte;
    self->stream.read = &__spi_stream_read;
    self->stream.write = &__spi_stream_write;

    bin_init_t bin_init = {
        .type = BIN_INIT_ALLOC_SIZE,
        .alloc_size = SPI_STREAM_BUF_SIZE
    };
    ring_buffer_t rbuf = ring_buffer_create(&bin_init);
    self->stream.input = rbuf;
    self->stream.output = rbuf;
}

bool hal_spi_is_reserved(inst_num_t inst_num) {
    // • SPI0 used by ESP32-S3’s GDMA controller and cache to access in-package or off-package flash/PSRAM
    // • SPI1 used by the CPU to access in-package or off-package flash/PSRAM
    // • SPI2 is a general purpose SPI controller with access to a DMA channel allocated by the GDMA controller
    // • SPI3 is a general purpose SPI controller with access to a DMA channel allocated by the GDMA controller
    return inst_num < 2;
}

code_t hal_spi_default_pins(spi_bus_t *self) {
    gpio_config_t cfg = {
        
    };

    if (HAL_SPI_IS_IO_MUX(self->inst_num)) {

    } else {
    }

    gpio_iomux_in()
}

code_t hal_spi_activate(spi_bus_t *self);
// TODO: update these (and UART/I2C/etc) to use byte_t instead of buf/len, or eliminate and only use stream? maybe move these to non-hal io layer?
int hal_spi_read_write(spi_bus_t *self, byte_t *read_buf, byte_t *write_buf, size_t len);
int hal_spi_write(spi_bus_t *self, byte_t *buf, size_t len);
code_t hal_spi_configure(spi_bus_t *self); // necessary?
code_t hal_spi_deinit(spi_bus_t *self);