// https://github.com/abc123me/driver-74hc595
// https://github.com/admantium-sg/rp2040-pico-shift-register-74HC595/blob/main/src/rp2040_shift_register.c


#include "t3/ic/io/snx4595.h"
#include "t3/core/log.h"


#if OS_CAPS(IC_SNx4595)


code_t snx4595_init(snx4595_t *self, snx4595_interfaces_t *interface, snx4595_config_t *config) {
    validate(self != NULL);
    validate(interface != NULL);

    if (config == NULL) {
        config = &SNx4595_CONFIG();
    }
    
    validate(config->chain_len > 0 && config->chain_len < SNx4595_MAX_CHAIN_LEN);

    self->interface = *interface;
    self->chain_len = config->chain_len;
    self->data = (uint8_t*)mem->alloc(sizeof(uint8_t) * config->chain_len);
    self->pin_auto_update = config->pin_auto_update;
    self->bit_order = config->bit_order;
    self->byte_order = config->byte_order;
    self->snx4 = config->snx4;

    if (self->snx4 != NULL) {
        snx4_gpio_set_595(self->snx4, self);
    }

    return CODE_SUCCESS;
}

static code_t __snx4595_write(snx4595_t *self, snx4595_interface_t *iface) {
    bool bit;
    divmodu32_result_t divmod;

    for (int ic = self->chain_len - 1; ic >= 0; ic--) {
        for (int ib = 0; ib < SNx4595_PIN_COUNT; ib++) {
            if (self->bit_order == CFG_SYS_BIT_ORDER) {
                bit = (self->data[ic] & (1 << ib)) > 0;
            } else {
                bit = (self->data[ic] & (1 << (7 - ib))) > 0;
            }
            iface->shift_bit_out(self, bit);
            iface->clock_pulse(self);
    #ifdef SNx4_DEBUG_WRITE
            debug("snx4595: %i:%i", (self->chain_len * SNx4595_PIN_COUNT) - i, bit);
    #endif
        }
    }
    iface->latch_bit(self);
    return CODE_SUCCESS;
}

static code_t __snx4595_serial_write_byte(snx4595_t *self, serial_interface_t *iface, byte_t data) {
    try_fail_seq(
        iface->select(iface, true),
        iface->write(iface, &data, 1),
        iface->select(iface, false)
    );
    
    return CODE_SUCCESS;
}

code_t snx4595_write_byte(snx4595_t *self, byte_t data) {
    code_t result;
    self->data[0] = data;

    if (self->interface.mode == SNx4595_INTERFACE_MODE_GPIO) {
        self->interface.gpio->base.begin_op(self);
        result = __snx4595_write(self, &self->interface.gpio->base);
        self->interface.gpio->base.end_op(self);
    } else if (self->interface.mode == SNx4595_INTERFACE_MODE_SERIAL) {
        result = __snx4595_serial_write_byte(self, self->interface.serial, data);
    } else if (self->interface.mode == SNx4595_INTERFACE_MODE_CUSTOM) {
        self->interface.custom->begin_op(self);
        result = __snx4595_write(self, self->interface.custom);
        self->interface.custom->end_op(self);
    } else {
        return error(CODE_INVALID_ARGS, "unknown snx4595 mode: %i", self->interface.mode);
    }
    return result;
}

code_t snx4595_write(snx4595_t *self, void *data, snx4_chain_len_t len) {
    if (len > self->chain_len) {
        return error(CODE_OVERFLOW, "data len %i larger than chain_len %i", len, self->chain_len);
    }

    int8_t i;
    for (i = 0; i < len; i++) {
        self->data[i] = ((byte_t *)data)[i];
    }

    return snx4595_flush(self);
}

code_t snx4595_flush(snx4595_t *self) {
    int i;

    if (self->interface.mode == SNx4595_INTERFACE_MODE_GPIO) {
        self->interface.gpio->base.begin_op(self);
        __snx4595_write(self, &self->interface.gpio->base);
        self->interface.gpio->base.end_op(self);
    } else if (self->interface.mode == SNx4595_INTERFACE_MODE_SERIAL) {
        try_fail_seq(
            self->interface.serial->select(self->interface.serial, true),
            self->interface.serial->write(self->interface.serial, self->data, self->chain_len),
            self->interface.serial->select(self->interface.serial, false)
        );
    } else if (self->interface.mode == SNx4595_INTERFACE_MODE_CUSTOM) {
        self->interface.custom->begin_op(self);
        __snx4595_write(self, self->interface.custom);
        self->interface.custom->end_op(self);
    } else {
        return error(CODE_INVALID_ARGS, "unknown snx4595 mode: %i", self->interface.mode);
    }
    return CODE_SUCCESS;
}

