#include "t3/io/pins.h"
#include "t3/core/log.h"
#include "t3/hal/claims.h"
#include "t3/hal/board.h"

// TODO: rename to gpio.h?


//**** GENERAL PIN FUNCTIONS ****//



#if OS_CAPS(IO_GPIO)

//**** PIN_NUMS ****//
inst_num_t pin_nums_get_pin(pin_nums_t *self, pin_num_scheme_t scheme) {
    switch (scheme) {
        case PIN_NUM_SCHEME_BOARD:
            return self->board;
        case PIN_NUM_SCHEME_CHIP:
            return self->chip;
        case PIN_NUM_SCHEME_GPIO:
            return self->gpio;
        default:
            error(CODE_INVALID_PARAM, "invalid pin number scheme: %i", scheme);
            return IO_PIN_NULL;
    }
}

bool pin_nums_equals(pin_nums_t *self, inst_num_t pin_num, pin_num_scheme_t scheme) {
    return pin_nums_get_pin(self, scheme) == pin_num;
}

bool pin_nums_equal(pin_nums_t *self, pin_nums_t *other) {
    return self->board == other->board && self->chip == other->chip && self->gpio == other->gpio;
}


static bool __pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}




//**** IO PIN ****//
static bool __verify_caps_functions(io_pin_t *self, gpio_caps_t caps) {
    if (has_flags(caps, GPIO_CAPS_INPUT) && self->value.get == NULL) {
        error(CODE_INVALID_STATE, "pin%i has GPIO_CAPS_INPUT but no value.get", self->pin_num);
        return false;
    }
    if (has_flags(caps, GPIO_CAPS_OUTPUT) && self->value.set == NULL) {
        error(CODE_INVALID_STATE, "pin%i has GPIO_CAPS_OUTPUT but no value.set", self->pin_num);
        return false;
    }
    if (has_flags(caps, GPIO_CAPS_PULL_UP_DOWN) && (self->pull.get == NULL || self->pull.set == NULL)) {
        error(CODE_INVALID_STATE, "pin%i has GPIO_CAPS_PULL_UP_DOWN but no pull.get/set", self->pin_num);
        return false;
    }
    if (has_flags(caps, GPIO_CAPS_DRIVE) && (self->drive.get == NULL || self->drive.set == NULL)) {
        error(CODE_INVALID_STATE, "pin%i has GPIO_CAPS_DRIVE but no drive.get/set", self->pin_num);
        return false;
    }
    if (has_flags(caps, GPIO_CAPS_FUNC) && (self->func.get == NULL || self->func.set == NULL)) {
        error(CODE_INVALID_STATE, "pin%i has GPIO_CAPS_FUNC but no func.get/set", self->pin_num);
        return false;
    }

    return true;
}

bool io_pin_has_any_caps(io_pin_t *self, gpio_caps_t caps) {
    if (!has_any_flags(self->caps, caps)) {
        return false;
    }
    
    return __verify_caps_functions(self, caps);
}

bool io_pin_has_all_caps(io_pin_t *self, gpio_caps_t caps) {
    if (!has_all_flags(self->caps, caps)) {
        return false;
    }
    
    return __verify_caps_functions(self, caps);
}

// TODO: should this be split into 2 functions? configure_in and configure_out?
io_pin_t *io_pin_config_in(io_pin_t *self, io_pin_function_t function, io_pull_t pull, bool active_high) {
    if (!io_pin_has_all_caps(self, GPIO_CAPS_INPUT)) {
        error(CODE_INVALID_STATE, "pin%i does not support GPIO_CAPS_INPUT", self->pin_num);
        return NULL;
    }
    
    if (io_pin_has_all_caps(self, GPIO_CAPS_FUNC)) {
        self->func.set(self, function);
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_INPUT_OUTPUT)) {
        self->dir.set(self, IO_DIR_IN);
    }
    if ((pull == IO_PULL_UP && io_pin_has_all_caps(self, GPIO_CAPS_PULL_UP)) ||
        (pull == IO_PULL_DOWN && io_pin_has_all_caps(self, GPIO_CAPS_PULL_DOWN)) ||
        (pull == IO_PULL_FLOAT && io_pin_has_all_caps(self, GPIO_CAPS_PULL_FLOAT))) {
        self->pull.set(self, pull);
    }
    self->active_high = active_high;
    return self;
}

