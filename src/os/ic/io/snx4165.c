#include "t3/ic/io/snx4165.h"
#include "t3/io/board.h"
#include "t3/core/log.h"


#if OS_CAPS(IC_SNx4165)


static byte_t __read_cache[SNx4165_MAX_CHAIN_LEN];


code_t snx4165_init(snx4165_t *self, snx4165_interfaces_t *interface, snx4165_config_t *config) {
    validate(self != NULL);
    validate(interface != NULL);
    validate(interface->mode != SNx4165_INTERFACE_MODE_UNKNOWN);
    // interfaces are a union, so if one is set none should be null
    validate(interface->custom != NULL);
    
    if (config == NULL) {
        config = &SNx4165_CONFIG();
    }
    self->bit_order = config->bit_order;
    self->byte_order = config->byte_order;
    self->chain_len = config->chain_len;
    self->interface = *interface;
    self->invert_output = config->invert_output;
    self->snx4 = config->snx4;

    if (self->snx4 != NULL) {
        snx4_gpio_set_165(self->snx4, self);
    }

    // if (self->mode == SNx4165_MODE_PINS) {
    //     // retain active_high setting for clk since it can vary between clk, and clk_inh?
    //     io_pin_config_out(self->config.pins.clk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    //     io_pin_config_out(self->config.pins.sh_ld, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
        
    //     // qh can be one of two pins, one that inverts the bits or one that doesn't
    //     io_pin_config_in(self->config.pins.qh, IO_PIN_FUNC_GPIO, IO_PULL_NONE, !config.pins.invert_qh);

    //     if (self->config.pins.clk_inh != NULL) {
    //         // if clk_inh is not provided, then clk is always active and we need to ensure it is set properly during the loading process?
    //         io_pin_config_out(self->config.pins.clk_inh, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
    //     }

    //     if (self->config.pins.ser != NULL) {
    //         // if clk_inh is not provided, it should either be pulled low or configured from a parent snx4165?
    //         io_pin_config_out(self->config.pins.ser, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    //     }
    // } else if (self->mode == SNx4165_MODE_SPI) {
    //     // TODO: spi
    //     return CODE_UNIMPLEMENTED;
    // } else if (self->mode == SNx4165_MODE_PIO) {
    //     // TODO: pio
    //     return CODE_UNIMPLEMENTED;
    // } else {
    //     return CODE_ERROR;
    // }

    return CODE_SUCCESS;
}

static code_t __snx4165_arrange_output(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    // the bits shift in from H-A, so depending on how inputs are wired up to it may end up
    // appearing in MSB or LSB... user must be aware and configure bit/byte order accordingly
    if (self->bit_order == BIT_ORDER_MSB || self->byte_order == BYTE_ORDER_MSB) {
        byte_t buf[len];
        memcpy(buf, out_data, len);

        // reverse bits and/or bytes
        for (int i = 0; i < len; i++) {
            ((byte_t*)out_data)[self->byte_order == BYTE_ORDER_MSB ? (len - (i + 1)) : i] = 
                self->bit_order == BIT_ORDER_MSB ? reverse_bits8(buf[i]) : buf[i];
        }
    }
    return CODE_SUCCESS;
}

static code_t __snx4165_serial_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    if (len > self->chain_len) {
        warn("snx4165_read: requested len: %d is greater than configured chain_len %d. using configured chain_len", len, self->chain_len);
        len = self->chain_len;
    }

    // set clk_inh high to set parallel load mode
    self->interface.serial->select(self->interface.serial, false);
    byte_t buf[1];
    buf[0] = 0;
    // set sh/ld low to load serial bits (is overkill, only need to set pin low not write entire byte)
    self->interface.serial->write(self->interface.serial, buf, 1);
    buf[0] = 1;
    // set sh/ld high again to enable shift mode (is overkill, only need to set pin high not write entire byte)
    self->interface.serial->write(self->interface.serial, buf, 1);
    // set sh/ld low to begin shifting in bits
    self->interface.serial->select(self->interface.serial, true);
    // read in parallel bits one byte at a time up to the length of the chain
    self->interface.serial->read(self->interface.serial, out_data, len);

    return __snx4165_arrange_output(self, out_data, len);
}


static code_t __snx4165_gpio_load_pins(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    iface->clk->value.set(iface->clk, true);
    // data is loaded into each input pin on sh_ld falling edge
    if (iface->clk_inh != NULL) {
        iface->clk_inh->value.set(iface->clk_inh, true);
        // io_pin_set_active(iface->clk_inh, true);
    }

    // io_pin_set_active(iface->clk, false);
    iface->sh_ld->value.set(iface->sh_ld, false);
    iface->sh_ld->value.set(iface->sh_ld, true);
    // io_pin_set_active(iface->sh_ld, true);
    // sleep_us(1);
    // io_pin_set_active(iface->sh_ld, false);
    // sleep_us(1);
    return CODE_SUCCESS;
}

