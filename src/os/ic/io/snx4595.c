// https://github.com/abc123me/driver-74hc595
// https://github.com/admantium-sg/rp2040-pico-shift-register-74HC595/blob/main/src/rp2040_shift_register.c


#include "t3/ic/io/snx4595.h"
#include "t3/core/log.h"


#if OS_CAPS(IC_SNx4595)

#if HAL_CAPS(PIO)
/**** PIO FUNCTIONS */
// https://github.com/Gerhard-Vienna/PICO-PIO-74HC595/blob/main/CMakeLists.txt
#include "snx4595.pio.h"
#endif


/**** CHIP FUNCTIONS */
static void __snx4595_clock(snx4595_t *self){
#if HAL_CAPS(GPIO)
    if (self->mode == SNx4595_MODE_PINS) {
        io_pin_t *clk = NULL;
        if (self->config.pins.rclk != NULL && self->config.pins.srclk != NULL) {
            // separate register and storage clocks
            clk = self->config.pins.srclk;
        } else {
            // clks are tied together srclk is always one pulse ahead of rclk
            // this means we need an extra clk pulse here 
            clk = self->config.pins.srclk != NULL ? self->config.pins.srclk : self->config.pins.rclk;
        }

        clk->value.set(clk, true);
        clk->value.set(clk, false);
    }
#endif
}

static void __snx4595_latch(snx4595_t *self) {
    if (false) {
#if HAL_CAPS(SPI)
    } else if (self->mode == SNx4595_MODE_SPI) {
        self->config.spi_slave->cs->value.set(self->config.spi_slave->cs, true);
        self->config.spi_slave->cs->value.set(self->config.spi_slave->cs, false);
#endif
#if HAL_CAPS(GPIO)
    } else if (self->mode == SNx4595_MODE_PINS) {
        io_pin_t *clk = NULL;
        if (self->config.pins.rclk != NULL && self->config.pins.srclk != NULL) {
            // separate register and serial clocks
            clk = self->config.pins.rclk;
        } else {
            // TODO: the datasheet claims this is possible:
            // "If both clocks are tied together, the storage register is always 
            // one clock pulse ahead of the shift register."
            // but i can't seem to get the timing working right. it would be great
            // to be able to use the same pin for both clocks, only 2 required pins for the whole chain

            // clks are tied togetner srclk is always one pulse ahead of rclk
            // this means we need an extra clk pulse here 
            clk = self->config.pins.rclk != NULL ? self->config.pins.rclk : self->config.pins.srclk;
            // clk->value.set(clk, true);
            // clk->value.set(clk, false);
        }
        clk->value.set(clk, true);
        clk->value.set(clk, false);
    }
#endif
}

#if HAL_CAPS(GPIO)

static void __snx4595_write_byte(snx4595_t *self, uint8_t data, len_t l) {
    bool bit;

    for (uint8_t i = 0; i < SNx4_PIN_CNT; i++) {
        if (self->bit_order == CFG_SYS_BIT_ORDER) {
            bit = (data & (1 << i)) > 0;
        } else {
            bit = (data & (1 << (7 - i))) > 0;
        }
        self->config.pins.ser->value.set(self->config.pins.ser, bit);
        __snx4595_clock(self);
#ifdef SNx4_DEBUG_WRITE
        debug("snx4595: %i:%i", (SNx4_PIN_CNT * l) + i, bit);
#endif
    }

    __snx4595_latch(self);
}
#endif

static void __snx4595_begin_op(snx4595_t *self) {
#if HAL_CAPS(GPIO)
    if (self->mode == SNx4595_MODE_PINS) {
        if (self->config.pins.srclk != NULL) {
            self->config.pins.srclk->value.set(self->config.pins.srclk, false);
        }
        if (self->config.pins.rclk != NULL) {
            self->config.pins.rclk->value.set(self->config.pins.rclk, false);
        }

        if (self->config.pins.srclr != NULL) {
            // TODO: test this works/is necessary?
            self->config.pins.srclr->value.set(self->config.pins.srclr, false);
            self->config.pins.srclr->value.set(self->config.pins.srclr, true);
        }

        if (self->config.pins.oe != NULL) {
            // active low
            self->config.pins.oe->value.set(self->config.pins.oe, false);
        }
    }
#endif
}

