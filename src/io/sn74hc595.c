// https://github.com/abc123me/driver-74hc595
// https://github.com/admantium-sg/rp2040-pico-shift-register-74HC595/blob/main/src/rp2040_shift_register.c
// https://github.com/Gerhard-Vienna/PICO-PIO-74HC595/blob/main/CMakeLists.txt


#include "hardware/spi.h"
#include "t3/sn74hc595.h"


/**** PIO FUNCTIONS */
#include "sn74hc595.pio.h"


/**** CHIP FUNCTIONS */
static void sn74hc595_begin_op(sn74hc595_t *self) {
    // if (self->pin_config != NULL) {
    //     if (self->pin_config->oe != NULL) {
    //         output_pin_set_active(self->pin_config->oe, true);
    //     }
    // }
}

static void sn74hc595_end_op(sn74hc595_t *self) {
    // if (self->pin_config != NULL) {
    //     if (self->pin_config->oe != NULL) {
    //         output_pin_set_active(self->pin_config->oe, false);
    //     }
    // }
}

static void sn74hc595_clock(sn74hc595_t *self){
    if (self->spi != NULL) {
        // gpio_put(PICO_DEFAULT_SPI_CSN_PIN, true);
        // sleep_us(1);
        // gpio_put(PICO_DEFAULT_SPI_CSN_PIN, false);
        // sleep_us(1);
    } else if (self->pin_config != NULL) {
        output_pin_set_active(self->pin_config->srclk, true);
        sleep_us(1);
        output_pin_set_active(self->pin_config->srclk, false);
        sleep_us(1);
    }
}

static void sn74hc595_latch(sn74hc595_t *self){
    if (self->spi != NULL) {
        gpio_put(PICO_DEFAULT_SPI_CSN_PIN, true);
        sleep_us(1);
        gpio_put(PICO_DEFAULT_SPI_CSN_PIN, false);
        sleep_us(1);
    } else if (self->pin_config != NULL) {
        output_pin_set_active(self->pin_config->rclk, true);
        sleep_us(1);
        output_pin_set_active(self->pin_config->rclk, false);
        sleep_us(1);
    }
}

void _sn74hc595_write_byte(sn74hc595_t *self, uint8_t data) {
    for (uint8_t i = 7; i >= 0; i--) {
        gpio_put(self->pin_config->ser->pin, (data & (1 << i) != 0));
		sn74hc595_clock(self);
	}
    sn74hc595_latch(self);
}

void *sn74hc595_create(pin_number_t ser, pin_number_t srclk, pin_number_t rclk, pin_number_t srclr, pin_number_t oe, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74hc595_pin_config_t *cfg = malloc(sizeof(sn74hc595_pin_config_t));
    cfg->ser = output_pin_create(ser, true, false);
    // clk pins can be tied together
    cfg->rclk = output_pin_create(rclk, true, false);
    cfg->srclk = output_pin_create(srclk, true, false);
    // optional pins, can be tied high/low
    cfg->oe = output_pin_create(oe, false, false);
    cfg->srclr = output_pin_create(srclr, false, false);

    sn74hc595_t *self = malloc(sizeof(sn74hc595_t));
    self->pin_config = cfg;
    self->spi = NULL;
    self->chain_length = chain_length;
    self->data = malloc(sizeof(uint8_t) * chain_length);

    return self;
}

sn74hc595_t *sn74hc595_create_spi_default(size_t chain_length) {
    uint baud_rate = spi_init(spi_default, SN74HC595_DEF_BAUD_RATE);
    gpio_set_function(PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_TX_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_CSN_PIN, GPIO_FUNC_SIO);

    return sn74hc595_create_spi(spi_default, baud_rate, chain_length);
}

sn74hc595_t *sn74hc595_create_spi(spi_inst_t *spi, uint baud_rate, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74hc595_t *self = malloc(sizeof(sn74hc595_t));
    self->spi = spi;
    self->pin_config = NULL;
    self->chain_length = chain_length;
    self->baud_rate = baud_rate;
    self->data = malloc(sizeof(uint8_t) * chain_length);

    return self;
}