static code_t __snx4165_gpio_shift_pins(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    if (iface->clk_inh != NULL) {
        iface->clk_inh->value.set(iface->clk_inh, false);
        // io_pin_set_active(iface->clk_inh, false);
        // sleep_us(1);
    }

    // io_pin_set_active(iface->clk, true);
    // sleep_us(1);
    // io_pin_set_active(iface->clk, false);

    
    return CODE_SUCCESS;
}

static bool __snx4165_gpio_read_bit(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    static bool b;
    iface->clk->value.set(iface->clk, true);
    // io_pin_set_active(iface->clk, true);
    // sleep_us(1);
    b = iface->qh->value.get(iface->qh);
    iface->clk->value.set(iface->clk, false);
    // io_pin_set_active(iface->clk, false); 
    // sleep_us(1);

    return b;
}

static code_t __snx4165_custom_read(snx4165_t *self, snx4165_interface_t *iface, void *out_data, snx4_chain_len_t len) {
    iface->load_pins(self);
    iface->shift_pins(self);
    bool bit;
    for (int i = 0; i < len; i++) {
        ((byte_t*)out_data)[i] = 0;
        for (int j = 0; j < SNx4_PIN_CNT; j++) {
            bit = iface->read_bit(self);
            // if invert_output is true, we need to invert the bit read
            if (self->invert_output) {
                bit = !bit;
            }
            ((byte_t*)out_data)[i] |= bit << j;
#if SNx4_DEBUG_READ
    debug("snx4165: %i:%i", (i * SNx4165_PIN_COUNT) + j, bit);
    // debug("snx4165: %i:%i", (l * SNx4_PIN_CNT) + i, b);
#endif
        }
    }
    return __snx4165_arrange_output(self, out_data, len);
}

code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    if (self->interface.mode == SNx4165_INTERFACE_MODE_SERIAL) {
        return __snx4165_serial_read(self, out_data, len);
    } else if (self->interface.mode == SNx4165_INTERFACE_MODE_GPIO) {
        return __snx4165_custom_read(self, &self->interface.gpio->base, out_data, len);
    } else if (self->interface.mode == SNx4165_INTERFACE_MODE_CUSTOM) {
        return __snx4165_custom_read(self, self->interface.custom, out_data, len);
    } else {
        return error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->interface.mode);
    }
}

byte_t snx4165_read_byte(snx4165_t *self) {
    byte_t byte;
    snx4165_read(self, &byte, 1);
    return byte;
}

// static void __snx4165_pins_load(snx4165_t *self) {
//     // data is loaded into each input pin on sh_ld falling edge

//     if (self->config.pins.clk_inh != NULL) {
//         io_pin_set_active(self->config.pins.clk_inh, true);
//     }

//     io_pin_set_active(self->config.pins.clk, false);
//     io_pin_set_active(self->config.pins.sh_ld, true);
//     io_pin_set_active(self->config.pins.sh_ld, false);
// }

// static void __snx4165_pins_shift(snx4165_t *self) {
//     io_pin_set_active(self->config.pins.clk, true);
//     io_pin_set_active(self->config.pins.clk, false);

//     if (self->config.pins.clk_inh != NULL) {
//         io_pin_set_active(self->config.pins.clk_inh, false);
//     }
// }

// static bool __snx4165_pins_read_bit(snx4165_t *self) {
//     static bool b;
//     io_pin_set_active(self->config.pins.clk, true);
//     b = io_pin_get_active(self->config.pins.qh);
//     io_pin_set_active(self->config.pins.clk, false); 
//     return b;
// }

// static void __snx4165_pins_read_bits(snx4165_t *self, byte_t *byte, len_t l) {
//     static bool bit;
//     (*byte) = 0; // clear all bits so we can or in the new bits
//     for (uint8_t i = 0; i < SNx4165_PIN_COUNT; i++) {
//         bit = __snx4165_pins_read_bit(self);
//         /**** READ THIS BEFORE THINKING THE BIT/READ ORDER IS BACKWARDS!! ****/
//         // bit order is read in reverse, from pin H->A. This is the default behavior of the 74165
//         // therefore if the assumption is that pin A represents LSB, and pin H represents MSB,
//         // to produce an LSB byte, we need to shift the bit to the left by 7-i, 
//         // and for an MSB byte, we need to shift the bit to the right by i
//         /**** READ THIS BEFORE THINKING THE BIT/READ ORDER IS BACKWARDS!! ****/
//         if (self->bit_order == CFG_SYS_BIT_ORDER) {
//             (*byte) |= (bit << (i));
//         } else {
//             (*byte) |= (bit << (7 - i));
//         }
// #ifdef SNx4_DEBUG_READ
//         debug("snx4165: %i:%i", (l * SNx4_PIN_CNT) + i, bit);
// #endif
//     }
// }

// static code_t __snx4165_pins_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
//     validate(len > 0 && len <= self->chain_len);
    