// TODO: should be init_value or init_active?
io_pin_t *io_pin_config_out(io_pin_t *self, io_pin_function_t function, io_drive_t drive, bool active_high, bool init_value) {
    if (!io_pin_has_all_caps(self, GPIO_CAPS_OUTPUT)) {
        error(CODE_INVALID_STATE, "pin%i does not support GPIO_CAPS_OUTPUT", self->pin_num);
        return NULL;
    }
    
    if (io_pin_has_all_caps(self, GPIO_CAPS_FUNC)) {
        self->func.set(self, function);
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_INPUT_OUTPUT)) {
        self->dir.set(self, IO_DIR_OUT);
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_DRIVE)) {
        self->drive.set(self, drive);
    }
    self->active_high = active_high;
    self->value.set(self, init_value);
    return self;
}

code_t io_pin_reset(io_pin_t *self) {
    if (self->gpio != NULL && hw_claims_is_claimed(&self->gpio->claims, self->pin_num)) {
        return error(CODE_ALREADY_CLAIMED, "pin %i is claimed, you must first release the claim before resetting it");
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_FUNC)) {
        self->func.set(self, IO_PIN_FUNC_DEFAULT);
    }
    if (io_pin_has_any_caps(self, GPIO_CAPS_PULL_UP | GPIO_CAPS_PULL_DOWN | GPIO_CAPS_PULL_FLOAT)) {
        self->pull.set(self, IO_PULL_NONE);
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_INPUT_OUTPUT)) {
        self->dir.set(self, IO_DIR_NONE);
    }
    if (io_pin_has_all_caps(self, GPIO_CAPS_DRIVE)) {
        self->drive.set(self, IO_DRIVE_DEFAULT);
    }
    self->active_high = false;
    return CODE_SUCCESS;
}

void io_pin_set_value(io_pin_t *self, bool value) {
    // debug("set pin %i to %i", self->pin_num, value);
    if (self->dir.get(self) != IO_DIR_OUT) {
        io_pin_config_out(self, self->func.get(self), hal_io_get_def_drive(), self->active_high, value);
    } else {
        hal_io_pin_write(self->pin_num, value);
    }
    self->last_write_value = value;
}

bool io_pin_get_value(io_pin_t *self) {
    if (self->dir.get(self) != IO_DIR_IN) {
        io_pin_config_in(self, self->func.get(self), self->pull.get(self), self->active_high);
    }
    self->last_read_value = hal_io_pin_read(self->pin_num);
    return self->last_read_value;
}

static bool __io_pin_get_last_value(io_pin_t *self) {
    io_dir_t dir = self->dir.get(self);
    if (dir == IO_DIR_IN) {
        self->last_read_value = hal_io_pin_read(self->pin_num);
        return self->last_read_value;
    } else if (dir == IO_DIR_OUT) {
        return self->last_write_value;
    } else {
        error(CODE_INVALID_STATE, "pin %i is not configured as input or output", self->pin_num);
        return false;
    }
}

static void __io_pin_set_last_value(io_pin_t *self, bool value) {
    io_dir_t dir = self->dir.get(self);
    if (dir == IO_DIR_IN) {
        self->last_read_value = value;
    } else if (dir == IO_DIR_OUT) {
        self->last_write_value = value;
    } else {
        error(CODE_INVALID_STATE, "pin %i is not configured as input or output", self->pin_num);
    }
}

void io_pin_toggle(io_pin_t *self) {
    io_pin_set_value(self, !self->last_value.get(self));
}

// TODO: rename to io_pin_is_active
bool io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
}

WEAK gpio_caps_t hal_io_get_pin_caps(pin_nums_t *pin_nums) {
    if (hal_io_pin_reserved(pin_nums)) {
        return GPIO_CAPS_NONE;
    } else {
        return GPIO_CAPS_ALL;
    }
}

