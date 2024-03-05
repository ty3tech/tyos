#include <stdlib.h>
#include "pico/stdlib.h"
#include "t3/io.h"


#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000


//**** BUS FUNCTIONS ****//
spi_inst_t *spi_create_inst(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs) {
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

    spi_inst_t *spi = NULL;

    if (instance_index == 0) {
        spi = spi0;
    } else if (instance_index == 1) {
        spi = spi1;
    }

    if (spi == NULL) {
        raise_error_msg("invalid SPI instance");
        return NULL;
    }

    if ((spi_get_hw(spi)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
        return NULL;
    }

    spi_init(spi, IO_SPI_DEF_BAUDRATE);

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

    return spi;
}


//**** PIN FUNCTIONS ****//
static uint32_t never_reset_pins;

static void output_pin_off(output_pin_t *output) {
    gpio_put(output->pin, !output->active_high);
}

static void output_pin_on(output_pin_t *output) {
    gpio_put(output->pin, output->active_high);
}

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}

output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active) {
    // if (pin == IO_PIN_NULL) {
    //     return (output_pin_t *)NULL;
    // }

    output_pin_t *output = malloc(sizeof(output_pin_t)); 
    output->pin = pin;
    output->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, true);
    output_pin_set_active(output, init_active);

    return output;
}

input_pin_t *input_pin_create(pin_number_t pin, bool active_high) {
    input_pin_t *input = malloc(sizeof(input_pin_t)); 
    input->pin = pin;
    input->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, false);

    return input;
}

bool output_pin_get_active(output_pin_t *output) {
    if (output->active_high) {
        return gpio_get(output->pin);
    } else {
        return !gpio_get(output->pin);
    }
}

void output_pin_set_active(output_pin_t *output, bool is_active) {
    if (output->active_high) {
        gpio_put(output->pin, is_active);
    } else {
        gpio_put(output->pin, !is_active);
    }
}

bool input_pin_get_active(input_pin_t *input) {
    if (input->active_high) {
        return gpio_get(input->pin);
    } else {
        return !gpio_get(input->pin);
    }
}

void never_reset_pin_number(uint8_t pin_number) {
    if (pin_number >= NUM_BANK0_GPIOS) {
        return;
    }

    never_reset_pins |= 1 << pin_number;
}

void output_pin_dispose(output_pin_t *output) {
    if (output != NULL && !pin_is_disposed(output->pin)) {
        gpio_deinit(output->pin);
        output->pin = IO_PIN_NULL;
        free(output);
    }
}

void input_pin_dispose(input_pin_t *input) {
    if (input != NULL && !pin_is_disposed(input->pin)) {
        gpio_deinit(input->pin);
        input->pin = IO_PIN_NULL;
        free(input);
    }
}