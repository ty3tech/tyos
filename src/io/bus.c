#include "t3/bus.h"


#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000


//**** BUS FUNCTIONS ****//
spi_inst_t *spi_inst_create(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs) {
    size_t instance_index = IO_SPI_NO_INSTANCE;

    if (clock % 4 == 2) {
        instance_index = (clock / 8) % 2;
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

    return spi_inst_init(self, clock, mosi, miso, cs);
}

spi_inst_t *spi_inst_init(spi_inst_t *self, pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs) {
    spi_init(self, IO_SPI_DEF_BAUDRATE);

    gpio_set_function(clock, GPIO_FUNC_SPI);

    if (mosi != IO_PIN_NULL) {
        gpio_set_function(mosi, GPIO_FUNC_SPI);
    }
    if (miso != IO_PIN_NULL) {
        gpio_set_function(miso, GPIO_FUNC_SPI);
    }
    if (cs != IO_PIN_NULL) {
        gpio_set_function(cs, GPIO_FUNC_SPI);
    }

    return self;
}
