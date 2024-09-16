#if OS_CAPS_IO_SNx4595

#pragma once

#include "t3/core.h"
#include "t3/ic/io/snx4.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"

#define SNx4595_PIN_COUNT         8
// TODO: find out what this is
#define SNx4595_MAX_CHAIN_LEN     4
#define snx4595_DEF_BAUD_RATE     100000


typedef enum {
    SNx4595_MODE_UNKNOWN,
    SNx4595_MODE_PINS,
    SNx4595_MODE_SPI,
#ifdef HAL_CAPS_PIO
    SNx4595_MODE_PIO,
#endif
} snx4595_mode_t;

typedef struct {
    // serial data input
    io_pin_t *ser;
    // storage register clock
    io_pin_t *rclk;
    // shift register clock
    io_pin_t *srclk;
    // output enable
    io_pin_t *oe;
    // shift register clear
    io_pin_t *srclr;
} snx4595_pin_config_t;

#ifdef HAL_CAPS_PIO
#include "hardware/pio.h"

typedef struct {
    PIO pio;
    inst_num_t sm_inst;
    uint32_t pin_base;
} snx4595_pio_config_t;
#endif

typedef union {
    snx4595_pin_config_t pins;
    snx4595_pio_config_t pio;
    spi_t *spi;
} snx4595_config_t;

typedef struct {
    snx4595_mode_t mode;
    snx4595_config_t config;
//     spi_t *spi;
//     snx4595_pin_config_t *pin_config;
// #ifdef HAL_CAPS_PIO
//     snx4595_pio_config_t *pio_config;
// #endif
    snx4_chain_len_t chain_length;
    // uint32_t baud_rate;
    bit_order_t bit_order;
    byte_order_t byte_order;
    uint8_t pin_auto_update;
    byte_t *data;
} snx4595_t;


#ifdef HAL_CAPS_PIO
snx4595_config_t snx4595_get_pio_defaults(pin_number_t pin_base);

// snx4595_t *snx4595_create_pio_default(pin_number_t pin_base, size_t chain_length);
// snx4595_t *snx4595_create_pio(PIO pio, inst_num_t sm_inst, pin_number_t pin_base, size_t chain_length);
#endif
#ifdef HAL_CAPS_SPI
// snx4595_t *snx4595_create_spi(spi_t *spi, size_t chain_length);
#endif
#ifdef HAL_CAPS_GPIO
// snx4595_t *snx4595_create(io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
//     io_pin_t *oe, size_t chain_length);
// code_t snx4595_init_pins(snx4595_t *self, size_t chain_length);
code_t snx4595_init(snx4595_t *self, snx4595_mode_t mode, snx4_chain_len_t chain_len, snx4595_config_t config);
void snx4595_write_byte(snx4595_t *self, byte_t data);
void snx4595_write(snx4595_t *self, byte_t *data, snx4_chain_len_t len);
// snx4595_mode_t snx4595_get_mode(snx4595_t *self);
// char *snx4595_get_mode_name(snx4595_t *self);
void snx4595_dispose(snx4595_t *self);

io_pin_t *snx4595_create_pin(snx4595_t *self, pin_number_t pin_num, bool active_high);
code_t snx4595_init_pin(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif

#endif
