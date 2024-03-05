// https://github.com/abc123me/driver-74hc595
// https://github.com/admantium-sg/rp2040-pico-shift-register-74HC595/blob/main/src/rp2040_shift_register.c
// https://github.com/Gerhard-Vienna/PICO-PIO-74HC595/blob/main/CMakeLists.txt


#include "hardware/spi.h"
#include "hardware/clocks.h"
#include "t3/sn74595.h"
#include "sn74595.pio.h"


/**** PIO FUNCTIONS */
#include "sn74595.pio.h"


/**** CHIP FUNCTIONS */
static void sn74595_begin_op(sn74595_t *self) {
    // if (self->pin_config != NULL) {
    //     if (self->pin_config->oe != NULL) {
    //         output_pin_set_active(self->pin_config->oe, true);
    //     }
    // }
}

static void sn74595_end_op(sn74595_t *self) {
    // if (self->pin_config != NULL) {
    //     if (self->pin_config->oe != NULL) {
    //         output_pin_set_active(self->pin_config->oe, false);
    //     }
    // }
}

static void sn74595_clock(sn74595_t *self){
    // if (self->spi != NULL) {
    //     // gpio_put(PICO_DEFAULT_SPI_CSN_PIN, true);
    //     // sleep_us(1);
    //     // gpio_put(PICO_DEFAULT_SPI_CSN_PIN, false);
    //     // sleep_us(1);
    // } else 
    if (self->pin_config != NULL) {
        printf("clocking data\n");
        // sleep_us(5);
        output_pin_set_active(self->pin_config->srclk, true);
        // sleep_us(5);
        output_pin_set_active(self->pin_config->srclk, false);
        // sleep_us(5);
    }
}

static void sn74595_latch(sn74595_t *self){
    if (self->spi != NULL) {
        // sleep_us(5);
        gpio_put(5, true);
        // sleep_us(5);
        gpio_put(5, false);
        // sleep_us(5);
    } else if (self->pin_config != NULL) {
        printf("latching data\n");
        // sleep_us(5);
        output_pin_set_active(self->pin_config->rclk, true);
        // sleep_us(5);
        output_pin_set_active(self->pin_config->rclk, false);
        // sleep_us(5);
    }
}

static void _sn74595_write_byte(sn74595_t *self, uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        int bit = (data & (1 << i)) != 0;
        printf("setting bit %i to %i\n", i, bit);
        gpio_put(self->pin_config->ser->pin, bit);
		sn74595_clock(self);
        // gpio_put(self->pin_config->ser->pin, 0);
	}
    sn74595_latch(self);
}

sn74595_t *sn74595_create_pio_default(uint pin_base, size_t chain_length) {
    return sn74595_create_pio(pio0, 1, pin_base, chain_length);
}

sn74595_t *sn74595_create_pio(PIO pio, uint sm, uint pin_base, size_t chain_length) {
    sn74595_pio_config_t *cfg = malloc(sizeof(sn74595_pio_config_t));
    cfg->pio = pio;
    cfg->sm = sm;
    cfg->pin_base = pin_base;

    sn74595_t *self = malloc(sizeof(sn74595_t));
    self->pio_config = cfg;
    self->spi = NULL;
    self->pin_config = NULL;
    self->chain_length = chain_length;
    self->data = malloc(sizeof(uint8_t) * chain_length);
    
    sn74595_pio_init(pio, sm, pin_base);

    return self;
}

sn74595_t *sn74595_create(pin_number_t ser, pin_number_t srclk, pin_number_t rclk, pin_number_t srclr, pin_number_t oe, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74595_pin_config_t *cfg = malloc(sizeof(sn74595_pin_config_t));
    cfg->rclk = output_pin_create(rclk, true, false);
    cfg->ser = output_pin_create(ser, true, false);
    // clk pins can be tied together
    cfg->srclk = output_pin_create(srclk, true, false);
    // optional pins, can be tied high/low
    cfg->oe = NULL;  //output_pin_create(oe, false, false);
    cfg->srclr = NULL; //output_pin_create(srclr, false, false);

    sn74595_t *self = malloc(sizeof(sn74595_t));
    self->pin_config = cfg;
    self->spi = NULL;
    self->pio_config = NULL;
    self->chain_length = chain_length;
    self->data = malloc(sizeof(uint8_t) * chain_length);

    return self;
}

sn74595_t *sn74595_create_spi_default(size_t chain_length) {
    spi_deinit(spi_default);
    uint baud_rate = spi_init(spi_default, sn74595_DEF_BAUD_RATE);
    gpio_set_function(PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_TX_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_CSN_PIN, GPIO_FUNC_SPI);

    return sn74595_create_spi(spi_default, baud_rate, chain_length);
}

sn74595_t *sn74595_create_spi(spi_inst_t *spi, uint baud_rate, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74595_t *self = malloc(sizeof(sn74595_t));
    self->spi = spi;
    self->pin_config = NULL;
    self->pio_config = NULL;
    self->chain_length = chain_length;
    self->baud_rate = baud_rate;
    self->data = malloc(sizeof(uint8_t) * chain_length);

    printf("sn74595: SPI initialized at baud: %i\n", baud_rate);

    return self;
}

