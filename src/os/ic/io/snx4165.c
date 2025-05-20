#include "t3/ic/io/snx4165.h"
#include "t3/io/board.h"
#include "t3/core/log.h"
#include "t3/core/bin.h"


#if OS_CAPS(IC_SNx4165)

#define SNx4_DEBUG_READ 0
#define VALIDATE_PIN_SYNC 1

// TODO: safe to use a global buffer here? should just alloc per instance?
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
    self->wait_delay = config->wait_delay;
    self->invert_output = config->invert_output;
    self->snx4 = config->snx4;
    self->value_cache = config->value_cache;

    if (self->snx4 != NULL) {
        snx4_gpio_set_165(self->snx4, self);
    }

    return CODE_SUCCESS;
}

static code_t __snx4165_validate_pin_sync(snx4165_t *self) {
    byte_t pin_mask[self->chain_len];
    MEMSET(pin_mask, 0, sizeof(pin_mask));
    bool mismatch = false;
    divmodu32_result_t divmod;

    for (int i = 0; i < self->chain_len * SNx4_PIN_CNT; i++) {
        io_pin_t *pin = &self->snx4->gpio.pins[i];
        if (pin == NULL) {
            error(CODE_NULL_REF, "snx4165_sync_pin_values: pin %d is null", i);
            continue;
        }

        divmod = divmodu32(i, SNx4165_PIN_COUNT);

        bool snx4_value = (self->value_cache[divmod.quotient] & (1 << divmod.remainder)) > 0;
        // bool snx4_value = (self->value_cache[i / 8] & (1 << (i % 8))) > 0;

        // pin_mask[(self->chain_len - 1) - divmod.quotient] |= (snx4_value << divmod.remainder);
        pin_mask[divmod.quotient] |= (pin->last_read_value << divmod.remainder);
        
        if (pin->last_read_value != snx4_value) {
            mismatch = true;
            // error(CODE_INVALID_STATE, "snx4165_validate_pin_sync: pin[%d] value mismatch: %i != %i", i, pin->last_read_value, snx4_value);
            // pin->last_read_value = snx4_value;
        }
    }

    if (mismatch) {
        // this is for testing purposes only, PRINTB has a global buffer that is reused, so if there
        // are multiple calls to it before the buffer is printed, it will overwrite the previous output
        char printb_buf2[PRINTB_BUF_SIZE];
        ibuf_t printb_ibuf2;
        ibuf_init(&printb_ibuf2, printb_buf2, PRINTB_BUF_SIZE, DATATYPE_CHAR, false);
        
        return error(CODE_INVALID_STATE, "snx4165_validate_pin_sync: pins:%s != snx4:%s", 
            PRINTB(pin_mask, (self->chain_len * SNx4_PIN_CNT), .print_byte_order = self->byte_order, .print_byte_order = self->bit_order),
            PRINTB(self->value_cache, (self->chain_len * SNx4_PIN_CNT), .buf = &printb_ibuf2, .print_byte_order = self->byte_order, .print_byte_order = self->bit_order));
    } else {
        return CODE_SUCCESS;
    }
}

