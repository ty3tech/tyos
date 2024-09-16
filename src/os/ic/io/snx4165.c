#include "t3/ic/io/snx4165.h"
#include "t3/io/board.h"
#include "t3/log.h"


code_t snx4165_init(snx4165_t *self, snx4165_mode_t mode, len_t chain_length, snx4165_config_t config) {
    self->mode = mode;
    self->bit_order = BIT_ORDER_LSB;
    self->chain_length = chain_length;
    self->config = config;
    self->data = (byte_t*)mem.alloc0(sizeof(byte_t) * chain_length);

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

static code_t __snx4165_pins_read(snx4165_t *self, void *out_data, len_t len) {
    validate(len > 0 && len <= self->chain_length);
    
    bool bit;
    byte_t *byte = out_data;
    __snx4165_pins_load(self);
    __snx4165_pins_shift(self);

    for (len_t l = 0; l < len; l++) {
        (*byte) = 0; // clear all bits so we can or in the new bits

        for (uint8_t i = 0; i < 8; i++) {
            bit = __snx4165_pins_read_bit(self);
            // bit order is read in reverse, from pin H->A. This is the default behavior of the 74165
            // therefore if the assumption is that pin A represents LSB, and pin H represents MSB,
            // to produce an LSB byte, we need to shift the bit to the left by 7-i, 
            // and for an MSB byte, we need to shift the bit to the right by i
            if (self->bit_order == BIT_ORDER_LSB) {
                (*byte) |= (bit << (7 - i));
            } else {
                (*byte) |= (bit << (i));
            }
        }

        byte += 1;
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

code_t snx4165_read(snx4165_t *self, void *out_data, len_t len) {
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
// bool __snx4165_pin_get_value(io_pin_t *pin) {
//     sn74595_t *self = (sn74595_t*)pin->parent;
//     uint8_t byte_pos = pin->pin_num / sn74595_PIN_COUNT;
//     uint8_t byte_pin = pin->pin_num % sn74595_PIN_COUNT;
//     return (self->data[byte_pos] & (1 << byte_pin)) == (1 << byte_pin);
// }

// void __snx4165_pin_set_value(io_pin_t *pin, bool value) {
//     sn74595_t *self = (sn74595_t*)pin->parent;
//     uint8_t byte_pos = pin->pin_num / sn74595_PIN_COUNT;
//     uint8_t byte_pin = pin->pin_num % sn74595_PIN_COUNT;
//     uint8_t data = self->data[byte_pos];
//     if (value) {
//         data |= 1 << byte_pin;
//     } else {
//         data &= ~(1 << byte_pin);
//     }
//     if (self->pin_auto_update) {
//         sn74595_write_byte_blocking(self, data);
//     }
// }

// code_t __pin_output_mode(io_pin_t *self, bool active_high, bool init_value) {
//     // stub to satisfy interface, can only be output mode
//     error(CODE_INVALID_ACTION, "snx4165 pin[%i] can only be input", self->pin_num);
//     self->active_high = active_high;
//     self->value.set(self, init_value);
//     return self;
// }

// io_pin_t *__pin_input_mode(io_pin_t *self, bool active_high, io_pull_t pull) {
//     return self;
// }

// io_pin_t *sn74595_get_pin(snx4165_t *self, pin_number_t pin_num, bool active_high) {
//     io_pin_t *pin = io_pin_create(self, pin_num, active_high);
//     pin->value.get = &__sn74595_pin_get_value;
//     pin->value.set = &__sn74595_pin_set_value;
//     pin->output_mode = &__pin_output_mode;
//     pin->input_mode = &__pin_input_mode;
//     return pin;
// }