#include "t3/io/pins.h"
#include "t3/core/log.h"
#include "t3/hal/claims.h"

// TODO: rename to gpio.h?


//**** GENERAL PIN FUNCTIONS ****//



#if HAL_CAPS(GPIO)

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
// TODO: should this be split into 2 functions? configure_in and configure_out?
io_pin_t *io_pin_config_in(io_pin_t *self, io_pin_function_t function, io_pull_t pull, bool active_high) {
    self->func.set(self, function);
    self->dir.set(self, IO_DIR_IN);
    self->pull.set(self, pull);
    self->active_high = active_high;
    return self;
}

// TODO: should be init_value or init_active?
io_pin_t *io_pin_config_out(io_pin_t *self, io_pin_function_t function, io_drive_t drive, bool active_high, bool init_value) {
    self->func.set(self, function);
    self->dir.set(self, IO_DIR_OUT);
    self->drive.set(self, drive);
    self->active_high = active_high;
    self->value.set(self, init_value);
    return self;
}

code_t io_pin_reset(io_pin_t *self) {
    if (hw_claims_is_claimed(&self->gpio->claims, self->pin_num)) {
        return error(CODE_ALREADY_CLAIMED, "pin %i is claimed, you must first release the claim before resetting it");
    }
    self->func.set(self, IO_PIN_FUNC_DEFAULT);
    self->dir.set(self, IO_DIR_NONE);
    self->drive.set(self, IO_DRIVE_DEFAULT);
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
    self->last_value = value;
}

bool io_pin_get_value(io_pin_t *self) {
    if (self->dir.get(self) != IO_DIR_IN) {
        io_pin_config_in(self, self->func.get(self), self->pull.get(self), self->active_high);
    }
    self->last_value = hal_io_pin_read(self->pin_num);
    return self->last_value;
}

void io_pin_toggle(io_pin_t *self) {
    io_pin_set_value(self, !self->last_value);
}

// TODO: rename to io_pin_is_active
bool io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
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

code_t io_pin_init(io_pin_t *self, gpio_ctrl_t *gpio, pin_nums_t *pins) {
    validate(pins != NULL);

    self->pin_nums = *pins;
    self->pin_num = pin_nums_get_pin(pins, PIN_NUM_SCHEME_GPIO);
    
    self->active_high = false;
    self->last_value = false;
    self->gpio = gpio;
    // PROPS
    self->pull.get = hal_io_pin_get_pull;
    self->pull.set = hal_io_pin_set_pull;
    self->func.get = hal_io_pin_get_func;
    self->func.set = hal_io_pin_set_func;
    self->dir.get = hal_io_pin_get_dir;
    self->dir.set = hal_io_pin_set_dir;
    self->is_active.get = io_pin_get_active;
    self->is_active.set = io_pin_set_active;
    self->value.get = io_pin_get_value;
    self->value.set = io_pin_set_value;
    self->drive.get = hal_io_pin_get_drive;
    self->drive.set = hal_io_pin_set_drive;
    // DELEGATES
    self->dispose = &io_pin_dispose;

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
    self->last_value = false;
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
    self->drive.get = __io_pin_reserved_get_drive;
    self->drive.set = __io_pin_reserved_set_drive;
    // DELEGATES
    self->dispose = &__io_pin_reserved_dispose;
}

bool io_pin_is_reserved(pin_number_t pin_num, pin_num_scheme_t scheme) {
    pin_nums_t pin_nums;
    if_not_try(hal_io_get_pin_nums(&pin_nums, pin_num, scheme)) {
        error(CODE_INVALID_ARGS, "board_claim_pin: invalid pin_num: %i, scheme: %i", pin_num, scheme);
        return true;
    }
    return hal_io_pin_reserved(&pin_nums);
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
    self->pin->active_high = true;
    self->is_active.get = &__led_get_active;
    self->is_active.set = &__led_set_active;
    return self;
}



#endif
