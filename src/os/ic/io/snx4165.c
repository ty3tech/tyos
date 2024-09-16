#include "t3/ic/io/snx4165.h"
#include "t3/io/board.h"
#include "t3/log.h"


static byte_t __read_cache[SNx4165_MAX_CHAIN_LEN];


code_t snx4165_init(snx4165_t *self, snx4165_mode_t mode, snx4_chain_len_t chain_length, snx4165_config_t config) {
    self->mode = mode;
    self->bit_order = BIT_ORDER_LSB;
    self->byte_order = BYTE_ORDER_MSB;
    self->chain_length = chain_length;
    self->config = config;

    if (self->mode == SNx4165_MODE_PINS) {
        // retain active_high setting for clk since it can vary between clk, and clk_inh
        io_pin_config_out(self->config.pins.clk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
        io_pin_config_out(self->config.pins.sh_ld, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
        // maintain active_high, qh can be one of two pins, one that inverts the bits or one that doesn't
        io_pin_config_in(self->config.pins.qh, IO_PIN_FUNC_GPIO, IO_PULL_NONE, self->config.pins.qh->active_high);

        if (self->config.pins.clk_inh != NULL) {
            // if clk_inh is not provided, then clk is always active and we need to ensure it is set properly during the loading process?
            io_pin_config_out(self->config.pins.clk_inh, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
        }

        if (self->config.pins.ser != NULL) {
            // if clk_inh is not provided, it should either be pulled low or configured from a parent snx4165?
            io_pin_config_out(self->config.pins.ser, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
        }
    } else if (self->mode == SNx4165_MODE_SPI) {
        // TODO: spi
        return CODE_UNIMPLEMENTED;
    } else if (self->mode == SNx4165_MODE_PIO) {
        // TODO: pio
        return CODE_UNIMPLEMENTED;
    } else {
        return CODE_ERROR;
    }
}

static void __snx4165_pins_load(snx4165_t *self) {
    // data is loaded into each input pin on sh_ld falling edge
    if (self->config.pins.clk_inh != NULL) {
        io_pin_set_active(self->config.pins.clk_inh, true);
    }

    io_pin_set_active(self->config.pins.clk, false);
    io_pin_set_active(self->config.pins.sh_ld, true);
    io_pin_set_active(self->config.pins.sh_ld, false);
}

static void __snx4165_pins_shift(snx4165_t *self) {
    io_pin_set_active(self->config.pins.clk, true);
    io_pin_set_active(self->config.pins.clk, false);

    if (self->config.pins.clk_inh != NULL) {
        io_pin_set_active(self->config.pins.clk_inh, false);
    }
}

static bool __snx4165_pins_read_bit(snx4165_t *self) {
    static bool b;
    io_pin_set_active(self->config.pins.clk, true);
    b = io_pin_get_active(self->config.pins.qh);
    io_pin_set_active(self->config.pins.clk, false);
    return b;
}

static void __snx4165_pins_read_bits(snx4165_t *self, byte_t *byte) {
    static bool bit;
    (*byte) = 0; // clear all bits so we can or in the new bits
    for (uint8_t i = 0; i < SNx4165_PIN_COUNT; i++) {
        bit = __snx4165_pins_read_bit(self);
        // bit order is read in reverse, from pin H->A. This is the default behavior of the 74165
        // therefore if the assumption is that pin A represents LSB, and pin H represents MSB,
        // to produce an LSB byte, we need to shift the bit to the left by 7-i, 
        // and for an MSB byte, we need to shift the bit to the right by i
        if (self->bit_order == BIT_ORDER_LSB) {
            (*byte) |= (bit << (7 - i));
        } else if (self->bit_order == BIT_ORDER_MSB) {
            (*byte) |= (bit << (i));
        } else {
            error(CODE_INVALID_PARAM, "invalid snx4165 bit order: %i", self->bit_order);
        }
    }
}

static code_t __snx4165_pins_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    validate(len > 0 && len <= self->chain_length);
    
    bool bit;
    __snx4165_pins_load(self);
    __snx4165_pins_shift(self);

    if (self->byte_order == BYTE_ORDER_LSB) {
        byte_t *byte = out_data;
        for (len_t l = 0; l < len; l++) {
            __snx4165_pins_read_bits(self, byte);
            byte++;
        }
    } else if (self->byte_order == BYTE_ORDER_MSB) {
        byte_t *byte = out_data + (len - 1);
        for (int l = len; l >= 0; l--) {
            __snx4165_pins_read_bits(self, byte);
            byte--;
        }
    } else {
        return error(CODE_INVALID_PARAM, "invalid snx4165 byte order: %i", self->byte_order);
    }

    io_pin_set_active(self->config.pins.clk, false);
    io_pin_set_active(self->config.pins.sh_ld, false);

    if (self->config.pins.clk_inh != NULL) {
        io_pin_set_active(self->config.pins.clk_inh, true);
    }

    return CODE_SUCCESS;
}

byte_t snx4165_read_byte(snx4165_t *self) {
    if (self->mode == SNx4165_MODE_PINS) {
        byte_t byte;
        __snx4165_pins_read(self, &byte, 1);
        return byte;
    } else if (self->mode == SNx4165_MODE_SPI) {
        error(CODE_UNIMPLEMENTED, "snx4165 SPI not implemented");
        return 0;
    } else if (self->mode == SNx4165_MODE_PIO) {
        error(CODE_UNIMPLEMENTED, "snx4165 PIO not implemented");
        return 0;
    } else {
        error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->mode);
        return 0;
    }
}

code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    if (self->mode == SNx4165_MODE_PINS) {
        return __snx4165_pins_read(self, out_data, len);
    } else if (self->mode == SNx4165_MODE_SPI) {
        return error(CODE_UNIMPLEMENTED, "snx4165 SPI not implemented");
    } else if (self->mode == SNx4165_MODE_PIO) {
        return error(CODE_UNIMPLEMENTED, "snx4165 PIO not implemented");
    } else {
        return error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->mode);
    }
}




