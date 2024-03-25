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


//**** GENERAL PIN FUNCTIONS ****//
static uint32_t never_reset_pins;

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}

void never_reset_pin_number(uint8_t pin_number) {
    if (pin_number >= NUM_BANK0_GPIOS) {
        return;
    }

    never_reset_pins |= 1 << pin_number;
}


//**** OUTPUT PIN ****//
void __output_pin_set_value(void *pin, bool value) {
    output_pin_set_value((output_pin_t*)pin, value);
}

static void output_pin_off(output_pin_t *output) {
    gpio_put(output->pin, !output->active_high);
}

static void output_pin_on(output_pin_t *output) {
    gpio_put(output->pin, output->active_high);
}

output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active) {
    if (pin == IO_PIN_NULL) {
        return NULL;
    } else {
        output_pin_t *self = (output_pin_t*)talloc(sizeof(output_pin_t)); 
        return output_pin_init(self, pin, active_high, init_active);
    }
}

output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active) {
    if (pin == IO_PIN_NULL) {
        return NULL;
    }

    self->pin = pin;
    self->active_high = active_high;
    self->set_value = &__output_pin_set_value;

    gpio_init(pin);
    gpio_set_dir(pin, true);
    output_pin_set_active(self, init_active);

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
        output_pin_set_value(output, is_active);
    } else {
        output_pin_set_value(output, !is_active);
    }
}

void output_pin_dispose(output_pin_t *output) {
    if (output != NULL && !pin_is_disposed(output->pin)) {
        gpio_deinit(output->pin);
        output->pin = IO_PIN_NULL;
        free(output);
    }
}


//**** INPUT PIN ****//
bool __input_pin_get_value(void *pin) {
    return input_pin_get_value((input_pin_t*)pin);
}

input_pin_t *input_pin_create(pin_number_t pin, bool active_high) {
    input_pin_t *self = (input_pin_t*)talloc(sizeof(input_pin_t)); 
    return input_pin_init(self, pin, active_high);
}

input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high) {
    self->pin = pin;
    self->active_high = active_high;
    self->get_value = &__input_pin_get_value;
    gpio_init(pin);
    gpio_set_dir(pin, false);

    return self;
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

void input_pin_dispose(input_pin_t *input) {
    if (input != NULL && !pin_is_disposed(input->pin)) {
        gpio_deinit(input->pin);
        input->pin = IO_PIN_NULL;
        free(input);
    }
}


//**** IO PIN ****//
bool __io_pin_get_value(io_pin_t *self) {
    io_pin_input(self, self->pull);
    return gpio_get(self->pin_num);
}

bool __io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void __io_pin_set_value(io_pin_t *self, bool value) {
    if (self->dir != IO_DIR_OUT) {
        io_pin_output(self, value);
    } else {
        gpio_put(self->pin_num, value);
    }
}

void __io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
}

io_pin_t *io_pin_output(io_pin_t *self, bool init_value) {
    if (self->dir != IO_DIR_OUT) {
        gpio_set_dir(self->pin_num, true);
        self->dir = IO_DIR_OUT;
        self->pull = IO_PULL_FLOAT;
    }
    self->value.set(self, init_value);
}

io_pin_t *io_pin_input(io_pin_t *self, int8_t pull) {
    if (self->dir != IO_DIR_IN) {
        gpio_set_dir(self->pin_num, false);
        self->dir = IO_DIR_IN;
        self->pull = pull;
        if (pull > 0) {
            gpio_pull_up(self->pin_num);
        } else if (pull < 0) {
            gpio_pull_down(self->pin_num);
        } else {
            gpio_disable_pulls(self->pin_num);
        }
    }
}

io_pin_t *io_pin_create(void *parent, pin_number_t pin, bool active_high) {
    io_pin_t *self = talloc(sizeof(io_pin_t));
    return io_pin_init(self, parent, pin, active_high);
}

io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin, bool active_high) {
    self->pin_num = pin;
    self->active_high = active_high;
    self->pull = IO_PULL_FLOAT;
    self->dir = IO_DIR_NONE;
    self->parent = parent;
    self->is_active.get = &__io_pin_get_active;
    self->is_active.set = &__io_pin_set_active;
    self->value.get = NULL;
    self->value.set = NULL;
    self->input_mode = NULL;
    self->output_mode = NULL;
    return self;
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


//**** LED ****//
bool __led_get_active(led_t *self) {
    return self->pin->is_active.get(self->pin);
}

void __led_set_active(led_t *self, bool value) {
    return self->pin->is_active.set(self->pin, value);
}

void led_toggle(led_t *self) {
    self->is_active.set(self, !self->is_active.get(self));
}

led_t *led_init(led_t *self, io_pin_t *pin, bool init_active) {
    self->pin = pin;
    self->is_active.get = &__led_get_active;
    self->is_active.set = &__led_set_active;
    return self;
}


//**** BOARD FUNCTIONS ****//
io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    io_pin_init(pin, self, pin_num, active_high);
    pin->value.get = &__io_pin_get_value;
    pin->value.set = &__io_pin_set_value;
    pin->input_mode = &io_pin_input;
    pin->output_mode = &io_pin_output;
    gpio_init(pin->pin_num);
    return pin;
}