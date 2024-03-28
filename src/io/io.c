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

#if HAL_CAPS_IO_PINS

//**** IO PIN ****//
bool __io_pin_get_value(io_pin_t *self) {
    io_pin_input(self, self->active_high, self->pull);
    return hal_io_pin_read(self->pin_num);
}

bool __io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void __io_pin_set_value(io_pin_t *self, bool value) {
    if (self->dir != IO_DIR_OUT) {
        io_pin_output(self, self->active_high, value);
    } else {
        hal_io_pin_write(self->pin_num, value);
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

#if HAL_CAPS_IRQ
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
    hal_io_irq_configure(pin_num, event_mask, enabled, handler);
}

void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
    io_irq_set_enabled(pin_num, event_mask, enabled);
}
#endif

#endif

#if HAL_CAPS_ADC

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