void snx4595_dispose(snx4595_t *self) {
    if (self->interface.mode == SNx4595_INTERFACE_MODE_SERIAL) {
        self->interface.serial->dispose(self->interface.serial);
    } else if (self->interface.mode == SNx4595_INTERFACE_MODE_GPIO) {
        self->interface.gpio->base.dispose(self);
    }

    // TODO: should we keep track of pins we create and dispose them too?

    free(self->data);
    self->data = NULL;

    // free(self);
}





static code_t __snx4595_gpio_begin_op(snx4595_t *self) {
    snx4595_gpio_interface_t *iface = self->interface.gpio;
        
    if (iface->srclk != NULL) {
        iface->srclk->value.set(iface->srclk, false);
    }
    if (iface->rclk != NULL) {
        iface->rclk->value.set(iface->rclk, false);
    }

    if (iface->srclr != NULL) {
        // TODO: test this works/is necessary?
        iface->srclr->value.set(iface->srclr, false);
        iface->srclr->value.set(iface->srclr, true);
    }

    if (iface->oe != NULL) {
        // active low
        iface->oe->value.set(iface->oe, false);
    }
    return CODE_SUCCESS;
}

static code_t __snx4595_gpio_end_op(snx4595_t *self) {
    snx4595_gpio_interface_t *iface = self->interface.gpio;
    // TODO: srclr on op_end?

    if (iface->oe != NULL) {
        iface->oe->value.set(iface->oe, true);
    }

    if (iface->srclk != NULL) {
        iface->srclk->value.set(iface->srclk, false);
    }
    if (iface->rclk != NULL) {
        iface->rclk->value.set(iface->rclk, false);
    }
    return CODE_SUCCESS;
}

static code_t __snx4595_gpio_clock_pulse(snx4595_t *self){
    snx4595_gpio_interface_t *iface = self->interface.gpio;

    io_pin_t *clk = NULL;
    if (iface->rclk != NULL && iface->srclk != NULL) {
        // separate register and storage clocks
        clk = iface->srclk;
    } else {
        // clks are tied together srclk is always one pulse ahead of rclk
        // this means we need an extra clk pulse here 
        clk = iface->srclk != NULL ? iface->srclk : iface->rclk;
    }

    clk->value.set(clk, true);
    clk->value.set(clk, false);
    return CODE_SUCCESS;
}

static code_t __snx4595_gpio_latch_bit(snx4595_t *self) {
    snx4595_gpio_interface_t *iface = self->interface.gpio;

    io_pin_t *clk = NULL;
    if (iface->rclk != NULL && iface->srclk != NULL) {
        // separate register and serial clocks
        clk = iface->rclk;
    } else {
        // TODO: the datasheet claims this is possible:
        // "If both clocks are tied together, the storage register is always 
        // one clock pulse ahead of the shift register."
        // but i can't seem to get the timing working right. it would be great
        // to be able to use the same pin for both clocks, only 2 required pins for the whole chain

        // clks are tied together srclk is always one pulse ahead of rclk
        // this means we need an extra clk pulse here 
        clk = iface->rclk != NULL ? iface->rclk : iface->srclk;
        // clk->value.set(clk, true);
        // clk->value.set(clk, false);
    }
    clk->value.set(clk, true);
    clk->value.set(clk, false);
    return CODE_SUCCESS;
}

static code_t __snx4595_gpio_shift_bit_out(snx4595_t *self, bool bit) {
    snx4595_gpio_interface_t *iface = self->interface.gpio;

    // static bool b;
    // iface->srclk->value.set(iface->srclk, true);
    iface->ser->value.set(iface->ser, bit);
    // iface->srclk->value.set(iface->srclk, false); 
    return CODE_SUCCESS;
}

static void __snx4595_gpio_dispose(snx4595_t *self) {
    snx4595_gpio_interface_t *iface = self->interface.gpio;
    iface->ser->dispose(iface->ser);
    if (iface->srclk != NULL) {
        iface->srclk->dispose(iface->srclk);
    }
    if (iface->srclk != NULL) {
        iface->rclk->dispose(iface->rclk);
    }
    iface->srclr->dispose(iface->srclr);
    iface->oe->dispose(iface->oe);
}

