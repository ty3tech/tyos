#include "t3/ic/io/snx4165.h"
#include "t3/io/board.h"
#include "t3/log.h"


static byte_t __read_cache[SNx4165_MAX_CHAIN_LEN];


code_t snx4165_init(snx4165_t *self, snx4165_mode_t mode, snx4_chain_len_t chain_length, snx4165_config_t config) {
    self->mode = mode;
    self->bit_order = SYS_CFG(BIT_ORDER);
    self->byte_order = SYS_CFG(BYTE_ORDER);
    self->chain_length = chain_length;
    self->config = config;
    self->snx4 = NULL;

    if (self->mode == SNx4165_MODE_PINS) {
        // retain active_high setting for clk since it can vary between clk, and clk_inh?
        io_pin_config_out(self->config.pins.clk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
        io_pin_config_out(self->config.pins.sh_ld, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
        
        // qh can be one of two pins, one that inverts the bits or one that doesn't
        io_pin_config_in(self->config.pins.qh, IO_PIN_FUNC_GPIO, IO_PULL_NONE, !config.pins.invert_qh);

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

static void __snx4165_pulse_clock(snx4165_t *self) {
    io_pin_set_active(self->config.pins.clk, true);
    io_pin_set_active(self->config.pins.clk, false);
}

static void __snx4165_pins_load(snx4165_t *self) {
    // data is loaded into each input pin on sh_ld falling edge
    io_pin_set_active(self->config.pins.clk, false);

    if (self->config.pins.clk_inh != NULL) {
        io_pin_set_active(self->config.pins.clk_inh, true);
    }

    __snx4165_pulse_clock(self);

    io_pin_set_active(self->config.pins.sh_ld, true);
    __snx4165_pulse_clock(self);
    io_pin_set_active(self->config.pins.sh_ld, false);
}

static void __snx4165_pins_shift(snx4165_t *self) {
    io_pin_set_active(self->config.pins.clk, true);
    io_pin_set_active(self->config.pins.clk, false);

    if (self->config.pins.clk_inh != NULL) {
        io_pin_set_active(self->config.pins.clk_inh, false);
    }
    
    __snx4165_pulse_clock(self);
}

static bool __snx4165_pins_read_bit(snx4165_t *self) {
    static bool b;
    io_pin_set_active(self->config.pins.clk, true);
    b = io_pin_get_active(self->config.pins.qh);
    io_pin_set_active(self->config.pins.clk, false);
    return b;
}

static void __snx4165_pins_read_bits(snx4165_t *self, byte_t *byte, len_t l) {
    static bool bit;
    (*byte) = 0; // clear all bits so we can or in the new bits
    for (uint8_t i = 0; i < SNx4165_PIN_COUNT; i++) {
        bit = __snx4165_pins_read_bit(self);
        // bit order is read in reverse, from pin H->A. This is the default behavior of the 74165
        // therefore if the assumption is that pin A represents LSB, and pin H represents MSB,
        // to produce an LSB byte, we need to shift the bit to the left by 7-i, 
        // and for an MSB byte, we need to shift the bit to the right by i
        if (self->bit_order == SYS_CFG(BIT_ORDER)) {
            (*byte) |= (bit << (i));
        } else {
            (*byte) |= (bit << (7 - i));
        }
        debug("snx4165: %i:%i", (l * SNx4_PIN_CNT) + i, bit);
    }
}

static code_t __snx4165_pins_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    validate(len > 0 && len <= self->chain_length);
    
    bool bit;
    __snx4165_pins_load(self);
    __snx4165_pins_shift(self);

    if (self->byte_order == SYS_CFG(BYTE_ORDER)) {
        byte_t *byte = (byte_t *)out_data;
        for (len_t l = 0; l < len; l++) {
            __snx4165_pins_read_bits(self, byte, l);
            byte++;
        }
    } else {
        byte_t *byte = out_data + (len - 1);
        for (int l = len - 1; l >= 0; l--) {
            __snx4165_pins_read_bits(self, byte, l);
            byte--;
        }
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
    snx4_gpio_t *snx4 = (snx4_gpio_t*)pin->gpio->parent;
    snx4165_t *self = snx4->snx4165;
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

void __snx4165_pin_set_active(io_pin_t *pin, bool active) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}

io_pin_t *snx4165_pin_create(snx4165_t *self, pin_number_t pin_num, bool active_high) {
    io_pin_t *pin = io_pin_create(self, pin_num, active_high);
    snx4165_pin_init(self, pin, pin_num, active_high);
    return pin;
}

code_t snx4165_pin_init(snx4165_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    validate(pin != NULL);
    validate(pin_num < self->chain_length * SNx4165_PIN_COUNT);

    // if gpio is already set, we're initializing a gpio parented pin and the base has already been initialized
    if (pin->gpio == NULL) {
        // otherwise these are standalone pins and we need to initialize the gpio
        snx4_pin_init(pin, pin_num, active_high);
        pin->dir.get = pin->dir.get == NULL ? __snx4165_pin_get_dir : pin->dir.get;
        pin->dir.set = pin->dir.set == NULL ? __snx4165_pin_set_dir : pin->dir.set;

        if (self->snx4 == NULL) {
            error(CODE_NULL_REF, "pin->gpio is already set but snx4165->snx4 is NULL");
        }
    }
    if (self->snx4 == NULL) {
        self->snx4 = snx4_gpio_create(pin->gpio, self, NULL, pin);
    }

    pin->gpio = &self->snx4->gpio;

    // PROPS
    pin->value.get = __snx4165_pin_get_value;
    pin->value.set = pin->value.set == NULL ? __snx4165_pin_set_value : pin->value.set;
    
    return CODE_SUCCESS;
}