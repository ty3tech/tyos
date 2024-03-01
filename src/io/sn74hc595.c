// https://github.com/abc123me/driver-74hc595

#include "hardware/spi.h"
#include "t3/sn74hc595.h"


// TODO: create bitbang version?
void *sn74hc595_create(uint clock, uint latch, uint mosi, size_t chain_length) {
    
}


sn74hc595_t *sn74hc595_create_spi_default(size_t chain_length) {
    uint baud_rate = spi_init(spi_default, SN74HC595_DEF_BAUD_RATE);
    gpio_set_function(PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_TX_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_CSN_PIN, GPIO_FUNC_SPI);

    return sn74hc595_create_spi(spi_default, baud_rate, chain_length);
}

sn74hc595_t *sn74hc595_create_spi(spi_inst_t *spi, uint baud_rate, size_t chain_length) {
    if (chain_length < 1) {
        raise_error_msg("chain_length must be at least 1");
    }

    sn74hc595_t *self = malloc(sizeof(sn74hc595_t));
    self->spi = spi;
    self->chain_length = chain_length;
    self->baud_rate = baud_rate;

    // for (uint8_t i = 0; i < SN74HC595_PIN_COUNT; i++) {
    //     self->pins[i] = sn74hc595_get_pin(self, i);
    // }

    return self;
}

void sn74hc595_write_blocking(sn74hc595_t *self, uint8_t *data) {
    self->data = data;
    printf("sn74hc595 writing byte: %i\n", data[0]);
    spi_write_blocking(self->spi, data, self->chain_length);
}

void sn74hc595_dispose(sn74hc595_t *self) {
    // for (uint8_t i = 0; i < SN74HC595_PIN_COUNT; i++) {
    //     sn74hc595_pin_dispose(self->pins[i]);
    // }

    spi_deinit(self->spi);
    self->spi = NULL;

    free(self->data);
    self->data = NULL;

    free(self);
}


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

    sn74hc595_write_blocking(pin->shift_reg, pin->shift_reg->data);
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

