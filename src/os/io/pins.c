#include "t3/io/pins.h"
#include "t3/log.h"

// TODO: rename to gpio.h?


//**** GENERAL PIN FUNCTIONS ****//
static uint32_t __never_reset_pins;
// TODO: this will break down on any mcu with more than 64 pins
// TODO: this should be replaced by board claims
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

// io_pin_t *io_pin_output(io_pin_t *self, bool active_high, bool init_value) {
//     if (self->dir != IO_DIR_OUT) {
//         hal_io_pin_set_dir(self->pin_num, IO_DIR_OUT);
//         self->dir = IO_DIR_OUT;
//         // leave pull as it is? or set to float?
//         // when changing back to input does it remember it's last float value?
//         // self->pull = IO_PULL_FLOAT;
//     }
    
//     self->active_high = active_high;
//     self->value.set(self, init_value);
//     return self;
// }

// io_pin_t *io_pin_input(io_pin_t *self, bool active_high, io_pull_t pull) {
//     if (self->dir != IO_DIR_IN) {
//         hal_io_pin_set_dir(self->pin_num, IO_DIR_IN);
//         self->dir = IO_DIR_IN;
//         hal_io_pin_set_pull(self->pin_num, pull);
//         self->pull = pull;
//     }
//     self->active_high = active_high;
//     return self;
// }

// TODO: rename to io_pin_is_active
bool io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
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

// TODO: remove these, replace with claims
void io_pin_unlock(pin_number_t pin_num) {
    __pin_locks &= ~(1 << pin_num);
}

bool io_pin_is_locked(pin_number_t pin_num) {
    return __pin_locks & (1 << pin_num);
}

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

// io_pin_function_t io_pin_get_function(pin_number_t pin_num) {
//     return __pin_functions[pin_num];
// }

// bool io_pin_set_function(io_pin_t *self, io_pin_function_t function) {
//     if (__auto_lock_pins) {
//         if (!io_pin_lock(self->pin_num)) {
//             return false;
//         }
//     }
//     io_pin_function_t current = __pin_functions[self->pin_num];

//     if (current != self->func) {
//         warn("pin %i has function %i, but self->func is %i", self->pin_num, current, self->func);
//         self->func = current;
//     }

//     if (current == function) {
//         info("pin %i already has function %i, ignoring", self->pin_num, function);
//         return false;
//     }
    
//     if (current != IO_PIN_FUNC_DEFAULT) {
//         warn("pin %i already has different function assigned: %i", self->pin_num, current);
//     }

//     code_t result = hal_io_pin_set_function(self, current, function);

//     if (result == CODE_SUCCESS) {
//         __pin_functions[self->pin_num] = function;
//         self->func = function;
//         return true;
//     } else {
//         error(result, "failed to set function %i for pin %i", function, self->pin_num);
//         return false;
//     }
// }

// void io_pin_set_dir(io_pin_t *self, io_dir_t dir) {
//     // TODO: what other state do we need to setup when dir changes?
//     hal_io_pin_set_dir(self->pin_num, dir);
// }

// void io_pin_set_pull(io_pin_t *self, io_pull_t pull) {
//     if (hal_io_pin_set_pull(self->pin_num, pull) == CODE_SUCCESS) {
//         self->pull = pull;
//     }
// }

// io_drive_t io_pin_get_drive(io_pin_t *self) {
//     return hal_io_pin_get_drive(self->pin_num);
// }

// void io_pin_set_drive(io_pin_t *self, io_drive_t drive) {
//     // TODO: only for output pins?
//     hal_io_pin_set_drive(self, drive);
// }

io_pin_t *io_pin_create(void *parent, pin_number_t pin, bool active_high) {
    io_pin_t *self = talloc(sizeof(io_pin_t));
    return io_pin_init(self, parent, pin, active_high);
}

io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin, bool active_high) {
    self->pin_num = pin;
    self->active_high = active_high;
    self->last_value = false;
    __pin_functions[pin] = IO_PIN_FUNC_DEFAULT;
    self->parent = parent;
    // PROPS
    self->pull.get = hal_io_pin_get_pull;
    self->pull.set = hal_io_pin_set_pull;
    self->func.get = hal_io_pin_get_func;
    self->func.set = hal_io_pin_set_func;
    self->dir.get = hal_io_pin_get_dir;
    self->dir.set = hal_io_pin_set_dir;
    self->is_active.get = &io_pin_get_active;
    self->is_active.set = &io_pin_set_active;
    self->value.get = &io_pin_get_value;
    self->value.set = &io_pin_set_value;
    // self->input_mode = &io_pin_input;
    // self->output_mode = &io_pin_output;
    self->drive.get = hal_io_pin_get_drive;
    self->drive.set = hal_io_pin_set_drive;
    // hal_io_pin_init(self);

    // self->pull.set(self, IO_PULL_FLOAT);
    // self->func.set(self, IO_PIN_FUNC_DEFAULT);
    
    return self;
}

void io_pin_dispose(io_pin_t *pin) {
    if (pin != NULL && !pin_is_disposed(pin->pin_num)) {
        hal_io_pin_deinit(pin);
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



#endif