//     bool bit;
//     __snx4165_pins_load(self);
//     __snx4165_pins_shift(self);

//     if (self->byte_order != CFG_SYS_BYTE_ORDER) {
//         byte_t *byte = (byte_t *)out_data;
//         for (len_t l = 0; l < len; l++) {
//             __snx4165_pins_read_bits(self, byte, l);
//             byte++;
//         }
//     } else {
//         byte_t *byte = out_data + (len - 1);
//         for (int l = len - 1; l >= 0; l--) {
//             __snx4165_pins_read_bits(self, byte, l);
//             byte--;
//         }
//     }

//     io_pin_set_active(self->config.pins.clk, false);
//     io_pin_set_active(self->config.pins.sh_ld, false);

//     if (self->config.pins.clk_inh != NULL) {
//         io_pin_set_active(self->config.pins.clk_inh, true);
//     }

//     return CODE_SUCCESS;
// }

// byte_t snx4165_read_byte(snx4165_t *self) {
//     if (self->mode == SNx4165_MODE_PINS) {
//         byte_t byte;
//         __snx4165_pins_read(self, &byte, 1);
//         return byte;
//     } else if (self->mode == SNx4165_MODE_SPI) {
//         error(CODE_UNIMPLEMENTED, "snx4165 SPI not implemented");
//         return 0;
//     } else if (self->mode == SNx4165_MODE_PIO) {
//         error(CODE_UNIMPLEMENTED, "snx4165 PIO not implemented");
//         return 0;
//     } else {
//         error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->mode);
//         return 0;
//     }
// }

// code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
//     if (self->mode == SNx4165_MODE_PINS) {
//         return __snx4165_pins_read(self, out_data, len);
//     } else if (self->mode == SNx4165_MODE_SPI) {
//         return error(CODE_UNIMPLEMENTED, "snx4165 SPI not implemented");
//     } else if (self->mode == SNx4165_MODE_PIO) {
//         return error(CODE_UNIMPLEMENTED, "snx4165 PIO not implemented");
//     } else {
//         return error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->mode);
//     }
// }





// TODO: there is no reason to provide ser pin, it must be wired to the QH of another snx4165
// and the clk_inh pin is supposedly optional, so we can just use clk for the clocking and save a pin
code_t snx4165_gpio_interface_init(snx4165_gpio_interface_t *self, snx4165_interfaces_t *interfaces,
    io_pin_t *clk, io_pin_t *sh_ld, io_pin_t *qh, io_pin_t *clk_inh) {
    validate(interfaces != NULL);
    validate(self != NULL);
    validate(clk != NULL);
    validate(sh_ld != NULL);
    validate(qh != NULL);

    self->clk = clk;
    self->clk_inh = clk_inh;
    self->sh_ld = sh_ld;
    self->qh = qh;
    self->base.impl = self;
    self->base.load_pins = &__snx4165_gpio_load_pins;
    self->base.shift_pins = &__snx4165_gpio_shift_pins;
    self->base.read_bit = &__snx4165_gpio_read_bit;

    io_pin_config_out(self->clk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(self->sh_ld, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
    
    // qh can be one of two pins, one that inverts the bits or one that doesn't
    io_pin_config_in(self->qh, IO_PIN_FUNC_GPIO, IO_PULL_NONE, true);

    if (self->clk_inh != NULL) {
        // if clk_inh is not provided, then clk is always active and we need to ensure it is set properly during the loading process?
        io_pin_config_out(self->clk_inh, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
    }

    interfaces->gpio = self;
    interfaces->mode = SNx4165_INTERFACE_MODE_GPIO;
    
    return CODE_SUCCESS;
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
    validate(pin_num < self->chain_len * SNx4165_PIN_COUNT);

    // if gpio is already set, we're initializing a gpio parented pin and the base has already been initialized
    if (pin->gpio == NULL) {
        // otherwise these are standalone pins and we need to initialize the gpio
        snx4_pin_init(NULL, pin, pin_num, active_high);
        pin->dir.get = pin->dir.get == NULL ? __snx4165_pin_get_dir : pin->dir.get;
        pin->dir.set = pin->dir.set == NULL ? __snx4165_pin_set_dir : pin->dir.set;

        if (self->snx4 == NULL) {
            warn("snx4165_pin_init: pin->gpio is already set but snx4165->snx4 is NULL");
            // TODO: should we automatically assign the gpio_ctrl and assume it is an snx4_gpio?
            // self->snx4 = (snx4_gpio_t *)pin->gpio->parent;
        }
    }
    // if (self->snx4 == NULL) {
    //     self->snx4 = snx4_gpio_create(pin->gpio, self, NULL, pin);
    // }

    // pin->gpio = &self->snx4->gpio;

    // PROPS
    pin->value.get = __snx4165_pin_get_value;
    pin->value.set = pin->value.set == NULL ? __snx4165_pin_set_value : pin->value.set;
    
    return CODE_SUCCESS;
}


#endif