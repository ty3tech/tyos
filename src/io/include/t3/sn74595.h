#pragma once

#include "hardware/spi.h"
#include "hardware/pio.h"
#include "t3/core.h"
#include "t3/io.h"

#define sn74595_PIN_COUNT         8
#define sn74595_DEF_BAUD_RATE     100000


typedef enum {
    SN74595_MODE_PINS,
    SN74595_MODE_SPI,
    SN74595_MODE_PIO,
    SN74595_MODE_UNKNOWN,
} sn74595_modes_t;

typedef struct {
    output_pin_t *ser;
    output_pin_t *rclk;
    output_pin_t *srclk;
    output_pin_t *oe;
    output_pin_t *srclr;
} sn74595_pin_config_t;

typedef struct {
    PIO pio;
    uint sm;
    uint pin_base;
} sn74595_pio_config_t;

typedef struct {
    spi_inst_t *spi;
    sn74595_pin_config_t *pin_config;
    sn74595_pio_config_t *pio_config;
    size_t chain_length;
    uint baud_rate;
    bit_order_t bit_order;
    uint8_t pin_auto_update;
    uint8_t *data;
} sn74595_t;

typedef struct {
    uint pin_num;
    sn74595_t *shift_reg;
    size_t byte_pin;
    size_t byte_pos;
} sn74595_pin_t;


sn74595_t *sn74595_create(pin_number_t ser, pin_number_t srclk, pin_number_t rclk, pin_number_t srclr, pin_number_t oe, size_t chain_length);
sn74595_t *sn74595_create_pio_default(uint pin_base, size_t chain_length);
sn74595_t *sn74595_create_pio(PIO pio, uint sm, uint pin_base, size_t chain_length);
sn74595_t *sn74595_create_spi_default(size_t chain_length);
sn74595_t *sn74595_create_spi(spi_inst_t *spi, uint baud_rate, size_t chain_length);
void sn74595_write_byte_blocking(sn74595_t *self, uint8_t data);
void sn74595_write_blocking(sn74595_t *self, uint8_t *data, uint8_t len);
sn74595_modes_t sn74595_get_mode(sn74595_t *self);
char *sn74595_get_mode_name(sn74595_t *self);
void sn74595_dispose(sn74595_t *self);

io_pin_t *sn74595_get_pin(sn74595_t *self, uint pin_num, bool active_high);
sn74595_pin_t *sn74595_get_pins(sn74595_t *self, uint pin_num);
bool sn74595_pin_get_value(sn74595_pin_t *pin);
void sn74595_pin_set_value(sn74595_pin_t *pin, bool value);
void sn74595_pin_dispose(sn74595_pin_t *self);
void sn74595_pins_dispose(sn74595_pin_t pins[sn74595_PIN_COUNT]);
