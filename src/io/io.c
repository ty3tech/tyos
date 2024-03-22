#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "t3/io.h"
#include "t3/log.h"


#define IO_SPI_NO_INSTANCE 0xff
#define IO_SPI_DEF_BAUDRATE 250000

#define ADC_BASE_PIN 26
#define ADC_VREF 3.3
#define ADC_MAX 1.0
#define ADC_RANGE (1 << 12)
#define ADC_CONVERT (ADC_MAX / (ADC_RANGE - 1))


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
    output_pin_t *self = (output_pin_t*)talloc(sizeof(output_pin_t)); 
    return output_pin_init(self, pin, active_high, init_active);
}

output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active) {
    if (pin == IO_PIN_NULL) {
        return NULL;
    }

    self->pin = pin;
    self->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, true);
    output_pin_set_active(self, init_active);

    return self;
}

input_pin_t *input_pin_create(pin_number_t pin, bool active_high) {
    input_pin_t *self = (input_pin_t*)talloc(sizeof(input_pin_t)); 
    return input_pin_init(self, pin, active_high);
}

input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high) {
    self->pin = pin;
    self->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, false);

    return self;
}

bool output_pin_get_active(output_pin_t *output) {
    if (output->active_high) {
        return gpio_get(output->pin);
    } else {
        return !gpio_get(output->pin);
    }
}

void output_pin_set_value(output_pin_t *output, bool value) {
    gpio_put(output->pin, value);
}

void output_pin_set_active(output_pin_t *output, bool is_active) {
    if (output->active_high) {
        gpio_put(output->pin, is_active);
    } else {
        gpio_put(output->pin, !is_active);
    }
}

bool input_pin_get_value(input_pin_t *input) {
    return gpio_get(input->pin);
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


/**** ADC FUNCTIONS ****/
static float _adc_pin_get_value(void *parent) {
    input_adc_t *self = (input_adc_t*)parent;
    adc_select_input(self->channel);
    uint16_t val = adc_read();
    self->last_value = (float)val * ADC_CONVERT;
    // self->last_value = (float)val / UINT16_MAX;
    return self->last_value;
}

input_adc_t *input_adc_create(adc_channel_t ch) {
    input_adc_t *self = (input_adc_t*)talloc(sizeof(input_adc_t));
    return input_adc_init(self, ch);
}

input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch) {
    self->parent = NULL;
    self->channel = ch;
    self->get_value = &_adc_pin_get_value;

    adc_gpio_init(ADC_BASE_PIN + ch);

    if (!(adc_hw->cs & ADC_CS_READY_BITS)) {
        adc_init();
    } else {
        info("adc pin %i already initialized", ch);
    }

    adc_select_input(ch);

    return self;
}

float input_adc_get_value(input_adc_t *self) {
    return self->get_value(self);
}

void input_adc_dispose(input_adc_t **self) {
    if (self && *self) {
        gpio_deinit(ADC_BASE_PIN + (*self)->channel);
        free(*self);
        self = NULL;
    }
}

uint32_t adc_calc_clock_div(uint32_t sample_rate) {
    return ADC_BASE_CLOCK / sample_rate;
}