// https://github.com/abc123me/driver-74hc595
// https://github.com/admantium-sg/rp2040-pico-shift-register-74HC595/blob/main/src/rp2040_shift_register.c

#if OS_CAPS_IO_SN74595

#include "t3/io/sn74595.h"
#include "t3/log.h"


#ifdef HAL_CAPS_PIO
/**** PIO FUNCTIONS */
// https://github.com/Gerhard-Vienna/PICO-PIO-74HC595/blob/main/CMakeLists.txt
#include "sn74595.pio.h"
#endif


/**** CHIP FUNCTIONS */
static void sn74595_begin_op(sn74595_t *self) {
#ifdef HAL_CAPS_GPIO
    if (self->pin_config != NULL) {
        if (self->pin_config->oe != NULL) {
            self->pin_config->oe->value.set(self->pin_config->oe, true);
        }
    }
#endif
}

static void sn74595_end_op(sn74595_t *self) {
#ifdef HAL_CAPS_GPIO
    if (self->pin_config != NULL) {
        if (self->pin_config->oe != NULL) {
            self->pin_config->oe->value.set(self->pin_config->oe, false);
        }
    }
#endif
}

static void sn74595_clock(sn74595_t *self){
#ifdef HAL_CAPS_GPIO
    if (self->pin_config != NULL) {
        self->pin_config->srclk->value.set(self->pin_config->srclk, true);
        self->pin_config->srclk->value.set(self->pin_config->srclk, false);
    }
#endif
}

static void sn74595_latch(sn74595_t *self) {
    if (false) {
#ifdef HAL_CAPS_SPI
    } else if (self->spi != NULL) {
        self->spi->cs->value.set(self->spi->cs, true);
        self->spi->cs->value.set(self->spi->cs, false);
#endif
#ifdef HAL_CAPS_GPIO
    } else if (self->pin_config != NULL) {
        self->pin_config->rclk->value.set(self->pin_config->rclk, true);
        self->pin_config->rclk->value.set(self->pin_config->rclk, false);
    }
#endif
}

#ifdef HAL_CAPS_GPIO
static void _sn74595_write_byte(sn74595_t *self, uint8_t data) {
    bool bit;
    if (self->bit_order == BIT_ORDER_MSB) {
        for (uint8_t i = 0; i < 8; i++) {
            bit = (data & (1 << i)) > 0;
            self->pin_config->ser->value.set(self->pin_config->ser, bit);
            sn74595_clock(self);
        }
    } else {
        for (int8_t i = 7; i >= 0; i--) {
            bit = (data & (1 << i)) > 0;
            self->pin_config->ser->value.set(self->pin_config->ser, bit);
            sn74595_clock(self);
        }
    }
    sn74595_latch(self);
}
#endif

#ifdef HAL_CAPS_PIO
sn74595_t *sn74595_create_pio_default(pin_number_t pin_base, size_t chain_length) {
    return sn74595_create_pio(pio0, 1, pin_base, chain_length);
}

sn74595_t *sn74595_create_pio(PIO pio, inst_num_t sm_inst, pin_number_t pin_base, size_t chain_length) {
    sn74595_pio_config_t *cfg = (sn74595_pio_config_t*)talloc(sizeof(sn74595_pio_config_t));
    cfg->pio = pio;
    cfg->sm_inst = sm_inst;
    cfg->pin_base = pin_base;

    sn74595_t *self = (sn74595_t*)talloc(sizeof(sn74595_t));
    self->pio_config = cfg;
    self->pin_auto_update = true;
    self->spi = NULL;
    self->pin_config = NULL;
    self->chain_length = chain_length;
    self->data = (uint8_t*)talloc(sizeof(uint8_t) * chain_length);
    
    sn74595_pio_init(pio, sm_inst, pin_base);

    return self;
}
#endif