static code_t __snx4165_sync_pin_values(snx4165_t *self, byte_t *data_buf) {
    if (self->snx4 != NULL) {
        validatec(data_buf != NULL, CODE_NULL_REF);

        divmodu32_result_t divmod;
        uint8_t error_count = 0;

        // once we reach here, the data_buf should contain the bytes/bits in the expected default order:
        // - byte_order: first IC in the chain is byte 0, second IC is byte 1, etc.
        // - bit_order: bits order is reversed to be LSB first, so bit 0 corresponds to pin A, bit 1 to pin B, etc.
        for (int ibyte = 0; ibyte < self->chain_len; ibyte++) {
            for (int ibit = 0; ibit < SNx4_PIN_CNT; ibit++) {
                // TODO: need to sort out these bit/byte order checks throughout these
                // snx4 functions and make sure they are consistent with the config and working
                inst_num_t bit_num = (SNx4_PIN_CNT * ibyte) + ibit;

                io_pin_t *pin = &self->snx4->gpio.pins[bit_num];
                if (pin == NULL) {
                    error(CODE_NULL_REF, "snx4165_sync_pin_values: pin %d is null", bit_num);
                    error_count++;
                    continue;
                }
        
                divmod = divmodu32(bit_num, SNx4165_PIN_COUNT);
                pin->last_read_value = (data_buf[divmod.quotient] & (1 << divmod.remainder)) > 0;
            }
        }

        // // bytes are read in MSB first, but bits are read in LSB first,
        // // so we need to reverse the bits in each byte if the bit order is MSB
        // for (int ibyte = 0; ibyte < self->chain_len; ibyte++) {
        //     for (int ibit = SNx4_PIN_CNT - 1; ibit >= 0; ibit--) {
        //         // TODO: need to sort out these bit/byte order checks throughout these
        //         // snx4 functions and make sure they are consistent with the config and working
        //         inst_num_t pin_num = (SNx4_PIN_CNT * self->chain_len) - ((SNx4_PIN_CNT * ibyte) + ibit);
        //         inst_num_t bit_num = (SNx4_PIN_CNT * ibyte) + (ibit - (SNx4_PIN_CNT - 1));

        //         io_pin_t *pin = &self->snx4->gpio.pins[pin_num];
        //         if (pin == NULL) {
        //             error(CODE_NULL_REF, "snx4165_sync_pin_values: pin %d is null", pin_num);
        //             error_count++;
        //             continue;
        //         }
        
        //         divmod = divmodu32(bit_num, SNx4165_PIN_COUNT);
        //         pin->last_read_value = (data_buf[divmod.quotient] & (1 << divmod.remainder)) > 0;
        //     }
        // }

#if VALIDATE_PIN_SYNC
        __snx4165_validate_pin_sync(self);
#endif

        // for (int i = 0; i < self->chain_len * SNx4_PIN_CNT; i++) {
        //     io_pin_t *pin = &self->snx4->gpio.pins[i];
        //     if (pin == NULL) {
        //         error(CODE_NULL_REF, "snx4165_sync_pin_values: pin %d is null", i);
        //         error_count++;
        //         continue;
        //     }
    
        //     divmod = divmodu32(i, SNx4165_PIN_COUNT);
        //     pin->last_read_value = (data_buf[divmod.quotient] & (1 << divmod.remainder)) > 0;
        // }

        if (error_count == self->snx4->gpio.pin_cnt) {
            return error(CODE_NULL_REF, "snx4165_sync_pin_values: all pins are null");
        } else if (error_count > 0) {
            return error(CODE_PARTIAL_SUCCESS, "snx4165_sync_pin_values: %d pins were null", error_count);
        } else {
            return  CODE_SUCCESS;
        }
    } else {
        return CODE_UNHANDLED;
    }
}

static code_t __snx4165_arrange_output(snx4165_t *self, byte_t *data_buf, snx4_chain_len_t len) {
    // the bits shift in from H-A, so depending on how inputs are wired up to it may end up
    // appearing in MSB or LSB... user must be aware and configure bit/byte order accordingly
    validatec(data_buf != NULL, CODE_NULL_REF);

    return CODE_SUCCESS;

    // TODO: revisit this, need to establish an expected, default bit/byte order
    // and then possibly rearrange from there based on settings
    
    // if (self->bit_order == BIT_ORDER_MSB || self->byte_order == BYTE_ORDER_MSB) {
    //     byte_t tmp_buf[len];
    //     MEMCPY(tmp_buf, data_buf, len);

    //     // reverse bits and/or bytes
    //     for (int i = 0; i < len; i++) {
    //         data_buf[self->byte_order == BYTE_ORDER_MSB ? (len - (i + 1)) : i] = 
    //             self->bit_order == BIT_ORDER_MSB ? reverse_bits8(tmp_buf[i]) : tmp_buf[i];
    //     }
    // }
    // return CODE_SUCCESS;
}

static code_t __snx4165_serial_read(snx4165_t *self, byte_t *data_buf, snx4_chain_len_t len) {
    if (len > self->chain_len) {
        warn("snx4165_read: requested len: %d is greater than configured chain_len %d. using configured chain_len", len, self->chain_len);
        len = self->chain_len;
    }

    validatec(data_buf != NULL, CODE_NULL_REF);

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
    self->interface.serial->read(self->interface.serial, data_buf, len);

    try_fail(__snx4165_arrange_output(self, data_buf, len));

    return CODE_SUCCESS;
}