void io_pin_dispose(io_pin_t *self) {
    // TODO: should we allow board pins to be disposed?
    if (self != NULL && !__pin_is_disposed(self->pin_num)) {
        if (self->gpio != NULL) {
            hw_claims_try(&self->gpio->claims, self->pin_num, false);
        }
        hal_io_pin_deinit(self);
        self->pin_num = IO_PIN_NULL;
        // TODO: need to be sure we don't try to free board level pins which weren't allocated...
        // free(pin);
    }
}

code_t io_pin_init(io_pin_t *self, pin_nums_t *pins, io_pin_config_t *config) {
    validate(pins != NULL);

    if (config == NULL) {
        config = &IO_PIN_CONFIG();
    }

    self->pin_nums = *pins;
    // TODO: remove and use pin_nums instead
    self->pin_num = pin_nums_get_pin(pins, PIN_NUM_SCHEME_GPIO);
    
    self->caps = config->caps;
    self->active_high = config->active_high;
    self->last_read_value = !self->active_high;
    self->last_write_value = !self->active_high;
    self->gpio = config->gpio;
    // PROPS
    self->pull.get = config->get_pull;
    self->pull.set = config->set_pull;
    self->func.get = config->get_func;
    self->func.set = config->set_func;
    self->dir.get = config->get_dir;
    self->dir.set = config->set_dir;
    self->is_active.get = config->get_is_active;
    self->is_active.set = config->set_is_active;
    self->value.get = config->get_value;
    self->value.set = config->set_value;
    self->drive.get = config->get_drive;
    self->drive.set = config->set_drive;
    self->dispose = config->dispose;

    if (self->dispose == NULL) {
        self->dispose = io_pin_dispose;
    }

    if (self->caps == GPIO_CAPS_NONE) {
        // dynamically determine caps based on configured functions
        if (self->value.get != NULL) {
            self->caps |= GPIO_CAPS_INPUT;
        }
        if (self->value.set != NULL) {
            self->caps |= GPIO_CAPS_OUTPUT;
        }
        if (self->pull.get != NULL || self->pull.set != NULL) {
            self->caps |= GPIO_CAPS_PULL_UP_DOWN;
        } else {
            self->caps |= GPIO_CAPS_PULL_FLOAT;
        }
        if (self->func.get != NULL || self->func.set != NULL) {
            self->caps |= GPIO_CAPS_FUNC;
        }
        if (self->drive.get != NULL || self->drive.set != NULL) {
            self->caps |= GPIO_CAPS_DRIVE;
        }
    } else {
        // dynamically determine functions based on caps
        if (self->value.get == NULL && has_flags(self->caps, GPIO_CAPS_INPUT)) {
            self->value.get = &io_pin_get_value;
        }
        if (self->value.set == NULL && has_flags(self->caps, GPIO_CAPS_OUTPUT)) {
            self->value.set = &io_pin_set_value;
        }
        if (self->is_active.get == NULL && has_flags(self->caps, GPIO_CAPS_INPUT)) {
            self->is_active.get = &io_pin_get_active;
        }
        if (self->is_active.set == NULL && has_flags(self->caps, GPIO_CAPS_OUTPUT)) {
            self->is_active.set = &io_pin_set_active;
        }
        if (self->dir.get == NULL && has_all_flags(self->caps, GPIO_CAPS_INPUT_OUTPUT)) {
            self->dir.get = &hal_io_pin_get_dir;
        }
        if (self->dir.set == NULL && has_all_flags(self->caps, GPIO_CAPS_INPUT_OUTPUT)) {
            self->dir.set = &hal_io_pin_set_dir;
        }
        if (self->pull.get == NULL && has_any_flags(self->caps, GPIO_CAPS_PULL_UP_DOWN)) {
            self->pull.get = &hal_io_pin_get_pull;
        }
        if (self->pull.set == NULL && has_any_flags(self->caps, GPIO_CAPS_PULL_UP_DOWN)) {
            self->pull.set = &hal_io_pin_set_pull;
        }
        if (self->func.get == NULL && has_any_flags(self->caps, GPIO_CAPS_FUNC)) {
            self->func.get = &hal_io_pin_get_func;
        }
        if (self->func.set == NULL && has_any_flags(self->caps, GPIO_CAPS_FUNC)) {
            self->func.set = &hal_io_pin_set_func;
        }
        if (self->drive.get == NULL && has_any_flags(self->caps, GPIO_CAPS_DRIVE)) {
            self->drive.get = &hal_io_pin_get_drive;
        }
        if (self->drive.set == NULL && has_any_flags(self->caps, GPIO_CAPS_DRIVE)) {
            self->drive.set = &hal_io_pin_set_drive;
        }
    }

    return CODE_SUCCESS;
}