#ifdef HAL_CAPS_SPI
sn74595_t *sn74595_create_spi(spi_t *spi, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74595_t *self = (sn74595_t*)talloc(sizeof(sn74595_t));
    self->spi = spi;
    self->pin_auto_update = true;
    self->pin_config = NULL;
#ifdef HAL_CAPS_PIO
    self->pio_config = NULL;
#endif
    self->chain_length = chain_length;
    self->data = (uint8_t*)talloc(sizeof(uint8_t) * chain_length);
    spi->config.bitorder = BIT_ORDER_MSB;
    spi->config.data_bits = SERIAL_DATABITS_8;
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    spi_configure(spi);

    return self;
}
#endif

#ifdef HAL_CAPS_GPIO
sn74595_t *sn74595_create(io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
    io_pin_t *oe, size_t chain_length) {
    sn74595_t *self = (sn74595_t*)talloc(sizeof(sn74595_t));
    sn74595_init(self, ser, srclk, rclk, srclr, oe, chain_length);
    return self;
}

code_t sn74595_init(sn74595_t *self, io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, 
    io_pin_t *srclr, io_pin_t *oe, size_t chain_length) {
    validate(chain_length > 0);
    validate(rclk != NULL);
    validate(ser != NULL);

    sn74595_pin_config_t *cfg = (sn74595_pin_config_t*)mem.alloc0(sizeof(sn74595_pin_config_t));
    
    cfg->rclk = rclk; // shift reg clock
    cfg->ser = ser; // shift trigger
    cfg->srclk = srclk; // main clock
    cfg->oe = oe;
    cfg->srclr = srclr;

    // required pins
    io_pin_config_out(rclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(ser, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);

    if (srclk != NULL) {
        // clk pins can be tied together
        io_pin_config_out(srclk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }

    // optional pins, can be tied high/low
    if (oe != NULL) {
        io_pin_config_out(oe, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }
    if (srclr != NULL) {
        io_pin_config_out(srclr, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    }

    self->pin_config = cfg;
    self->pin_auto_update = true;
    self->bit_order = BIT_ORDER_LSB;
    self->spi = NULL;
#ifdef HAL_CAPS_PIO
    self->pio_config = NULL;
#endif
    self->chain_length = chain_length;
    self->data = (uint8_t*)talloc(sizeof(uint8_t) * chain_length);

    return CODE_SUCCESS;
}
#endif

void sn74595_write_byte_blocking(sn74595_t *self, uint8_t data) {
    self->data[0] = data;
    sn74595_begin_op(self);
    if (false) { // to allow for variable hw options below in an if/else
#ifdef HAL_CAPS_SPI
    } else if (self->spi != NULL) {
        spi_write(self->spi, self->data, 1);
#endif
#ifdef HAL_CAPS_PIO
    } else if (self->pio_config != NULL) {
        sn74595_pio_write(self->pio_config->pio, self->pio_config->sm_inst, (uint32_t)data);
#endif
#ifdef HAL_CAPS_GPIO
    } else if (self->pin_config != NULL) {
        _sn74595_write_byte(self, data);
    }
#endif
    sn74595_end_op(self);
}

void sn74595_write_blocking(sn74595_t *self, uint8_t *data, uint8_t len) {
    if (len > self->chain_length) {
        raise_error_msgf("data len %i larger than chain_len %i", len, self->chain_length);
    }

    uint8_t i;
    for (i = 0; i < len; i++) {
        self->data[i] = data[i];
    }
    self->data = data;
    sn74595_begin_op(self);
    if (false) {
#ifdef HAL_CAPS_SPI
    } else if (self->spi != NULL) {
        spi_write(self->spi, data, len);
        sn74595_latch(self);
#endif
#ifdef HAL_CAPS_PIO
    } else if (self->pio_config != NULL) {
        if (len > 4) {
            raise_error_msg("PIO only supports a chain length up to 4 devices.");
        }

        uint32_t pdata;
        for (i = 0; i < len; i++) {
            // should this be MSB or LSB?
            pdata |= (data[i] << (i * 8));
        }
        sn74595_pio_write(self->pio_config->pio, self->pio_config->sm_inst, pdata);
#endif
#ifdef HAL_CAPS_GPIO
    } else if (self->pin_config != NULL) {
        for (i = 0; i < len; i++) {
            _sn74595_write_byte(self, data[i]);
        } 
    }
#endif
    sn74595_end_op(self);
}

void sn74595_set_clear(sn74595_t *self) {
    // TODO: hardware clear is specified, else overwrite?
}

void sn74595_set_enabled(sn74595_t *self, bool input_enabled, bool output_enabled) {
    // TODO: hardware disable if set, else software lock?
}

sn74595_modes_t sn74595_get_mode(sn74595_t *self) {
    if (false) {
        return 0;
#ifdef HAL_CAPS_SPI
    } else if (self->spi != NULL) {
        return SN74595_MODE_SPI;
#endif
#ifdef HAL_CAPS_GPIO
    } else if (self->pin_config != NULL) {
        return SN74595_MODE_PINS;
#endif
#ifdef HAL_CAPS_PIO
    } else if (self->pio_config != NULL) {
        return SN74595_MODE_PIO;
#endif
    } else {
        raise_error_msg("unable to determine SN74595_MODE");
        return SN74595_MODE_UNKNOWN;
    }
}

void sn74595_dispose(sn74595_t *self) {
#ifdef HAL_CAPS_SPI
    if (self->spi != NULL) {
        spi_dispose(self->spi);
        self->spi = NULL;
    }
#endif

#ifdef HAL_CAPS_GPIO
    if (self->pin_config != NULL) {
        io_pin_dispose(self->pin_config->ser);
        io_pin_dispose(self->pin_config->srclk);
        io_pin_dispose(self->pin_config->rclk);
        io_pin_dispose(self->pin_config->srclr);
        io_pin_dispose(self->pin_config->oe);
        free(self->pin_config);
        self->pin_config = NULL;
    }
#endif

    // TODO: should we keep track of pins we create and dispose them too?

    free(self->data);
    self->data = NULL;

    free(self);
}

#ifdef HAL_CAPS_GPIO
/**** PIN FUNCTIONS */
bool __sn74595_pin_get_value(io_pin_t *pin) {
    sn74595_t *self = (sn74595_t*)pin->parent;
    uint8_t byte_pos = pin->pin_num / sn74595_PIN_COUNT;
    uint8_t byte_pin = pin->pin_num % sn74595_PIN_COUNT;
    return (self->data[byte_pos] & (1 << byte_pin)) == (1 << byte_pin);
}

void __sn74595_pin_set_value(io_pin_t *pin, bool value) {
    sn74595_t *self = (sn74595_t*)pin->parent;
    uint8_t byte_pos = pin->pin_num / sn74595_PIN_COUNT;
    uint8_t byte_pin = pin->pin_num % sn74595_PIN_COUNT;
    uint8_t data = self->data[byte_pos];
    if (value) {
        data |= 1 << byte_pin;
    } else {
        data &= ~(1 << byte_pin);
    }
    if (self->pin_auto_update) {
        sn74595_write_byte_blocking(self, data);
    }
}

io_dir_t __sn74595_pin_get_dir(io_pin_t *self) {
    return IO_DIR_OUT;
}

void __sn74595_pin_set_dir(io_pin_t *self, io_dir_t dir) {
    error(CODE_INVALID_ACTION, "SN74595 pin[%i] can only be output_mode", self->pin_num);
}


io_pin_t *__pin_output_mode(io_pin_t *self, bool active_high, bool init_value) {
    // stub to satisfy interface, can only be output mode
    self->active_high = active_high;
    self->value.set(self, init_value);
    return self;
}

io_pin_t *__pin_input_mode(io_pin_t *self, bool active_high, io_pull_t pull) {
    raise_error_msgf("SN74595 pin[%i] can only be output_mode", self->pin_num);
    return self;
}

io_pin_t *sn74595_get_pin(sn74595_t *self, pin_number_t pin_num, bool active_high) {
    io_pin_t *pin = io_pin_create(self, pin_num, active_high);
    pin->value.get = &__sn74595_pin_get_value;
    pin->value.set = &__sn74595_pin_set_value;
    pin->dir.get = __sn74595_pin_get_dir;
    pin->dir.set = __sn74595_pin_set_dir;
    // pin->output_mode = &__pin_output_mode;
    // pin->input_mode = &__pin_input_mode;
    return pin;
}
#endif

#endif