code_t snx4595_gpio_interface_init(snx4595_gpio_interface_t *self, snx4595_interfaces_t *interfaces,
    io_pin_t *ser, io_pin_t *rclk, io_pin_t *srclk, io_pin_t *oe, io_pin_t *srclr) {
    validate(ser != NULL);
    validate(rclk != NULL || srclk != NULL);

    self->ser = ser;
    self->rclk = rclk;
    self->srclk = srclk;
    self->oe = oe;
    self->srclr = srclr;

    self->base.impl = self;
    self->base.begin_op = __snx4595_gpio_begin_op;
    self->base.end_op = __snx4595_gpio_end_op;
    self->base.clock_pulse = __snx4595_gpio_clock_pulse;
    self->base.latch_bit = __snx4595_gpio_latch_bit;
    self->base.shift_bit_out = __snx4595_gpio_shift_bit_out;
    self->base.dispose = __snx4595_gpio_dispose;

    // required pins
    io_pin_config_out(self->ser, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);

    // clk pins can be tied together but at least one is required
    if (self->srclk != NULL) {
        io_pin_config_out(self->srclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }
    if (self->rclk != NULL) {
        io_pin_config_out(self->rclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }

    // optional pins, can be tied high/low
    if (self->oe != NULL) {
        io_pin_config_out(self->oe, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }
    if (self->srclr != NULL) {
        io_pin_config_out(self->srclr, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }

    interfaces->mode = SNx4595_INTERFACE_MODE_GPIO;
    interfaces->gpio = self;

    return CODE_SUCCESS;
}




#if HAL_CAPS(GPIO)
/**** PIN FUNCTIONS */
bool __snx4595_pin_get_value(io_pin_t *pin) {
    // pins are write-only, can only return last set value
    return pin->last_value;
}

void __snx4595_pin_set_value(io_pin_t *pin, bool value) {
    snx4_gpio_t *snx4 = (snx4_gpio_t*)pin->gpio->parent;
    snx4595_t *self = snx4->snx4595;
    divmodu32_result_t divmod = divmodu32(pin->pin_num, SNx4595_PIN_COUNT);
    uint8_t data = self->data[divmod.quotient];
    if (value) {
        data |= 1 << divmod.remainder;
    } else {
        data &= ~(1 << divmod.remainder);
    }
    self->data[divmod.quotient] = data;
    pin->last_value = value;
    
    if (self->pin_auto_update) {
        // if we call write_byte here and the chain_len > 1, we will be overwriting data[0]
        // which may not be the correct byte to write to the chain, and will cause the chain to
        // be out of sync with the data array. it may also cause any further 595's in the chain
        // to be 0'd out, not sure the behavior if they are chained and we don't write to them...
        // so, to be safe, we need to flush the whole chain every time a pin is set, unless
        // pin_auto_update is disabled, then it is the responsibility of the user to call flush
        snx4595_flush(self);
        // snx4595_write_byte(self, data);
    }
}

io_dir_t __snx4595_pin_get_dir(io_pin_t *pin) {
    return IO_DIR_OUT;
}

void __snx4595_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    if (dir != IO_DIR_OUT) {
        error(CODE_INVALID_ACTION, "snx4595 pin %i is write-only", pin->pin_num);
    }
}

io_pin_function_t __snx4595_pin_get_func(io_pin_t *pin) {
    return IO_PIN_FUNC_GPIO;
}

void __snx4595_pin_set_func(io_pin_t *pin, io_pin_function_t func) {
    if (func != IO_PIN_FUNC_GPIO) {
        error(CODE_INVALID_ACTION, "snx4595 pin %i is read only and only usable as GPIO", pin->pin_num);
    }
}

io_pull_t __snx4595_pin_get_pull(io_pin_t *pin) {
    return IO_PULL_NONE;
}

void __snx4595_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    error(CODE_INVALID_ACTION, "snx4595 pin %i has no pull resistors", pin->pin_num);
}

io_drive_t __snx4595_pin_get_drive(io_pin_t *pin) {
    return IO_DRIVE_DEFAULT;
}

void __snx4595_pin_set_drive(io_pin_t *pin, io_drive_t drive) {
    error(CODE_INVALID_ACTION, "snx4595 pin %i has no variable drive", pin->pin_num);
}

gpio_ctrl_t *snx4595_create_gpio(snx4595_t *self, bool active_high) {
    if (self->snx4 == NULL) {
        verbose("auto-creating snx4_gpio for snx4595");
        #if OS_CAPS(IC_SNx4165)
            self->snx4 = snx4_gpio_create(NULL, self, NULL);
        #else
            self->snx4 = snx4_gpio_create(self, NULL);
        #endif
    } else {
        warn("snx4595->snx4_gpio already created");
    }
    return &self->snx4->gpio;
}

io_pin_t *snx4595_pin_create(snx4595_t *self, pin_number_t pin_num, bool active_high) {
    io_pin_t *pin = io_pin_create(self, pin_num, active_high);
    snx4595_pin_init(self, pin, pin_num, active_high);
    return pin;
}

io_pin_t *snx4595_pin_create_all(snx4595_t *self, bool active_high) {
    io_pin_t *pins = mem->alloc(sizeof(io_pin_t) * SNx4595_PIN_COUNT);

    if (pins == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc %i snx4595 pins", SNx4595_PIN_COUNT);
        return NULL;
    }
    
    try(snx4595_pin_init_all(self, active_high, pins));
    return pins;
}

io_pin_t *snx4595_pin_create_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high) {
    io_pin_t *pins = mem->alloc(sizeof(io_pin_t) * (end_pin_num - start_pin_num + 1));

    if (pins == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc %i snx4595 pins", (end_pin_num - start_pin_num + 1));
        return NULL;
    }
    
    try(snx4595_pin_init_range(self, start_pin_num, end_pin_num, active_high, pins));
    return pins;
}

code_t snx4595_pin_init_all(snx4595_t *self, bool active_high, io_pin_t out_pins[SNx4595_PIN_COUNT]) {
    return snx4595_pin_init_range(self, 0, SNx4595_PIN_COUNT - 1, active_high, out_pins);
}

code_t snx4595_pin_init_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high, io_pin_t *out_pins) {
    validate(start_pin_num < end_pin_num);
    validate(end_pin_num < self->chain_len * SNx4595_PIN_COUNT);
    validate(out_pins != NULL);

    for (int i = start_pin_num; i < end_pin_num; i++) {
        try_fail(snx4595_pin_init(self, &out_pins[i], i, active_high));
    }
    return CODE_SUCCESS;
}