void sn74hc595_write_byte_blocking(sn74hc595_t *self, uint8_t data) {
    self->data[0] = data;
    sn74hc595_begin_op(self);
    if (self->spi != NULL) {
        printf("sn74hc595.spi writing byte: %i\n", data);
        spi_write_blocking(self->spi, &data, 1);
        sn74hc595_latch(self);
    } else if (self->pin_config != NULL) {
        printf("sn74hc595.pins writing byte: %i\n", data);
        _sn74hc595_write_byte(self, data);
    }
    sn74hc595_end_op(self);
}

void sn74hc595_write_blocking(sn74hc595_t *self, uint8_t *data, uint8_t len) {
    if (len > self->chain_length) {
        raise_error_msg("data len %i larger than chain_len %i", len, self->chain_length);
    }

    uint8_t i;
    for (i = 0; i < len; i++) {
        self->data[i] = data[i];
    }
    self->data = data;
    sn74hc595_begin_op(self);
    if (self->spi != NULL) {
        spi_write_blocking(self->spi, data, len);
        sn74hc595_latch(self);
    } else if (self->pin_config != NULL) {
        for (i = 0; i < len; i++) {
            _sn74hc595_write_byte(self, data[i]);
        } 
    }
    sn74hc595_end_op(self);
}

void sn74hc595_set_clear(sn74hc595_t *self) {
    // TODO: hardware clear is specified, else overwrite?
}

void sn74hc595_set_enabled(sn74hc595_t *self, bool input_enabled, bool output_enabled) {
    // TODO: hardware disable if set, else software lock?
}

void sn74hc595_dispose(sn74hc595_t *self) {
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
sn74hc595_pin_t *sn74hc595_get_pin(sn74hc595_t *self, uint pin_num) {
    sn74hc595_pin_t *pin = malloc(sizeof(sn74hc595_pin_t));
    pin->shift_reg = self;
    pin->pin_num = pin_num;
    pin->byte_pos = pin_num / SN74HC595_PIN_COUNT;
    pin->byte_pin = pin_num % SN74HC595_PIN_COUNT;

    return pin;
}

sn74hc595_pin_t *sn74hc595_get_pins(sn74hc595_t *self, uint pin_num) {
    sn74hc595_pin_t *pins = malloc(sizeof(sn74hc595_pin_t) * SN74HC595_PIN_COUNT);

    for (uint8_t i = 0; i < SN74HC595_PIN_COUNT; i++) {
        sn74hc595_pin_t pin = {
            .shift_reg = self,
            .pin_num = pin_num,
            .byte_pin = pin_num / SN74HC595_PIN_COUNT,
            .byte_pin = pin_num % SN74HC595_PIN_COUNT,
        };
        pins[i] = pin;
    }

    return pins;
}

bool sn74hc595_pin_get_value(sn74hc595_pin_t *pin) {
    return (pin->shift_reg->data[pin->byte_pos] & (1 << pin->byte_pin)) == (1 << pin->byte_pin);
}

void sn74hc595_pin_set_value(sn74hc595_pin_t *pin, bool value) {
    pin->shift_reg->data[pin->byte_pos] &= ~(1 << pin->byte_pin);

    sn74hc595_write_byte_blocking(pin->shift_reg, pin->shift_reg->data[pin->byte_pos]);
}

void sn74hc595_pin_dispose(sn74hc595_pin_t *self) {
    self->shift_reg = NULL;
    free(self);
}

void sn74hc595_pins_dispose(sn74hc595_pin_t pins[SN74HC595_PIN_COUNT]) {
    for (uint8_t i = 0; i < SN74HC595_PIN_COUNT; i++) {
        sn74hc595_pin_dispose(&pins[i]);
    }
}