/********* RESERVED_PINS *********/
static io_pull_t __io_pin_reserved_get_pull(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return IO_PULL_NONE;
}

static void __io_pin_reserved_set_pull(io_pin_t *self, io_pull_t pull) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static io_pin_function_t __io_pin_reserved_get_func(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return IO_PIN_FUNC_UNKNOWN;
}

static void __io_pin_reserved_set_func(io_pin_t *self, io_pin_function_t pull) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static io_dir_t __io_pin_reserved_get_dir(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return IO_DIR_NONE;
}

static void __io_pin_reserved_set_dir(io_pin_t *self, io_dir_t dir) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static bool __io_pin_reserved_get_is_active(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return false;
}

static void __io_pin_reserved_set_is_active(io_pin_t *self, bool is_active) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static bool __io_pin_reserved_get_value(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return false;
}

static void __io_pin_reserved_set_value(io_pin_t *self, bool value) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static bool __io_pin_reserved_get_last_value(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return false;
}

static void __io_pin_reserved_set_last_value(io_pin_t *self, bool value) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static io_drive_t __io_pin_reserved_get_drive(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
    return IO_DRIVE_DEFAULT;
}

static void __io_pin_reserved_set_drive(io_pin_t *self, io_drive_t drive) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

static void __io_pin_reserved_dispose(io_pin_t *self) {
    error(CODE_RESERVED, "pin %i is reserved", self->pin_num);
}

code_t io_pin_init_reserved(io_pin_t *self, gpio_ctrl_t *gpio, pin_nums_t *pins) {
    validate(pins != NULL);

    self->pin_nums = *pins;
    self->pin_num = pin_nums_get_pin(pins, PIN_NUM_SCHEME_GPIO);

    self->active_high = false;
    self->last_read_value = false;
    self->last_write_value = false;
    self->gpio = gpio;
    // PROPS
    self->pull.get = __io_pin_reserved_get_pull;
    self->pull.set = __io_pin_reserved_set_pull;
    self->func.get = __io_pin_reserved_get_func;
    self->func.set = __io_pin_reserved_set_func;
    self->dir.get = __io_pin_reserved_get_dir;
    self->dir.set = __io_pin_reserved_set_dir;
    self->is_active.get = __io_pin_reserved_get_is_active;
    self->is_active.set = __io_pin_reserved_set_is_active;
    self->value.get = __io_pin_reserved_get_value;
    self->value.set = __io_pin_reserved_set_value;
    self->last_value.get = __io_pin_reserved_get_last_value;
    self->last_value.set = __io_pin_reserved_set_last_value;
    self->drive.get = __io_pin_reserved_get_drive;
    self->drive.set = __io_pin_reserved_set_drive;
    // DELEGATES
    self->dispose = &__io_pin_reserved_dispose;

    return CODE_SUCCESS;
}

bool io_pin_is_reserved(pin_number_t pin_num, pin_num_scheme_t scheme) {
    pin_nums_t pin_nums;
    if_not_try(hal_io_get_pin_nums(&pin_nums, pin_num, scheme)) {
        error(CODE_INVALID_ARGS, "board_claim_pin: invalid pin_num: %i, scheme: %i", pin_num, scheme);
        return true;
    }
    return hal_io_pin_reserved(&pin_nums);
}




