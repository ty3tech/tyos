#include "t3/rp2/spi.h"
#include "t3/hal/spi.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"

#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000

int __spi_stream_read_byte(stream_t *stream) {

}

void hal_spi_init(spi_t *self, baudrate_t baudrate) {
    size_t instance_index = IO_SPI_NO_INSTANCE;

    if (self->sck != NULL && self->sck->pin_num % 4 == 2) {
        instance_index = (self->sck->pin_num / 8) % 2;
    }
    if (self->mosi != NULL) {
        // Make sure the set MOSI matches the clock settings.
        if (self->mosi->pin_num % 4 != 3 ||
            (self->mosi->pin_num / 8) % 2 != instance_index) {
            instance_index = IO_SPI_NO_INSTANCE;
        }
    }
    if (self->miso != NULL) {
        // Make sure the set MOSI matches the clock settings.
        if (self->miso->pin_num % 4 != 0 ||
            (self->miso->pin_num / 8) % 2 != instance_index) {
            instance_index = IO_SPI_NO_INSTANCE;
        }
    }

    // TODO: Check to see if we're sharing the SPI with a native APA102.

    if (instance_index == IO_SPI_NO_INSTANCE) {
        raise_error_msg("invalid spi pins specified");
        return;
    }

    spi_inst_t *inst = NULL;

    if (instance_index == 0) {
        inst = spi0;
    } else if (instance_index == 1) {
        inst = spi1;
    }

    if (inst == NULL) {
        raise_error_msg("invalid SPI instance");
    } else if ((spi_get_hw(inst)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
    } else {
        self->actual_baudrate = spi_init(inst, baudrate);

        self->config.baudrate = self->actual_baudrate;
        self->config.data_bits = SERIAL_DATABITS_8;
        self->config.polarity = SPI_POLARITY_0;
        self->config.phase = SPI_PHASE_0;
        self->config.bitorder = BIT_ORDER_MSB;

        if (self->sck != NULL) {
            gpio_set_function(self->sck->pin_num, GPIO_FUNC_SPI);
        }
        if (self->mosi != NULL) {
            gpio_set_function(self->mosi->pin_num, GPIO_FUNC_SPI);
        }
        if (self->miso != NULL) {
            gpio_set_function(self->miso->pin_num, GPIO_FUNC_SPI);
        }
        if (self->cs != NULL) {
            gpio_set_function(self->cs->pin_num, GPIO_FUNC_SPI);
        }

        self->impl = inst;
    }
}

int hal_spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    spi_inst_t *inst = self->impl;
    return spi_write_read_blocking(inst, read_buf, write_buf, len);
}

void hal_spi_configure(spi_t *self, spi_config_t *config) {
    if (config->baudrate != self->actual_baudrate) {
        self->actual_baudrate = spi_set_baudrate((spi_inst_t*)self->impl, config->baudrate);
        self->config.baudrate = self->actual_baudrate;
    }
     
    spi_set_format((spi_inst_t*)self->impl, config->data_bits, config->polarity, config->phase, config->bitorder);
}
 
void hal_spi_deinit(spi_t *self) {
    spi_deinit((spi_inst_t*)self->impl);
}

int hal_spi_write(spi_t *self, uint8_t *buf, size_t len) {
    return spi_write_blocking((spi_inst_t*)self->impl, buf, len);
}