code_t snx4595_pin_init(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    validate(pin != NULL);
    validate(pin_num < self->chain_len * SNx4595_PIN_COUNT);

    // if (self->snx4 == NULL) {
    //     info("auto-creating snx4_gpio for snx4595");
    //     #if OS_CAPS(IC_SNx4165)
    //         self->snx4 = snx4_gpio_create(NULL, self, pin);
    //     #else
    //         self->snx4 = snx4_gpio_create(self, pin);
    //     #endif
    // }

    // if gpio is already set, we're initializing a gpio parented pin and the base has already been initialized
    if (pin->gpio == NULL) {
        // otherwise these are standalone pins and we need to initialize the gpio
        snx4_pin_init(pin, pin_num, active_high);
        pin->dir.get = pin->dir.get == NULL ? __snx4595_pin_get_dir : pin->dir.get;
        pin->dir.set = pin->dir.set == NULL ? __snx4595_pin_set_dir : pin->dir.set;

        if (self->snx4 == NULL) {
            warn("snx4595_pin_init: pin->gpio is already set but snx4165->snx4 is NULL");
            // TODO: should we automatically assign the gpio_ctrl and assume it is an snx4_gpio?
            // self->snx4 = (snx4_gpio_t *)pin->gpio->parent;
        }
    }

    // pin->gpio = &self->snx4->gpio;

    // PROPS
    
    pin->value.get = pin->value.get == NULL ? __snx4595_pin_get_value : pin->value.get;
    pin->value.set = __snx4595_pin_set_value;
    
    return CODE_SUCCESS;
    
    // // TODO: create gpio_ctrl
    // pin->pin_num = pin_num;
    // pin->active_high = active_high;
    // // PROPS
    // pin->value.get = __snx4595_pin_get_value;
    // pin->value.set = __snx4595_pin_set_value;
    // pin->dir.get = __snx4595_pin_get_dir;
    // pin->dir.set = __snx4595_pin_set_dir;
    // pin->value.get = __snx4595_pin_get_value;
    // pin->value.set = __snx4595_pin_set_value;
    // pin->dir.get = __snx4595_pin_get_dir;
    // pin->dir.set = __snx4595_pin_set_dir;
    // pin->func.get = __snx4595_pin_get_func;
    // pin->func.set = __snx4595_pin_set_func;
    // pin->pull.get = __snx4595_pin_get_pull;
    // pin->pull.set = __snx4595_pin_set_pull;
    // pin->drive.get = __snx4595_pin_get_drive;
    // pin->drive.set = __snx4595_pin_set_drive;
    // pin->is_active.get = io_pin_get_active;
    // pin->is_active.set = io_pin_set_active;

    // return CODE_SUCCESS;
}
#endif

#endif