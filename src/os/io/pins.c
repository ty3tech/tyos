#include "t3/io/pins.h"
#include "t3/core/log.h"
#include "t3/hal/claims.h"

// TODO: rename to gpio.h?


//**** GENERAL PIN FUNCTIONS ****//

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_PIN_NULL;
}

#if HAL_CAPS(GPIO)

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

// TODO: rename to io_pin_is_active
bool io_pin_get_active(io_pin_t *self) {
    return self->value.get(self) == self->active_high;
}

void io_pin_set_active(io_pin_t *self, bool value) {
    self->value.set(self, value == self->active_high);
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

// io_pin_t *io_pin_create(void *parent, pin_number_t pin, bool active_high) {
//     io_pin_t *self = mem->alloc(sizeof(io_pin_t));
//     return io_pin_init(self, parent, pin);
// }

static void __io_pin_dispose(io_pin_t *self) {
    if (self != NULL) {
        hal_io_pin_deinit(self);
        if (self->gpio != NULL) {
            hw_claims_try(&self->gpio->claims, self->pin_num, false);
        }
    }
}

io_pin_t *io_pin_init(io_pin_t *self, gpio_ctrl_t *gpio, pin_number_t pin) {
    self->pin_num = pin;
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
    self->dispose = &__io_pin_dispose;

    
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
    self->pin->active_high = true;
    self->is_active.get = &__led_get_active;
    self->is_active.set = &__led_set_active;
    return self;
}



#endif