//**** GPIO_SERIAL_INTERFACE ****//
static bool __gpio_serial_can_read(serial_interface_t *serial) {
    gpio_serial_interface_t *self = serial->impl;
    return self->data_in != NULL;
}

static bool __gpio_serial_can_write(serial_interface_t *serial) {
    gpio_serial_interface_t *self = serial->impl;
    return self->data_out != NULL;
}

static code_t __gpio_serial_select(serial_interface_t *serial, bool state) {
    gpio_serial_interface_t *self = serial->impl;
    if (self->cs != NULL) {
        io_pin_set_active(self->cs, state);
        return CODE_SUCCESS;
    }
    return CODE_UNHANDLED;
}

static ticks_t __gpio_serial_clk_ticks_per_pulse(gpio_serial_interface_t *self) {
    // TODO: determine clk pulse rate based on baudrate
    // TODO: implement irq based clocking
    baudrate_t pulses_per_sec = self->serial_config.baudrate * 2;    
    return HAL_TICKS_PER_SEC / pulses_per_sec;
}

// TODO: option to use irq callbacks for async clock?
static void __gpio_serial_clock(gpio_serial_interface_t *self, ticks_t ticks_per_pulse) {
    if (self->clk == NULL) {
        return;
    }

    io_pin_toggle(self->clk);
    sleep_ticks(ticks_per_pulse);
    io_pin_toggle(self->clk);
}

static code_t __gpio_serial_read(serial_interface_t *serial, void *buf, len_t len) {
    gpio_serial_interface_t *self = serial->impl;
    if (self->data_in == NULL) {
        return error(CODE_INVALID_STATE, "gpio_serial_interface has no data_in pin");
    }
    self->is_reading = true;
    ticks_t ticks_per_pulse = __gpio_serial_clk_ticks_per_pulse(self);
    
    for (int i = 0; i < len * BITS_PER_BYTE; i++) {
        __gpio_serial_clock(self, ticks_per_pulse);
        // TODO: verify (this was copilot generated)
        ((uint8_t*)buf)[i / BITS_PER_BYTE] |= (hal_io_pin_read(self->data_in->pin_num) << (i % BITS_PER_BYTE));
    }
    self->is_reading = false;
    return CODE_SUCCESS;
}

static code_t __gpio_serial_write(serial_interface_t *serial, void *buf, len_t len) {
    gpio_serial_interface_t *self = serial->impl;
    if (self->data_out == NULL) {
        return error(CODE_INVALID_STATE, "gpio_serial_interface has no data_out pin");
    }
    self->is_writing = true;
    ticks_t ticks_per_pulse = __gpio_serial_clk_ticks_per_pulse(self);
    
    for (int i = 0; i < len * BITS_PER_BYTE; i++) {
        __gpio_serial_clock(self, ticks_per_pulse);
        // TODO: verify
        hal_io_pin_write(self->data_out->pin_num, ((uint8_t*)buf)[i / BITS_PER_BYTE] & (1 << (i % BITS_PER_BYTE)));
    }
    self->is_writing = false;
    return CODE_SUCCESS;
}

static code_t __gpio_serial_read_write(serial_interface_t *serial, void *read_buf, void *write_buf, len_t len) {
    gpio_serial_interface_t *self = serial->impl;
    if (self->data_out == NULL) {
        return error(CODE_INVALID_STATE, "gpio_serial_interface has no data_out pin");
    }
    self->is_writing = true;
    self->is_reading = true;
    ticks_t ticks_per_pulse = __gpio_serial_clk_ticks_per_pulse(self);
    
    for (int i = 0; i < len * BITS_PER_BYTE; i++) {
        __gpio_serial_clock(self, ticks_per_pulse);
        // TODO: verify
        ((uint8_t*)read_buf)[i / BITS_PER_BYTE] |= (hal_io_pin_read(self->data_in->pin_num) << (i % BITS_PER_BYTE));
        hal_io_pin_write(self->data_out->pin_num, ((uint8_t*)write_buf)[i / BITS_PER_BYTE] & (1 << (i % BITS_PER_BYTE)));
    }
    self->is_writing = false;
    self->is_reading = false;
}