static code_t __snx4165_gpio_load_pins(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    // iface->sh_ld->value.set(iface->sh_ld, true);

    // for (int i = 0; i < SNx4_PIN_CNT; i++) {
    //     __snx4165_gpio_pulse_clk(self);
    // }

    iface->clk->value.set(iface->clk, true);
    // data is loaded into each input pin on sh_ld falling edge
    // if (iface->clk_inh != NULL) {
    //     iface->clk_inh->value.set(iface->clk_inh, true);
    //     // io_pin_set_active(iface->clk_inh, true);
    // }

    // io_pin_set_active(iface->clk, false);
    iface->sh_ld->value.set(iface->sh_ld, false);
    wait_ticks(self->wait_delay);
    iface->sh_ld->value.set(iface->sh_ld, true);
    wait_ticks(self->wait_delay);
    // sleep_us(2);
    // io_pin_set_active(iface->sh_ld, true);
    // sleep_us(1);
    // io_pin_set_active(iface->sh_ld, false);
    // sleep_us(1);
    return CODE_SUCCESS;
}

static void __snx4165_gpio_pulse_clk(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    iface->clk->value.set(iface->clk, false);
    wait_ticks(self->wait_delay);
    iface->clk->value.set(iface->clk, true);
    wait_ticks(self->wait_delay);
    // sleep_us(2);
    // iface->clk->value.set(iface->clk, false);
    // sleep_us(2);
}

static code_t __snx4165_gpio_shift_pins(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    // if (iface->clk_inh != NULL) {
    //     iface->clk_inh->value.set(iface->clk_inh, false);
    //     // io_pin_set_active(iface->clk_inh, false);
    //     // sleep_us(1);
    // }

    // io_pin_set_active(iface->clk, true);
    // sleep_us(1);
    // io_pin_set_active(iface->clk, false);

    
    return CODE_SUCCESS;
}

static bool __snx4165_gpio_read_bit(snx4165_t *self) {
    snx4165_gpio_interface_t *iface = (snx4165_gpio_interface_t*)self->interface.gpio;

    static bool b;
    b = iface->qh->value.get(iface->qh);
    __snx4165_gpio_pulse_clk(self);

    // sleep_us(1);
    // io_pin_set_active(iface->clk, true);
    // sleep_us(1);
    // io_pin_set_active(iface->clk, false); 
    // sleep_us(1);

    return b;
}

