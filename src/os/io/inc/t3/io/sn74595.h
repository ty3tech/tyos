#if OS_CAPS_IO_SN74595

#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"

#define sn74595_PIN_COUNT         8
// TODO: find out what this is
#define SNx4595_MAX_CHAIN_LEN     4
#define sn74595_DEF_BAUD_RATE     100000


typedef enum {
    SN74595_MODE_PINS,
    SN74595_MODE_SPI,
#ifdef HAL_CAPS_PIO
    SN74595_MODE_PIO,
#endif
    SN74595_MODE_UNKNOWN,
} sn74595_modes_t;

typedef struct {
    io_pin_t *ser;
    io_pin_t *rclk;
    io_pin_t *srclk;
    io_pin_t *oe;
    io_pin_t *srclr;
} sn74595_pin_config_t;

#ifdef HAL_CAPS_PIO
#include "hardware/pio.h"

typedef struct {
    PIO pio;
    inst_num_t sm_inst;
    uint32_t pin_base;
} sn74595_pio_config_t;
#endif

typedef struct {
    spi_t *spi;
    sn74595_pin_config_t *pin_config;
#ifdef HAL_CAPS_PIO
    sn74595_pio_config_t *pio_config;
#endif
    size_t chain_length;
    uint32_t baud_rate;
    bit_order_t bit_order;
    uint8_t pin_auto_update;
    uint8_t *data;
} sn74595_t;


#ifdef HAL_CAPS_PIO
sn74595_t *sn74595_create_pio_default(pin_number_t pin_base, size_t chain_length);
sn74595_t *sn74595_create_pio(PIO pio, inst_num_t sm_inst, pin_number_t pin_base, size_t chain_length);
#endif
#ifdef HAL_CAPS_SPI
sn74595_t *sn74595_create_spi(spi_t *spi, size_t chain_length);
#endif
#ifdef HAL_CAPS_GPIO
sn74595_t *sn74595_create(io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
    io_pin_t *oe, size_t chain_length);
code_t sn74595_init(sn74595_t *self, io_pin_t *ser, io_pin_t *srclk, io_pin_t *rclk, io_pin_t *srclr, 
    io_pin_t *oe, size_t chain_length);
void sn74595_write_byte_blocking(sn74595_t *self, uint8_t data);
void sn74595_write_blocking(sn74595_t *self, uint8_t *data, uint8_t len);
sn74595_modes_t sn74595_get_mode(sn74595_t *self);
char *sn74595_get_mode_name(sn74595_t *self);
void sn74595_dispose(sn74595_t *self);

io_pin_t *sn74595_create_pin(sn74595_t *self, pin_number_t pin_num, bool active_high);
code_t sn74595_init_pin(sn74595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif

#endif