static bool __gpio_serial_is_busy(serial_interface_t *serial, io_dir_t dir) {
    gpio_serial_interface_t *self = serial->impl;
    if (dir == IO_DIR_IN) {
        return self->is_reading;
    } else if (dir == IO_DIR_OUT) {
        return self->is_writing;
    } else if (dir == IO_DIR_ANY) {
        return self->is_reading || self->is_writing;
    } else if (dir == IO_DIR_NONE) {
        return !self->is_reading && !self->is_writing;
    } else {
        error(CODE_INVALID_PARAM, "invalid io_dir_t: %i", dir);
        return false;
    }
}

static bool __gpio_serial_is_ready(serial_interface_t *serial, io_dir_t dir) {
    return !serial->is_busy(serial, dir);
}

static void __gpio_serial_dispose(serial_interface_t *serial) {
    gpio_serial_interface_t *self = serial->impl;
    if (self->clk != NULL) {
        io_pin_dispose(self->clk);
    }
    if (self->cs != NULL) {
        io_pin_dispose(self->cs);
    }
    if (self->data_in != NULL) {
        io_pin_dispose(self->data_in);
    }
    if (self->data_out != NULL) {
        io_pin_dispose(self->data_out);
    }
    self->clk = NULL;
    self->cs = NULL;
    self->data_in = NULL;
    self->data_out = NULL;
    self->base.impl = NULL;
}

serial_interface_t *gpio_serial_interface_create(io_pin_t *clk, io_pin_t *cs, io_pin_t *data_out, 
    io_pin_t *data_in, bool use_irq_clk, serial_config_t *config) {
    gpio_serial_interface_t *self = mem->alloc(sizeof(gpio_serial_interface_t));
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate gpio_serial_interface_t");
        return NULL;
    }
    if (gpio_serial_interface_init(self, clk, cs, data_out, data_in, use_irq_clk, config) < CODE_SUCCESS) {
        error(_os_code, "gpio_serial_interface_init failed");
        mem->try_free(self);
        return NULL;
    }
    return &self->base;
}

code_t gpio_serial_interface_init(gpio_serial_interface_t *self, io_pin_t *clk, io_pin_t *cs, 
    io_pin_t *data_out, io_pin_t *data_in, bool use_irq_clk, serial_config_t *config) {
    self->clk = clk;
    self->cs = cs;
    self->data_in = data_in;
    self->data_out = data_out;
    self->use_irq_clk = 

    self->base.impl = self;
    self->base.can_read = &__gpio_serial_can_read;
    self->base.can_write = &__gpio_serial_can_write;
    self->base.select = __gpio_serial_select;
    self->base.read = __gpio_serial_read;
    self->base.write = __gpio_serial_write;
    self->base.read_write = __gpio_serial_read_write;
    self->base.is_busy = __gpio_serial_is_busy;
    self->base.is_ready = __gpio_serial_is_ready;
    self->base.dispose = __gpio_serial_dispose;
    
    return CODE_SUCCESS;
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

code_t led_set_active(led_t *self, bool active) {
    validatec(self != NULL && self->pin != NULL, CODE_NULL_REF);
    
    if (self->is_active.get != NULL) {
        if (self->is_active.get(self)) {
            return CODE_NO_CHANGE;
        }
    } else {
        if (self->pin->is_active.get(self->pin)) {
            return CODE_NO_CHANGE;
        }
    }
    
    if (self->is_active.set != NULL) {
        self->is_active.set(self, active);
    } else {
        self->pin->is_active.set(self->pin, active);
    }

    return CODE_SUCCESS;
}

led_t *led_init(led_t *self, io_pin_t *pin, bool init_active) {
    self->pin = pin;
    self->pin->active_high = true;
    self->is_active.get = &__led_get_active;
    self->is_active.set = &__led_set_active;

    self->pin->is_active.set(self->pin, init_active);
    
    return self;
}



#endif
