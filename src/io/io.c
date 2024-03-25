#include "t3/io.h"
#include "t3/log.h"




//**** GENERAL PIN FUNCTIONS ****//
static uint32_t never_reset_pins;

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}

void never_reset_pin_number(uint8_t pin_number) {
    // if (pin_number >= NUM_BANK0_GPIOS) {
    //     return;
    // }

    never_reset_pins |= 1 << pin_number;
}


//**** OUTPUT PIN ****//
// void __output_pin_set_value(void *pin, bool value) {
//     output_pin_set_value((output_pin_t*)pin, value);
// }

// static void output_pin_off(output_pin_t *output) {
//     gpio_put(output->pin, !output->active_high);
// }

// static void output_pin_on(output_pin_t *output) {
//     gpio_put(output->pin, output->active_high);
// }

// output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active) {
//     if (pin == IO_PIN_NULL) {
//         return NULL;
//     } else {
//         output_pin_t *self = (output_pin_t*)talloc(sizeof(output_pin_t)); 
//         return output_pin_init(self, pin, active_high, init_active);
//     }
// }

// output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active) {
//     if (pin == IO_PIN_NULL) {
//         return NULL;
//     }

//     self->pin = pin;
//     self->active_high = active_high;
//     self->set_value = &__output_pin_set_value;

//     gpio_init(pin);
//     gpio_set_dir(pin, true);
//     output_pin_set_active(self, init_active);

//     return self;
// }

// bool output_pin_get_active(output_pin_t *output) {
//     if (output->active_high) {
//         return gpio_get(output->pin);
//     } else {
//         return !gpio_get(output->pin);
//     }
// }

// void output_pin_set_value(output_pin_t *output, bool value) {
//     gpio_put(output->pin, value);
// }

// void output_pin_set_active(output_pin_t *output, bool is_active) {
//     if (output->active_high) {
//         output_pin_set_value(output, is_active);
//     } else {
//         output_pin_set_value(output, !is_active);
//     }
// }

// void output_pin_dispose(output_pin_t *output) {
//     if (output != NULL && !pin_is_disposed(output->pin)) {
//         gpio_deinit(output->pin);
//         output->pin = IO_PIN_NULL;
//         free(output);
//     }
// }


//**** INPUT PIN ****//
// bool __input_pin_get_value(void *pin) {
//     return input_pin_get_value((input_pin_t*)pin);
// }

// input_pin_t *input_pin_create(pin_number_t pin, bool active_high) {
//     input_pin_t *self = (input_pin_t*)talloc(sizeof(input_pin_t)); 
//     return input_pin_init(self, pin, active_high);
// }

// input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high) {
//     self->pin = pin;
//     self->active_high = active_high;
//     self->get_value = &__input_pin_get_value;
//     gpio_init(pin);
//     gpio_set_dir(pin, false);

//     return self;
// }

// bool input_pin_get_value(input_pin_t *input) {
//     return gpio_get(input->pin);
// }

// bool input_pin_get_active(input_pin_t *input) {
//     if (input->active_high) {
//         return gpio_get(input->pin);
//     } else {
//         return !gpio_get(input->pin);
//     }
// }

// void input_pin_dispose(input_pin_t *input) {
//     if (input != NULL && !pin_is_disposed(input->pin)) {
//         gpio_deinit(input->pin);
//         input->pin = IO_PIN_NULL;
//         free(input);
//     }
// }


//**** IO PIN ****//
bool __io_pin_get_value(io_pin_t *self) {
    io_pin_input(self, self->active_high, self->pull);
    return hal_io_pin_read_blocking(self->pin_num);
}

bool __io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void __io_pin_set_value(io_pin_t *self, bool value) {
    if (self->dir != IO_DIR_OUT) {
        io_pin_output(self, self->active_high, value);
    } else {
        hal_io_pin_write_blocking(self->pin_num, value);
    }
}

void __io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
}

io_pin_t *io_pin_output(io_pin_t *self, bool active_high, bool init_value) {
    if (self->dir != IO_DIR_OUT) {
        hal_io_pin_set_dir(self->pin_num, IO_DIR_OUT);
        self->dir = IO_DIR_OUT;
        self->pull = IO_PULL_FLOAT;
    }
    self->active_high = active_high;
    self->value.set(self, init_value);
    return self;
}

io_pin_t *io_pin_input(io_pin_t *self, bool active_high, int8_t pull) {
    if (self->dir != IO_DIR_IN) {
        hal_io_pin_set_dir(self->pin_num, IO_DIR_IN);
        self->dir = IO_DIR_IN;
        hal_io_pin_set_pull(self->pin_num, pull);
        self->pull = pull;
    }
    self->active_high = active_high;
    return self;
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

void io_pin_dispose(io_pin_t *pin) {
    if (pin != NULL && !pin_is_disposed(pin->pin_num)) {
        hal_io_pin_deinit(pin->pin_num);
        pin->pin_num = IO_PIN_NULL;
        // TODO: need to be sure we don't try to free board level pins which weren't allocated...
        free(pin);
    }
}

/**** ADC FUNCTIONS ****/
static float _adc_pin_get_value(void *parent) {
    input_adc_t *self = (input_adc_t*)parent;
    self->last_value = hal_adc_readf(self->channel);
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
    hal_adc_init(ch);

    return self;
}

float input_adc_get_value(input_adc_t *self) {
    return self->get_value(self);
}

void input_adc_dispose(input_adc_t **self) {
    if (self && *self) {
        hal_adc_deinit((*self)->channel);
        free(*self);
        self = NULL;
    }
}

uint32_t adc_calc_clock_div(uint32_t sample_rate) {
    return adc_calc_clock_div(sample_rate);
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
    hal_io_pin_init(pin->pin_num);
    return pin;
}