static void __snx4595_end_op(snx4595_t *self) {
#if HAL_CAPS(GPIO)
    if (self->mode == SNx4595_MODE_PINS) {
        // TODO: srclr on op_end?

        if (self->config.pins.oe != NULL) {
            self->config.pins.oe->value.set(self->config.pins.oe, true);
        }

        if (self->config.pins.srclk != NULL) {
            self->config.pins.srclk->value.set(self->config.pins.srclk, false);
        }
        if (self->config.pins.rclk != NULL) {
            self->config.pins.rclk->value.set(self->config.pins.rclk, false);
        }
    }
#endif
}

#if HAL_CAPS(PIO)
snx4595_config_t snx4595_get_pio_defaults(pin_number_t pin_base) {
    return (snx4595_config_t) {
        .pio = {
            .pio = pio0,
            .sm_inst = 1,
            .pin_base = pin_base
        }
    };
}

static code_t __snx4595_init_pio(snx4595_t *self) {
    // call into compiled pio code
    snx4595_pio_init(self->config.pio.pio, self->config.pio.sm_inst, self->config.pio.pin_base);

    return CODE_SUCCESS;
}
#endif

#if HAL_CAPS(SPI)
static code_t __snx4595_init_spi(snx4595_t *self) {
    validate(self->config.spi_slave != NULL);

    spi_bus_t *spi = self->config.spi_slave->bus;
    self->config.spi_slave->config.bitorder = BIT_ORDER_MSB;
    self->config.spi_slave->config.data_bits = SERIAL_DATABITS_8;
    self->config.spi_slave->config.phase = SPI_PHASE_0;
    self->config.spi_slave->config.polarity = SPI_POLARITY_0;
    spi_bus_configure(spi, &self->config.spi_slave->config);

    return CODE_SUCCESS;
}
#endif

