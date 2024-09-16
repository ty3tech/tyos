#if OS_CAPS_IO_SNx4595

#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"

#define SNx4595_PIN_COUNT         8
// TODO: find out what this is
#define SNx4595_MAX_CHAIN_LEN     4
#define snx4595_DEF_BAUD_RATE     100000


typedef enum {
    SNx4595_MODE_PINS,
    SNx4595_MODE_SPI,
#ifdef HAL_CAPS_PIO
    SNx4595_MODE_PIO,
#endif
    SNx4595_MODE_UNKNOWN,
} snx4595_modes_t;

typedef struct {
    io_pin_t *ser;
    io_pin_t *rclk;
    io_pin_t *srclk;
    io_pin_t *oe;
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

typedef struct {
    spi_t *spi;
    snx4595_pin_config_t *pin_config;
#ifdef HAL_CAPS_PIO
    snx4595_pio_config_t *pio_config;
#endif
    size_t chain_length;
    uint32_t baud_rate;
    bit_order_t bit_order;
    uint8_t pin_auto_update;
    uint8_t *data;
} snx4595_t;


#ifdef HAL_CAPS_PIO
snx4595_t *snx4595_create_pio_default(pin_number_t pin_base, size_t chain_length);
snx4595_t *snx4595_create_pio(PIO pio, inst_num_t sm_inst, pin_number_t pin_base, size_t chain_length);
#endif
#ifdef HAL_CAPS_SPI
snx4595_t *snx4595_create_spi(spi_t *spi, size_t chain_length);
#endif
#ifdef HAL_CAPS_GPIO
snx4595_t *snx4595_create(io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
    io_pin_t *oe, size_t chain_length);
code_t snx4595_init(snx4595_t *self, io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
    io_pin_t *oe, size_t chain_length);
void snx4595_write_byte_blocking(snx4595_t *self, uint8_t data);
void snx4595_write_blocking(snx4595_t *self, uint8_t *data, uint8_t len);
snx4595_modes_t snx4595_get_mode(snx4595_t *self);
char *snx4595_get_mode_name(snx4595_t *self);
void snx4595_dispose(snx4595_t *self);

io_pin_t *snx4595_create_pin(snx4595_t *self, pin_number_t pin_num, bool active_high);
code_t snx4595_init_pin(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif

#endif