void sn74595_write_byte_blocking(sn74595_t *self, uint8_t data) {
    self->data[0] = data;
    // sn74595_begin_op(self);
    if (self->spi != NULL) {
        printf("sn74595.spi writing byte: %i\n", data);
        spi_write_blocking(self->spi, self->data, 1);
        // sn74595_latch(self);
    } else if (self->pio_config != NULL) {
        sn74595_pio_write(self->pio_config->pio, self->pio_config->sm, data);
    } else if (self->pin_config != NULL) {
        // printf("sn74595.pins writing byte: %i\n", data);
        _sn74595_write_byte(self, data);
    }
    // sn74595_end_op(self);
}

void sn74595_write_blocking(sn74595_t *self, uint8_t *data, uint8_t len) {
    if (len > self->chain_length) {
        raise_error_msg("data len %i larger than chain_len %i", len, self->chain_length);
    }

    uint8_t i;
    for (i = 0; i < len; i++) {
        self->data[i] = data[i];
    }
    self->data = data;
    sn74595_begin_op(self);
    if (self->spi != NULL) {
        spi_write_blocking(self->spi, data, len);
        sn74595_latch(self);
    } else if (self->pin_config != NULL) {
        for (i = 0; i < len; i++) {
            _sn74595_write_byte(self, data[i]);
        } 
    }
    sn74595_end_op(self);
}

void sn74595_set_clear(sn74595_t *self) {
    // TODO: hardware clear is specified, else overwrite?
}

void sn74595_set_enabled(sn74595_t *self, bool input_enabled, bool output_enabled) {
    // TODO: hardware disable if set, else software lock?
}

sn74595_modes_t sn74595_get_mode(sn74595_t *self) {
    if (self->spi != NULL) {
        return SN74595_MODE_SPI;
    } else if (self->pin_config != NULL) {
        return SN74595_MODE_PINS;
    } else if (self->pio_config != NULL) {
        return SN74595_MODE_PIO;
    } else {
        raise_error_msg("unable to determine SN74595_MODE");
        return SN74595_MODE_UNKNOWN;
    }
}

char *sn74595_get_mode_name(sn74595_t *self) {
    if (self->spi != NULL) {
        return "SPI";
    } else if (self->pin_config != NULL) {
        return "PINS";
    } else if (self->pio_config != NULL) {
        return "PIO";
    } else {
        raise_error_msg("unable to determine SN74595_MODE");
        return "UNKNOWN";
    }
}

void sn74595_dispose(sn74595_t *self) {
    if (self->spi != NULL) {
        spi_deinit(self->spi);
        self->spi = NULL;
    }

    if (self->pin_config != NULL) {
        output_pin_dispose(self->pin_config->ser);
        output_pin_dispose(self->pin_config->srclk);
        output_pin_dispose(self->pin_config->rclk);
        output_pin_dispose(self->pin_config->srclr);
        output_pin_dispose(self->pin_config->oe);
        free(self->pin_config);
        self->pin_config = NULL;
    }

    free(self->data);
    self->data = NULL;

    free(self);
}


/**** PIN FUNCTIONS */
sn74595_pin_t *sn74595_get_pin(sn74595_t *self, uint pin_num) {
    sn74595_pin_t *pin = malloc(sizeof(sn74595_pin_t));
    pin->shift_reg = self;
    pin->pin_num = pin_num;
    pin->byte_pos = pin_num / sn74595_PIN_COUNT;
    pin->byte_pin = pin_num % sn74595_PIN_COUNT;

    return pin;
}

sn74595_pin_t *sn74595_get_pins(sn74595_t *self, uint pin_num) {
    sn74595_pin_t *pins = malloc(sizeof(sn74595_pin_t) * sn74595_PIN_COUNT);

    for (uint8_t i = 0; i < sn74595_PIN_COUNT; i++) {
        sn74595_pin_t pin = {
            .shift_reg = self,
            .pin_num = pin_num,
            .byte_pin = pin_num / sn74595_PIN_COUNT,
            .byte_pin = pin_num % sn74595_PIN_COUNT,
        };
        pins[i] = pin;
    }

    return pins;
}

bool sn74595_pin_get_value(sn74595_pin_t *pin) {
    return (pin->shift_reg->data[pin->byte_pos] & (1 << pin->byte_pin)) == (1 << pin->byte_pin);
}

void sn74595_pin_set_value(sn74595_pin_t *pin, bool value) {
    pin->shift_reg->data[pin->byte_pos] &= ~(1 << pin->byte_pin);

    sn74595_write_byte_blocking(pin->shift_reg, pin->shift_reg->data[pin->byte_pos]);
}

void sn74595_pin_dispose(sn74595_pin_t *self) {
    self->shift_reg = NULL;
    free(self);
}

void sn74595_pins_dispose(sn74595_pin_t pins[sn74595_PIN_COUNT]) {
    for (uint8_t i = 0; i < sn74595_PIN_COUNT; i++) {
        sn74595_pin_dispose(&pins[i]);
    }
}