//======== PIN_FUNCTIONS ========//
bool __snx4165_pin_get_value(io_pin_t *pin) {
    snx4165_t *self = (snx4165_t*)pin->parent;
    divmodu32_result_t divmod = divmodu32(pin->pin_num, SNx4165_PIN_COUNT);
    snx4165_read(self, __read_cache, divmod.quotient + 1);
    pin->last_value = (__read_cache[divmod.quotient] & (1 << divmod.remainder)) > 0;
    return pin->last_value;
}

void __snx4165_pin_set_value(io_pin_t *pin, bool value) {
    error(CODE_READ_ONLY, "snx4165 pin[%i] is read only", pin->pin_num);
}

io_dir_t __snx4165_pin_get_dir(io_pin_t *pin) {
    return IO_DIR_IN;
}

void __snx4165_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}

io_pin_function_t __snx4165_pin_get_func(io_pin_t *pin) {
    return IO_PIN_FUNC_GPIO;
}

void __snx4165_pin_set_func(io_pin_t *pin, io_pin_function_t func) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only and only usable as GPIO", pin->pin_num);
}

io_pull_t __snx4165_pin_get_pull(io_pin_t *pin) {
    return IO_PULL_NONE;
}

void __snx4165_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i has no pull resistors", pin->pin_num);
}

io_drive_t __snx4165_pin_get_drive(io_pin_t *pin) {
    return IO_DRIVE_DEFAULT;
}

void __snx4165_pin_set_drive(io_pin_t *pin, io_drive_t drive) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}

void __snx4165_pin_set_active(io_pin_t *pin, bool active) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}

io_pin_t *snx4165_create_pin(snx4165_t *self, pin_number_t pin_num, bool active_high) {
    io_pin_t *pin = io_pin_create(self, pin_num, active_high);
    snx4165_init_pin(self, pin, pin_num, active_high);
    return pin;
}

code_t snx4165_init_pin(snx4165_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    validate(pin != NULL);
    validate(pin_num < self->chain_length * SNx4165_PIN_COUNT);
    
    pin->pin_num = pin_num;
    pin->parent = self;
    pin->active_high = active_high;
    pin->board = NULL;
    // PROPS
    pin->value.get = __snx4165_pin_get_value;
    pin->value.set = __snx4165_pin_set_value;
    pin->dir.get = __snx4165_pin_get_dir;
    pin->dir.set = __snx4165_pin_set_dir;
    pin->func.get = __snx4165_pin_get_func;
    pin->func.set = __snx4165_pin_set_func;
    pin->pull.get = __snx4165_pin_get_pull;
    pin->pull.set = __snx4165_pin_set_pull;
    pin->drive.get = __snx4165_pin_get_drive;
    pin->drive.set = __snx4165_pin_set_drive;
    pin->is_active.get = io_pin_get_active;
    pin->is_active.set = __snx4165_pin_set_active;
    
    return CODE_SUCCESS;
}