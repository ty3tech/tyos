#include "t3/io/pins.h"
#include "t3/log.h"


//**** GENERAL PIN FUNCTIONS ****//
static uint32_t __never_reset_pins;
// TODO: this will break down on any mcu with more than 64 pins
static uint64_t __pin_locks = 0;
static io_pin_function_t __pin_functions[BOARD_PIN_COUNT] = {0};
static bool __auto_lock_pins = true;
static bool __allow_override_locks = false;

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}

void never_reset_pin_number(uint8_t pin_number) {
    // if (pin_number >= NUM_BANK0_GPIOS) {
    //     return;
    // }

    __never_reset_pins |= 1 << pin_number;
}

#ifdef HAL_CAPS_GPIO

//**** IO PIN ****//
void io_pin_set_value(io_pin_t *self, bool value) {
    // debug("set pin %i to %i", self->pin_num, value);
    if (self->dir != IO_DIR_OUT) {
        io_pin_output(self, self->active_high, value);
    } else {
        hal_io_pin_write(self->pin_num, value);
    }
    self->last_value = value;
}

bool io_pin_get_value(io_pin_t *self) {
    io_pin_input(self, self->active_high, self->pull);
    self->last_value = hal_io_pin_read(self->pin_num);
    return self->last_value;
}

bool io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void io_pin_toggle(io_pin_t *self) {
    io_pin_set_value(self, !self->last_value);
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

io_pin_t *io_pin_input(io_pin_t *self, bool active_high, io_pull_t pull) {
    if (self->dir != IO_DIR_IN) {
        hal_io_pin_set_dir(self->pin_num, IO_DIR_IN);
        self->dir = IO_DIR_IN;
        hal_io_pin_set_pull(self->pin_num, pull);
        self->pull = pull;
    }
    self->active_high = active_high;
    return self;
}

void io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
}

bool io_pin_lock(pin_number_t pin_num) {
    if (__pin_locks & (1 << pin_num)) {
        if (__allow_override_locks) {
            warn("pin %i is already locked", pin_num);
            return true;
        } else {
            error(CODE_LOCKED, "pin %i is already locked", pin_num);
            return false;
        }
    } else {
        __pin_locks |= 1 << pin_num;
        return true;
    }
}

void io_pin_unlock(pin_number_t pin_num) {
    __pin_locks &= ~(1 << pin_num);
}

bool io_pin_is_locked(pin_number_t pin_num) {
    return __pin_locks & (1 << pin_num);
}

io_pin_function_t io_pin_get_function(pin_number_t pin_num) {
    return __pin_functions[pin_num];
}

bool io_pin_set_function(pin_number_t pin_num, io_pin_function_t function) {
    if (__auto_lock_pins) {
        if (!io_pin_lock(pin_num)) {
            return false;
        }
    }
    io_pin_function_t current = __pin_functions[pin_num];

    if (current == function) {
        info("pin %i already has function %i, ignoring", pin_num, function);
        return false;
    }
    
    if (current != IO_PIN_FUNC_DEFAULT) {
        warn("pin %i already has different function assigned: %i", pin_num, current);
    }

    code_t result = hal_io_pin_set_function(pin_num, current, function);

    if (result == CODE_SUCCESS) {
        __pin_functions[pin_num] = function;
        return true;
    } else {
        error(result, "failed to set function %i for pin %i", function, pin_num);
        return false;
    }
}

io_pin_t *io_pin_create(void *parent, pin_number_t pin, bool active_high) {
    io_pin_t *self = talloc(sizeof(io_pin_t));
    return io_pin_init(self, parent, pin, active_high);
}

io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin, bool active_high) {
    self->pin_num = pin;
    self->active_high = active_high;
    self->last_value = false;
    self->pull = IO_PULL_FLOAT;
    self->dir = IO_DIR_NONE;
    __pin_functions[pin] = IO_PIN_FUNC_DEFAULT;
    self->parent = parent;
    self->is_active.get = &io_pin_get_active;
    self->is_active.set = &io_pin_set_active;
    self->value.get = &io_pin_get_value;
    self->value.set = &io_pin_set_value;
    self->input_mode = &io_pin_input;
    self->output_mode = &io_pin_output;
    // hal_io_pin_init(self);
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


//**** LED ****//
bool __led_get_active(led_t *self) {
    return self->pin->is_active.get(self->pin);
}

void __led_set_active(led_t *self, bool value) {
    self->pin->is_active.set(self->pin, value);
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


//** IRQ **//
#ifdef HAL_CAPS_IRQ
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
    hal_io_irq_configure(pin_num, event_mask, enabled, handler);
}

void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
    io_irq_set_enabled(pin_num, event_mask, enabled);
}
#endif

#endif

#ifdef HAL_CAPS_ADC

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
    return hal_adc_calc_clock_div(sample_rate);
}

#endif
