
#pragma once

#include "t3/core.h"
#include "t3/ic/io/snx4.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"


#if OS_CAPS(IC_SNx4595)


#define SNx4595_PIN_COUNT         8
// TODO: find out what this is
#define SNx4595_MAX_CHAIN_LEN     4
#define snx4595_DEF_BAUD_RATE     100000


typedef enum {
    SNx4595_MODE_UNKNOWN,
    SNx4595_MODE_PINS,
#if HAL_CAPS(SPI)
    SNx4595_MODE_SPI,
#endif
#if HAL_CAPS(PIO)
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

// #if HAL_CAPS(PIO)
// #include "hardware/pio.h"

// typedef struct {
//     PIO pio;
//     inst_num_t sm_inst;
//     uint32_t pin_base;
// } snx4595_pio_config_t;
// #endif

typedef union {
    snx4595_pin_config_t pins;
// #if HAL_CAPS(PIO)
//     snx4595_pio_config_t pio;
// #endif
#if HAL_CAPS(SPI)
    spi_slave_t *spi_slave;
#endif
} snx4595_config_t;


typedef struct __snx4595 {
    snx4595_mode_t mode;
    snx4595_config_t config;
    snx4_chain_len_t chain_length;
    bit_order_t bit_order;
    byte_order_t byte_order;
    uint8_t pin_auto_update;
    byte_t *data;
    snx4_gpio_t *snx4;
    union {
        snx4595_pin_config_t pins_config;
// #if HAL_CAPS(PIO)
//         snx4595_pio_config_t pio_config;
// #endif
    };
} snx4595_t;


#if HAL_CAPS(PIO)
snx4595_config_t snx4595_get_pio_defaults(pin_number_t pin_base);
#endif
#if HAL_CAPS(GPIO)
code_t snx4595_init(snx4595_t *self, snx4595_mode_t mode, snx4_chain_len_t chain_len, snx4595_config_t *config);
void snx4595_write_byte(snx4595_t *self, byte_t data);
void snx4595_write(snx4595_t *self, void *data, snx4_chain_len_t len);
void snx4595_flush(snx4595_t *self);
void snx4595_dispose(snx4595_t *self);


gpio_ctrl_t *snx4595_create_gpio(snx4595_t *self, bool active_high);
io_pin_t *snx4595_pin_create(snx4595_t *self, pin_number_t pin_num, bool active_high);
io_pin_t *snx4595_pin_create_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high);
io_pin_t *snx4595_pin_create_all(snx4595_t *self, bool active_high);
code_t snx4595_pin_init_all(snx4595_t *self, bool active_high, io_pin_t out_pins[SNx4595_PIN_COUNT]);
code_t snx4595_pin_init_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high, io_pin_t *out_pins);
code_t snx4595_pin_init(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif

#endif