static code_t __snx4165_custom_read(snx4165_t *self, snx4165_interface_t *iface, byte_t *data_buf, snx4_chain_len_t len) {
    validatec(data_buf != NULL, CODE_NULL_REF);

    // ensure the data buffer is 0'd out so we can simply OR the bits into it
    MEMSET(data_buf, 0, len);
    
    iface->load_pins(self);
    iface->shift_pins(self);
    bool bit;

    // each snx4165 produces 8-bits of output, so each one is effectively a byte.
    // when chained together, the first snx4165 in the chain produces the first byte,
    // so we read them in ascending order
    int i = 0;
    // for (int ibyte = 0; ibyte < len; ibyte++) {
    for (int ibyte = len - 1; ibyte >= 0; ibyte--) {
        data_buf[ibyte] = 0;
        // bits are read back from pin H - A, so we need to read them in reverse order
        // for them to end up in the 'expected' order in the byte. from there, they can be
        // rearranged based on the bit/byte order settings
        for (int ibit = SNx4_PIN_CNT - 1; ibit >= 0; ibit--) {
        // for (int ibit = 0; ibit < BITS_PER_BYTE; ibit++) {
            bit = iface->read_bit(self);
            // if invert_output is true, we need to invert the bit read
            if (self->invert_output) {
                bit = !bit;
            }
            data_buf[ibyte] |= bit << ibit;
#if SNx4_DEBUG_READ
            debug("snx4165_read[%d]: %d:%d", i, (ibyte * SNx4165_PIN_COUNT) + ibit, bit);
            // debug("snx4165: %i:%i", (l * SNx4_PIN_CNT) + i, b);
#endif

            i++;
        }
    }

//     for (int i = 0; i < len; i++) {
//         data_buf[i] = 0;
//         for (int j = 0; j < SNx4_PIN_CNT; j++) {
//             bit = iface->read_bit(self);
//             // if invert_output is true, we need to invert the bit read
//             if (self->invert_output) {
//                 bit = !bit;
//             }
//             data_buf[i] |= bit << j;
// #if SNx4_DEBUG_READ
//     debug("snx4165: %i:%i", (i * SNx4165_PIN_COUNT) + j, bit);
//     // debug("snx4165: %i:%i", (l * SNx4_PIN_CNT) + i, b);
// #endif
//         }
//     }

    try_fail(__snx4165_arrange_output(self, data_buf, len));

    if (iface->end_read != NULL) {
        return iface->end_read(self);
    }

    if (self->interface.mode == SNx4165_INTERFACE_MODE_GPIO) {
        // ensure all pins are reset to default state
        __snx4165_gpio_pulse_clk(self);
        self->interface.gpio->sh_ld->value.set(self->interface.gpio->clk, true);
        self->interface.gpio->clk->value.set(self->interface.gpio->clk, true);
        // if (self->interface.gpio->clk_inh != NULL) {
        //     self->interface.gpio->clk_inh->value.set(self->interface.gpio->clk_inh, true);
        // }
    }
    
    return CODE_SUCCESS;
}

code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    // TODO: add a lock/mutex to prevent multiple threads from reading at the same time?
    code_t result = CODE_SUCCESS;

    byte_t *data_buf = self->value_cache != NULL ? self->value_cache : out_data;
    if (data_buf == NULL) {
        return error(CODE_INVALID_ARGS, "snx4165_read: no data buffer provided");
    }

    if (self->interface.mode == SNx4165_INTERFACE_MODE_SERIAL) {
        result = __snx4165_serial_read(self, data_buf, len);
    } else if (self->interface.mode == SNx4165_INTERFACE_MODE_GPIO) {
        result = __snx4165_custom_read(self, &self->interface.gpio->base, data_buf, len);
    } else if (self->interface.mode == SNx4165_INTERFACE_MODE_CUSTOM) {
        result = __snx4165_custom_read(self, self->interface.custom, data_buf, len);
    } else {
        return error(CODE_UNIMPLEMENTED, "unknown snx4165 mode: %i", self->interface.mode);
    }

    if (!FAILURE) {
        if (self->value_cache != NULL && out_data != NULL && out_data != self->value_cache) {
            MEMCPY(out_data, self->value_cache, len);
        }

        // for (int i = 0; i < SNx4_PIN_CNT; i++) {
        //     __snx4165_gpio_pulse_clk(self);
        // }
        
        __snx4165_sync_pin_values(self, data_buf);
    }

    return result;
}

byte_t snx4165_read_byte(snx4165_t *self) {
    byte_t byte;
    snx4165_read(self, &byte, 1);
    return byte;
}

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
        io_pin_config_out(self->clk_inh, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }

    interfaces->gpio = self;
    interfaces->mode = SNx4165_INTERFACE_MODE_GPIO;
    
    return CODE_SUCCESS;
}




//======== PIN_FUNCTIONS ========//
bool __snx4165_pin_get_value(io_pin_t *pin) {
    snx4_gpio_t *snx4 = (snx4_gpio_t*)pin->gpio->parent;
    snx4165_t *self = snx4->snx4165;
    ptr_t data_buf = self->value_cache == NULL ? __read_cache : self->value_cache;
    divmodu32_result_t divmod = divmodu32(pin->pin_num, SNx4165_PIN_COUNT);
    if_try(snx4165_read(self, data_buf, divmod.quotient + 1)) {
        pin->last_read_value = (((byte_t *)data_buf)[divmod.quotient] & (1 << divmod.remainder)) > 0;
    } else {
        error(CODE_IO_ERROR, "snx4165 pin[%i] read error", pin->pin_num);
    }
    return pin->last_read_value;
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