#if HAL_CAPS(GPIO)
static code_t __snx4595_init_pins(snx4595_t *self) {
    validate(self->config.pins.ser != NULL);
    validate(self->config.pins.rclk != NULL || self->config.pins.srclk != NULL);

    // required pins
    io_pin_config_out(self->config.pins.ser, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);

    // clk pins can be tied together but at least one is required
    if (self->config.pins.srclk != NULL) {
        io_pin_config_out(self->config.pins.srclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }
    if (self->config.pins.rclk != NULL) {
        io_pin_config_out(self->config.pins.rclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }

    // optional pins, can be tied high/low
    if (self->config.pins.oe != NULL) {
        io_pin_config_out(self->config.pins.oe, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }
    if (self->config.pins.srclr != NULL) {
        io_pin_config_out(self->config.pins.srclr, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }

    return CODE_SUCCESS;
}
#endif

code_t snx4595_init(snx4595_t *self, snx4595_mode_t mode, snx4_chain_len_t chain_len, snx4595_config_t *config) {
    validate(chain_len > 0 && chain_len < SNx4595_MAX_CHAIN_LEN);

    self->mode = mode;
    self->chain_length = chain_len;
    self->config = *config;
    self->data = (uint8_t*)mem->alloc(sizeof(uint8_t) * chain_len);
    self->pin_auto_update = true;
    self->bit_order = SYS_CFG(BIT_ORDER);
    self->byte_order = SYS_CFG(BYTE_ORDER);
    self->snx4 = NULL;

    if (self->snx4 != NULL) {
        snx4_gpio_init(self->snx4, self, NULL);
    }

    if (mode == SNx4595_MODE_UNKNOWN) {
        return error(CODE_INVALID_ARGS, "mode is required");
#if HAL_CAPS(SPI)
    } else if (mode == SNx4595_MODE_SPI) {
        if (config->spi_slave == NULL) {
            return error(CODE_INVALID_ARGS, "SPI config is required for SNx4595_MODE_SPI");
        }
        __snx4595_init_spi(self);
#endif
#if HAL_CAPS(GPIO)
    } else if (mode == SNx4595_MODE_PINS) {
        if (self->config.pins.ser == NULL || (self->config.pins.srclk == NULL && self->config.pins.rclk == NULL)) {
            return error(CODE_INVALID_ARGS, "SER, SRCLK, and RCLK pins are required for SNx4595_MODE_PINS");
        }
        return __snx4595_init_pins(self);
#endif
#if HAL_CAPS(PIO)
    } else if (mode == SNx4595_MODE_PIO) {
        if (config.pio.pio == NULL) {
            return error(CODE_INVALID_ARGS, "PIO config is required for SNx4595_MODE_PIO");
        }
        __snx4595_init_pio(self);
        return error(CODE_UNSUPPORTED, "SNx4595_MODE_PIO not supported");
#else
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "unknown or unavailable SNx4595_MODE: %i", mode);
    }

    return CODE_SUCCESS;
}


void snx4595_write_byte(snx4595_t *self, byte_t data) {
    self->data[0] = data;
    __snx4595_begin_op(self);
    if (false) { // to allow for variable hw options below in an if/else
#if HAL_CAPS(SPI)
    } else if (self->mode == SNx4595_MODE_SPI) {
        spi_slave_write(self->config.spi_slave, self->data, 1);
#endif
#if HAL_CAPS(PIO)
    } else if (self->mode == SNx4595_MODE_PIO) {
        snx4595_pio_write(self->config.pio.pio, self->config.pio.sm_inst, (uint32_t)data);
#endif
#if HAL_CAPS(GPIO)
    } else if (self->mode == SNx4595_MODE_PINS) {
        __snx4595_write_byte(self, data, 0);
    }
#endif
    __snx4595_end_op(self);
}

void snx4595_write(snx4595_t *self, void *data, snx4_chain_len_t len) {
    if (len > self->chain_length) {
        raise_error_msgf("data len %i larger than chain_len %i", len, self->chain_length);
    }

    int8_t i;
    for (i = 0; i < len; i++) {
        self->data[i] = ((byte_t *)data)[i];
    }
    // self->data = data;
    __snx4595_begin_op(self);
    if (false) {
#if HAL_CAPS(SPI)
    } else if (self->mode == SNx4595_MODE_SPI) {
        spi_slave_write(self->config.spi_slave, data, len);
        __snx4595_latch(self);
#endif
#if HAL_CAPS(PIO)
    } else if (self->mode == SNx4595_MODE_PIO) {
        if (len > 4) {
            raise_error_msg("PIO only supports a chain length up to 4 devices.");
        }

        uint32_t pdata;
        for (i = 0; i < len; i++) {
            // should this be MSB or LSB?
            pdata |= (self->data[i] << (i * 8));
        }
        snx4595_pio_write(self->config.pio.pio, self->config.pio.sm_inst, pdata);
#endif
#if HAL_CAPS(GPIO)
    } else if (self->mode == SNx4595_MODE_PINS) {
        if (self->byte_order == CFG_SYS_BYTE_ORDER) {
            for (i = 0; i < len; i++) {
                __snx4595_write_byte(self, self->data[i], i);
            }
        } else {
            for (i = len - 1; i >= 0; i--) {
                __snx4595_write_byte(self, self->data[i], i);
            }
        }
    }
#endif
    __snx4595_end_op(self);
}

void snx4595_dispose(snx4595_t *self) {
#if HAL_CAPS(SPI)
    if (self->mode == SNx4595_MODE_SPI) {
        if (self->config.spi_slave != NULL) {
            spi_slave_dispose(self->config.spi_slave);
            self->config.spi_slave = NULL;
        }
    }
#endif

#if HAL_CAPS(GPIO)
    if (self->mode == SNx4595_MODE_PINS) {
        self->config.pins.ser->dispose(self->config.pins.ser);
        self->config.pins.srclk->dispose(self->config.pins.srclk);
        self->config.pins.rclk->dispose(self->config.pins.rclk);
        self->config.pins.srclr->dispose(self->config.pins.srclr);
        self->config.pins.oe->dispose(self->config.pins.oe);
    }
#endif

    // TODO: should we keep track of pins we create and dispose them too?

    free(self->data);
    self->data = NULL;

    free(self);
}

void snx4595_flush(snx4595_t *self) {
    for (int i = 0; i < self->chain_length; i++) {
        snx4595_write_byte(self, self->data[i]);
    }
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
    pin->last_value = value;
    if (self->pin_auto_update) {
        snx4595_write_byte(self, data);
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
    validate(end_pin_num < self->chain_length * SNx4595_PIN_COUNT);
    validate(out_pins != NULL);

    for (int i = start_pin_num; i < end_pin_num; i++) {
        try_fail(snx4595_pin_init(self, &out_pins[i], i, active_high));
    }
    return CODE_SUCCESS;
}

code_t snx4595_pin_init(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    validate(pin != NULL);
    validate(pin_num < self->chain_length * SNx4595_PIN_COUNT);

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

        // if (self->snx4 == NULL) {
        //     error(CODE_NULL_REF, "pin->gpio is already set but snx4165->snx4 is NULL");
        // }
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