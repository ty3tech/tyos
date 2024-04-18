#include "t3/pico/bus.h"

#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000

void *hal_spi_init(pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, unsigned int baud) {
    size_t instance_index = IO_SPI_NO_INSTANCE;

    if (sck % 4 == 2) {
        instance_index = (sck / 8) % 2;
    }
    if (mosi != IO_PIN_NULL) {
        // Make sure the set MOSI matches the clock settings.
        if (mosi % 4 != 3 ||
            (mosi / 8) % 2 != instance_index) {
            instance_index = IO_SPI_NO_INSTANCE;
        }
    }
    if (miso != IO_PIN_NULL) {
        // Make sure the set MOSI matches the clock settings.
        if (miso % 4 != 0 ||
            (miso / 8) % 2 != instance_index) {
            instance_index = IO_SPI_NO_INSTANCE;
        }
    }

    // TODO: Check to see if we're sharing the SPI with a native APA102.

    if (instance_index > 1) {
        raise_error_msg("invalid spi pins specified");
        return NULL;
    }

    spi_inst_t *self = NULL;

    if (instance_index == 0) {
        self = spi0;
    } else if (instance_index == 1) {
        self = spi1;
    }

    if (self == NULL) {
        raise_error_msg("invalid SPI instance");
        return NULL;
    }

    if ((spi_get_hw(self)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
        return NULL;
    }

    spi_init(self, baud);

    gpio_set_function(sck, GPIO_FUNC_SPI);

    if (mosi != IO_PIN_NULL) {
        gpio_set_function(mosi, GPIO_FUNC_SPI);
    }
    if (miso != IO_PIN_NULL) {
        gpio_set_function(miso, GPIO_FUNC_SPI);
    }
    if (cs != IO_PIN_NULL) {
        gpio_set_function(cs, GPIO_FUNC_SPI);
    }

    spi_set_format(self, 8, 0, 0, SPI_MSB_FIRST); // necessary?

    return self;
}

int hal_spi_read_write(void *impl, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    spi_inst_t *self = impl;
    return spi_write_read_blocking(impl, read_buf, write_buf, len);
}

void hal_spi_configure(void *impl, unsigned int data_bits, spi_polarity_t cpol, spi_phase_t cpha, bit_order_t order) {
    spi_set_format((spi_inst_t*)impl, data_bits, cpol, cpha, order);
}

void hal_spi_deinit(void *impl) {
    spi_deinit((spi_inst_t*)impl);
}

int hal_spi_write(void *impl, uint8_t *buf, size_t len) {
    return spi_write_blocking((spi_inst_t*)impl, buf, len);
}