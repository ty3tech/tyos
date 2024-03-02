#pragma once

#include "hardware/spi.h"
#include "t3/core.h"
#include "t3/io.h"

#define SN74HC595_PIN_COUNT         8
#define SN74HC595_DEF_BAUD_RATE     1000000

typedef struct {
    output_pin_t *ser;
    output_pin_t *rclk;
    output_pin_t *srclk;
    output_pin_t *oe;
    output_pin_t *srclr;
} sn74hc595_pin_config_t;

typedef struct {
    spi_inst_t *spi;
    sn74hc595_pin_config_t *pin_config;
    size_t chain_length;
    uint baud_rate;
    uint8_t *data;
    // sn74hc595_pin_t pins[SN74HC595_PIN_COUNT];
} sn74hc595_t;

typedef struct {
    uint pin_num;
    sn74hc595_t *shift_reg;
    size_t byte_pin;
    size_t byte_pos;
} sn74hc595_pin_t;


void *sn74hc595_create(pin_number_t ser, pin_number_t srclk, pin_number_t rclk, pin_number_t srclr, pin_number_t oe, size_t chain_length);
sn74hc595_t *sn74hc595_create_spi_default(size_t chain_length);
sn74hc595_t *sn74hc595_create_spi(spi_inst_t *spi, uint baud_rate, size_t chain_length);
void sn74hc595_write_byte_blocking(sn74hc595_t *self, uint8_t data);
void sn74hc595_write_blocking(sn74hc595_t *self, uint8_t *data, uint8_t len);
void sn74hc595_dispose(sn74hc595_t *self);

sn74hc595_pin_t *sn74hc595_get_pin(sn74hc595_t *self, uint pin_num);
sn74hc595_pin_t *sn74hc595_get_pins(sn74hc595_t *self, uint pin_num);
bool sn74hc595_pin_get_value(sn74hc595_pin_t *pin);
void sn74hc595_pin_set_value(sn74hc595_pin_t *pin, bool value);
void sn74hc595_pin_dispose(sn74hc595_pin_t *self);
void sn74hc595_pins_dispose(sn74hc595_pin_t pins[SN74HC595_PIN_COUNT]);
